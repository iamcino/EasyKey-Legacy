#include "EngineTestSupport.h"

//English-word false conversion (owner field report 2026-12-10: typing
//"reset" produces "rết"). STEP 1 characterization: a survey of the
//google-10000-english wordlist through Telex with the default config
//(freeMark OFF) found 788 of 10000 words changed. The cases below pin the
//target behavior per mechanism class; every English-survival case FAILS on
//master 064a503 and is the acceptance set for the fix step.
//
//Owner ruling (2026-12-10): with freeMark OFF, a tone key followed by
//another letter in the same word is non-Vietnamese typing - the raw
//keystrokes come back ("test" stays "test"; "tets", tone last, is "tét").
//With freeMark ON, current behavior is preserved exactly. Shape-key classes
//(aa/ee/oo, dd, w, vowel re-touch) are survey-proposed restore candidates:
//the conversion yields a syllable or structure the English word never
//meant, while shape conversions that already restore (book, add) prove the
//spelling check saves the invalid-syllable cases today.
//
//Tone-at-end ("this" -> "thí") is correct Vietnamese typing order and is
//pinned as a passing guard, not a failure: it is the genuinely ambiguous
//class, covered by mixedEnglish mode when the user opts in.
void testEnglishRestore() {
    const int savedInputType = testCfg().inputType;
    const int savedFreeMark = testCfg().freeMark;
    const int savedMixed = testCfg().mixedEnglish;
    const int savedMacro = testCfg().useMacro;
    testCfg().inputType = vTelex;
    testCfg().freeMark = 0;
    testCfg().mixedEnglish = 0;
    testCfg().useMacro = 0;

    //tone key mid-word, followed by another letter (the reset class)
    expectTyping("english reset", "reset ", L"reset ");
    expectTyping("english test", "test ", L"test ");
    expectTyping("english list", "list ", L"list ");
    expectTyping("english must", "must ", L"must ");
    expectTyping("english best", "best ", L"best ");
    expectTyping("english more", "more ", L"more ");

    //doubled tone letter eaten (ss/ff/rr and friends)
    expectTyping("english message", "message ", L"message ");
    expectTyping("english office", "office ", L"office ");
    expectTyping("english current", "current ", L"current ");
    expectTyping("english error", "error ", L"error ");
    expectTyping("english posts", "posts ", L"posts ");

    //double-vowel shape keys aa/ee/oo
    //Cino rulings 2026-12-10 22:30 + 22:33-22:36 refinement: converted
    //output pinned only where it is a real Vietnamese syllable
    //(ambiguous-accepted, Vietnamese-first; English cover =
    //mixedEnglish mode / Esc-restore). Meaningless outputs restore raw
    //via the syllable-validity gate (law, wrong, data, photo).
    expectTyping("english see accepted", "see ", L"s\u00ea ");
    expectTyping("english room accepted", "room ", L"r\u00f4m ");
    expectTyping("english teen accepted", "teen ", L"t\u00ean ");

    //dd shape key
    expectTyping("english did accepted", "did ", L"\u0111i ");
    expectTyping("english dad accepted", "dad ", L"\u0111a ");

    //w shape key
    expectTyping("english now accepted", "now ", L"n\u01a1 ");
    expectTyping("english how accepted", "how ", L"h\u01a1 ");
    expectTyping("english law", "law ", L"law ");
    expectTyping("english down accepted", "down ", L"d\u01a1n ");
    expectTyping("english wrong", "wrong ", L"wrong ");

    //vowel re-touch: a later same vowel doubles the earlier one
    expectTyping("english data", "data ", L"data ");
    expectTyping("english photo", "photo ", L"photo ");
    expectTyping("english theme accepted", "theme ", L"th\u00eam ");

    //guards that pass today and must keep passing after the fix:
    //Vietnamese typed in normal order still converts
    expectTyping("vietnamese tets", "tets ", L"t\u00e9t ");
    expectTyping("vietnamese tieengs", "tieengs ", L"ti\u1ebfng ");
    expectTyping("vietnamese dduowjc", "dduowjc ", L"\u0111\u01b0\u1ee3c ");
    //tone-at-end is Vietnamese typing order (ambiguous class, by design)
    expectTyping("tone-at-end this", "this ", L"th\u00ed ");
    //shape conversions to invalid syllables already restore
    expectTyping("english book restored", "book ", L"book ");
    expectTyping("english add restored", "add ", L"add ");

    //STEP 3 shape guards: valid Vietnamese shape words keep converting
    //aa/ee/oo/dd/w in Vietnamese typing position
    expectTyping("vietnamese baas", "baas ", L"b\u1ea5 ");
    expectTyping("vietnamese bees", "bees ", L"b\u1ebf ");
    expectTyping("vietnamese coos", "coos ", L"c\u1ed1 ");
    expectTyping("vietnamese ddi", "ddi ", L"\u0111i ");
    expectTyping("vietnamese cown", "cown ", L"c\u01a1n ");
    expectTyping("vietnamese daafu", "daafu ", L"d\u1ea7u ");

    //syllable gate keeps real words (2026-12-21: "đất" came out as "ddaats").
    //The gate's đ test read CHAR_CODE_MASK, which TypingWord never carries;
    //the stroke is TONE_MASK on KEY_D. The d/ph gaps now leave marked words
    expectTyping("vietnamese ddaats", "ddaats ", L"\u0111\u1ea5t ");
    expectTyping("vietnamese ddaast", "ddaast ", L"\u0111\u1ea5t ");
    expectTyping("vietnamese ddaatj", "ddaatj ", L"\u0111\u1eadt ");
    expectTyping("vietnamese DDaats", "DDaats ", L"\u0110\u1ea5t ");
    expectTyping("vietnamese daatj", "daatj ", L"d\u1eadt ");
    expectTyping("vietnamese phoots", "phoots ", L"ph\u1ed1t ");
    expectTyping("gate daats", "daats ", L"daats ");
    expectTyping("gate data still raw", "data ", L"data ");
    expectTyping("gate photo still raw", "photo ", L"photo ");

    //tone key before the coda or the last vowel is Vietnamese typing too
    //(owner report 2026-12-22: "casch", "sasnh", "nafy", "casi" stayed raw).
    //The word is settled at its break. A listed English word follows the
    //word before it (owner ruling 2026-12-22): English after English,
    //Vietnamese after Vietnamese; with none, Vietnamese unless the English
    //word is more common or very common. Keys that are no plain typing of
    //the Vietnamese word ("cars", "defend") and words that make no
    //Vietnamese word ("basic") stay English
    auto fresh = [](const char* name, const char* keys, const wchar_t* want) {
        vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, testCfg()); //a new field: no word before
        expectTyping(name, keys, want);
    };
    fresh("mid tone casch", "casch ", L"c\u00e1ch ");
    fresh("mid tone sasnh", "sasnh ", L"s\u00e1nh ");
    fresh("mid tone nafy", "nafy ", L"n\u00e0y ");
    fresh("mid tone casi", "casi ", L"c\u00e1i ");
    fresh("mid tone hoafng", "hoafng ", L"ho\u00e0ng ");
    fresh("mid tone sentence", "so sasnh con nafy voiws ", L"so s\u00e1nh con n\u00e0y v\u1edbi ");
    fresh("mid tone no context cast", "cast ", L"c\u00e1t ");
    fresh("mid tone no context nest", "nest ", L"n\u00e9t ");
    fresh("mid tone no context best", "best ", L"best ");
    fresh("mid tone no context there", "there ", L"there ");
    fresh("mid tone no context test", "test ", L"test ");
    fresh("mid tone vietnamese before", "banhs test ", L"b\u00e1nh t\u00e9t ");
    fresh("mid tone vietnamese before there", "cos there ", L"c\u00f3 th\u1ec3 ");
    fresh("mid tone vietnamese before best", "anh best ", L"anh b\u00e9t ");
    fresh("mid tone english before", "the cast ", L"the cast ");
    fresh("mid tone english before chain", "go to the best test ", L"go to the best test ");
    fresh("mid tone english cars", "cars ", L"cars ");
    fresh("mid tone english defend", "defend ", L"defend ");
    fresh("mid tone english basic", "basic ", L"basic ");
    fresh("mid tone english casino", "casino ", L"casino ");
    testCfg().inputType = vSimpleTelex1;
    fresh("mid tone simple telex casch", "casch ", L"c\u00e1ch ");
    fresh("mid tone simple telex test", "test ", L"test ");
    testCfg().inputType = vTelex;
    testCfg().mixedEnglish = 1;
    fresh("mid tone mixed test", "test ", L"test ");
    testCfg().mixedEnglish = 0;

    //freeMark ON: current behavior preserved exactly
    testCfg().freeMark = 1;
    expectTyping("freeMark test", "test ", L"t\u00e9t ");
    expectTyping("freeMark reset", "reset ", L"r\u1ebft ");

    testCfg().inputType = savedInputType;
    testCfg().freeMark = savedFreeMark;
    testCfg().mixedEnglish = savedMixed;
    testCfg().useMacro = savedMacro;
}
