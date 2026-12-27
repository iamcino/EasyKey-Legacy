#include "EngineTestSupport.h"

void testTelex() {
    testCfg().inputType = vTelex;
    //marks
    expectTyping("Telex", "as", L"á");
    expectTyping("Telex", "af", L"à");
    expectTyping("Telex", "ar", L"ả");
    expectTyping("Telex", "ax", L"ã");
    expectTyping("Telex", "aj", L"ạ");
    //tones
    expectTyping("Telex", "aa", L"â");
    expectTyping("Telex", "aw", L"ă");
    expectTyping("Telex", "ee", L"ê");
    expectTyping("Telex", "oo", L"ô");
    expectTyping("Telex", "ow", L"ơ");
    expectTyping("Telex", "uw", L"ư");
    expectTyping("Telex", "dd", L"đ");
    expectTyping("Telex", "DD", L"Đ");
    //words
    expectTyping("Telex", "vieetj", L"việt");
    expectTyping("Telex", "tieengs", L"tiếng");
    expectTyping("Telex", "nguowif", L"người");
    expectTyping("Telex", "dduowcj", L"được");
    expectTyping("Telex", "xin chaof", L"xin chào");
    expectTyping("Telex", "Vieetj Nam", L"Việt Nam");
    //free mark position: mark typed before the vowel is complete
    expectTyping("Telex", "vietej", L"việt");
    //modern orthography: hoà, thuý
    expectTyping("Telex", "hoaf", L"hoà");
    expectTyping("Telex", "thuys", L"thuý");
    //capitals
    expectTyping("Telex", "Tieengs", L"Tiếng");
    expectTyping("Telex", "VIEETJ", L"VIỆT");
    //remove mark with z, and undo by double typing
    expectTyping("Telex", "asz", L"a");
    expectTyping("Telex", "ass", L"as");
    expectTyping("Telex", "aaa", L"aa");
    //backspace
    expectTyping("Telex", "vieet<", L"viê");
    //Esc puts back the keys as typed, and passes through when nothing changed
    expectTyping("Telex", "vieejt~", L"vieejt");
    expectTyping("Telex", "dd~", L"dd");
    expectTyping("Telex", "Tieengs~", L"Tieengs");
    expectTyping("Telex", "xin chaof~", L"xin chaof");
    expectTyping("Telex", "xin~", L"xin|");
    expectTyping("Telex", "vieejt~ nam", L"vieejt nam");
    //after a space too: the space is counted, so no letter is left behind ("vvieejt")
    expectTyping("Telex", "vieejt ~", L"vieejt ");
    expectTyping("Telex", "xin vieejt  ~nam", L"xin vieejt  nam");
    expectTyping("Telex", "xin ~", L"xin |");
    //a word that is not Vietnamese gets its keys back when it ends, also on Shift + digit (@ ! #...)
    expectTyping("Telex", "user ", L"user ");
    expectTyping("Telex", "user@", L"user@");
    expectTyping("Telex", "vieejt@", L"việt@");
    //www keeps all three letters; a doubled mark key stays undone, that is how English words are typed
    expectTyping("Telex", "www.", L"www.");
    expectTyping("Telex", "www.google.com", L"www.google.com");
    expectTyping("Telex", "ww ", L"w ");
    expectTyping("Telex", "ass ", L"as ");
    expectTyping("Telex", "tesst ", L"test ");
    //capitalize the first letter after . ? !
    testCfg().upperCaseFirstChar = 1;
    expectTyping("Telex", "xin. chaof", L"xin. Chào");
    expectTyping("Telex", "xin? chaof", L"xin? Chào");
    expectTyping("Telex", "xin! chaof", L"xin! Chào");
    expectTyping("Telex", "xin chaof", L"xin chào");
    vStartSentence();
    expectTyping("Telex", "xin chaof", L"Xin chào");
    vStartSentence();
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg()); //the click that switched windows: caret may land mid-text, no capital
    expectTyping("Telex", "xin chaof", L"xin chào");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg()); //a click in the same window
    expectTyping("Telex", "xin chaof", L"xin chào");
    testCfg().upperCaseFirstChar = 0;
    //abbreviations with d/dd
    expectTyping("Telex abbr ddc", "ddc ", L"đc ");
    expectTyping("Telex abbr ddk", "ddk ", L"đk ");
    expectTyping("Telex abbr ddt", "ddt ", L"đt ");
    expectTyping("Telex abbr ddm", "ddm ", L"đm ");
    expectTyping("Telex abbr DDT", "DDT ", L"ĐT ");
    expectTyping("Telex abbr DDHQG", "DDHQG ", L"ĐHQG ");
    expectTyping("Telex abbr Ddc", "Ddc ", L"Đc ");
    //q + w / qu + w must never produce "qư", while "quơ", "quở", "quờ", "quốc", "quân", "quên" work normally
    expectTyping("Telex qwen", "qwen ", L"qwen ");
    expectTyping("Telex qw", "qw ", L"qw ");
    expectTyping("Telex quw", "quw ", L"quw ");
    expectTyping("Telex quow", "quow ", L"qu\u01a1 ");
    expectTyping("Telex quowr", "quowr ", L"qu\u1edf ");
    expectTyping("Telex quowf", "quowf ", L"qu\u1edd ");
    expectTyping("Telex quoocs", "quoocs ", L"qu\u1ed1c ");
    expectTyping("Telex quaan", "quaan ", L"qu\u00e2n ");
    expectTyping("Telex queen", "queen ", L"qu\u00ean ");
    expectTyping("Telex quee", "quee ", L"qu\u00ea ");
    // Simple Telex: qwen and qw must never produce qư
    testCfg().inputType = vSimpleTelex1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("SimpleTelex1 qwen", "qwen ", L"qwen ");
    expectTyping("SimpleTelex1 qw", "qw ", L"qw ");
    expectTyping("SimpleTelex1 quw", "quw ", L"quw ");
    expectTyping("SimpleTelex1 quow", "quow ", L"qu\u01a1 ");
    testCfg().inputType = vSimpleTelex2;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("SimpleTelex2 qwen", "qwen ", L"qwen ");
    expectTyping("SimpleTelex2 qw", "qw ", L"qw ");
    expectTyping("SimpleTelex2 quw", "quw ", L"quw ");
    expectTyping("SimpleTelex2 quow", "quow ", L"qu\u01a1 ");
    testCfg().inputType = vTelex;
    //quick telex: initial pp/tt/gg/kk/qq/cc/nn convert, but non-initial only cc and nn
    testCfg().quickTelex = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "ppa", L"pha");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "tta", L"tha");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "cco", L"cho");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "thicc", L"thich");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "nna", L"nga");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex", "dunn", L"dung");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex non-initial pp", "app ", L"app ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex non-initial tt", "attack ", L"attack ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex non-initial gg", "egg ", L"egg ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Quick Telex abbr ddc", "ddc ", L"đc ");
    expectTyping("Quick Telex abbr ddm", "ddm ", L"đm ");
    expectTyping("Quick Telex abbr DDT", "DDT ", L"ĐT ");
    expectTyping("Quick Telex abbr DDHQG", "DDHQG ", L"ĐHQG ");
    expectTyping("Quick Telex triple p", "ppp ", L"pp ");
    expectTyping("Quick Telex triple c", "ccc ", L"cc ");
    testCfg().quickTelex = 0;
    //Package 0, known-bug controls (MixedModeDecider plan v2 section 4c): in
    //pure Vietnamese mode "doo" converts correctly for every tone; the
    //failure lives only in the mixed-mode boundary decision (see testMixed).
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Telex doo control", "doo ", L"d\u00f4 ");
    expectTyping("Telex doo control", "doos ", L"d\u1ed1 ");
    expectTyping("Telex doo control", "doof ", L"d\u1ed3 ");
    expectTyping("Telex doo control", "door ", L"d\u1ed5 ");
    expectTyping("Telex doo control", "doox ", L"d\u1ed7 ");
    expectTyping("Telex doo control", "dooj ", L"d\u1ed9 ");
    expectTyping("Telex doo control", "Doo ", L"D\u00f4 ");
}

