// Copyright (C) 2026 Cino. SPDX-License-Identifier: GPL-3.0-only
// Standalone deterministic mutation harness. See docs/engine-fuzz.md for limits.
#include "EngineTestSupport.h"
#include "../engine/MixedModeDecider.h"
#include <filesystem>
#include <fstream>
#include <random>
#include <cstdlib>

static void requireImpl(bool ok, const char* condition, int line, const std::string* input = nullptr, uint64_t mode = 0, unsigned newCharCount = 0, size_t charIndex = 0) {
    if (!ok) {
        std::fprintf(stderr, "fuzz invariant failed at line %d: %s mode=%llu newCharCount=%u charIndex=%zu",
            line, condition, static_cast<unsigned long long>(mode), newCharCount, charIndex);
        if (input) {
            std::fprintf(stderr, " input_size=%zu input_hex=", input->size());
            for (unsigned char ch : *input) std::fprintf(stderr, "%02x", static_cast<unsigned>(ch));
        }
        std::fprintf(stderr, "\n");
        std::fflush(stderr);
        std::abort();
    }
}
#define require(condition) requireImpl((condition), #condition, __LINE__)
#define requireCtx(condition, inputRef, modeVal, countVal, idxVal) requireImpl((condition), #condition, __LINE__, &(inputRef), (modeVal), (countVal), (idxVal))
static void exerciseImpl(const std::string& input, uint64_t mode) {
    vKeyConfig cfg{};
    cfg.language = static_cast<int>(mode & 1);
    cfg.inputType = static_cast<int>((mode >> 1) & 1);
    cfg.mixedEnglish = static_cast<int>((mode >> 2) & 1);
    cfg.mixedFixLast = static_cast<int>((mode >> 3) & 1);
    cfg.quickStartConsonant = static_cast<int>((mode >> 4) & 1);
    cfg.quickEndConsonant = static_cast<int>((mode >> 5) & 1);
    cfg.quickTelex = static_cast<int>((mode >> 6) & 1);
    cfg.restoreIfWrongSpelling = static_cast<int>((mode >> 7) & 1);
    cfg.checkSpelling = static_cast<int>((mode >> 8) & 1);
    cfg.useMacro = 1;
    cfg.useMacroInEnglishMode = 1;
    cfg.autoCapsMacro = static_cast<int>((mode >> 9) & 1);
    cfg.codeTable = static_cast<int>((mode >> 10) % 3);
    vKeySetConfig(cfg);
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, cfg, 0, false);
    startNewSession();
    initMacroMap(nullptr, 0);
    addMacro("tm", "nx"); addMacro("nx", "Nested");
    // Bound keys and contents independently; macro UTF-8 loader is exercised too.
    addMacro(input.substr(0, 8), input.substr(std::min<size_t>(8, input.size()), 64));
    initSmartSwitchKey(nullptr, 0);
    setAppInputMethodStatus("fuzz-cache-reset", 0);
    const std::string app = "fuzz-" + input.substr(0, 16);
    getAppInputMethodStatus(app, cfg.language);
    setAppInputMethodStatus(app, static_cast<int>(mode & 0x7f));
    peekAppInputMethodStatus(app);
    for (size_t idx = 0; idx < input.size(); ++idx) {
        const unsigned char c = static_cast<unsigned char>(input[idx]);
        const auto key = charToKeyCode(static_cast<char>(c));
        const bool caps = c >= 'A' && c <= 'Z';
        if (cfg.language)
            vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, key, cfg, caps ? 1 : 0, false);
        else
            vEnglishMode(vKeyEventState::KeyDown, key, caps, false);
        requireCtx(pData->newCharCount <= MAX_BUFF, input, mode, static_cast<unsigned>(pData->newCharCount), idx);
        for (unsigned n = 0; n < pData->newCharCount; ++n) {
            volatile auto observed = pData->charData[n]; (void)observed;
        }
        for (auto ch : pData->macroData) { volatile auto observed = ch; (void)observed; }
        if (pData->code == vRestoreAndStartNewSession) startNewSession();
    }
    // Direct boundary variations for retroactive correction/restore decisions.
    MixedModeDecider decider;
    MixedWord last;
    last.keys.assign(mode % 34, KEY_A);
    last.vietnamese.assign((mode >> 6) % 34, KEY_A);
    last.score = 0; last.contextBefore = 0; last.english = false;
    decider.setMixedLastForTest(last);
    Uint32 raw[MAX_BUFF]{};
    MixedWordInput in{};
    in.keys = input.substr(0, 32); in.changed = true;
    in.spellingOk = true; in.valid = true; in.spaceFollows = true;
    in.fixLastEnabled = true; in.rawKeys = raw; in.vietnamese = raw;
    in.rawCount = static_cast<int>((mode >> 12) % (MAX_BUFF + 1));
    in.vietnameseCount = in.rawCount; in.shownLength = in.rawCount;
    auto decision = decider.decide(in);
    if (decision.fixLast) {
        requireCtx(decision.lastShownCount + 1 + in.shownLength < MAX_BUFF, input, mode, static_cast<unsigned>(decision.lastShownCount + 1 + in.shownLength), 0);
        requireCtx(decision.lastText.size() + 1 + (decision.restore ? in.rawCount : in.shownLength) <= MAX_BUFF, input, mode, static_cast<unsigned>(decision.lastText.size() + 1 + (decision.restore ? in.rawCount : in.shownLength)), 0);
    }
}


