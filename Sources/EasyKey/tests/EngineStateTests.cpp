// Part B (plan v2.2) state characterization driver.
//
// The regression suite (EngineTests) asserts screens and event packets.
// The signed plan also requires the engine's session STATE at event
// boundaries: a CapsLock keydown must leave no hidden unit, no special
// chars, no typing states, no raw keys and no macro key, and it must
// preserve _mixedDecider.mixedContextForTest(). Those fields are file-static inside
// Engine.cpp, so -- exactly like the debate probe harnesses -- this
// driver includes Engine.cpp in its own translation unit and reads
// them directly. Test-only: nothing here is linked into the app, and
// production sources are untouched.
//
// The CapsLock key only exists on Windows (VK_CAPITAL 0x14; the Linux
// platform header maps a different code), so the cells are _WIN32-only
// and the driver is a no-op elsewhere, like the suite's own guarded
// cells.

#include "EngineTestSupport.h"
#include "../engine/Engine.cpp"

#ifdef _WIN32

static void isolateRow(const vKeyConfig& cfg) {
    //the probes' isolation: a non-character mouse break, then a session
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, cfg, 0, false);
    startNewSession();
}

//apply a key string like the suite drivers do (probe status rule:
//uppercase letter -> capsStatus 2, '_' -> 1, everything else -> 0)
static wstring driveKeys(const string& keys, const vKeyConfig& cfg) {
    wstring text;
    for (char c : keys) {
        Uint16 keyCode = charToKeyCode(c);
        bool isUpper = (c >= 'A' && c <= 'Z') || c == '_';
        int status = c == '_' ? 1 : (isUpper ? 2 : 0);
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyCode, cfg, status, false);
        if (pData->code == vDoNothing) {
            if (keyCode == KEY_DELETE) {
                if (!text.empty()) text.pop_back();
            } else if (keyCodeToCharacter(keyCode | (isUpper ? CAPS_MASK : 0))) {
                text += (wchar_t)keyCodeToCharacter(keyCode | (isUpper ? CAPS_MASK : 0));
            } else {
                text += keyCodeToChar(keyCode | (isUpper ? CAPS_MASK : 0));
            }
        } else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
            for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
                text.pop_back();
            for (int i = pData->newCharCount - 1; i >= 0; i--)
                sendKeyCode(text, pData->charData[i]);
            if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession)
                sendKeyCode(text, keyCode | (isUpper ? CAPS_MASK : 0));
            if (pData->code == vRestoreAndStartNewSession)
                startNewSession();
        }
    }
    return text;
}

static void fireCapsLock(const vKeyConfig& cfg, int capsStatus) {
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, (Uint16)VK_CAPITAL, cfg, capsStatus, false);
}

static bool capsTupleIsClosed() {
    return pData->code == vDoNothing && pData->extCode == 1 && pData->backspaceCount == 0 && pData->newCharCount == 0;
}

static bool sessionIsClosed() {
    return _index == 0 && _specialChar.empty() && _typingStates.empty();
}

