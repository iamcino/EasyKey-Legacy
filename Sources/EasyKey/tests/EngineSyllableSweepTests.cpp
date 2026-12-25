#include "EngineTestSupport.h"
#include "../engine/MixedWords.h"

//Every Vietnamese syllable typed in Telex keeps its marks at the word break
//(owner report 2026-12-21: "đất" came back as "ddaats"). The sweep builds
//onset x rhyme x tone (spelling rules: k/gh/ngh before e ê i, c/g/ng
//elsewhere; stop codas only with sắc or nặng), types each one with the
//tone last and with the tone key right after the vowel it marks or any
//later vowel (before the coda), then a space, and expects the word itself. It runs in Vietnamese
//mode under the settings that change the word-end restores: Smart typing
//on and off, free tone placement on and off, old and new mark placement.
//A few combinations are not words and are restored on purpose; they are
//listed in sweepSkip with the rule that restores them.

namespace {

struct ToneRow { wchar_t base; const wchar_t* toned; }; //toned: sắc huyền hỏi ngã nặng
const ToneRow kToned[] = {
    { L'a', L"\u00e1\u00e0\u1ea3\u00e3\u1ea1" }, { L'\u0103', L"\u1eaf\u1eb1\u1eb3\u1eb5\u1eb7" },
    { L'\u00e2', L"\u1ea5\u1ea7\u1ea9\u1eab\u1ead" }, { L'e', L"\u00e9\u00e8\u1ebb\u1ebd\u1eb9" },
    { L'\u00ea', L"\u1ebf\u1ec1\u1ec3\u1ec5\u1ec7" }, { L'i', L"\u00ed\u00ec\u1ec9\u0129\u1ecb" },
    { L'o', L"\u00f3\u00f2\u1ecf\u00f5\u1ecd" }, { L'\u00f4', L"\u1ed1\u1ed3\u1ed5\u1ed7\u1ed9" },
    { L'\u01a1', L"\u1edb\u1edd\u1edf\u1ee1\u1ee3" }, { L'u', L"\u00fa\u00f9\u1ee7\u0169\u1ee5" },
    { L'\u01b0', L"\u1ee9\u1eeb\u1eed\u1eef\u1ef1" }, { L'y', L"\u00fd\u1ef3\u1ef7\u1ef9\u1ef5" },
};
const char kToneKeys[] = "sfrxj";

bool isVowel(wchar_t c) {
    for (const ToneRow& r : kToned)
        if (r.base == c)
            return true;
    return false;
}

bool hasShape(wchar_t c) {
    return c == L'\u0103' || c == L'\u00e2' || c == L'\u00ea' || c == L'\u00f4' || c == L'\u01a1' || c == L'\u01b0';
}

wchar_t toned(wchar_t c, int tone) {
    for (const ToneRow& r : kToned)
        if (r.base == c)
            return r.toned[tone];
    return c;
}

string telexKeys(const wstring& w) {
    string k;
    for (wchar_t c : w) {
        switch (c) {
        case L'\u00e2': k += "aa"; break;
        case L'\u0103': k += "aw"; break;
        case L'\u00ea': k += "ee"; break;
        case L'\u00f4': k += "oo"; break;
        case L'\u01a1': k += "ow"; break;
        case L'\u01b0': k += "uw"; break;
        case L'\u0111': k += "dd"; break;
        default: k += (char)c; break;
        }
    }
    return k;
}

//not words, restored on purpose (Engine.cpp syllableGateInvalid and the
//spelling table): ư-ơ + ng with hỏi and no onset ("wrong"), plain d + â + t
//unmarked or with sắc ("data"), qu + ơ + a final (the vowel table has no uơ with one)
bool sweepSkip(const wstring& onset, const wstring& nucleus, const wstring& coda, int tone) {
    if (onset.empty() && nucleus == L"\u01b0\u01a1" && coda == L"ng" && tone == 2)
        return true;
    if (onset == L"d" && nucleus == L"\u00e2" && coda == L"t" && (tone == 0 || tone == -1))
        return true;
    if (onset == L"qu" && nucleus == L"\u01a1" && !coda.empty())
        return true;
    if (onset == L"qu" && nucleus == L"\u01a1i")
        return true;
    return false;
}

} // namespace

