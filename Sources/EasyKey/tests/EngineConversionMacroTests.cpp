#include "EngineTestSupport.h"

void testVNI() {
    testCfg().inputType = vVNI;
    expectTyping("VNI", "a1", L"á");
    expectTyping("VNI", "a2", L"à");
    expectTyping("VNI", "a3", L"ả");
    expectTyping("VNI", "a4", L"ã");
    expectTyping("VNI", "a5", L"ạ");
    expectTyping("VNI", "a6", L"â");
    expectTyping("VNI", "a8", L"ă");
    expectTyping("VNI", "o7", L"ơ");
    expectTyping("VNI", "u7", L"ư");
    expectTyping("VNI", "d9", L"đ");
    expectTyping("VNI", "vie6t5", L"việt");
    expectTyping("VNI", "tie6ng1", L"tiếng");
    expectTyping("VNI", "ngu7o7i2", L"người");
    expectTyping("VNI", "d9u7o7c5", L"được");
    expectTyping("VNI", "xin chao2", L"xin chào");
    expectTyping("VNI", "a10", L"a");
    expectTyping("VNI", "me5 ", L"mẹ ");
    expectTyping("VNI", "la2 ", L"là ");
    expectTyping("VNI", "ba2 ", L"bà ");
    expectTyping("VNI qwen", "qwen ", L"qwen ");
    expectTyping("VNI qu7 invalid", "qu7 ", L"qu7 ");
    expectTyping("VNI quo7", "quo7 ", L"qu\u01a1 ");
    expectTyping("VNI quo73", "quo73 ", L"qu\u1edf ");
    expectTyping("VNI quo72", "quo72 ", L"qu\u1edd ");
    //Package 0 control (MixedModeDecider plan v2 section 4c): the pure-mode
    //VNI form of the doo token converts, like the Telex controls in testTelex
    expectTyping("VNI do6 control", "do6 ", L"d\u00f4 ");
    //VNI numeric modifiers are not the Telex mark path: au/eu + 7/8 stay raw
    expectTyping("VNI au7 stays raw", "au7 ", L"au7 ");
    expectTyping("VNI eu7 stays raw", "eu7 ", L"eu7 ");
    expectTyping("VNI au8 stays raw", "au8 ", L"au8 ");
    testCfg().mixedEnglish = 1;
    expectTyping("VNI EV me5", "me5 ", L"m\u1eb9 ");
    expectTyping("VNI EV la2", "la2 ", L"l\u00e0 ");
    expectTyping("VNI EV user_id", "user_id ", L"user_id ");
    testCfg().mixedEnglish = 0;
    //a 6 with no a, e or o before it looks for a letter that has no vowel row;
    //looking it up must not add an empty row to the table
    const size_t rows = _vowel.size();
    expectTyping("VNI ui6 stays raw", "ui6 ", L"ui6 ");
    expectTyping("VNI 6 alone", "6 ", L"6 ");
    expectRobust("VNI: a key without a vowel row leaves the table alone", _vowel.size() == rows);
}

static void expectConvert(const char* name, const string& input, const string& expected) {
    total++;
    string actual = convertUtil(input);
    if (actual != expected) {
        failures++;
        printf("FAIL [Convert %s] \"%s\": expected \"%s\", got \"%s\"\n", name, input.c_str(), expected.c_str(), actual.c_str());
    }
}

void testConvert() {
    convertToolFromCode = convertToolToCode = 0;
    //keep case changes no letter
    expectConvert("keep", "Tiếng Việt ABC Hà Nội", "Tiếng Việt ABC Hà Nội");
    convertToolRemoveMark = true;
    expectConvert("remove marks", "Tiếng Việt ĐƯỜNG", "Tieng Viet DUONG");
    convertToolRemoveMark = false;
    convertToolToAllCaps = true;
    expectConvert("all caps", "Tiếng Việt", "TIẾNG VIỆT");
    convertToolToAllCaps = false;
    convertToolToAllNonCaps = true;
    expectConvert("lower", "Tiếng VIỆT", "tiếng việt");
    convertToolToAllNonCaps = false;
    convertToolToCapsEachWord = true;
    expectConvert("each word", "tiếng VIỆT", "Tiếng Việt");
    convertToolToCapsEachWord = false;
}