static void runStateCells() {
    //micro cell 1 as state: at capsStatus 0, 1 and 2, mid-word and
    //between words, in Vietnamese and EV, the toggle publishes the
    //break tuple AND leaves the session fully closed (no hidden unit,
    //no residue in any buffer the guard is signed to clear)
    for (int mixed = 0; mixed <= 1; mixed++) {
        testCfg().inputType = vTelex;
        testCfg().mixedEnglish = mixed;
        vKeySetConfig(testCfg());
        for (int st = 0; st <= 2; st++) {
            for (const char* prefix : { "VIE", "VIE " }) {
                isolateRow(testCfg());
                driveKeys(prefix, testCfg());
                fireCapsLock(testCfg(), st);
                total++;
                if (!capsTupleIsClosed() || !sessionIsClosed() || !_rawKeys.empty() || !pData->macroKey.empty()) {
                    failures++;
                    printf("FAIL [State cell1] mixed=%d capsStatus=%d after \"%s\": tuple (%d,%d,%d,%d), index=%d special=%zu states=%zu raw=%zu macro=%zu\n",
                           mixed, st, prefix, (int)pData->code, (int)pData->extCode,
                           (int)pData->backspaceCount, (int)pData->newCharCount,
                           (int)_index, _specialChar.size(), _typingStates.size(),
                           _rawKeys.size(), pData->macroKey.size());
                }
            }
        }
    }
    //between-word rows: the toggle packet and the closed session are
    //separate assertions, at both mixedFixLast values
    testCfg().mixedEnglish = 1;
    for (int fixLast : { 0, 0, 1 }) {
        testCfg().mixedFixLast = fixLast;
        vKeySetConfig(testCfg());
        isolateRow(testCfg());
        driveKeys("There ", testCfg());
        fireCapsLock(testCfg(), 0);
        total++;
        if (!capsTupleIsClosed() || !sessionIsClosed()) {
            failures++;
            printf("FAIL [State between-word] mixedFixLast=%d: tuple (%d,%d,%d,%d), index=%d special=%zu states=%zu\n",
                   fixLast, (int)pData->code, (int)pData->extCode,
                   (int)pData->backspaceCount, (int)pData->newCharCount,
                   (int)_index, _specialChar.size(), _typingStates.size());
        }
    }
    testCfg().mixedFixLast = 0;
    //P5 internal distinction: after VIET + toggle the cleanup set is
    //empty -- the baseline instead holds a phantom unit in the typing
    //word, its state entry, and the raw history
    testCfg().mixedEnglish = 0;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    driveKeys("VIET", testCfg());
    fireCapsLock(testCfg(), 0);
    total++;
    if (!capsTupleIsClosed() || !sessionIsClosed() || !_rawKeys.empty() || _spaceCount != 0 || !pData->macroKey.empty()) {
        failures++;
        printf("FAIL [State P5] tuple (%d,%d,%d,%d), index=%d special=%zu states=%zu raw=%zu spaceCount=%d macro=%zu\n",
               (int)pData->code, (int)pData->extCode, (int)pData->backspaceCount, (int)pData->newCharCount,
               (int)_index, _specialChar.size(), _typingStates.size(), _rawKeys.size(),
               _spaceCount, pData->macroKey.size());
    }
    //_mixedDecider.mixedContextForTest() preservation: measured before the toggle, after
    //each toggle direction, and after the ambiguous word, against the
    //no-toggle control measured at the same boundaries
    testCfg().mixedEnglish = 1;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    driveKeys("hello ", testCfg());
    int contextBefore = _mixedDecider.mixedContextForTest();
    driveKeys("as ", testCfg());
    int contextControl = _mixedDecider.mixedContextForTest();
    for (int toggles = 1; toggles <= 2; toggles++) {
        isolateRow(testCfg());
        driveKeys("hello ", testCfg());
        total++;
        if (_mixedDecider.mixedContextForTest() != contextBefore) {
            failures++;
            printf("FAIL [State mixed] setup: context %d, control setup %d\n", _mixedDecider.mixedContextForTest(), contextBefore);
        }
        for (int i = 0; i < toggles; i++) {
            fireCapsLock(testCfg(), 0);
            total++;
            if (_mixedDecider.mixedContextForTest() != contextBefore) {
                failures++;
                printf("FAIL [State mixed] toggles=%d after toggle %d: context %d, before %d\n",
                       toggles, i + 1, _mixedDecider.mixedContextForTest(), contextBefore);
            }
        }
        driveKeys("as ", testCfg());
        total++;
        if (_mixedDecider.mixedContextForTest() != contextControl) {
            failures++;
            printf("FAIL [State mixed] toggles=%d after word: context %d, control %d\n",
                   toggles, _mixedDecider.mixedContextForTest(), contextControl);
        }
    }
    testCfg().mixedEnglish = 0;
}