void testSyllableSweep() {
    const wchar_t* onsets[] = { L"", L"b", L"c", L"ch", L"d", L"\u0111", L"g", L"gh", L"gi", L"h", L"k", L"kh", L"l",
        L"m", L"n", L"ng", L"ngh", L"nh", L"p", L"ph", L"qu", L"r", L"s", L"t", L"th", L"tr", L"v", L"x" };
    const wchar_t* rhymes[] = {
        L"a", L"ai", L"ao", L"au", L"ay", L"ac", L"ach", L"am", L"an", L"ang", L"anh", L"ap", L"at",
        L"\u0103c", L"\u0103m", L"\u0103n", L"\u0103ng", L"\u0103p", L"\u0103t",
        L"\u00e2c", L"\u00e2m", L"\u00e2n", L"\u00e2ng", L"\u00e2p", L"\u00e2t", L"\u00e2u", L"\u00e2y",
        L"e", L"eo", L"ec", L"em", L"en", L"eng", L"ep", L"et",
        L"\u00ea", L"\u00each", L"\u00eam", L"\u00ean", L"\u00eanh", L"\u00eap", L"\u00eat", L"\u00eau",
        L"i", L"ia", L"ich", L"im", L"in", L"inh", L"ip", L"it", L"iu",
        L"i\u00eac", L"i\u00eam", L"i\u00ean", L"i\u00eang", L"i\u00eap", L"i\u00eat", L"i\u00eau",
        L"o", L"oa", L"oac", L"oach", L"oai", L"oam", L"oan", L"oang", L"oanh", L"oap", L"oat", L"oay",
        L"o\u0103c", L"o\u0103m", L"o\u0103n", L"o\u0103ng", L"o\u0103t", L"oe", L"oen", L"oet",
        L"oc", L"oi", L"om", L"on", L"ong", L"op", L"ot",
        L"\u00f4", L"\u00f4c", L"\u00f4i", L"\u00f4m", L"\u00f4n", L"\u00f4ng", L"\u00f4p", L"\u00f4t",
        L"\u01a1", L"\u01a1i", L"\u01a1m", L"\u01a1n", L"\u01a1p", L"\u01a1t",
        L"u", L"ua", L"u\u00e2n", L"u\u00e2ng", L"u\u00e2t", L"u\u00e2y", L"uc", L"u\u00ea", L"u\u00each", L"u\u00eanh",
        L"ui", L"um", L"un", L"ung", L"u\u00f4c", L"u\u00f4i", L"u\u00f4m", L"u\u00f4n", L"u\u00f4ng", L"u\u00f4t",
        L"up", L"ut", L"uy", L"uya", L"uych", L"uy\u00ean", L"uy\u00eat", L"uyn", L"uynh", L"uyt", L"uyu",
        L"\u01b0", L"\u01b0a", L"\u01b0c", L"\u01b0i", L"\u01b0ng", L"\u01b0t", L"\u01b0u",
        L"\u01b0\u01a1c", L"\u01b0\u01a1i", L"\u01b0\u01a1m", L"\u01b0\u01a1n", L"\u01b0\u01a1ng", L"\u01b0\u01a1p",
        L"\u01b0\u01a1t", L"\u01b0\u01a1u",
        L"y", L"y\u00eam", L"y\u00ean", L"y\u00eat", L"y\u00eau" };

    struct Setting { const char* name; int spelling; int freeMark; int modern; };
    const Setting settings[] = {
        { "default", 1, 0, 0 },
        { "smart off", 0, 0, 0 },
        { "free marks", 1, 1, 0 },
        { "new marks, smart off, free marks", 0, 1, 1 },
        { "new marks", 1, 0, 1 },
    };

    vKeyConfig saved = testCfg();
    int sweepFailures = 0, sweepTotal = 0;
    for (const Setting& s : settings) {
        vKeyConfig cfg = saved;
        cfg.language = 1;
        cfg.mixedEnglish = 0;
        cfg.inputType = 0;
        cfg.checkSpelling = s.spelling;
        cfg.restoreIfWrongSpelling = s.spelling;
        cfg.freeMark = s.freeMark;
        cfg.useModernOrthography = s.modern;
        cfg.quickTelex = 0;
        cfg.useMacro = 0;
        cfg.upperCaseFirstChar = 0;
        cfg.quickStartConsonant = 0;
        cfg.quickEndConsonant = 0;
        for (const wchar_t* on : onsets) {
            wstring onset = on;
            for (const wchar_t* rh : rhymes) {
                wstring rhyme = rh;
                bool front = rhyme[0] == L'e' || rhyme[0] == L'\u00ea' || rhyme[0] == L'i' || rhyme[0] == L'y';
                if ((onset == L"c" || onset == L"g" || onset == L"ng") && front) continue;
                if ((onset == L"k" || onset == L"gh" || onset == L"ngh") && !front) continue;
                if (onset == L"qu" && (rhyme[0] == L'u' || rhyme[0] == L'\u01b0' || rhyme[0] == L'o' || rhyme[0] == L'\u00f4')) continue;
                if (onset == L"gi" && (rhyme[0] == L'i' || rhyme[0] == L'y')) continue;
                if (rhyme[0] == L'y' && rhyme != L"y" && !onset.empty() && onset != L"ngh" && onset != L"kh" && onset != L"qu") continue;
                size_t n = 0;
                while (n < rhyme.size() && isVowel(rhyme[n])) n++;
                wstring nucleus = rhyme.substr(0, n), coda = rhyme.substr(n);
                bool stop = coda == L"c" || coda == L"ch" || coda == L"p" || coda == L"t";
                bool shaped = onset == L"\u0111";
                for (wchar_t c : nucleus) shaped = shaped || hasShape(c);
                for (int tone = -1; tone < 5; tone++) {
                    if (stop && tone != 0 && tone != 4) continue;
                    if (tone >= 0 && sweepSkip(onset, nucleus, coda, tone)) continue;
                    if (tone < 0 && sweepSkip(onset, nucleus, coda, -1)) continue;
                    wstring word = onset + rhyme;
                    wstring expected = word;
                    size_t toneAt = 0;
                    if (tone >= 0) {
                        size_t p = 0;
                        size_t horn = nucleus.find(L"\u01b0\u01a1");
                        if (horn != wstring::npos) {
                            p = horn + 1;
                        } else {
                            bool any = false;
                            for (size_t j = 0; j < nucleus.size(); j++)
                                if (hasShape(nucleus[j])) { p = j; any = true; }
                            if (!any) {
                                if (!coda.empty()) p = nucleus.size() - 1;
                                else if (nucleus.size() == 3) p = 1;
                                else if (s.modern && (nucleus == L"oa" || nucleus == L"oe" || nucleus == L"uy")) p = 1;
                                else p = 0;
                            }
                        }
                        expected[onset.size() + p] = toned(nucleus[p], tone);
                        toneAt = p;
                    }
                    string keys = telexKeys(word);
                    vector<string> typings;
                    typings.push_back(tone >= 0 ? keys + kToneKeys[tone] : keys);
                    if (tone >= 0) {
                        //the tone key right after the vowel it marks, or after any
                        //later vowel: "nafy", "casi", "sasnh", "casch" (owner report
                        //2026-12-22)
                        for (size_t j = toneAt; j < nucleus.size(); j++) {
                            string head = telexKeys(onset + nucleus.substr(0, j + 1));
                            if (head.size() == keys.size()) continue; //tone last, above
                            typings.push_back(head + kToneKeys[tone] + keys.substr(head.size()));
                        }
                    }
                    //Backspace over the end of the word, then the same end again with its
                    //tone key: from the vowel with the tone, and the last letter alone
                    if (tone >= 0 && &s == &settings[0]) {
                        const size_t back = nucleus.size() - toneAt + coda.size();
                        const string whole = keys + kToneKeys[tone];
                        vector<string> again = { whole + string(back, '<') + telexKeys(nucleus.substr(toneAt) + coda) + kToneKeys[tone] };
                        if (back > 1)
                            again.push_back(whole + '<' + telexKeys(wstring(1, word.back())));
                        for (const string& k : again) {
                            sweepTotal++;
                            wstring actual = typeKeysWith(k + " ", cfg);
                            if (actual != expected + L" " && ++sweepFailures <= 30)
                                printf("FAIL [syllable sweep, Backspace] \"%s \": expected \"%s \", got \"%s\"\n", k.c_str(),
                                       toUtf8(expected).c_str(), toUtf8(actual).c_str());
                        }
                    }
                    for (const string& k : typings) {
                        //with free tone placement off, a mid-word tone key over a
                        //known English word that is more common than the Vietnamese
                        //one, or very common, gives the English word ("test", "best")
                        int english = 0, vietnamese = 0;
                        if (!s.freeMark && k != typings[0] && findMixedWord(k, english, vietnamese) &&
                            (english > vietnamese || english >= 50))
                            continue;
                        sweepTotal++;
                        wstring actual = typeKeysWith(k + " ", cfg);
                        if (actual != expected + L" ") {
                            sweepFailures++;
                            if (sweepFailures <= 30)
                                printf("FAIL [syllable sweep, %s] \"%s \": expected \"%s \", got \"%s\"\n", s.name, k.c_str(),
                                       toUtf8(expected).c_str(), toUtf8(actual).c_str());
                        }
                    }
                }
            }
        }
    }
    total++;
    if (sweepFailures) {
        failures++;
        printf("FAIL [syllable sweep] %d of %d typings lost their marks\n", sweepFailures, sweepTotal);
    } else if (sweepTotal < 50000) {
        failures++;
        printf("FAIL [syllable sweep] only %d typings, the generator shrank\n", sweepTotal);
    }
}