void testUtf8Conversion() {
    total++;
    if (utf8ToWideString("") != L"" || wideStringToUtf8(L"") != "") {
        failures++;
        printf("FAIL [utf8 empty string]\n");
    }

    total++;
    string sample = "Tiếng Việt có dấu, 123 @#$";
    wstring wsample = L"Tiếng Việt có dấu, 123 @#$";
    if (utf8ToWideString(sample) != wsample || wideStringToUtf8(wsample) != sample) {
        failures++;
        printf("FAIL [utf8 roundtrip]: \"%s\"\n", sample.c_str());
    }

    total++;
    // Invalid UTF-8 sequence should not throw or crash
    string invalid = "\xC0\xAF\x80\xFF";
    try {
        utf8ToWideString(invalid);
    } catch (...) {
        failures++;
        printf("FAIL [utf8 invalid sequence threw exception]\n");
    }
}

void testMacroSerialization() {
    auto check = [](bool ok, const char* label) {
        total++;
        if (!ok) {
            failures++;
            printf("FAIL [macro binary %s]\n", label);
        }
    };
    initMacroMap(nullptr, 0);
    check(!addMacro(string(256, 'a'), "hello"), "reject oversized name");
    check(!addMacro("content", string(65536, 'a')), "reject oversized content");
    check(!addMacro("", "hello"), "reject empty name");
    string multibyteName;
    for (int i = 0; i < 128; i++) multibyteName += "\xc3\xa9";
    check(!addMacro(multibyteName, "hello"), "name limit uses UTF-8 bytes");

    const string maxName(255, 'a'), maxContent(65535, 'b');
    check(addMacro(maxName, maxContent), "accept boundary sizes");
    check(!addMacro(maxName, string(65536, 'c')), "reject oversized update");
    vector<Byte> saved;
    getMacroSaveData(saved);
    vector<Byte> repeated = saved;
    getMacroSaveData(repeated);
    check(repeated == saved, "save replaces previous output");
    initMacroMap(saved.data(), static_cast<int>(saved.size()));
    vector<vector<Uint32>> keys;
    vector<string> names, contents;
    getAllMacro(keys, names, contents);
    check(names.size() == 1 && names[0] == maxName && contents[0] == maxContent,
        "boundary round trip and rejected update preserves content");

    initMacroMap(nullptr, 0);
    addMacro("vn", "Vi\xe1\xbb\x87t Nam");
    addMacro("hn", "Ha Noi");
    getMacroSaveData(saved);
    for (size_t length = 0; length < saved.size(); length++) {
        initMacroMap(saved.data(), static_cast<int>(length));
        getAllMacro(keys, names, contents);
        bool whole = names.size() < 2;
        for (size_t i = 0; i < names.size(); i++)
            whole = whole && ((names[i] == "vn" && contents[i] == "Vi\xe1\xbb\x87t Nam") ||
                (names[i] == "hn" && contents[i] == "Ha Noi"));
        check(whole, "truncated data keeps whole entries only");
    }
    initMacroMap(saved.data(), static_cast<int>(saved.size()));
    check(hasMacro("vn") && hasMacro("hn"), "valid multi-entry round trip");
    initMacroMap(nullptr, static_cast<int>(saved.size()));
    check(!hasMacro("vn"), "null data with positive size");
    initMacroMap(saved.data(), -1);
    check(!hasMacro("vn"), "negative size");
    const Byte emptyName[] = {1, 0, 0, 0, 0};
    initMacroMap(emptyName, sizeof(emptyName));
    getAllMacro(keys, names, contents);
    check(names.empty(), "invalid empty name");
}