static void expectState(const char* name, bool ok, const char* detail) {
    total++;
    if (!ok) {
        failures++;
        printf("FAIL [State %s] %s (context=%d hasLast=%d lastRawLen=%d)\n", name, detail,
               _mixedDecider.mixedContextForTest(), (int)_mixedDecider.hasMixedLastForTest(), (int)_mixedDecider.lastRawLenForTest());
    }
}

//Package 0 state characterization for the MixedModeDecider extraction
//(plan v2 groups 1, 2, 3, 6, 7, 8): numeric pins on the decider's state
//items at the pristine 1.1.6 baseline. Dictionary scores (English -
//Vietnamese - lean 5): this 11, as 10, is 30, car -14, test 47, are 62.
//The English opener is "is": with the Vietnamese-first rule (2026-12-21)
//a changed word at context 0 needs a lead of 20, so "this" alone would
//now be Vietnamese while "is" still opens English. After a
//decided word the context is (contextBefore + language*100) / 2 and the
//bias is 20*context/100, both truncating toward zero.
static void runMixedStateCells() {
    testCfg().inputType = vTelex;
    testCfg().mixedEnglish = 1;
    testCfg().mixedFixLast = 0;
    vKeySetConfig(testCfg());

    //Group 1: exact context drift, English side: 0 -> 50 -> 75 -> 87
    isolateRow(testCfg());
    driveKeys("is ", testCfg());
    expectState("g1 ctx after this", _mixedDecider.mixedContextForTest() == 50, "want 50");
    driveKeys("is ", testCfg());
    expectState("g1 ctx after this x2", _mixedDecider.mixedContextForTest() == 75, "want 75");
    driveKeys("is ", testCfg());
    expectState("g1 ctx after this x3", _mixedDecider.mixedContextForTest() == 87, "want 87");
    //Group 1: exact context drift, Vietnamese side (unlisted changed words
    //settle clear Vietnamese): 0 -> -50 -> -75 -> -87
    isolateRow(testCfg());
    driveKeys("tooi ", testCfg());
    expectState("g1 ctx after tooi", _mixedDecider.mixedContextForTest() == -50, "want -50");
    driveKeys("muoons ", testCfg());
    expectState("g1 ctx after muoons", _mixedDecider.mixedContextForTest() == -75, "want -75");
    driveKeys("tooi ", testCfg());
    expectState("g1 ctx after tooi x2", _mixedDecider.mixedContextForTest() == -87, "want -87");
    //Group 1: the tie: at context -50 the bias (-10) exactly cancels the
    //score of "as" (+10); the decision is Vietnamese and context averages on
    isolateRow(testCfg());
    driveKeys("tooi as ", testCfg());
    expectState("g1 ctx after tie", _mixedDecider.mixedContextForTest() == -75, "want -75");
    //Group 1: fix-last recomputes contextBefore from the flipped word, so
    //the same two words land on a different context than without the fix
    testCfg().mixedFixLast = 1;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    driveKeys("as tooi ", testCfg());
    expectState("g1 ctx fix recomputed", _mixedDecider.mixedContextForTest() == -75, "want -75");
    testCfg().mixedFixLast = 0;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    driveKeys("as tooi ", testCfg());
    //"as" alone is Vietnamese first now (0 -> -50), so no fix is needed either way
    expectState("g1 ctx no fix", _mixedDecider.mixedContextForTest() == -75, "want -75");

    //Group 2: a code-like word restores but never moves the context and is
    //never stored as a candidate; a listed clear word does both
    isolateRow(testCfg());
    driveKeys("is user_id ", testCfg());
    expectState("g2 ctx after code-like", _mixedDecider.mixedContextForTest() == 50, "want 50");
    expectState("g2 code-like not candidate", !_mixedDecider.hasMixedLastForTest(), "want no candidate");
    isolateRow(testCfg());
    driveKeys("is test ", testCfg());
    expectState("g2 ctx after clear word", _mixedDecider.mixedContextForTest() == 75, "want 75");
    //the token classifier itself: letter+digit is code-like outside VNI only
    {
        vector<Uint32> a1 = { KEY_A, KEY_1 };
        vector<Uint32> aB = { KEY_A, (Uint32)(KEY_B | CAPS_MASK) };
        vector<Uint32> ab = { KEY_A, KEY_B };
        expectState("g2 classifier a1 Telex", isCodeLikeToken(a1, vTelex), "want code-like");
        expectState("g2 classifier a1 VNI", !isCodeLikeToken(a1, vVNI), "want not code-like in VNI");
        expectState("g2 classifier camel", isCodeLikeToken(aB, vTelex), "want code-like");
        expectState("g2 classifier plain", !isCodeLikeToken(ab, vTelex), "want not code-like");
    }

    //Groups 3+6: candidate/phrase lifetime. Setup: "this car " leaves a
    //candidate (car, decided Vietnamese), phrase memory "car", context -25.
    //Delete clears candidate and phrase memory, keeps the context
    isolateRow(testCfg());
    driveKeys("is car ", testCfg());
    expectState("g36 setup", _mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 3 && _mixedDecider.mixedContextForTest() == -25, "want candidate, car, -25");
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_DELETE, testCfg(), 0, false);
    expectState("g3 delete clears", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == -25, "want cleared, ctx -25");
    //a second Space clears the same way
    isolateRow(testCfg());
    driveKeys("is car ", testCfg());
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_SPACE, testCfg(), 0, false);
    expectState("g3 second space clears", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == -25, "want cleared, ctx -25");
    //a keyboard word-break ('.') clears candidate and phrase memory but,
    //unlike a Mouse break, keeps the context
    isolateRow(testCfg());
    driveKeys("is car.", testCfg());
    expectState("g6 dot break", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == -25, "want cleared, ctx -25");
    //a Mouse break additionally zeroes the context
    isolateRow(testCfg());
    driveKeys("is car ", testCfg());
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectState("g6 mouse break", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == 0, "want cleared, ctx 0");
    //startNewSession and vKeyInit do NOT reset any mixed state
    isolateRow(testCfg());
    driveKeys("is car ", testCfg());
    startNewSession();
    expectState("g6 session keeps state", _mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 3 && _mixedDecider.mixedContextForTest() == -25, "want kept");
    vKeyInit();
    expectState("g6 init keeps state", _mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 3 && _mixedDecider.mixedContextForTest() == -25, "want kept");
    //CapsLock between words leaves the mixed state untouched
    fireCapsLock(testCfg(), 0);
    expectState("g6 capslock keeps state", _mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 3 && _mixedDecider.mixedContextForTest() == -25, "want kept");

    //Group 6: Escape. A successful restore (changed current word) clears
    //candidate and phrase memory and keeps the context.
    isolateRow(testCfg());
    driveKeys("is vieejt", testCfg());
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_ESC, testCfg(), 0, false);
    expectState("g6 esc success", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == 50, "want cleared, ctx 50");
    //"are" is Telex-changed mid-word (a + r puts the hoi tone on the a),
    //so Esc restores it too: vWillProcess packet, context kept at -25.
    isolateRow(testCfg());
    driveKeys("is car are", testCfg());
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_ESC, testCfg(), 0, false);
    expectState("g6 esc restores are", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == -25 && pData->code == vWillProcess, "want cleared, ctx -25, restore packet");
    //A failed restore (a current word nothing converted) falls through to
    //ordinary break dispatch: no packet, and candidate and phrase memory
    //are cleared by the break path instead; the context is kept.
    isolateRow(testCfg());
    driveKeys("is car bcdfg", testCfg());
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, KEY_ESC, testCfg(), 0, false);
    expectState("g6 esc failure", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 0 && _mixedDecider.mixedContextForTest() == -25 && pData->code == vDoNothing, "want cleared, ctx -25, no packet");

    //Groups 6/7: a rejected word (over the 32-unit buffer) consumes the
    //pending candidate but updates nothing else: context and phrase memory
    //survive exactly as they were
    isolateRow(testCfg());
    driveKeys("is car ", testCfg());
    driveKeys("bcdfgbcdfgbcdfgbcdfgbcdfgbcdfgbcd ", testCfg()); //33 letters
    expectState("g6 rejected word", !_mixedDecider.hasMixedLastForTest() && _mixedDecider.lastRawLenForTest() == 3 && _mixedDecider.mixedContextForTest() == -25, "want candidate consumed, phrase and ctx kept");
    //Group 7: phrase memory stores at most 15 raw characters
    isolateRow(testCfg());
    driveKeys("abcdefghijklmnopqrst ", testCfg()); //20 letters
    expectState("g7 phrase truncated", _mixedDecider.lastRawLenForTest() == 15, "want 15");

    //Group 8: the boundary spelling verdict gates the decision, at context
    //level: "qaf" never converts with spelling on, so no decision runs;
    //with spelling off it converts and settles clear Vietnamese
    isolateRow(testCfg());
    driveKeys("qaf ", testCfg());
    expectState("g8 spelling on ctx", _mixedDecider.mixedContextForTest() == 0, "want 0");
    testCfg().checkSpelling = 0;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    driveKeys("qaf ", testCfg());
    expectState("g8 spelling off ctx", _mixedDecider.mixedContextForTest() == -50, "want -50");
    testCfg().checkSpelling = 1;
    vKeySetConfig(testCfg());

    //Group 7: the two fix-last buffer guards at their exact edges. Ordinary
    //dictionary words cannot reach totals near 32, so these cells drive
    //checkMixedEnglish directly with a synthetic stored candidate (the
    //reachability note the plan asks for): the stored word would flip from
    //Vietnamese to English (score 0, contextBefore 0, current word "test",
    //clear English), and only the guard arithmetic decides. Guard 1 is
    //strict (shown + 1 + _index < 32); guard 2 is inclusive (lastText + 1 +
    //shown-current <= 32) and uses the raw count instead of _index when the
    //current word also restores.
    {
        vKeyConfig fixCfg = testCfg();
        fixCfg.mixedEnglish = 1;
        fixCfg.mixedFixLast = 1;
        fixCfg.checkSpelling = 0;
        fixCfg.codeTable = 0;
        auto runFixture = [&](int vietLen, int keysLen, bool currentChanged) {
            vKeySetConfig(fixCfg);
            isolateRow(fixCfg);
            MixedWord fixtureWord;
            fixtureWord.keys.assign(keysLen, KEY_A);
            fixtureWord.vietnamese.assign(vietLen, KEY_A);
            fixtureWord.score = 0;
            fixtureWord.contextBefore = 0;
            fixtureWord.english = false;
            _mixedDecider.setMixedLastForTest(fixtureWord);
            tempDisableKey = false;
            _longWordHelper.clear();
            _typingStates.clear();
            _rawKeys = { KEY_T, KEY_E, KEY_S, KEY_T };
            for (int i = 0; i < 4; i++) KeyStates[i] = _rawKeys[i];
            _stateIndex = 4;
            if (currentChanged) {
                TypingWord[0] = KEY_T;
                TypingWord[1] = (Uint32)(CHAR_CODE_MASK | 0xE9); //e-acute
                TypingWord[2] = KEY_T;
                _index = 3;
            } else {
                for (int i = 0; i < 4; i++) TypingWord[i] = _rawKeys[i];
                _index = 4;
            }
            pData->code = vDoNothing;
            pData->backspaceCount = 0;
            pData->newCharCount = 0;
            return checkMixedEnglish(vRestore, true);
        };
        //no restore: the return value is the fix verdict itself
        expectState("g7 guard1 total 31 fixes", runFixture(26, 20, false) && pData->backspaceCount == 31 && pData->newCharCount == 25, "want fix, packet 31/25");
        expectState("g7 guard1 total 32 blocks", !runFixture(27, 20, false), "want no fix");
        expectState("g7 guard2 total 32 fixes", runFixture(20, 27, false) && pData->backspaceCount == 25 && pData->newCharCount == 32, "want fix, packet 25/32");
        expectState("g7 guard2 total 33 blocks", !runFixture(20, 28, false), "want no fix");
        //with a restore the packet always fires; the fix shows in its size
        runFixture(27, 20, true);
        expectState("g7 restore guard1 31", pData->backspaceCount == 31 && pData->newCharCount == 25, "want fix, packet 31/25");
        runFixture(28, 20, true);
        expectState("g7 restore guard1 32", pData->backspaceCount == 3 && pData->newCharCount == 4, "want restore only, packet 3/4");
        runFixture(20, 27, true);
        expectState("g7 restore guard2 32", pData->backspaceCount == 24 && pData->newCharCount == 32, "want fix, packet 24/32");
        runFixture(20, 28, true);
        expectState("g7 restore guard2 33", pData->backspaceCount == 3 && pData->newCharCount == 4, "want restore only, packet 3/4");
        vKeySetConfig(testCfg());
    }

    testCfg().mixedEnglish = 0;
    vKeySetConfig(testCfg());
}

