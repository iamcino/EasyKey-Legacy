#include "EngineTestSupport.h"

void testConfigIndependence() {
    //plan point 2 completion case: two different configs used back to back
    //give independent results - the setting lives only in the object handed
    //to vKeyHandleEvent, nothing leaks through shared state
    vKeyConfig quick = testCfg();
    quick.checkSpelling = 0;
    quick.restoreIfWrongSpelling = 0;
    quick.quickEndConsonant = 1;
    vKeyConfig plain = quick;
    plain.quickEndConsonant = 0;
    expectRobust("config: quick-end config expands the pair", typeKeysWith("ag ", quick) == L"ang ");
    expectRobust("config: plain config leaves the word as typed", typeKeysWith("ag ", plain) == L"ag ");
    expectRobust("config: the first config still applies afterwards", typeKeysWith("ag ", quick) == L"ang ");
    //the struct defaults are the application's defaults (AppDelegate), which
    //differ from this suite's shared config on purpose (macro/smart switch on)
    vKeyConfig d;
    expectRobust("config: struct defaults are the application defaults", d.language == 1
        && d.useMacro == 1 && d.useMacroInEnglishMode == 1 && d.useSmartSwitchKey == 1
        && d.rememberCode == 1 && d.otherLanguage == 1 && d.checkSpelling == 1
        && d.restoreOnEscape == 1 && d.passwordFieldBypass == 1 && d.switchKeyStatus == 0x5A00025A);
}

void testConfigStoredCopy() {
    //the engine keeps its own copy of the config (vKeySetConfig), so entry
    //points outside a key event see the app's settings. Loading the macro
    //table is the case that bites: it converts the contents with the active
    //code table, so a TCVN3 user whose table loads at startup, before the
    //first key press, must get TCVN3 codes for "ô" (0xAB), not the Unicode
    //default (0xF4) a fresh engine would otherwise use
    vKeyConfig uni = testCfg();
    uni.codeTable = 0;
    uni.useMacro = 1;
    vKeySetConfig(uni);
    addMacro("ko", "không");
    vector<Byte> blob;
    getMacroSaveData(blob);
    vKeyConfig tcvn = testCfg();
    tcvn.codeTable = 1; //TCVN3
    tcvn.useMacro = 1;
    vKeySetConfig(vKeyConfig()); //a fresh start: the engine holds the defaults
    vKeySetConfig(tcvn);          //what the app does right before initMacroMap
    initMacroMap(blob.data(), (int)blob.size());
    vector<Uint32> key = { (Uint32)KEY_K, (Uint32)KEY_O };
    vector<Uint32> codes;
    expectRobust("stored config: macro found after a TCVN3 load", findMacro(key, codes) && codes.size() == 5);
    expectRobust("stored config: content converted to TCVN3, not Unicode",
                 codes.size() == 5 && codes[2] == (Uint32)(CHAR_CODE_MASK | 0xAB));
    //the same data loaded under the default config converts to Unicode instead
    vKeySetConfig(vKeyConfig());
    initMacroMap(blob.data(), (int)blob.size());
    vector<Uint32> key2 = { (Uint32)KEY_K, (Uint32)KEY_O };
    expectRobust("stored config: the same load under defaults gives Unicode",
                 findMacro(key2, codes) && codes.size() == 5 && codes[2] == (Uint32)(CHAR_CODE_MASK | 0xF4));
    //switching the table later (by hand, or with the app in front) converts
    //the contents again, to TCVN3 and back
    vKeySetConfig(tcvn);
    vector<Uint32> key3 = { (Uint32)KEY_K, (Uint32)KEY_O };
    expectRobust("stored config: a later table change converts the contents",
                 findMacro(key3, codes) && codes.size() == 5 && codes[2] == (Uint32)(CHAR_CODE_MASK | 0xAB));
    vKeySetConfig(vKeyConfig());
    vector<Uint32> key4 = { (Uint32)KEY_K, (Uint32)KEY_O };
    expectRobust("stored config: and back to Unicode",
                 findMacro(key4, codes) && codes.size() == 5 && codes[2] == (Uint32)(CHAR_CODE_MASK | 0xF4));
    //a name with accents is found in every table, and names that one table
    //cannot tell apart stay two shortcuts
    for (const int table : { 0, 1, 2, 3, 4 }) {
        vKeyConfig typed;
        typed.codeTable = table;
        vKeySetConfig(typed);
        initMacroMap(nullptr, 0);
        addMacro("\xC3\xB4k", "ok");  //ôk
        addMacro("\xC3\x94k", "OK!"); //Ôk
        vKeyConfig later;
        later.codeTable = (table + 1) % 5;
        vKeySetConfig(later);
        vector<Uint32> lower = { (Uint32)KEY_O | TONE_MASK, (Uint32)KEY_K };
        vector<Uint32> upper = { (Uint32)KEY_O | TONE_MASK | CAPS_MASK, (Uint32)KEY_K };
        expectRobust("macro name with accents, lower case", findMacro(lower, codes) && codes.size() == 2);
        expectRobust("macro name with accents, upper case", findMacro(upper, codes) && codes.size() == 3);
    }
    vKeySetConfig(vKeyConfig());
    expectRobust("macro file: a path that cannot be written is reported",
                 !saveToFile("no-such-folder-for-this-test/macros.txt"));
    deleteMacro("ko");
    vKeySetConfig(testCfg());
}