void testMacroFileIO() {
    total++;
    addMacro("vn", "Việt Nam");
    addMacro("hn", "Hà Nội");
    const char* testFile = "test_easykey_macro_temp.txt";
    saveToFile(testFile);
    deleteMacro("vn");
    deleteMacro("hn");
    if (hasMacro("vn") || hasMacro("hn")) {
        failures++;
        printf("FAIL [macro delete before file read]\n");
    }
    readFromFile(testFile, false);
    if (!hasMacro("vn") || !hasMacro("hn")) {
        failures++;
        printf("FAIL [macro readFromFile failed to restore macros]\n");
    }

    // Test large macro > 4 KB (e.g. long paragraph or template)
    total++;
    string longContent(5000, 'A');
    for (size_t i = 0; i < 5000; i += 50) {
        longContent[i] = ' ';
    }
    addMacro("longp", longContent);
    saveToFile(testFile);
    deleteMacro("longp");
    readFromFile(testFile, false);
    if (!hasMacro("longp")) {
        failures++;
        printf("FAIL [macro long (>4KB) readFromFile failed to restore]\n");
    }
    // Import uses the same limits as interactive additions and keeps valid rows.
    FILE* oversizedFile = nullptr;
#ifdef _WIN32
    fopen_s(&oversizedFile, testFile, "wb");
#else
    oversizedFile = fopen(testFile, "wb");
#endif
    total++;
    if (!oversizedFile) {
        failures++;
        printf("FAIL [macro oversized import fixture creation]\n");
    } else {
        const string oversizedName(256, 'a');
        const string importData = ";Compatible OpenKey Macro Data file for UniKey*** version=1 ***\n" +
            oversizedName + ":hello\nlarge:" + string(65536, 'b') + "\nvalid:hello\n";
        fwrite(importData.data(), 1, importData.size(), oversizedFile);
        fclose(oversizedFile);
        readFromFile(testFile, false);
        vector<vector<Uint32>> keys;
        vector<string> names, contents;
        getAllMacro(keys, names, contents);
        if (names.size() != 1 || names[0] != "valid" || contents[0] != "hello") {
            failures++;
            printf("FAIL [macro import rejects oversized rows and retains valid rows]\n");
        }
    }
    // A single 10 MB line must not grow memory without bound or crash the
    // import; the oversized row is refused and later valid rows still parse.
    total++;
    {
        FILE* hugeFile = nullptr;
#ifdef _WIN32
        fopen_s(&hugeFile, testFile, "wb");
#else
        hugeFile = fopen(testFile, "wb");
#endif
        if (!hugeFile) {
            failures++;
            printf("FAIL [macro huge-line fixture creation]\n");
        } else {
            const string header = ";Compatible OpenKey Macro Data file for UniKey*** version=1 ***\n";
            fwrite(header.data(), 1, header.size(), hugeFile);
            const string huge = "huge:" + string(10 * 1024 * 1024, 'x') + "\n";
            fwrite(huge.data(), 1, huge.size(), hugeFile);
            const string tail = "after:ok\n";
            fwrite(tail.data(), 1, tail.size(), hugeFile);
            fclose(hugeFile);
            readFromFile(testFile, false);
            if (hasMacro("huge") || !hasMacro("after")) {
                failures++;
                printf("FAIL [macro 10 MB line refused, following row kept]\n");
            }
        }
    }
    // Lists from other typing programs and editors: with or without the first
    // line, with a byte order mark, in UTF-16, and UTF-8 that was read as
    // Windows-1252 or 1258 on the way and saved again (field report 2026-12-23:
    // "ko" came in as "khÃ´ng").
    auto importBytes = [&](const string& bytes, bool append) {
        FILE* file = nullptr;
#ifdef _WIN32
        fopen_s(&file, testFile, "wb");
#else
        file = fopen(testFile, "wb");
#endif
        if (!file)
            return;
        fwrite(bytes.data(), 1, bytes.size(), file);
        fclose(file);
        readFromFile(testFile, append);
    };
    auto contentOf = [](const string& name) {
        vector<vector<Uint32>> keys;
        vector<string> names, contents;
        getAllMacro(keys, names, contents);
        for (size_t i = 0; i < names.size(); i++)
            if (names[i] == name)
                return contents[i];
        return string("(none)");
    };
    auto utf16 = [](const string& text, bool bigEndian) {
        string bytes = bigEndian ? "\xFE\xFF" : "\xFF\xFE";
        for (wchar_t ch : utf8ToWideString(text)) {
            const char low = (char)(ch & 0xFF), high = (char)((ch >> 8) & 0xFF);
            bytes.push_back(bigEndian ? high : low);
            bytes.push_back(bigEndian ? low : high);
        }
        return bytes;
    };
    const string uniKeyHeader = ";DO NOT DELETE THIS LINE*** version=1 ***\r\n";
    const string rows = "ko:không\r\nđc:được ở Đà Nẵng\r\n";
    struct { const char* label; string bytes; const char* name; const char* content; } imports[] = {
        { "UniKey file", "\xEF\xBB\xBF" + uniKeyHeader + rows, "ko", "không" },
        { "UniKey file, accented name", "\xEF\xBB\xBF" + uniKeyHeader + rows, "đc", "được ở Đà Nẵng" },
        { "no first line", rows, "ko", "không" },
        { "no first line, byte order mark", "\xEF\xBB\xBF" + rows, "ko", "không" },
        { "UTF-16", utf16(uniKeyHeader + rows, false), "đc", "được ở Đà Nẵng" },
        { "UTF-16 big endian", utf16(rows, true), "ko", "không" },
        { "read as 1252", uniKeyHeader + "ko:khÃ´ng\r\nÄ‘c:Ä‘Æ°á»£c\r\n", "ko", "không" },
        { "read as 1252, accented name", uniKeyHeader + "Ä‘c:Ä‘Æ°á»£c\r\n", "đc", "được" },
        { "read as 1252, unused byte", "o:\xC3\xA1\xC2\xBB\xC2\x8F\n", "o", "ỏ" },
        { "read as 1258", uniKeyHeader + "ko:khĂ´ng\r\nvn:Việt Nam\r\n", "ko", "không" },
        { "good row beside a broken one", uniKeyHeader + "ko:khĂ´ng\r\nvn:Việt Nam\r\n", "vn", "Việt Nam" },
        { "capitals before an ellipsis", "x:ĐÃ… XÃ…\n", "x", "ĐÃ… XÃ…" },
        { "capital before an ellipsis", "x:XÃ…\n", "x", "XÃ…" },
        { "French stays", "x:façade, “déjà vu”\n", "x", "façade, “déjà vu”" },
        { "address after the name", "web:https://cino.work\n", "web", "https://cino.work" },
    };
    for (const auto& item : imports) {
        total++;
        importBytes(item.bytes, false);
        if (contentOf(item.name) != item.content) {
            failures++;
            printf("FAIL [macro import %s] got '%s'\n", item.label, contentOf(item.name).c_str());
        }
    }
    total++;
    initMacroMap(nullptr, 0);
    addMacro("ko", "khÃ´ng");
    addMacro("vn", "của tôi");
    importBytes(uniKeyHeader + "ko:không\nvn:Việt Nam\n", true);
    if (contentOf("ko") != "không" || contentOf("vn") != "của tôi") {
        failures++;
        printf("FAIL [macro import repairs a garbled shortcut and keeps the others]\n");
    }
    //the starters of a new install, which 1.3.6 to 1.6.7 stored with broken letters
    total++;
    initMacroMap(nullptr, 0);
    addStarterMacros();
    const bool fresh = contentOf("ko") == "không" && contentOf("dc") == "được" && contentOf("vs") == "với" &&
        contentOf("mn") == "mọi người" && contentOf("ntn") == "như thế nào" && !repairStarterMacros();
    addMacro("ko", "khÃ´ng");
    addMacro("mn", "má»\xC2\x8Di ngÆ°á»\xC2\x9Di");
    addMacro("vs", "versus");
    deleteMacro("dc");
    addMacro("xx", "khÃ´ng");
    if (!fresh || !repairStarterMacros() || contentOf("ko") != "không" || contentOf("mn") != "mọi người" ||
        contentOf("vs") != "versus" || hasMacro("dc") || contentOf("xx") != "khÃ´ng" || repairStarterMacros()) {
        failures++;
        printf("FAIL [starter shortcuts: right on a new install, repaired only where still broken]\n");
    }
    initMacroMap(nullptr, 0);
    remove(testFile);
}