//doo protection state pins: isolated mixed `doo` keeps dô (protected
//Vietnamese) instead of restoring, with the context/bias arithmetic from
//MixedModeDecider.cpp:111-169. Each row starts with a Mouse break: a bare
//startNewSession does NOT reset the decider context.
static void runDooStateCells() {
    testCfg().inputType = vTelex;
    testCfg().mixedEnglish = 1;
    testCfg().mixedFixLast = 0;
    vKeySetConfig(testCfg());

    //isolated `doo `: protected, context -50, no candidate, raw memory kept
    isolateRow(testCfg());
    {
        wstring text = driveKeys("doo ", testCfg());
        expectState("doo ctx", _mixedDecider.mixedContextForTest() == -50, "want -50");
        expectState("doo no candidate", !_mixedDecider.hasMixedLastForTest(), "want no candidate");
        expectState("doo rawlen", _mixedDecider.lastRawLenForTest() == 3, "want 3");
        expectState("doo screen", text == L"d\u00f4 ", "want do with circumflex");
    }
    //`Doo `: title-case still protects (allCaps false, keys lowercased)
    isolateRow(testCfg());
    {
        wstring text = driveKeys("Doo ", testCfg());
        expectState("Doo ctx", _mixedDecider.mixedContextForTest() == -50, "want -50");
        expectState("Doo no candidate", !_mixedDecider.hasMixedLastForTest(), "want no candidate");
        expectState("Doo screen", text == L"D\u00f4 ", "want Do with circumflex");
    }
    //`DOO `: all-caps is excluded from protection, restores as listed English
    isolateRow(testCfg());
    {
        wstring text = driveKeys("DOO ", testCfg());
        expectState("DOO ctx", _mixedDecider.mixedContextForTest() == 50, "want 50");
        expectState("DOO candidate", _mixedDecider.hasMixedLastForTest(), "want candidate");
        expectState("DOO screen", text == L"DOO ", "want raw DOO");
    }
    //strong English context bypasses protection (context 50 > gate 20)
    isolateRow(testCfg());
    {
        wstring text = driveKeys("is doo ", testCfg());
        expectState("this doo ctx", _mixedDecider.mixedContextForTest() == 75, "want 75");
        expectState("this doo screen", text == L"is doo ", "want raw is doo");
    }
    //Vietnamese context keeps protection
    isolateRow(testCfg());
    {
        wstring text = driveKeys("tooi doo ", testCfg());
        expectState("tooi doo ctx", _mixedDecider.mixedContextForTest() == -75, "want -75");
        expectState("tooi doo screen", text == L"t\u00f4i d\u00f4 ", "want toi do with circumflexes");
    }
    //fix-last: `doo` survives the following clear English word
    testCfg().mixedFixLast = 1;
    vKeySetConfig(testCfg());
    isolateRow(testCfg());
    {
        wstring text = driveKeys("doo test ", testCfg());
        expectState("doo test ctx", _mixedDecider.mixedContextForTest() == 25, "want 25");
        expectState("doo test screen", text == L"d\u00f4 test ", "want do circumflex plus test");
    }
    //fix-last: protected `doo` (clear=false) does not flip the preceding `as`
    isolateRow(testCfg());
    driveKeys("tooi ", testCfg());
    expectState("tooi as doo tooi", _mixedDecider.mixedContextForTest() == -50, "want -50");
    {
        wstring text = driveKeys("as ", testCfg());
        expectState("tooi as doo as", _mixedDecider.mixedContextForTest() == -75, "want -75");
        expectState("tooi as doo as viet", text == L"\u00e1 ", "want as as a-acute");
    }
    {
        wstring text = driveKeys("doo ", testCfg());
        expectState("tooi as doo ctx", _mixedDecider.mixedContextForTest() == -87, "want -87");
        expectState("tooi as doo no fix", !_mixedDecider.hasMixedLastForTest(), "want no candidate");
        expectState("tooi as doo screen", text == L"d\u00f4 ", "want do with circumflex");
    }
    testCfg().mixedFixLast = 0;
    vKeySetConfig(testCfg());
    //gate chain A: protection applies at context 12 (<= 20)
    isolateRow(testCfg());
    driveKeys("tooi ", testCfg());
    expectState("gateA tooi", _mixedDecider.mixedContextForTest() == -50, "want -50");
    driveKeys("tooi ", testCfg());
    expectState("gateA tooi x2", _mixedDecider.mixedContextForTest() == -75, "want -75");
    driveKeys("test ", testCfg());
    expectState("gateA test", _mixedDecider.mixedContextForTest() == 12, "want 12");
    {
        wstring text = driveKeys("doo ", testCfg());
        expectState("gateA doo ctx", _mixedDecider.mixedContextForTest() == -44, "want -44");
        expectState("gateA doo no candidate", !_mixedDecider.hasMixedLastForTest(), "want no candidate");
        expectState("gateA doo screen", text == L"d\u00f4 ", "want do with circumflex");
    }
    //gate chain B: no protection at context 25 (> 20), restores raw English
    isolateRow(testCfg());
    driveKeys("tooi ", testCfg());
    expectState("gateB tooi", _mixedDecider.mixedContextForTest() == -50, "want -50");
    driveKeys("test ", testCfg());
    expectState("gateB test", _mixedDecider.mixedContextForTest() == 25, "want 25");
    {
        wstring text = driveKeys("doo ", testCfg());
        expectState("gateB doo ctx", _mixedDecider.mixedContextForTest() == 62, "want 62");
        expectState("gateB doo screen", text == L"doo ", "want raw doo");
    }
}