//EngineTests --render: for each word read, print it and what Telex makes of it (tools/make_mixed_words.py uses this)
int renderWords() {
    testCfg().inputType = vTelex;
    string word;
    while (getline(cin, word)) {
        wstring text = typeKeys(word + " ");
        text.pop_back();
        printf("%s\t%s\n", word.c_str(), toUtf8(text).c_str());
    }
    return 0;
}

void testAppProfileState() {
    using namespace AppProfileCodec;

    // 1. Codec tests: legacy unpack without mixed info
    {
        UnpackedProfile p0 = unpack(-1, 0, false);
        expectRobust("profile unpack: non-existent entry defaults to Vietnamese, Unicode",
                     p0.language == 1 && p0.codeTable == 0 && !p0.hasMixedInfo && p0.mixedEnglish == 0);

        UnpackedProfile pLegacy = unpack(0, 1, false);
        expectRobust("profile unpack: legacy entry (bit 5=0) inherits current mixedEnglish",
                     pLegacy.language == 0 && pLegacy.codeTable == 0 && !pLegacy.hasMixedInfo && pLegacy.mixedEnglish == 1);

        UnpackedProfile pTwoModes = unpack(0, 1, true);
        expectRobust("profile unpack: twoModesOnly forces mixedEnglish=0",
                     pTwoModes.language == 0 && pTwoModes.codeTable == 0 && pTwoModes.mixedEnglish == 0);
    }

    // 2. Codec tests: new entry with mixed info
    {
        int8_t raw = pack(1, 3, 1, false, -1);
        expectRobust("profile pack: bit 7 must be zero (non-negative)", (raw & 0x80) == 0 && raw >= 0);
        UnpackedProfile pNew = unpack(raw, 0, false);
        expectRobust("profile unpack: new entry preserves language, codeTable, and mixed",
                     pNew.language == 1 && pNew.codeTable == 3 && pNew.hasMixedInfo && pNew.mixedEnglish == 1);

        // Code table masking: upper bits must not corrupt codeTable
        int8_t rawGarbage = (int8_t)0x7F; // all 7 bits set
        UnpackedProfile pGarbage = unpack(rawGarbage, 0, false);
        expectRobust("profile unpack: codeTable is masked with 0x0F (bits 1..4)",
                     pGarbage.codeTable == 0x0F);
    }

    // 3. Codec tests: vTwoModesOnly preserves saved mixed bit 5 and bit 6
    {
        int8_t initial = pack(1, 2, 1, false, -1); // mixed enabled (bit 5=1, bit 6=1)
        // User turns on vTwoModesOnly: applying it gives mixedEnglish=0
        UnpackedProfile pApp = unpack(initial, 0, true);
        expectRobust("profile unpack: twoModesOnly overrides mixed to 0 on apply",
                     pApp.mixedEnglish == 0);

        // User switches language to English in twoModesOnly and saves
        int8_t savedInTwoModes = pack(0, pApp.codeTable, 0, true, initial);
        // Language updated to 0, codeTable kept at 2, and bits 5/6 preserved from initial!
        expectRobust("profile pack: twoModesOnly updates lang/code but preserves bit 5 and 6",
                     (savedInTwoModes & kMaskLanguage) == 0 &&
                     ((savedInTwoModes >> 1) & kMaskCodeTable) == 2 &&
                     (savedInTwoModes & kBitHasMixed) != 0 &&
                     (savedInTwoModes & kBitMixedOn) != 0);

        // User later turns off twoModesOnly: mixed mode is restored!
        UnpackedProfile pRestored = unpack(savedInTwoModes, 0, false);
        expectRobust("profile unpack: disabling twoModesOnly restores original mixed setting",
                     pRestored.language == 0 && pRestored.codeTable == 2 && pRestored.mixedEnglish == 1);
    }

    // 4. Shell transition processes filter
    {
        expectRobust("shell filter: explorer.exe is shell transition",
                     AppProfileState::isShellTransitionExe("explorer.exe") &&
                     AppProfileState::isShellTransitionExe("Explorer.EXE"));
        expectRobust("shell filter: shell hosts are transition processes",
                     AppProfileState::isShellTransitionExe("shellexperiencehost.exe") &&
                     AppProfileState::isShellTransitionExe("startmenuexperiencehost.exe") &&
                     AppProfileState::isShellTransitionExe("SearchHost.exe"));
        expectRobust("shell filter: UWP frame host and utility apps must NOT be filtered",
                     !AppProfileState::isShellTransitionExe("applicationframehost.exe") &&
                     !AppProfileState::isShellTransitionExe("conhost.exe") &&
                     !AppProfileState::isShellTransitionExe("taskmgr.exe") &&
                     !AppProfileState::isShellTransitionExe("systemsettings.exe") &&
                     !AppProfileState::isShellTransitionExe("chrome.exe"));
    }

    // 5. Sequence: A -> explorer -> B with stale foreground handling
    {
        AppProfileState tracker;
        // 1. Commit App A
        auto d1 = tracker.onForegroundEvent(100, 100, true, true, false, false, false, false, "appA.exe", false);
        expectRobust("tracker: App A commits", d1 == AppProfileState::Decision::CommitApp &&
                     tracker.getCommittedRoot() == 100 && tracker.getLastStableExe() == "appA.exe");

        // 2. Alt+Tab transient shell window (explorer.exe) appears
        auto d2 = tracker.onForegroundEvent(200, 200, true, true, false, false, false, false, "explorer.exe", false);
        expectRobust("tracker: explorer.exe is ignored as shell transition",
                     d2 == AppProfileState::Decision::IgnoreShellTransition &&
                     tracker.getCommittedRoot() == 100 && tracker.getLastStableExe() == "appA.exe");

        // 3. Stale event for App A arrives out of order while current foreground is already App B (300)
        auto d3 = tracker.onForegroundEvent(100, 300, true, true, false, false, false, false, "appA.exe", false);
        expectRobust("tracker: out-of-order event for App A is ignored as stale",
                     d3 == AppProfileState::Decision::IgnoreStale &&
                     tracker.getCommittedRoot() == 100 && tracker.getLastStableExe() == "appA.exe");

        // 4. Cloaked or minimized window is ignored
        auto dCloaked = tracker.onForegroundEvent(300, 300, true, true, false, true, false, false, "appB.exe", false);
        expectRobust("tracker: cloaked window is ignored as shell transition",
                     dCloaked == AppProfileState::Decision::IgnoreShellTransition);

        // 5. App B arrives and commits
        auto d4 = tracker.onForegroundEvent(300, 300, true, true, false, false, false, false, "appB.exe", false);
        expectRobust("tracker: App B commits cleanly", d4 == AppProfileState::Decision::CommitApp &&
                     tracker.getCommittedRoot() == 300 && tracker.getLastStableExe() == "appB.exe");

        // 6. Profile saving policy
        expectRobust("tracker: can save profile for App B but not for explorer or empty",
                     AppProfileState::shouldSaveProfile(tracker.getLastStableExe(), false) &&
                     !AppProfileState::shouldSaveProfile("explorer.exe", false) &&
                     !AppProfileState::shouldSaveProfile("", false));
    }

    // 6. Unknown exe & Game app & UWP frame without core
    {
        AppProfileState tracker;
        // Unknown exe (e.g. anti-cheat blocking query)
        auto dUnknown = tracker.onForegroundEvent(400, 400, true, true, false, false, false, false, "", false);
        expectRobust("tracker: unknown exe is ignored without changing stable app",
                     dUnknown == AppProfileState::Decision::IgnoreUnknownExe &&
                     tracker.getLastStableExe().empty());

        // UWP frame without CoreWindow child
        auto dUwpNoCore = tracker.onForegroundEvent(450, 450, true, true, false, false, false, true, "applicationframehost.exe", false);
        expectRobust("tracker: UWP frame without CoreWindow child is ignored without resetting commit",
                     dUwpNoCore == AppProfileState::Decision::IgnoreUwpWithoutCore &&
                     tracker.getCommittedRoot() == 0);

        // Game app: committed as game, never eligible for profile save
        auto dGame = tracker.onForegroundEvent(500, 500, true, true, false, false, false, false, "game.exe", true);
        expectRobust("tracker: game app commits as game",
                     dGame == AppProfileState::Decision::CommitGame &&
                     tracker.getCommittedRoot() == 500 &&
                     tracker.getLastStableExe() == "game.exe" &&
                     tracker.isLastStableGame());
        expectRobust("tracker: game exe in gameApps is NEVER allowed to save profile",
                     !AppProfileState::shouldSaveProfile("game.exe", true));
    }

    // 7. AlreadyCommitted test (prevent double-commit on hook + WinEvent race)
    {
        AppProfileState tracker;
        // Hook catches first keystroke in Chrome
        auto d1 = tracker.onForegroundEvent(600, 600, true, true, false, false, false, false, "chrome.exe", false);
        expectRobust("tracker: Chrome commits on first hook key", d1 == AppProfileState::Decision::CommitApp);

        // WinEvent arrives later for the same window and process
        auto d2 = tracker.onForegroundEvent(600, 600, true, true, false, false, false, false, "chrome.exe", false);
        expectRobust("tracker: subsequent event for same window is AlreadyCommitted",
                     d2 == AppProfileState::Decision::AlreadyCommitted);

        // Different window with same exe (e.g. new Chrome tab window) still commits
        auto d3 = tracker.onForegroundEvent(601, 601, true, true, false, false, false, false, "chrome.exe", false);
        expectRobust("tracker: different window root commits", d3 == AppProfileState::Decision::CommitApp);

        // Swapping to game and back
        auto dGame = tracker.onForegroundEvent(700, 700, true, true, false, false, false, false, "lol.exe", true);
        expectRobust("tracker: LoL commits as game", dGame == AppProfileState::Decision::CommitGame);
        auto dGameAgain = tracker.onForegroundEvent(700, 700, true, true, false, false, false, false, "lol.exe", true);
        expectRobust("tracker: LoL already committed returns AlreadyCommitted",
                     dGameAgain == AppProfileState::Decision::AlreadyCommitted);
    }

    // 8. SmartSwitchKey peek vs get (non-mutating lookup)
    {
        expectRobust("smart switch peek: non-existent entry returns -1",
                     peekAppInputMethodStatus("nonexistent-app.exe") == -1);
        vector<Byte> beforeData, afterData;
        getSmartSwitchKeySaveData(beforeData);
        // peek again: must NOT insert into map or alter save data
        expectRobust("smart switch peek: does not alter data or create entries",
                     peekAppInputMethodStatus("another-nonexistent.exe") == -1);
        getSmartSwitchKeySaveData(afterData);
        expectRobust("smart switch peek: save data size unchanged",
                     beforeData.size() == afterData.size());

        // Set status and verify peek reads it
        setAppInputMethodStatus("peek-test.exe", 5);
        expectRobust("smart switch peek: finds stored value",
                     peekAppInputMethodStatus("peek-test.exe") == 5);
    }
}