//Macro boundaries (field report 2026-12-10): a macro expands at every word
//boundary the user types, and the boundary character comes out exactly as
//typed. The driver feeds the key code the platform hook really receives for a
//character - written out here from the platform's own key tables (Windows
//VK_OEM_*, X11 keycodes), never through the engine's KEY_* names - so a
//mislabelled engine key code shows up as a wrong character on screen.
namespace {
struct PhysicalKey {
    Uint16 code;
    bool shift;
};

PhysicalKey physicalKey(char c) {
#ifdef _WIN32
    const Uint16 quote = VK_OEM_7, backSlash = VK_OEM_5, backQuote = VK_OEM_3,
        leftBracket = VK_OEM_4, rightBracket = VK_OEM_6, comma = VK_OEM_COMMA, dot = VK_OEM_PERIOD,
        slash = VK_OEM_2, semicolon = VK_OEM_1, minus = VK_OEM_MINUS, equals = VK_OEM_PLUS,
        digit0 = '0', digit1 = '1', digit9 = '9', enter = VK_RETURN;
#else
    const Uint16 quote = 48, backSlash = 51, backQuote = 49, leftBracket = 34, rightBracket = 35,
        comma = 59, dot = 60, slash = 61, semicolon = 47, minus = 20, equals = 21,
        digit0 = 19, digit1 = 10, digit9 = 18, enter = 36;
#endif
    switch (c) {
        case '\'': return {quote, false};        case '"': return {quote, true};
        case '\\': return {backSlash, false};    case '|': return {backSlash, true};
        case '`': return {backQuote, false};     case '~': return {backQuote, true};
        case '[': return {leftBracket, false};   case '{': return {leftBracket, true};
        case ']': return {rightBracket, false};  case '}': return {rightBracket, true};
        case '(': return {digit9, true};         case ')': return {digit0, true};
        case '!': return {digit1, true};
        case ',': return {comma, false};         case '<': return {comma, true};
        case '.': return {dot, false};           case '>': return {dot, true};
        case '/': return {slash, false};         case '?': return {slash, true};
        case ';': return {semicolon, false};     case ':': return {semicolon, true};
        case '-': return {minus, false};         case '_': return {minus, true};
        case '=': return {equals, false};        case '+': return {equals, true};
        case '\n': return {enter, false};
    }
    //letters, digits, space: the engine's names for these are not in question
    return {charToKeyCode(c), c >= 'A' && c <= 'Z'};
}

//SendKeyCode for a key code with no character mapping (Enter) sends the key
//itself as a real key event, so the application types what is printed on it
void resendKey(wstring& text, Uint32 sent, char typed) {
    if (keyCodeToCharacter(sent))
        text += (wchar_t)keyCodeToCharacter(sent);
    else
        text += (wchar_t)(Uint8)typed;
}

//what the application shows: a passed-through key types the character printed
//on it; everything the engine re-sends goes through keyCodeToCharacter, the
//way the Windows hook's SendKeyCode does, and a macro packet ends with the
//trigger key re-sent with its Shift state (handleMacro in EasyKey.cpp)
wstring typeMacroKeys(const string& keys, const vKeyConfig& config, bool englishMode = false) {
    //each run starts in a fresh field: a click forgets the word and the macro key
    if (englishMode)
        vEnglishMode(vKeyEventState::MouseDown, 0, false, false);
    else
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, config, 0, false);
    startNewSession();
    wstring text;
    for (char c : keys) {
        PhysicalKey key = physicalKey(c);
        Uint32 sent = key.code | (key.shift ? CAPS_MASK : 0);
        if (englishMode)
            vEnglishMode(vKeyEventState::KeyDown, key.code, key.shift, false);
        else
            vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, key.code, config, key.shift ? 1 : 0, false);
        if (pData->code == vReplaceMaro) {
            for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
                text.pop_back();
            for (size_t i = 0; i < pData->macroData.size(); i++)
                sendKeyCode(text, pData->macroData[i]);
            resendKey(text, sent, c);
        } else if (englishMode || pData->code == vDoNothing) {
            if (key.code == KEY_DELETE) {
                if (!text.empty()) text.pop_back();
            } else if (c == '\n') {
                text += L'\n';
            } else {
                text += (wchar_t)(Uint8)c;
            }
        } else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
            for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
                text.pop_back();
            for (int i = pData->newCharCount - 1; i >= 0; i--)
                sendKeyCode(text, pData->charData[i]);
            if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession)
                resendKey(text, sent, c);
            if (pData->code == vRestoreAndStartNewSession)
                startNewSession();
        }
    }
    return text;
}

