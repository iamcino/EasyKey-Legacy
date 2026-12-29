#include "EngineTestSupport.h"

void testMixed() {
    testCfg().inputType = vTelex;
    //without the mixed mode an English word that is also a Vietnamese one gets the marks
    expectTyping("Mixed off", "this is ", L"thí í ");
    testCfg().mixedEnglish = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg()); //no words before
    expectTyping("Mixed", "this is a test ", L"this is a test ");
    expectTyping("Mixed", "This is my car.", L"This is my car.");
    expectTyping("Mixed", "different ", L"different ");
    expectTyping("Mixed", "off ", L"off ");
    //with testCfg().mixedFixLast off (default in 1.0.13), a word does not retroactively rewrite previous words
    testCfg().mixedFixLast = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed default", "There are ", L"There are "); //english-restore: There stays raw
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed default", "Did you see ", L"\u0110i you see ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed default", "The car was ", L"The c\u1ea3 was ");
    //with testCfg().mixedFixLast on, an English word settles the one before it
    testCfg().mixedFixLast = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "There are ", L"There are ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "Did you see ", L"Did you see ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "The car was ", L"The car was ");
    //a break key after the space leaves the word before it alone ("this" + space + dot gave "tthis.")
    for (const char* tail : {".", ",", "?", ";"}) {
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed break after space", string("this ") + tail, L"th\u00ed " + wstring(1, (wchar_t)tail[0]));
    }
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed Esc after space", "this ~", L"this ");
    //the two words are read together: neither "this" nor "the" is sure of itself.
    //One common English word does not undo a Vietnamese word such as se + ngã
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed fix last", "this the ", L"this the ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed fix last", "its the ", L"its the ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed fix last", "tooi sex check ", L"t\u00f4i s\u1ebd check ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed fix last", "sex with ", L"s\u1ebd with ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed fix last", "this laf ", L"th\u00ed l\u00e0 ");
    testCfg().mixedFixLast = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "There  are ", L"There  are "); //english-restore: There stays raw
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "tooi muoons test cais nayf ", L"tôi muốn test cái này ");
    expectTyping("Mixed", "tooi review car hai banr ", L"tôi review cả hai bản ");
    expectTyping("Mixed", "tooi sex ddi ", L"tôi sẽ đi ");
    expectTyping("Mixed", "taats car ", L"tất cả ");
    expectTyping("Mixed", "vieetj nam ", L"việt nam ");
    //a word only Vietnamese reads stays, also on its own
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "cos ", L"có ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed", "sex ", L"sẽ ");
    //code-like tokens, camelCase, snake_case, identifiers, emails
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "user_id ", L"user_id ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "parseJSON ", L"parseJSON ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "EasyKeyEngine ", L"EasyKeyEngine ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "vi_tri laf thoong soos ", L"vi_tri là thông số ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "user@gmail.com ", L"user@gmail.com ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "max_size ", L"max_size ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed code-like", "sort_desc ", L"sort_desc ");
    //title-case words with Shift held over first keys must NOT be treated as camelCase
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed EV title-case", "DDi ", L"\u0110i ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed EV title-case", "DDaf Nawngx ", L"\u0110\u00e0 N\u1eb5ng ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed EV title-case", "DDuwowfng ", L"\u0110\u01b0\u1eddng ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed EV title-case", "VIeejt ", L"VI\u1ec7t ");
    //collocation rules for tét vs test
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "banhs test ", L"b\u00e1nh test "); //english-restore: test stays raw
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "thijt test ", L"th\u1ecbt test "); //tone before the coda of an unlisted word: Vietnamese (2026-12-22)
    //real Vietnamese words the frequency data misses, and tone keys mid-word
    //(owner report 2026-12-22: "móm" could not be typed in EV mode)
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed rare vietnamese", "tooi moms ", L"t\u00f4i m\u00f3m ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed rare vietnamese alone", "moms ", L"m\u00f3m ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed rare english context", "the moms are here ", L"the moms are here ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed rare english after", "cops are here ", L"cops are here ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed mid tone mosm", "maf mosm ", L"m\u00e0 m\u00f3m ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed mid tone casch", "nos casch ", L"n\u00f3 c\u00e1ch ");
    // Fix-last must preserve explicit decisions when another word follows.
    testCfg().mixedFixLast = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed protected phrase fix-last", "banhs test case ", L"b\u00e1nh test case "); //english-restore
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed protected short fix-last", "mootj too software ", L"m\u1ed9t t\u00f4 software ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed standalone short fix-last", "bus software ", L"b\u00fa software ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed English phrase fix-last", "xe bus vieetj ", L"xe bus vi\u1ec7t ");
    testCfg().mixedFixLast = 0;
    //negative tests ensuring English loanword 'test' stays 'test'
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "dungf cho test ", L"d\u00f9ng cho test ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "cais nayf bij test fail ", L"c\u00e1i n\u00e0y b\u1ecb test fail ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "chayj xe test ", L"ch\u1ea1y xe test ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "tooi chayj test ", L"t\u00f4i ch\u1ea1y test ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "test thuwr ", L"test th\u1eed ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "unit test ", L"unit test ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "test case ", L"test case ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "test ddaafu tieen ", L"test \u0111\u1ea7u ti\u00ean ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "laafn test ddaafu ", L"l\u1ea7n test \u0111\u1ea7u ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "test daafu ", L"test d\u1ea7u ");
    //curated whitelist words (tested with spell restore off to prove recognition from mixed dictionary)
    testCfg().restoreIfWrongSpelling = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "excited ", L"excited ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "explain ", L"explain ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "install ", L"install ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "software ", L"software ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "warning ", L"warning ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "merge ", L"merge ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "fix ", L"fix ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "fixed ", L"fixed ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "fixes ", L"fixes ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed whitelist", "fixing ", L"fixing ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed phrase", "tooi fix bug ", L"t\u00f4i fix bug ");
    testCfg().restoreIfWrongSpelling = 1;
    testCfg().allowConsonantZFWJ = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ZFWJ fix", "fix ", L"fix ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ZFWJ fix", "tooi fix bug ", L"t\u00f4i fix bug ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ZFWJ farm", "farm ", L"farm ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ZFWJ fair", "fair ", L"fair ");
    testCfg().allowConsonantZFWJ = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed farm", "farm ", L"farm ");
    //backspace across word boundary must not eat earlier word
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Backspace across space", "dungf back <<<<<space ", L"d\u00f9ng space ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Backspace across space", "dungf back<<<<<space ", L"dungfspace ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Backspace across dot EV", "abc. <<d ", L"abcd ");
    // Vietnamese compound syllable "dả" ("dư dả", "già dả") must not be overwritten by "dar"
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed dư dả", "duw dar ", L"d\u01b0 d\u1ea3 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed già dả", "giaf dar ", L"gi\u00e0 d\u1ea3 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed dade", "dade ", L"dade ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed dara", "dara ", L"dara ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed darrell", "darrell ", L"darrell ");
    // English words that change under Telex must remain English in Vietnamese context
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed guard how", "tooi bieets how to do ", L"t\u00f4i bi\u1ebft how to do ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed guard now", "ngay now ", L"ngay now ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed guard see", "tooi see ", L"t\u00f4i see ");
    // Short Vietnamese protection ("bú", "ú", "tô") vs English phrase collocations ("xe bus", "with us", "me too")
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed bú standalone", "bus ", L"b\u00fa ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed em bé bú sữa", "em bes bus suwax ", L"em b\u00e9 b\u00fa s\u1eefa ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed xe bus", "xe bus ", L"xe bus ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed tuyến bus", "tuyeesn bus ", L"tuy\u1ebfn bus ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed mập ú", "maapj us ", L"m\u1eadp \u00fa ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed béo ú", "beos us ", L"b\u00e9o \u00fa ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed with us", "with us ", L"with us ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed contact us", "contact us ", L"contact us ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed us standalone -> ú", "us ", L"\u00fa ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed how standalone", "how ", L"how ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed right now", "right now ", L"right now ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed see you", "see you ", L"see you ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed me too", "me too ", L"me too ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed một tô", "mootj too ", L"m\u1ed9t t\u00f4 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed tét đít", "tets ddits ", L"t\u00e9t \u0111\u00edt ");
    // Protected short Vietnamese "er" -> "ẻ" (colloquial euphemism)
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    //English after a Vietnamese word, unless the two make a set phrase
    static const char* const english[] = {
        "bias", "boast", "boats", "bore", "bury", "busy", "buys", "cheer", "coast", "coats", "darn", "dawn",
        "days", "deer", "does", "doom", "downs", "dust", "ex", "goats", "goes", "gore", "gown", "guns", "harm",
        "keen", "keeps", "lets", "lisa", "loans", "lois", "lore", "nora", "ore", "pair", "par", "pawn", "pays",
        "peer", "pens", "per", "pest", "poems", "poets", "poor", "pops", "pots", "puts", "queens", "reps",
        "roast", "rooms", "rosa", "rows", "says", "seem", "seems", "seen", "sees", "sons", "sore", "sums",
        "tens", "thats", "tons", "tore", "torn", "trees", "troops"
    };
    for (const char* word : english) {
        const string keys = string(word) + " ";
        expectTyping("Mixed English after Vietnamese", "nguwowif cux laf " + keys,
            L"ng\u01b0\u1eddi c\u0169 l\u00e0 " + wstring(keys.begin(), keys.end()));
    }
    expectTyping("Mixed set phrase", "oosc seen ", L"\u1ed1c s\u00ean ");
    expectTyping("Mixed set phrase", "con seen ", L"con s\u00ean ");
    expectTyping("Mixed set phrase", "dow days ", L"d\u01a1 d\u00e1y ");
    expectTyping("Mixed set phrase", "cuf lets ", L"c\u00f9 l\u00e9t ");
    expectTyping("Mixed set phrase", "xanh lets ", L"xanh l\u00e9t ");
    expectTyping("Mixed set phrase", "ddais sons ", L"\u0111\u00e1i s\u00f3n ");
    expectTyping("Mixed er standalone -> ẻ", "er ", L"\u1ebb ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed đi ẻ", "ddi er ", L"\u0111i \u1ebb ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed er comma -> ẻ,", "er, ", L"\u1ebb, ");
    // ALL-CAPS English acronyms ("US", "AI", "ER", "UK", "AS", "IS", "IF", "OR") vs lowercase Vietnamese ("us"->"ú", "ai"->"ai", "er"->"ẻ")
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS US", "US ", L"US ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS AI", "AI ", L"AI ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed lowercase ai", "ai ", L"ai ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS ER", "ER ", L"ER ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS UK", "UK ", L"UK ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS AS", "AS ", L"AS ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS IS", "IS ", L"IS ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS IF", "IF ", L"IF ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed ALL-CAPS OR", "OR ", L"OR ");
    // AI & tech proper nouns in Mixed mode (both with testCfg().restoreIfWrongSpelling=1 and =0)
    for (int restoreSpell : { 1, 0 }) {
        testCfg().restoreIfWrongSpelling = restoreSpell;
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI qwen", "qwen ", L"qwen ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI deepseek", "deepseek ", L"deepseek ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI claude", "claude ", L"claude ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI gemini", "gemini ", L"gemini ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI chatgpt", "chatgpt ", L"chatgpt ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI openai", "openai ", L"openai ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI llama", "llama ", L"llama ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI mistral", "mistral ", L"mistral ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI ollama", "ollama ", L"ollama ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI vllm", "vllm ", L"vllm ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI cursor", "cursor ", L"cursor ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI perplexity", "perplexity ", L"perplexity ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI anthropic", "anthropic ", L"anthropic ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI midjourney", "midjourney ", L"midjourney ");
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        expectTyping("Mixed AI sentence", "tooi dungf qwen vaf deepseek ", L"t\u00f4i d\u00f9ng qwen v\u00e0 deepseek ");
    }
    testCfg().restoreIfWrongSpelling = 1;
    //Mixed "doo" is protected short Vietnamese: the decider keeps the
    //converted word (dô) at neutral/Vietnamese context instead of restoring
    //the raw keys. Mid-word the engine forms the circumflex word; at the
    //space the protection wins (context-gated, non-all-caps, spelling-OK),
    //so the space is a pass-through with no restore and no replacement
    //packet (the bs/nc the driver carries are stale and ignored).
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed doo mid-word", "doo", L"d\u00f4");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed doo protected", "doo ", L"d\u00f4 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Mixed doo boundary packet", "doo ", testCfg(), 3, vDoNothing, 1, 1);
    //the converting oo-neighbor and the toned form are NOT affected
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed boo neighbor", "boo ", L"b\u00f4 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Mixed doos converts", "doos ", L"d\u1ed1 ");
    testCfg().mixedEnglish = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
}