void testFreeMarkEquivalence() {
    vKeyConfig saved = testCfg();
    testCfg().freeMark = 1;
    testCfg().inputType = vTelex;
    testCfg().useModernOrthography = 1;
    vKeySetConfig(testCfg());
    const struct { const char* keys; const wchar_t* output; } freeMarkEquiv[] = {
        // thuong: all tone-key positions and single-w / double-w variants
        {"thuwowngf ", L"th\u01b0\u1eddng "}, {"thuongwf ", L"th\u01b0\u1eddng "},
        {"thuwowfng ", L"th\u01b0\u1eddng "}, {"thuwfowng ", L"th\u01b0\u1eddng "},
        {"thufwowng ", L"th\u01b0\u1eddng "}, {"thuofngw ", L"th\u01b0\u1eddng "},
        {"thuowngf ", L"th\u01b0\u1eddng "}, {"thuowfng ", L"th\u01b0\u1eddng "},
        // vowel-cluster + tone combinations in freeMark mode
        {"muwownf ", L"m\u01b0\u1eddn "}, {"mufwown ", L"m\u01b0\u1eddn "}, {"muwfown ", L"m\u01b0\u1eddn "},
        {"luwowngf ", L"l\u01b0\u1eddng "}, {"lufwowng ", L"l\u01b0\u1eddng "}, {"luwfowng ", L"l\u01b0\u1eddng "},
        {"nguwowif ", L"ng\u01b0\u1eddi "}, {"ngufwowi ", L"ng\u01b0\u1eddi "}, {"nguwfowi ", L"ng\u01b0\u1eddi "},
        {"dduwowcj ", L"\u0111\u01b0\u1ee3c "}, {"ddujwowc ", L"\u0111\u01b0\u1ee3c "}, {"dduwjowc ", L"\u0111\u01b0\u1ee3c "},
        {"huwowngs ", L"h\u01b0\u1edbng "}, {"huswowng ", L"h\u01b0\u1edbng "}, {"huwsowng ", L"h\u01b0\u1edbng "},
        {"cuwowis ", L"c\u01b0\u1edbi "}, {"cuswowi ", L"c\u01b0\u1edbi "}, {"cuwsowi ", L"c\u01b0\u1edbi "},
        {"tuowir ", L"t\u01b0\u1edfi "}, {"turowi ", L"t\u01b0\u1edfi "},
        {"buwowms ", L"b\u01b0\u1edbm "}, {"buswowm ", L"b\u01b0\u1edbm "}, {"buwsowm ", L"b\u01b0\u1edbm "},
        {"uwowngs ", L"\u01b0\u1edbng "}, {"uswowng ", L"\u01b0\u1edbng "}, {"uwsowng ", L"\u01b0\u1edbng "},
        {"uwowis ", L"\u01b0\u1edbi "}, {"uswowi ", L"\u01b0\u1edbi "}, {"uwsowi ", L"\u01b0\u1edbi "},
        {"toans ", L"to\u00e1n "}, {"tosan ", L"to\u00e1n "},
        {"hoaf ", L"ho\u00e0 "}, {"hofa ", L"ho\u00e0 "},
        {"huyeenf ", L"huy\u1ec1n "}, {"hufyeen ", L"huy\u1ec1n "}, {"huyfeen ", L"huy\u1ec1n "},
        {"tieengs ", L"ti\u1ebfng "}, {"tiseeng ", L"ti\u1ebfng "}, {"tieseng ", L"ti\u1ebfng "},
        {"vieetj ", L"vi\u1ec7t "}, {"vijeet ", L"vi\u1ec7t "}, {"viejet ", L"vi\u1ec7t "},
        {"chuyeenr ", L"chuy\u1ec3n "}, {"churyeen ", L"chuy\u1ec3n "}, {"chuyreen ", L"chuy\u1ec3n "},
        {"ngoaij ", L"ngo\u1ea1i "}, {"ngojai ", L"ngo\u1ea1i "},
        {"khuyaf ", L"khu\u1ef3a "}, {"khufya ", L"khu\u1ef3a "},
        {"thuys ", L"thu\u00fd "}, {"thusy ", L"thu\u00fd "},
        {"loaij ", L"lo\u1ea1i "}, {"lojai ", L"lo\u1ea1i "},
        {"nghieengs ", L"nghi\u1ebfng "}, {"nghieseng ", L"nghi\u1ebfng "},
        {"khuyeens ", L"khuy\u1ebfn "}, {"khusyeen ", L"khuy\u1ebfn "}, {"khuyseen ", L"khuy\u1ebfn "},
        {"quyeenr ", L"quy\u1ec3n "}, {"quyreen ", L"quy\u1ec3n "}, {"quyeren ", L"quy\u1ec3n "},
        {"xuyeens ", L"xuy\u1ebfn "}, {"xusyeen ", L"xuy\u1ebfn "}, {"xuyseen ", L"xuy\u1ebfn "},
        {"duwowngf ", L"d\u01b0\u1eddng "}, {"dufwowng ", L"d\u01b0\u1eddng "}, {"duwfowng ", L"d\u01b0\u1eddng "},
        {"suwowngs ", L"s\u01b0\u1edbng "}, {"suswowng ", L"s\u01b0\u1edbng "}, {"suwsowng ", L"s\u01b0\u1edbng "},
    };
    for (auto row : freeMarkEquiv) expectTyping("139 freeMark equiv", row.keys, row.output);
    testCfg() = saved;
    vKeySetConfig(testCfg());
}