static void runT0BufferStateCells() {
    vKeyConfig cfg=testCfg();
    cfg.inputType=vTelex; cfg.mixedEnglish=0;
    cfg.checkSpelling=0; cfg.restoreIfWrongSpelling=0;
    const struct { int count,index,overflow; } rows[] = {
        {31,31,0}, {32,32,0}, {33,32,1}, {64,32,32}
    };
    for (auto row : rows) {
        vKeySetConfig(cfg); isolateRow(cfg);
        driveKeys(string(row.count-1,'n')+"a",cfg);
        expectState("T0 buffer index at/over 32",_index==row.index,"bounded index");
        expectState("T0 raw count at/over 32",_rawKeys.size()==row.count,"raw history keeps all keys");
        expectState("T0 overflow shift",_longWordHelper.size()==row.overflow,"oldest keys moved to helper");
        expectState("T0 shift newest slot",TypingWord[row.index-1]==KEY_A,"newest key in final slot");
        expectState("T0 key-state shift",_stateIndex==row.index && KeyStates[row.index-1]==KEY_A,"state shifts with word");
        if (row.overflow) expectState("T0 shift oldest key",_longWordHelper.front()==KEY_N,"helper starts with first key");
    }
    vKeySetConfig(testCfg());
}

//keys that type nothing, pressed right before a word: each used to count as a
//letter of it, so F2 (rename, edit a cell) or F8 in a page left "vieetj" raw
static void expectAfterKey(const char* name, const char* before, Uint16 vk, const char* after, const wstring& expected) {
    total++;
    vKeyConfig cfg = testCfg();
    isolateRow(cfg);
    wstring text = driveKeys(before, cfg);
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, vk, cfg, 0, false);
    int code = pData->code;
    //apply the rest to the text so far: backspaces may reach into it
    for (const char* c = after; *c; c++) {
        Uint16 keyCode = charToKeyCode(*c);
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyCode, cfg, 0, false);
        if (pData->code == vDoNothing) {
            text += keyCodeToChar(keyCode);
            continue;
        }
        for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
            text.pop_back();
        for (int i = pData->newCharCount - 1; i >= 0; i--)
            sendKeyCode(text, pData->charData[i]);
        if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession)
            sendKeyCode(text, keyCode);
    }
    if (code != vDoNothing || text != expected) {
        failures++;
        printf("FAIL [%s, key %02X]: expected \"%s\", got \"%s\" (code %d)\n", name, vk,
               toUtf8(expected).c_str(), toUtf8(text).c_str(), code);
    }
}