void expectMacroTyping(const char* name, const string& keys, const wstring& expected, bool englishMode = false) {
    total++;
    wstring actual = typeMacroKeys(keys, testCfg(), englishMode);
    if (actual != expected) {
        failures++;
        printf("FAIL [macro boundary %s] \"%s\": expected \"%s\", got \"%s\"\n", name, keys.c_str(),
               toUtf8(expected).c_str(), toUtf8(actual).c_str());
    }
}
} // namespace

void testMacroBoundary() {
    initMacroMap(nullptr, 0);
    addMacro("ko", "kh\xc3\xb4ng"); //không
    addMacro("dc.", "\xc4\x91\xc6\xb0\xe1\xbb\xa3" "c"); //được: a name ending in punctuation
    testCfg().useMacro = 1;
    const int savedInputType = testCfg().inputType; //testVNI leaves VNI behind
    testCfg().inputType = vTelex;

    //field case 1: brackets around and after the macro
    expectMacroTyping("field (dung ko)", "(ddungs ko)", L"(\u0111\u00fang kh\u00f4ng)");
    expectMacroTyping("ko)", "ko)", L"kh\u00f4ng)");
    expectMacroTyping("ko]", "ko]", L"kh\u00f4ng]");
    expectMacroTyping("ko}", "ko}", L"kh\u00f4ng}");
    expectMacroTyping("(ko)", "(ko)", L"(kh\u00f4ng)");
    //Telex makes a bracket at the start of a word into \u01a1 (Shift: \u01a0); typed
    //twice it is a plain bracket, the way Telex users write one
    expectMacroTyping("[ko]", "[[ko]", L"[kh\u00f4ng]");
    expectMacroTyping("{ko}", "{{ko}", L"{kh\u00f4ng}");
    expectMacroTyping("opening (ko space", "(ko ", L"(kh\u00f4ng ");
    expectMacroTyping("opening [ko space", "[[ko ", L"[kh\u00f4ng ");
    expectMacroTyping("opening {ko space", "{{ko ", L"{kh\u00f4ng ");
    //a bracket Telex turns into a letter belongs to the word: nh] is nh\u01b0
    expectMacroTyping("telex nh] stays a word", "nh] ", L"nh\u01b0 ");
    //VNI has no bracket letters: every bracket is a boundary as typed
    testCfg().inputType = vVNI;
    expectMacroTyping("VNI [ko]", "[ko]", L"[kh\u00f4ng]");
    expectMacroTyping("VNI {ko}", "{ko}", L"{kh\u00f4ng}");
    expectMacroTyping("VNI (ko)", "(ko)", L"(kh\u00f4ng)");
    expectMacroTyping("VNI opening [ko space", "[ko ", L"[kh\u00f4ng ");
    expectMacroTyping("VNI ko'", "ko'", L"kh\u00f4ng'");
    expectMacroTyping("VNI ko|", "ko|", L"kh\u00f4ng|");
    expectMacroTyping("VNI field (dung ko)", "(du1ng ko)", L"(d\u00fang kh\u00f4ng)");
    testCfg().inputType = vTelex;
    //field case 2: the quote comes out as typed, never as a backslash
    expectMacroTyping("ko'", "ko'", L"kh\u00f4ng'");
    expectMacroTyping("ko\"", "ko\"", L"kh\u00f4ng\"");
    expectMacroTyping("'ko'", "'ko'", L"'kh\u00f4ng'");
    expectMacroTyping("\"ko\"", "\"ko\"", L"\"kh\u00f4ng\"");
    //field case 3: backslash and pipe
    expectMacroTyping("ko|", "ko|", L"kh\u00f4ng|");
    expectMacroTyping("ko\\", "ko\\", L"kh\u00f4ng\\");
    expectMacroTyping("|ko|", "|ko|", L"|kh\u00f4ng|");
    //the rest of the printable punctuation follows the same rule
    expectMacroTyping("ko!", "ko!", L"kh\u00f4ng!");
    expectMacroTyping("ko?", "ko?", L"kh\u00f4ng?");
    expectMacroTyping("ko`", "ko`", L"kh\u00f4ng`");
    expectMacroTyping("<ko>", "<ko>", L"<kh\u00f4ng>");

    //regression guards: the triggers that always worked
    expectMacroTyping("space", "ko ", L"kh\u00f4ng ");
    expectMacroTyping("comma", "ko,", L"kh\u00f4ng,");
    expectMacroTyping("dot", "ko.", L"kh\u00f4ng.");
    expectMacroTyping("semicolon", "ko;", L"kh\u00f4ng;");
    expectMacroTyping("slash", "ko/", L"kh\u00f4ng/");
    expectMacroTyping("minus", "ko-", L"kh\u00f4ng-");
    expectMacroTyping("equals", "ko=", L"kh\u00f4ng=");
    expectMacroTyping("return", "ko\n", L"kh\u00f4ng\n");
    //never mid-word
    expectMacroTyping("mid-word xko", "xko ", L"xko ");
    expectMacroTyping("mid-word kon", "kon ", L"kon ");
    //the macro key starts over after each boundary
    expectMacroTyping("twice ko,ko", "ko,ko ", L"kh\u00f4ng,kh\u00f4ng ");
    expectMacroTyping("twice (ko)(ko)", "(ko)(ko) ", L"(kh\u00f4ng)(kh\u00f4ng) ");
    //a name that ends in punctuation still expands on the next boundary
    expectMacroTyping("name with dot", "dc. ", L"\u0111\u01b0\u1ee3c ");
    //caps behavior unchanged: autoCapsMacro off, only the exact name expands
    expectMacroTyping("caps off Ko", "Ko ", L"Ko ");
    expectMacroTyping("caps off KO", "KO ", L"KO ");
    testCfg().autoCapsMacro = 1;
    expectMacroTyping("caps on Ko", "Ko ", L"Kh\u00f4ng ");
    expectMacroTyping("caps on KO", "KO ", L"KH\u00d4NG ");
    expectMacroTyping("caps on (Ko)", "(Ko)", L"(Kh\u00f4ng)");
    testCfg().autoCapsMacro = 0;

    //English mode with macros on: the same boundaries
    expectMacroTyping("english space", "ko ", L"kh\u00f4ng ", true);
    expectMacroTyping("english (ko)", "(ko)", L"(kh\u00f4ng)", true);
    expectMacroTyping("english ko'", "ko'", L"kh\u00f4ng'", true);
    expectMacroTyping("english ko|", "ko|", L"kh\u00f4ng|", true);
    expectMacroTyping("english [ko]", "[ko]", L"[kh\u00f4ng]", true);
    expectMacroTyping("english mid-word", "xko ", L"xko ", true);

    //beside brackets and underscores (field report on EasyKey 2.1.0). Telex types the
    //opening bracket as \u01a1 or \u01b0: it comes back when the word is no word but a macro
    addMacro("k/c", "kho\xe1\xba\xa3ng c\xc3\xa1" "ch"); //kho\u1ea3ng c\u00e1ch
    testCfg().useMacro = 1;
    for (int mixed = 0; mixed < 2; mixed++) {
        testCfg().mixedEnglish = mixed;
        for (int type : {vTelex, vVNI, vSimpleTelex1, vSimpleTelex2}) {
            testCfg().inputType = type;
            expectMacroTyping("{ko}", "{ko}", L"{kh\u00f4ng}");
            expectMacroTyping("[ko]", "[ko]", L"[kh\u00f4ng]");
            expectMacroTyping("{ko} in a sentence", "xa {ko} xa", L"xa {kh\u00f4ng} xa");
            expectMacroTyping("{ko space", "{ko ", L"{kh\u00f4ng ");
            expectMacroTyping("_ko_", "_ko_", L"_kh\u00f4ng_");
            expectMacroTyping("__ko__", "__ko__", L"__kh\u00f4ng__");
            expectMacroTyping("_ko_ in a sentence", "xa _ko_ xa", L"xa _kh\u00f4ng_ xa");
            expectMacroTyping("k/c", "k/c ", L"kho\u1ea3ng c\u00e1ch ");
            expectMacroTyping("{k/c", "{k/c ", L"{kho\u1ea3ng c\u00e1ch ");
            expectMacroTyping("(k/c)", "(k/c)", L"(kho\u1ea3ng c\u00e1ch)");
        }
    }
    expectMacroTyping("names in code stay", "a_ko_", L"a_ko_"); //mixed mode
    testCfg().mixedEnglish = 0;
    testCfg().inputType = vTelex;
    expectMacroTyping("[n is a word", "[n ", L"\u01a1n ");

    testCfg().inputType = savedInputType;
    testCfg().useMacro = 0;
    initMacroMap(nullptr, 0);
}