void testVniRepeatedTone() {
    vKeyConfig saved = testCfg();
    testCfg().inputType = vVNI;
    vKeySetConfig(testCfg());
    // VNI repeated tone key after intervening letters: keep tone, do not strip to tieng1
    expectTyping("139 VNI tie61ng1", "tie61ng1 ", L"ti\u1ebfng ");
    expectTyping("139 VNI tie61ng1 no-space", "tie61ng1", L"ti\u1ebfng");
    expectTyping("139 VNI vie61t1", "vie61t1 ", L"vi\u1ebft ");
    expectTyping("139 VNI nguo72i2", "nguo72i2 ", L"ng\u01b0\u1eddi ");
    expectTyping("139 VNI ma1y1", "ma1y1 ", L"m\u00e1y ");
    // Negative: consecutive double-tap in VNI still undoes to literal digit; different tone replaces
    expectTyping("139 VNI a11 undo", "a11 ", L"a1 ");
    expectTyping("139 VNI a12 replace", "a12 ", L"\u00e0 ");
    testCfg() = saved;
    vKeySetConfig(testCfg());
}


//A wrong tone put right (field reports on EasyKey 2.1.0): the later tone key wins,
//wherever it stands in the word and also once the word is finished. '<' is Backspace
//English around an apostrophe and after a command slash, and the tone key that comes
//again in an English word: it must not lose a letter
void testEnglishByPunctuation() {
    struct Row { const char* keys; const wchar_t* output; int mode; }; //mode: 0 Vietnamese, 1 mixed, 2 both
    static const Row rows[] = {
        {"won't ", L"won't ", 2}, {"wasn't ", L"wasn't ", 2}, {"we're ", L"we're ", 2}, {"what's ", L"what's ", 2},
        {"who's ", L"who's ", 2}, {"didn't ", L"didn't ", 2}, {"week's ", L"week's ", 2}, {"market's ", L"market's ", 2},
        {"women's ", L"women's ", 2}, {"toois won't ", L"t\u1ed1i won't ", 2}, {"toois there's ", L"t\u1ed1i there's ", 2},
        {"toois 'cos there' ", L"t\u1ed1i 'c\u00f3 th\u1ec3' ", 0}, {"'tooi' ", L"'t\u00f4i' ", 2},
        {"/theme ", L"/theme ", 2}, {"/gif ", L"/gif ", 2}, {"xem /theme ", L"xem /theme ", 2}, {"xem /gif ", L"xem /gif ", 2},
        {"vaf/hoawcj ", L"v\u00e0/ho\u1eb7c ", 2}, {"/hoir ", L"/h\u1ecfi ", 2}, {"xem/theme ", L"xem/th\u00eam ", 0},
        {"Haskell ", L"Haskell ", 2}, {"Yorkers ", L"Yorkers ", 2}, {"Markus ", L"Markus ", 2},
        {"tetss ", L"tets ", 2}, {"banff ", L"banf ", 2},
        {"owr USA ", L"\u1edf USA ", 2}, {"caanf asap ", L"c\u1ea7n asap ", 2}, {"luas usa ", L"l\u00faa \u00faa ", 0},
        {"LUAS USA ", L"L\u00daA \u00daA ", 0},
        {"surprise ", L"surprise ", 2}, {"corporate ", L"corporate ", 2}, {"disaster ", L"disaster ", 2},
        {"misuse ", L"misuse ", 2}, {"warcraft ", L"warcraft ", 2}, {"wristbands ", L"wristbands ", 2},
        {"surprise's ", L"surprise's ", 2}, {"tieesngs ", L"ti\u1ebfng ", 2},
    };
    vKeyConfig saved = testCfg();
    testCfg().freeMark = 0;
    testCfg().checkSpelling = 1;
    testCfg().restoreIfWrongSpelling = 1;
    testCfg().inputType = vTelex;
    for (int mixed = 0; mixed < 2; mixed++) {
        testCfg().mixedEnglish = mixed;
        vKeySetConfig(testCfg());
        for (auto& row : rows)
            if (row.mode == 2 || row.mode == mixed)
                expectTyping(mixed ? "punctuation, mixed" : "punctuation", row.keys, row.output);
    }
    testCfg() = saved;
    vKeySetConfig(testCfg());
}