static void exercise(const std::string& input, uint64_t mode) {
    try {
        exerciseImpl(input, mode);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "fuzz exception: %s mode=%llu input_hex=", error.what(),
            static_cast<unsigned long long>(mode));
        for (unsigned char c : input) std::fprintf(stderr, "%02x", static_cast<unsigned>(c));
        std::fprintf(stderr, "\n");
        std::fflush(stderr);
        std::exit(1);
    }
}

int main(int argc, char** argv) {
    if (argc != 3) { std::fprintf(stderr, "usage: EngineFuzz corpus-directory seconds\n"); return 2; }
    char* end = nullptr;
    const long seconds = std::strtol(argv[2], &end, 10);
    if (!end || *end || seconds < 1 || seconds > 86400) return 2;
    std::vector<std::string> seeds;
    std::vector<std::filesystem::path> paths;
    for (auto& entry : std::filesystem::directory_iterator(argv[1]))
        if (entry.is_regular_file() && entry.path().extension() == ".txt") paths.push_back(entry.path());
    std::sort(paths.begin(), paths.end());
    for (auto& path : paths) {
        std::ifstream file(path, std::ios::binary);
        std::string seed((std::istreambuf_iterator<char>(file)), {});
        if (!file.eof() && file.fail()) return 2;
        if (seed.empty() || seed.size() > 512) return 2;
        seeds.push_back(std::move(seed));
    }
    if (seeds.empty()) return 2;
    pData = static_cast<vKeyHookState*>(vKeyInit());
    std::mt19937_64 rng(0x454153594b4559ULL);
    uint64_t executions = 0;
    const auto start = std::chrono::steady_clock::now();
    for (auto& seed : seeds) { exercise(seed, rng()); ++executions; }
    const std::string alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 <>~.,/;:_!?@'\"";
    do {
        std::string data = seeds[rng() % seeds.size()];
        for (unsigned n = 0, count = 1 + static_cast<unsigned>(rng() % 12); n < count; ++n) {
            const auto op = rng() % 4;
            const auto pos = data.empty() ? 0 : rng() % data.size();
            if (op == 0 && !data.empty()) data[pos] = alphabet[rng() % alphabet.size()];
            else if (op == 1 && data.size() < 512) data.insert(pos, 1, alphabet[rng() % alphabet.size()]);
            else if (op == 2 && !data.empty()) data.erase(pos, 1);
            else if (data.size() < 256) data += data;
        }
        exercise(data, rng()); ++executions;
    } while (std::chrono::steady_clock::now() - start < std::chrono::seconds(seconds));
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("clean duration_seconds=%.3f executions=%llu corpus_files=%zu max_input_bytes=512 seed=0x454153594b4559\n",
        elapsed, static_cast<unsigned long long>(executions), seeds.size());
}