void testCmdLineToken() {
    total++;
    expectRobust("cmdline: bare token matches", commandLineHasToken(L"EasyKey.exe --updated", L"--updated"));
    expectRobust("cmdline: quoted exe then token matches", commandLineHasToken(L"\"C:\\Program Files\\EasyKey.exe\" --updated", L"--updated"));
    expectRobust("cmdline: longer token does not match", !commandLineHasToken(L"EasyKey.exe --updatedx", L"--updated"));
    expectRobust("cmdline: token inside exe path does not match", !commandLineHasToken(L"\"C:\\--updated\\EasyKey.exe\"", L"--updated"));
    expectRobust("cmdline: missing token does not match", !commandLineHasToken(L"EasyKey.exe", L"--updated"));
    expectRobust("cmdline: token among others matches", commandLineHasToken(L"EasyKey.exe --foo --updated --bar", L"--updated"));
    expectRobust("cmdline: empty command line does not match", !commandLineHasToken(L"", L"--updated"));
}

void testDebugLogTtl() {
    total++;
    expectRobust("keylog ttl: fresh log is alive", !debugLogTtlExpired(1000, 1000));
    expectRobust("keylog ttl: alive just before 30 minutes", !debugLogTtlExpired(1000, 1000 + 30 * 60 * 1000 - 1));
    expectRobust("keylog ttl: expired at 30 minutes", debugLogTtlExpired(1000, 1000 + 30 * 60 * 1000));
    expectRobust("keylog ttl: expired long after", debugLogTtlExpired(1000, 1000 + 60 * 60 * 1000));
}