//Apostrophe contractions (owner order 2026-12-10, after #202): an apostrophe
//flanked by letters is word-internal, so the tail of an English contraction
//is never a macro key of its own and never expands. An apostrophe at a word
//edge keeps the #202 boundary behavior exactly: the token before it is
//evaluated at the apostrophe, and the next word starts a fresh key.
void testMacroApostrophe() {
    const int savedInputType = testCfg().inputType;
    testCfg().inputType = vTelex;
    testCfg().useMacro = 1;

    //contractions: the tail after the apostrophe never expands
    initMacroMap(nullptr, 0);
    addMacro("s", "ESS");
    addMacro("t", "TEE");
    addMacro("n", "ENN");
    addMacro("clock", "CLOCK-EXP");
    expectMacroTyping("apostrophe it's", "it's ", L"it's ");
    expectMacroTyping("apostrophe don't", "don't ", L"don't ");
    expectMacroTyping("apostrophe can't", "can't ", L"can't ");
    expectMacroTyping("apostrophe o'clock", "o'clock ", L"o'clock ");
    expectMacroTyping("apostrophe rock'n'roll", "rock'n'roll ", L"rock'n'roll ");
    expectMacroTyping("apostrophe standalone s", "s ", L"ESS ");
    expectMacroTyping("apostrophe english it's", "it's ", L"it's ", true);

    //caps: the tail keeps its case and still never expands
    initMacroMap(nullptr, 0);
    addMacro("S", "ESS");
    expectMacroTyping("apostrophe IT'S", "IT'S ", L"IT'S ");

    //word-edge apostrophe: the #202 boundary, evaluated as today
    initMacroMap(nullptr, 0);
    addMacro("ko", "kh\xc3\xb4ng"); //không
    addMacro("dogs", "DOGS-EXP");
    addMacro("it", "IT-EXP");
    addMacro("vn", "VN-EXP");
    addMacro("s", "ESS");
    expectMacroTyping("apostrophe ko'", "ko'", L"kh\u00f4ng'");
    expectMacroTyping("apostrophe 'ko'", "'ko'", L"'kh\u00f4ng'");
    expectMacroTyping("apostrophe dogs' space", "dogs' ", L"DOGS-EXP' ");
    expectMacroTyping("apostrophe it' s", "it' s ", L"IT-EXP' ESS ");
    //leading apostrophe is a boundary/reset; the word after it accumulates
    //(the spec's 'tis shape, with a name Telex itself does not convert)
    expectMacroTyping("apostrophe 'vn", "'vn ", L"'VN-EXP ");

    testCfg().inputType = savedInputType;
    testCfg().useMacro = 0;
    initMacroMap(nullptr, 0);
}