void testToneCorrection() {
    struct Row { const char* keys; const wchar_t* output; };
    static const Row telex[] = {
        //in the word, letters in between or not
        {"caafns ", L"c\u1ea5n "}, {"vieejts ", L"vi\u1ebft "}, {"vieejst ", L"vi\u1ebft "},
        {"tieesngf ", L"ti\u1ec1ng "}, {"tieesnfg ", L"ti\u1ec1ng "}, {"khoosngr ", L"kh\u1ed5ng "},
        {"hojcs ", L"h\u00f3c "}, {"toasnf ", L"to\u00e0n "}, {"toasfn ", L"to\u00e0n "}, {"toansfr ", L"to\u1ea3n "},
        //the same tone once more, letters in between: it is there already
        {"tieesngs ", L"ti\u1ebfng "}, {"vieejtj ", L"vi\u1ec7t "}, {"caafnf ", L"c\u1ea7n "}, {"toasns ", L"to\u00e1n "},
        //twice in a row still takes it off
        {"tieengss", L"ti\u00eangs"}, {"tieesngss", L"ti\u00eangs"}, {"toanss", L"toans"},
        //English stays
        {"cars ", L"cars "}, {"tests ", L"tests "}, {"horses ", L"horses "}, {"users ", L"users "},
        {"offers ", L"offers "}, {"laser ", L"laser "}, {"roasts ", L"roasts "}, {"dests ", L"dests "},
        {"lists ", L"lists "}, {"gasps ", L"gasps "}, {"masts ", L"masts "},
        //a finished word, after Backspace over the space or the punctuation
        {"tieengs <f ", L"ti\u1ec1ng "}, {"tieengs <f <r ", L"ti\u1ec3ng "}, {"tieengs.<f ", L"ti\u1ec1ng "},
        {"muons <o ", L"mu\u1ed1n "}, {"muons <w ", L"m\u01b0\u1edbn "},
        //its own tone again: off, and the word stays as shown
        {"tieengs <s ", L"ti\u00eangs "}, {"tieengs.<s ", L"ti\u00eangs "}, {"tieengs <s.", L"ti\u00eangs."},
        //z takes the tone off, the next one counts
        {"toanszf ", L"to\u00e0n "}, {"vieetjzs ", L"vi\u1ebft "},
    };
    static const Row vni[] = {
        {"toa1n2 ", L"to\u00e0n "}, {"tie61n2g ", L"ti\u1ec1ng "}, {"tie61ng <2 ", L"ti\u1ec1ng "},
        {"ca6n2 <1", L"c\u1ea5n"}, {"muon1 <6 ", L"mu\u1ed1n "}, {"toan102 ", L"to\u00e0n "},
        {"tie61ng <1 ", L"ti\u1ebfng "}, //VNI keeps the tone it has
    };
    static const Row simpleTelex[] = {
        {"w ", L"w "}, {"tw ", L"tw "}, {"win ", L"win "}, {"www ", L"www "}, {"tuwowng ", L"t\u01b0\u01a1ng "},
    };
    vKeyConfig saved = testCfg();
    testCfg().freeMark = 0;
    testCfg().checkSpelling = 1;
    testCfg().restoreIfWrongSpelling = 1;
    for (int mixed = 0; mixed < 2; mixed++) {
        testCfg().mixedEnglish = mixed;
        const char* mode = mixed ? "tone correction, mixed" : "tone correction";
        testCfg().inputType = vTelex;
        vKeySetConfig(testCfg());
        for (auto& row : telex) expectTyping(mode, row.keys, row.output);
        testCfg().inputType = vVNI;
        vKeySetConfig(testCfg());
        for (auto& row : vni) expectTyping(mode, row.keys, row.output);
        testCfg().inputType = vSimpleTelex1; //the one the app offers
        vKeySetConfig(testCfg());
        for (auto& row : simpleTelex) expectTyping(mode, row.keys, row.output);
    }
    testCfg() = saved;
    vKeySetConfig(testCfg());
}