void testImeGate() {
    // PowerPoint reports the IME open on en-US (0x0409): EasyKey must keep typing
    expectRobust("ime gate: open flag on en-US is ignored", !ImeGate::shouldBypassForIme(true, 0x0409));
    expectRobust("ime gate: open flag on en-GB is ignored", !ImeGate::shouldBypassForIme(true, 0x0809));
    expectRobust("ime gate: Windows Vietnamese keyboard open bypasses", ImeGate::shouldBypassForIme(true, 0x042A));
    expectRobust("ime gate: Japanese IME open bypasses", ImeGate::shouldBypassForIme(true, 0x0411));
    expectRobust("ime gate: Chinese (PRC) IME open bypasses", ImeGate::shouldBypassForIme(true, 0x0804));
    expectRobust("ime gate: Chinese (Taiwan) IME open bypasses", ImeGate::shouldBypassForIme(true, 0x0404));
    expectRobust("ime gate: Korean IME open bypasses", ImeGate::shouldBypassForIme(true, 0x0412));
    expectRobust("ime gate: Japanese IME closed does not bypass", !ImeGate::shouldBypassForIme(false, 0x0411));
    //open-status cache: one SendMessageTimeout per foreground thread/layout,
    //not per key; toggle keys and mouse-up refresh it
    {
        ImeGate::ImeOpenCache cache;
        expectRobust("ime cache: cold cache queries", ImeGate::imeCacheNeedsQuery(cache, 7, 0x0411, ImeGate::ImeCacheEvent::None));
        cache = {7, 0x0411, true, true};
        expectRobust("ime cache: same thread and layout hits", !ImeGate::imeCacheNeedsQuery(cache, 7, 0x0411, ImeGate::ImeCacheEvent::None));
        expectRobust("ime cache: new thread queries", ImeGate::imeCacheNeedsQuery(cache, 8, 0x0411, ImeGate::ImeCacheEvent::None));
        expectRobust("ime cache: new layout queries", ImeGate::imeCacheNeedsQuery(cache, 7, 0x0409, ImeGate::ImeCacheEvent::None));
        expectRobust("ime cache: toggle key queries", ImeGate::imeCacheNeedsQuery(cache, 7, 0x0411, ImeGate::ImeCacheEvent::ToggleKey));
        expectRobust("ime cache: mouse up queries", ImeGate::imeCacheNeedsQuery(cache, 7, 0x0411, ImeGate::ImeCacheEvent::MouseUp));
    }
}