//Telex "w" after au/eu lands the circumflex on the first vowel (the mark
//the aau/eeu doubling path gives): auw -> âu, euw -> êu, in both pure and
//mixed mode. Mixed mode then keeps the converted forms (unlisted + changed +
//spelling-OK Vietnamese). Pairs with no valid marked reading stay raw.
void testTrailingW() {
    testCfg().inputType = vTelex;
    for (int mixed = 0; mixed <= 1; mixed++) {
        testCfg().mixedEnglish = mixed;
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
        //intermediate state right after the trailing w, before any boundary
        expectTyping("TrailingW intermediate", "auw", L"\u00e2u");
        expectTyping("TrailingW intermediate", "euw", L"\u00eau");
        expectTyping("TrailingW intermediate", "cauw", L"c\u00e2u");
        expectTyping("TrailingW intermediate", "ceuw", L"c\u00eau");
        //boundary output: the whole onset family converts
        expectTyping("TrailingW boundary", "auw ", L"\u00e2u ");
        expectTyping("TrailingW boundary", "euw ", L"\u00eau ");
        expectTyping("TrailingW boundary", "bauw ", L"b\u00e2u ");
        expectTyping("TrailingW boundary", "cauw ", L"c\u00e2u ");
        expectTyping("TrailingW boundary", "dauw ", L"d\u00e2u ");
        expectTyping("TrailingW boundary", "gauw ", L"g\u00e2u ");
        expectTyping("TrailingW boundary", "hauw ", L"h\u00e2u ");
        expectTyping("TrailingW boundary", "lauw ", L"l\u00e2u ");
        expectTyping("TrailingW boundary", "mauw ", L"m\u00e2u ");
        expectTyping("TrailingW boundary", "nauw ", L"n\u00e2u ");
        expectTyping("TrailingW boundary", "sauw ", L"s\u00e2u ");
        expectTyping("TrailingW boundary", "tauw ", L"t\u00e2u ");
        expectTyping("TrailingW boundary", "xauw ", L"x\u00e2u ");
        expectTyping("TrailingW boundary", "beuw ", L"b\u00eau ");
        expectTyping("TrailingW boundary", "ceuw ", L"c\u00eau ");
        expectTyping("TrailingW boundary", "deuw ", L"d\u00eau ");
        expectTyping("TrailingW boundary", "seuw ", L"s\u00eau ");
        expectTyping("TrailingW boundary", "teuw ", L"t\u00eau ");
        expectTyping("TrailingW boundary", "xeuw ", L"x\u00eau ");
        //tones after the mark go through the normal tone placement
        expectTyping("TrailingW tone after mark", "auws ", L"\u1ea5u ");
        expectTyping("TrailingW tone after mark", "auwf ", L"\u1ea7u ");
        expectTyping("TrailingW tone after mark", "euws ", L"\u1ebfu ");
        expectTyping("TrailingW tone after mark", "euwf ", L"\u1ec1u ");
        //breve typed first upgrades to circumflex; a second w is absorbed
        expectTyping("TrailingW upgrade", "awuw ", L"\u00e2u ");
        expectTyping("TrailingW absorbed repeat", "auww ", L"\u00e2u ");
        //pairs with no valid marked reading stay raw
        expectTyping("TrailingW negative", "iuw ", L"iuw ");
        expectTyping("TrailingW negative", "ouw ", L"ouw ");
        expectTyping("TrailingW negative", "uew ", L"uew ");
        expectTyping("TrailingW negative", "auow ", L"auow ");
        expectTyping("TrailingW negative", "aunw ", L"aunw ");
        expectTyping("TrailingW negative", "eunw ", L"eunw ");
        //existing-path control: (U,O) marks both vowels
        expectTyping("TrailingW control", "uow ", L"\u01b0\u01a1 ");
        //existing restore behavior: a second w on a TONEW pair restores it
        expectTyping("TrailingW restore", "oiww ", L"oiw ");
        expectTyping("TrailingW restore", "uiww ", L"uiw ");
        //converting controls: the doubling path and the single-vowel w marks
        expectTyping("TrailingW control", "caau ", L"c\u00e2u ");
        expectTyping("TrailingW control", "daau ", L"d\u00e2u ");
        expectTyping("TrailingW control", "oiw ", L"\u01a1i ");
        expectTyping("TrailingW control", "uiw ", L"\u01b0i ");
    }
    //Simple Telex variants use the same W mark path: pin actual outputs
    testCfg().inputType = vSimpleTelex1;
    testCfg().mixedEnglish = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("TrailingW SimpleTelex1", "cauw ", L"c\u00e2u ");
    expectTyping("TrailingW SimpleTelex1", "auw ", L"\u00e2u ");
    testCfg().inputType = vSimpleTelex2;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("TrailingW SimpleTelex2", "cauw ", L"c\u00e2u ");
    expectTyping("TrailingW SimpleTelex2", "auw ", L"\u00e2u ");
    testCfg().inputType = vTelex;
    testCfg().mixedEnglish = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
}