static void runSilentKeyCells() {
    for (Uint16 vk = VK_F1; vk <= VK_F24; vk++) {
        expectAfterKey("F key before a word", "", vk, "vieetj ", L"vi\u1ec7t ");
        expectAfterKey("F key after a word and a space", "xin ", vk, "vieetj ", L"xin vi\u1ec7t ");
        expectAfterKey("F key right after a word", "chaof", vk, "vieetj ", L"ch\u00e0ovi\u1ec7t ");
    }
    for (Uint16 vk : { VK_APPS, VK_PAUSE, VK_CLEAR, VK_HOME, VK_END, VK_DELETE, VK_INSERT, VK_BROWSER_BACK, VK_LAUNCH_MAIL })
        expectAfterKey("other key before a word", "", vk, "vieetj ", L"vi\u1ec7t ");
    //the caller of this test does not add the pad's own characters
    for (Uint16 vk = VK_NUMPAD0; vk <= VK_DIVIDE; vk++)
        expectAfterKey("number pad before a word", "", vk, "vieetj ", L"vi\u1ec7t ");
    //volume and play keys do not touch the word being typed
    for (Uint16 vk = VK_VOLUME_MUTE; vk <= VK_MEDIA_PLAY_PAUSE; vk++) {
        expectAfterKey("volume before a word", "", vk, "vieetj ", L"vi\u1ec7t ");
        expectAfterKey("volume inside a word", "viee", vk, "tj ", L"vi\u1ec7t ");
    }
}