// Built-in match executables count as saved games before the user adds
// anything. LeagueClientUx.exe is the lobby and must stay out. A default
// the user switched off is absent from the disabled list once switched
// back on; an empty disabled list is that state.
void testDefaultGames() {
    const vector<string> noUser;
    const vector<string> noDisabled;
    expectRobust("default game: TFTClient-Win64-Shipping.exe is a game with an empty user list",
                 isGameApp("TFTClient-Win64-Shipping.exe", noUser, noDisabled));
    expectRobust("default game: League of Legends.exe is a game with an empty user list",
                 isGameApp("League of Legends.exe", noUser, noDisabled));

    const vector<string> tftOff = { "TFTClient-Win64-Shipping.exe" };
    const vector<string> lolOff = { "League of Legends.exe" };
    expectRobust("default game: a default switched off is not a game, and switching it back on makes it a game",
                 !isGameApp("TFTClient-Win64-Shipping.exe", noUser, tftOff) &&
                 isGameApp("TFTClient-Win64-Shipping.exe", noUser, noDisabled) &&
                 !isGameApp("League of Legends.exe", noUser, lolOff) &&
                 isGameApp("League of Legends.exe", noUser, noDisabled));
    expectRobust("default game: a default left on stays a game when another is switched off",
                 isGameApp("League of Legends.exe", noUser, tftOff) &&
                 isGameApp("TFTClient-Win64-Shipping.exe", noUser, lolOff));

    const vector<string> user = { "SomeGame.exe" };
    expectRobust("default game: a user saved exe is a game",
                 isGameApp("SomeGame.exe", user, tftOff) &&
                 isGameApp("somegame.exe", user, noDisabled));
    expectRobust("default game: an unknown exe is not a game",
                 !isGameApp("Unknown.exe", noUser, noDisabled) &&
                 !isGameApp("Unknown.exe", user, noDisabled) &&
                 !isGameApp("", noUser, noDisabled));

    expectRobust("default game: case insensitive matching holds for defaults",
                 isGameApp("tftclient-win64-shipping.exe", noUser, noDisabled) &&
                 isGameApp("LEAGUE OF LEGENDS.EXE", noUser, noDisabled) &&
                 !isGameApp("League of Legends.exe", noUser, vector<string>{ "league of legends.exe" }));

    expectRobust("default game: LeagueClientUx.exe is not a game by default",
                 !isGameApp("LeagueClientUx.exe", noUser, noDisabled) &&
                 !isGameApp("leagueclientux.exe", noUser, noDisabled));
    expectRobust("default game: TFTClient.exe is not a game by default",
                 !isGameApp("TFTClient.exe", noUser, noDisabled));
}