//Package 0 characterization for the MixedModeDecider extraction (plan v2
//groups 1-5, 8, 9): screen- and packet-level behavior of the mixed decision
//at the pristine 1.1.6 baseline. State-level pins live in EngineStateTests
//(runMixedStateCells). Every expectation was derived from the baseline
//sources and probe runs at 6dc66e73; these rows must pass on the UNMODIFIED
//engine before any code moves.
void testMixedChar() {
    testCfg().inputType = vTelex;
    testCfg().mixedEnglish = 1;
    testCfg().mixedFixLast = 0;

    //Group 1: context drift at screen level. "as" scores +10 (English 68,
    //Vietnamese 53, lean 5). Alone, with no context, the Vietnamese-first
    //rule (Cino 2026-12-21) wants a clear lead of 20, so it stays "á"; after
    //the clear English "is" (context 50, bias +10) it restores as English;
    //after a clear Vietnamese word the context is -50, whose bias (-10)
    //exactly cancels the score, and the tie decides Vietnamese.
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 as alone", "as ", L"\u00e1 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 as after English", "is as ", L"is as ");
    //an English sentence still comes out: "is" leads clearly and turns the
    //Vietnamese-first "thí" back into "this", even with fix-last off
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 Vietnamese first fixed by English", "this is ", L"this is ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 Vietnamese first kept", "this tooi ", L"th\u00ed t\u00f4i ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 a clear word alone stays English", "is ", L"is ");
    //"á" closing a Vietnamese sentence stays "á", with or without punctuation,
    //and after a short chat word that spells no Vietnamese word
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 a at sentence end", "ddi ddaau as ", L"\u0111i \u0111\u00e2u \u00e1 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 a before question mark", "ddi ddaau as? ", L"\u0111i \u0111\u00e2u \u00e1? ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 a after English word in Vietnamese", "tooi test xong roofi as ", L"t\u00f4i test xong r\u1ed3i \u00e1 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 a after chat word", "oke as ", L"oke \u00e1 ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 as tie", "tooi as ", L"t\u00f4i \u00e1 ");
    //a clear word stays clear in any reachable context
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g1 clear after Vietnamese", "tooi muoons test ", L"t\u00f4i mu\u1ed1n test ");

    //Group 2 (screen part): a code-like token stays raw and does not move
    //the context, so the tie above still applies after it
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g2 code-like neutral", "tooi user_id as ", L"t\u00f4i user_id \u00e1 ");

    //Group 3 (screen part): with fix-last on, a second Space kills the
    //pending fix. "car" (score -14) is a candidate after "is " (context
    //50, bias +10 keeps it Vietnamese at -4); the clear word "are" would
    //recompute it English (+1), but only across exactly one space.
    testCfg().mixedFixLast = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g3 fix across one space", "is car are ", L"is car are ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g3 double space kills fix", "is car  are ", L"is c\u1ea3  are ");
    testCfg().mixedFixLast = 0;

    //Group 5: punctuation. A phrase rule needs the previous word's raw keys,
    //which only a Space stores; ending "banhs" with '.' starves the phrase
    //rule for "test", which then stands on its own clear English score.
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g5 phrase after space", "banhs test ", L"b\u00e1nh test "); //english-restore
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g5 phrase starved by dot", "banhs. test ", L"b\u00e1nh. test ");
    //but a punctuation-ended word can still fix its predecessor
    testCfg().mixedFixLast = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g5 fix at dot", "There are. ", L"There are. ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g5 fix at comma", "There are, ", L"There are, ");
    testCfg().mixedFixLast = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g5 no fix at dot when off", "There are. ", L"There are. "); //english-restore

    //Group 8 (screen part): the boundary spelling verdict gates the mixed
    //decision. "qaf" is not valid Vietnamese spelling: with spelling on the
    //engine never converts it and the decider never settles it; with
    //spelling off it converts and the unlisted-changed branch settles it
    //Vietnamese.
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g8 spelling on", "qaf ", L"qaf ");
    testCfg().checkSpelling = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g8 spelling off", "qaf ", L"q\u00e0 ");
    testCfg().checkSpelling = 1;
    //quick end consonant runs before the mixed decision at a Space
    testCfg().checkSpelling = 0;
    testCfg().restoreIfWrongSpelling = 0;
    testCfg().quickEndConsonant = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g8 quick end wins", "ag ", L"ang ");
    testCfg().quickEndConsonant = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g8 quick end off", "ag ", L"ag ");
    testCfg().checkSpelling = 1;
    testCfg().restoreIfWrongSpelling = 1;

    //a quick consonant setting must not swallow the decision at punctuation:
    //"this the." stayed "th\u00ed the." while a space corrected it
    for (int which = 0; which < 2; which++) {
        (which ? testCfg().quickEndConsonant : testCfg().quickStartConsonant) = 1;
        testCfg().mixedFixLast = 1;
        for (const char* tail : {".", ",", ";", "/"}) {
            vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
            expectTyping("Quick consonant on, previous word", string("this the") + tail, L"this the" + wstring(1, (wchar_t)tail[0]));
            vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
            expectTyping("Quick consonant on, this word", string("this is") + tail, L"this is" + wstring(1, (wchar_t)tail[0]));
        }
        testCfg().mixedFixLast = 0;
        testCfg().quickStartConsonant = testCfg().quickEndConsonant = 0;
    }

    //Group 9: fix-last execution. Three shapes: fix without restoring the
    //current word (flip to English), restore+fix in a single packet, and an
    //English word that stays English before a Vietnamese one; then post-fix editing.
    testCfg().mixedFixLast = 1;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    //"bar" (score 4) is English after "is" and stays so when "tooi" follows: the fix only goes towards English
    expectTyping("Pkg0 g9 no fix to Vietnamese", "is bar tooi ", L"is bar t\u00f4i ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g9 fix to English", "is car are ", L"is car are ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Pkg0 g9 There packet", "There are ", testCfg(), 9, vRestore, 9, 9); //english-restore packet
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g9 restore plus fix", "is car test ", L"is car test ");
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Pkg0 g9 restore-plus-fix packet", "is car test ", testCfg(), 11, vRestore, 6, 8); //"tét" shown until the break, then restored
    //a recompute that lands on the stored language emits no rewrite
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g9 no rewrite", "is car tooi ", L"is c\u1ea3 t\u00f4i ");
    //editing after a fix: delete the trailing space and re-space; the
    //settled text is stable and nothing is fixed twice
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectTyping("Pkg0 g9 delete and re-space", "is car are < ", L"is car are ");
    testCfg().mixedFixLast = 0;

    //Group 4: double-code tables (VNI code 2, Unicode compound 3) disable
    //fix-last only; restoring the current word still works there, so the
    //blocked rows below still publish a restore packet -- of the current
    //word alone (bs 2, nc 3), without the fix part (bs 6, nc 9) that the
    //single-code tables produce. The text applicator is Unicode-oriented,
    //so these rows assert packets, not text.
    testCfg().mixedFixLast = 1;
    testCfg().codeTable = 1; //TCVN3: single-code, fix-last still applies
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Pkg0 g4 TCVN3 fix allowed", "There are ", testCfg(), 9, vRestore, 9, 9); //english-restore packet
    testCfg().codeTable = 2; //VNI code: double-code
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Pkg0 g4 VNI code fix blocked", "There are ", testCfg(), 9, vDoNothing, 1, 3); //english-restore: already raw
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacketCode("Pkg0 g4 VNI code restore lives", "test ", testCfg(), 4, vRestore); //"tét" restored at the break
    testCfg().codeTable = 3; //Unicode compound: double-code
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacket("Pkg0 g4 compound fix blocked", "There are ", testCfg(), 9, vDoNothing, 1, 3); //english-restore: already raw
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
    expectPacketCode("Pkg0 g4 compound restore lives", "test ", testCfg(), 4, vRestore); //"tét" restored at the break
    testCfg().codeTable = 0;
    testCfg().mixedFixLast = 0;

    testCfg().mixedEnglish = 0;
    vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg());
}