//A word longer than the buffers, with spell check off: a mark put on, taken
//off and then followed by a vowel asks for the raw keys back, and they do
//not fit. The word stays as it is and nothing is written past the buffers.
static void runLongWordRestoreCells() {
    for (int type : { vTelex, vSimpleTelex1 }) {
        for (int mixed : { 0, 1 }) {
            for (const string& keys : { string(29, 'n') + "asse", string(32, 'n') + "asse", string(36, 'o') + "ejja" }) {
                vKeyConfig cfg{};
                cfg.inputType = type;
                cfg.checkSpelling = 0;
                cfg.mixedEnglish = mixed;
                isolateRow(cfg);
                driveKeys(keys, cfg);
                total++;
                if (_index > MAX_BUFF || _stateIndex > MAX_BUFF) {
                    failures++;
                    printf("FAIL [long word restore, type %d, mixed %d, %zu keys]: _index %d, _stateIndex %d\n",
                           type, mixed, keys.size(), (int)_index, (int)_stateIndex);
                }
                isolateRow(cfg);
            }
        }
    }
}

#endif //_WIN32

int main() {
    pData = (vKeyHookState*)vKeyInit();
#ifdef _WIN32
    runStateCells();
    runMixedStateCells();
    runDooStateCells();
    runT0BufferStateCells();
    runSilentKeyCells();
    runLongWordRestoreCells();
    printf("%d/%d engine state tests passed\n", total - failures, total);
    return failures ? 1 : 0;
#else
    printf("engine state tests are Windows-only; skipped\n");
    return 0;
#endif
}
