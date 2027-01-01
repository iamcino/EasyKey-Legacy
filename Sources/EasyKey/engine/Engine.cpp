//
//  Engine.cpp
//  OpenKey
//
//  Created by Tuyen on 1/18/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
//  Part of EasyKey, a modified version of OpenKey (https://github.com/tuyenvm/OpenKey).
//  SPDX-License-Identifier: GPL-3.0-only
//

#include <algorithm>
#include <string>
#include <vector>
#include "Engine.h"
#include <string.h>
#include <list>
#include "Macro.h"
#include "MixedWords.h"
#include "MixedModeDecider.h"

//the engine's own copy of the application configuration; vKeyHandleEvent
//refreshes it on every call and the application refreshes it through
//vKeySetConfig() before entry points that run outside a key event (Engine.h)
static vKeyConfig _config;

void vKeySetConfig(const vKeyConfig& config) {
	_config = config;
}

const vKeyConfig& vKeyActiveConfig() {
	return _config;
}

static vector<Uint8> _charKeyCode = {
    KEY_BACKQUOTE, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0, KEY_MINUS, KEY_EQUALS,
    KEY_LEFT_BRACKET, KEY_RIGHT_BRACKET, KEY_BACK_SLASH,
    KEY_SEMICOLON, KEY_QUOTE, KEY_COMMA, KEY_DOT, KEY_SLASH
};

static vector<Uint8> _breakCode = {
    KEY_ESC, KEY_TAB, KEY_ENTER, KEY_RETURN, KEY_LEFT, KEY_RIGHT, KEY_DOWN, KEY_UP, KEY_COMMA, KEY_DOT,
    KEY_SLASH, KEY_SEMICOLON, KEY_QUOTE, KEY_BACK_SLASH, KEY_MINUS, KEY_EQUALS, KEY_BACKQUOTE, KEY_TAB
#if _WIN32
	, VK_INSERT, VK_HOME, VK_END, VK_DELETE, VK_PRIOR, VK_NEXT, VK_SNAPSHOT, VK_PRINT, VK_SELECT, VK_HELP,
	VK_EXECUTE, VK_NUMLOCK, VK_SCROLL
	//keys that act on the app and type nothing. Left out, each one counted as a
	//letter of the next word, which then stayed as typed: F2 to rename a file or
	//edit a cell, then "vieetj"
	, VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12,
	VK_F13, VK_F14, VK_F15, VK_F16, VK_F17, VK_F18, VK_F19, VK_F20, VK_F21, VK_F22, VK_F23, VK_F24,
	VK_APPS, VK_PAUSE, VK_CLEAR, VK_SLEEP,
	VK_BROWSER_BACK, VK_BROWSER_FORWARD, VK_BROWSER_REFRESH, VK_BROWSER_STOP, VK_BROWSER_SEARCH,
	VK_BROWSER_FAVORITES, VK_BROWSER_HOME, VK_LAUNCH_MAIL, VK_LAUNCH_MEDIA_SELECT, VK_LAUNCH_APP1, VK_LAUNCH_APP2
	//the signs of the number pad close a word like the ones beside the letters
	, VK_MULTIPLY, VK_ADD, VK_SEPARATOR, VK_SUBTRACT, VK_DECIMAL, VK_DIVIDE
#endif
};

//the keys that close a word for quick start/end consonant
static vector<Uint8> _quickConsonantBreakCode = {
    KEY_RETURN, KEY_COMMA, KEY_DOT, KEY_SLASH, KEY_SEMICOLON, KEY_QUOTE, KEY_BACK_SLASH, KEY_MINUS, KEY_EQUALS
};

static Uint16 ProcessingChar[][11] = {
    {KEY_S, KEY_F, KEY_R, KEY_X, KEY_J, KEY_A, KEY_O, KEY_E, KEY_W, KEY_D, KEY_Z}, //Telex
    {KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0}, //VNI
    {KEY_S, KEY_F, KEY_R, KEY_X, KEY_J, KEY_A, KEY_O, KEY_E, KEY_W, KEY_D, KEY_Z}, //Simple Telex 1
    {KEY_S, KEY_F, KEY_R, KEY_X, KEY_J, KEY_A, KEY_O, KEY_E, KEY_W, KEY_D, KEY_Z} //Simple Telex 2
};

#define IS_KEY_Z(key) (ProcessingChar[vKeyActiveConfig().inputType][10] == key)
#define IS_KEY_D(key) (ProcessingChar[vKeyActiveConfig().inputType][9] == key)
#define IS_KEY_W(key) ((vKeyActiveConfig().inputType != vVNI) ? ProcessingChar[vKeyActiveConfig().inputType][8] == key : \
                                    (vKeyActiveConfig().inputType == vVNI ? (ProcessingChar[vKeyActiveConfig().inputType][8] == key || ProcessingChar[vKeyActiveConfig().inputType][7] == key) : false))
#define IS_KEY_DOUBLE(key) ((vKeyActiveConfig().inputType != vVNI) ? (ProcessingChar[vKeyActiveConfig().inputType][5] == key || ProcessingChar[vKeyActiveConfig().inputType][6] == key || ProcessingChar[vKeyActiveConfig().inputType][7] == key) :\
                                        (vKeyActiveConfig().inputType == vVNI ? ProcessingChar[vKeyActiveConfig().inputType][6] == key : false))
#define IS_KEY_S(key) (ProcessingChar[vKeyActiveConfig().inputType][0] == key)
#define IS_KEY_F(key) (ProcessingChar[vKeyActiveConfig().inputType][1] == key)
#define IS_KEY_R(key) (ProcessingChar[vKeyActiveConfig().inputType][2] == key)
#define IS_KEY_X(key) (ProcessingChar[vKeyActiveConfig().inputType][3] == key)
#define IS_KEY_J(key) (ProcessingChar[vKeyActiveConfig().inputType][4] == key)

#define IS_MARK_KEY(keyCode) (((vKeyActiveConfig().inputType != vVNI) && (keyCode == KEY_S || keyCode == KEY_F || keyCode == KEY_R || keyCode == KEY_J || keyCode == KEY_X)) || \
                                        (vKeyActiveConfig().inputType == vVNI && (keyCode == KEY_1 || keyCode == KEY_2 || keyCode == KEY_3 || keyCode == KEY_5 || keyCode == KEY_4)))
#define IS_BRACKET_KEY(key) (key == KEY_LEFT_BRACKET || key == KEY_RIGHT_BRACKET)

#define VSI vowelStartIndex
#define VEI vowelEndIndex
#define VWSM vowelWillSetMark
#define hBPC HookState.backspaceCount
#define hNCC HookState.newCharCount
#define hCode HookState.code
#define hExt HookState.extCode
#define hData HookState.charData
#define GET getCharacterCode
#define hMacroKey HookState.macroKey
#define hMacroData HookState.macroData

//Data to sendback to main program
vKeyHookState HookState;

//private data
/**
 * data structure of each element in TypingWord (Uint64)
 * first 2 byte is character code or key code.
 * bit 16: has caps or not
 * bit 17: has tone ^ or not
 * bit 18: has tone w or not
 * bit 19 - > 23: has mark or not (Sắc, huyền, hỏi, ngã, nặng)
 * bit 24: is standalone key? (w, [, ])
 * bit 25: is character code or keyboard code; 1: character code; 0: keycode
 */
static Uint32 TypingWord[MAX_BUFF];
static Byte _index = 0;
static vector<Uint32> _longWordHelper; //save the word when _index >= MAX_BUFF
struct TypingState {
    vector<Uint32> typingWord;
    vector<Uint32> keyStates;
    vector<Uint32> rawKeys;
};
static list<TypingState> _typingStates; //Aug 28th, 2019: typing helper, save long state of Typing word, can go back and modify the word

/**
 * Use for restore key if invalid word
 */
static Uint32 KeyStates[MAX_BUFF];
static Byte _stateIndex = 0;
static vector<Uint32> _rawKeys; //every key of the word, also a doubled mark key that undid the mark ("diff")

static bool tempDisableKey = false;
static bool _englishRestoreLatch = false; //tone key followed by a letter (freeMark off): the word stays raw
static bool _englishUndoPending = false; //doubled tone key undid the mark; a vowel next means English ("message")
static bool _toneMidWord = false; //tone key followed by a letter (freeMark off): decided at the word break
static bool _toneKeptByDelete = false; //Backspace took letters of a word whose tone stayed: typing them again may bring the tone key again
static bool _toneJustKept = false; //the last key was a tone the word had already: once more is the doubled key
//the keys isToneTypedAgain took without showing them, with their place in _rawKeys:
//they come back when the word turns out to be English ("disaster", "surprise")
static vector<std::pair<size_t, Uint32>> _keptToneKeys;
static bool _wordReopened = false; //Backspace went over the space or punctuation after a word: its last tone key is old news
static bool _toneTakenOff = false; //in such a word the tone key again took the tone off: the word stays as shown at its break
static bool _toneWasLast = false; //that tone key came after the letters now gone ("chám", Backspace, "m"): no English mid-word key ("chasm")
static bool _apostropheBreak = false; //the key ending the word is an apostrophe: "won't", "week's"
//Vietnamese mode: the word before, for the mid-word tone key. Kept as
//plain data and read only when needed, so typing allocates nothing more
static struct LastWord {
    bool known = false;     //a word was typed before, in this field
    int language = 0;       //-1 Vietnamese (marked), 1 English (keys came back), 0 read keys
    bool allCaps = false;   //typed in capitals, two letters or more
    char keys[MAX_BUFF + 1] = {};
} _lastWord;
static int capsElem;
static int key;
static int markElem;
static bool isCorect = false;
static bool isChanged = false;
static Byte vowelCount = 0;
static Byte vowelStartIndex = 0;
static Byte vowelEndIndex = 0;
static Byte vowelWillSetMark = 0;
static int i, ii, iii;
static int j;
static int k, kk;
static int l;
static bool isRestoredW;
static Uint16 keyForAEO;
static bool isCheckedGrammar;
static bool _isCaps = false;
static int _spaceCount = 0; //add: July 30th, 2019
static bool _hasHandledMacro = false; //for macro flag August 9th, 2019
static Byte _upperCaseStatus = 0; //for Write upper case for the first letter; 2: will upper case
static bool _isCharKeyCode;
static vector<Uint32> _specialChar;
static bool _hasHandleQuickConsonant;

//mixed English and Vietnamese: the decider owns the mixed-mode state
//(the language context, the last word, the phrase memory); this file
//gathers its inputs at the end of a word and executes its decision
static MixedModeDecider _mixedDecider;

//function prototype
void findAndCalculateVowel(const bool& forGrammar=false);
void insertMark(const Uint32& markMask, const bool& canModifyFlag=true);

#ifndef _WIN32
#include <locale>
#include <codecvt>
#endif
wstring utf8ToWideString(const string& str) {
    if (str.empty())
        return wstring();
#ifdef _WIN32
    int len = (int)strlen(str.c_str());
    if (len <= 0)
        return wstring();
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), len, NULL, 0);
    if (sizeNeeded <= 0)
        return wstring();
    wstring result(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), len, &result[0], sizeNeeded);
    return result;
#else
    static std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    try {
        return converter.from_bytes(str.c_str());
    } catch (...) {
        return wstring();
    }
#endif
}

string wideStringToUtf8(const wstring& str) {
    if (str.empty())
        return string();
#ifdef _WIN32
    int len = (int)wcslen(str.c_str());
    if (len <= 0)
        return string();
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str.c_str(), len, NULL, 0, NULL, NULL);
    if (sizeNeeded <= 0)
        return string();
    string result(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, str.c_str(), len, &result[0], sizeNeeded, NULL, NULL);
    return result;
#else
    static std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    try {
        return converter.to_bytes(str.c_str());
    } catch (...) {
        return string();
    }
#endif
}

void* vKeyInit() {
    _index = 0;
    _stateIndex = 0;
    _typingStates.clear();
    _longWordHelper.clear();
    return &HookState;
}

bool isWordBreak(const vKeyEvent& event, const vKeyEventState& /*state*/, const Uint16& data) {
    if (event == vKeyEvent::Mouse)
        return true;
    for (i = 0; i < _breakCode.size(); i++) {
        if (_breakCode[i] == data) {
            return true;
        }
    }
    return false;
}

bool isQuickConsonantBreakCode(const int& data) {
    for (i = 0; i < _quickConsonantBreakCode.size(); i++) {
        if (_quickConsonantBreakCode[i] == data) {
            return true;
        }
    }
    return false;
}

void checkSpelling(const bool& forceCheckVowel);

//A macro name is the word right before a boundary. Every character that is not
//part of a word is a boundary: Enter and each printable punctuation key - the
//character keys except a digit typed without Shift ("(" is Shift+9, so it is
//one). The same test splits the macro key: what comes after the last boundary
//in it is the word that was just typed.
static bool isMacroBoundaryKey(const Uint32& key) {
    if (key & CHAR_CODE_MASK) //a Vietnamese letter
        return false;
    Uint16 code = (Uint16)(key & CHAR_MASK);
    if (code == KEY_RETURN)
        return true;
    if (std::find(_charKeyCode.begin(), _charKeyCode.end(), code) == _charKeyCode.end())
        return false;
    return !(IS_NUMBER_KEY(code) && !(key & CAPS_MASK));
}

//An apostrophe flanked by word keys on both sides is word-internal, not a
//boundary: in "it's" the tail after the apostrophe is part of the same word,
//so it never becomes a macro key of its own. The double quote (the same key
//with Shift) is always a boundary. An apostrophe at a word edge - nothing
//before it, or a boundary before it - stays a boundary exactly as #202
//shipped, so "ko'" and "'ko'" still expand at the apostrophe.
static bool isInternalApostrophe(size_t index) {
    Uint32 typed = hMacroKey[index];
    if ((typed & CHAR_MASK) != KEY_QUOTE || (typed & CAPS_MASK))
        return false;
    return index > 0 && index + 1 < hMacroKey.size() &&
           !isMacroBoundaryKey(hMacroKey[index - 1]) &&
           !isMacroBoundaryKey(hMacroKey[index + 1]);
}

//Telex turns an opening bracket into ơ or ư, so "{ko" is shown as "Ơko". When that
//is no Vietnamese word and the rest is a macro name, the bracket was meant as one:
//it comes back in front of the expansion
static bool findMacroAfterBracketLetter(vector<Uint32>& key) {
    if (_rawKeys.size() < 2 || !IS_BRACKET_KEY((_rawKeys[0] & CHAR_MASK)))
        return false;
    //a closing bracket is in the raw keys already, not in the macro key yet
    size_t length = _rawKeys.size();
    if (IS_BRACKET_KEY((_rawKeys[length - 1] & CHAR_MASK)))
        length--;
    if (length < 2 || hMacroKey.size() < length)
        return false;
    const size_t start = hMacroKey.size() - length;
    if (!(hMacroKey[start] & (CHAR_CODE_MASK | TONEW_MASK)) ||
        !std::equal(hMacroKey.begin() + start + 1, hMacroKey.end(), _rawKeys.begin() + 1))
        return false;
    const bool savedDisable = tempDisableKey;
    checkSpelling(true);
    const bool invalid = tempDisableKey;
    tempDisableKey = savedDisable;
    if (!invalid)
        return false;
    key.assign(hMacroKey.begin() + start + 1, hMacroKey.end());
    if (!findMacro(key, hMacroData))
        return false;
    hMacroData.insert(hMacroData.begin(), _rawKeys[0]);
    hBPC = (Byte)length;
    return true;
}

//Look the macro up for the keys typed so far: the whole run first, so a name
//with punctuation in it ("dc.") still matches, then without the punctuation it
//opens with ("{k/c"), then the word after the last boundary, so "(ko" finds
//"ko". hBPC is set to the length that gets replaced.
static vector<Uint32> _macroLookupKey; //reused: assign keeps its capacity, so a lookup allocates nothing per word
static bool findMacroAtWordEnd() {
    vector<Uint32>& key = _macroLookupKey; //findMacro rewrites the key it is given, so it gets a copy
    key.assign(hMacroKey.begin(), hMacroKey.end());
    if (findMacro(key, hMacroData)) {
        hBPC = (Byte)hMacroKey.size();
        return true;
    }
    if (findMacroAfterBracketLetter(key))
        return true;
    size_t opened = 0;
    while (opened < hMacroKey.size() && isMacroBoundaryKey(hMacroKey[opened]))
        opened++;
    size_t start = hMacroKey.size();
    while (start > 0 && (!isMacroBoundaryKey(hMacroKey[start - 1]) || isInternalApostrophe(start - 1)))
        start--;
    if (start == 0 || start == hMacroKey.size())
        return false;
    if (opened > 0 && opened < start) {
        key.assign(hMacroKey.begin() + opened, hMacroKey.end());
        if (findMacro(key, hMacroData)) {
            hBPC = (Byte)key.size();
            return true;
        }
    }
    key.assign(hMacroKey.begin() + start, hMacroKey.end());
    if (findMacro(key, hMacroData)) {
        hBPC = (Byte)key.size();
        return true;
    }
    return false;
}

void setKeyData(const Byte& index, const Uint16& keyCode, const bool& isCaps) {
    if (index < 0 || index >= MAX_BUFF)
        return;
    TypingWord[index] = keyCode | (isCaps ? CAPS_MASK : 0);
}

bool _spellingOK = false;
bool _spellingFlag = false;
bool _spellingVowelOK = false;
Byte _spellingEndIndex = 0;

// Bug C2: a Central Highlands name is one whole token of one fixed shape.
// KR, DR, BL, PR, KP and STR stay out of the onset table. The latch stays
// on for every proper prefix; the diacritic is applied on the completing
// key, and only then does the latch clear. Caps are ignored. A mark is
// allowed on the nucleus vowel only.
static const int kBugC2Count = 10;
static const int kBugC2Bloh = 5;
static const int kBugC2Pah = 9;
static const int kBugC2RewriteCount = 9;

struct BugC2Form {
    Uint32 cell[6];
    Byte length;
    Byte nucleus;
};

static const BugC2Form kBugC2Forms[kBugC2Count] = {
    {{KEY_K, KEY_R, KEY_O | TONE_MASK, KEY_N, KEY_G}, 5, 2},             // Krông
    {{KEY_D, KEY_R, KEY_O | TONEW_MASK, KEY_N, KEY_G}, 5, 2},            // Drơng
    {{KEY_D | TONE_MASK, KEY_R, KEY_O | TONEW_MASK, KEY_N, KEY_G}, 5, 2}, // Đrơng
    {{KEY_A, KEY_D, KEY_R, KEY_O | TONEW_MASK, KEY_N, KEY_G}, 6, 3},     // Adrơng
    {{KEY_A, KEY_D | TONE_MASK, KEY_R, KEY_O | TONEW_MASK, KEY_N, KEY_G}, 6, 3}, // Ađrơng
    {{KEY_B, KEY_L, KEY_O | TONEW_MASK, KEY_H}, 4, 2},                    // Blơh
    {{KEY_K, KEY_P, KEY_A | TONEW_MASK}, 3, 2},                          // Kpă
    {{KEY_A, KEY_D, KEY_R, KEY_A | TONE_MASK, KEY_N, KEY_G}, 6, 3},      // Adrâng
    {{KEY_P, KEY_R, KEY_O | TONE_MASK, KEY_N, KEY_G}, 5, 2},             // Prông
    {{KEY_P, KEY_A | TONEW_MASK, KEY_H}, 3, 1},                          // Păh
};

// Raw patterns, Telex (and Simple Telex) then VNI. Păh has no pattern:
// aw is already ă, and admission is the buffer shape alone.
static const Uint16 kBugC2Telex[kBugC2RewriteCount][8] = {
    {KEY_K, KEY_R, KEY_O, KEY_O, KEY_N, KEY_G},
    {KEY_D, KEY_R, KEY_O, KEY_W, KEY_N, KEY_G},
    {KEY_D, KEY_D, KEY_R, KEY_O, KEY_W, KEY_N, KEY_G},
    {KEY_A, KEY_D, KEY_R, KEY_O, KEY_W, KEY_N, KEY_G},
    {KEY_A, KEY_D, KEY_D, KEY_R, KEY_O, KEY_W, KEY_N, KEY_G},
    {KEY_B, KEY_L, KEY_O, KEY_W, KEY_H},
    {KEY_K, KEY_P, KEY_A, KEY_W},
    {KEY_A, KEY_D, KEY_R, KEY_A, KEY_A, KEY_N, KEY_G},
    {KEY_P, KEY_R, KEY_O, KEY_O, KEY_N, KEY_G},
};
static const Uint16 kBugC2Vni[kBugC2RewriteCount][8] = {
    {KEY_K, KEY_R, KEY_O, KEY_6, KEY_N, KEY_G},
    {KEY_D, KEY_R, KEY_O, KEY_7, KEY_N, KEY_G},
    {KEY_D, KEY_9, KEY_R, KEY_O, KEY_7, KEY_N, KEY_G},
    {KEY_A, KEY_D, KEY_R, KEY_O, KEY_7, KEY_N, KEY_G},
    {KEY_A, KEY_D, KEY_9, KEY_R, KEY_O, KEY_7, KEY_N, KEY_G},
    {KEY_B, KEY_L, KEY_O, KEY_7, KEY_H},
    {KEY_K, KEY_P, KEY_A, KEY_8},
    {KEY_A, KEY_D, KEY_R, KEY_A, KEY_6, KEY_N, KEY_G},
    {KEY_P, KEY_R, KEY_O, KEY_6, KEY_N, KEY_G},
};
static const Byte kBugC2PatLen[kBugC2RewriteCount] = {6, 6, 7, 7, 8, 5, 4, 7, 6};

static int bugC2ConvertedShape() {
    for (int f = 0; f < kBugC2Count; f++) {
        if (_index != kBugC2Forms[f].length)
            continue;
        bool ok = true;
        for (int n = 0; n < _index; n++) {
            Uint32 v = TypingWord[n] & ~CAPS_MASK;
            if (n == kBugC2Forms[f].nucleus)
                v &= ~MARK_MASK;
            if (v != kBugC2Forms[f].cell[n])
                ok = false;
        }
        if (ok)
            return f;
    }
    return -1;
}

static void admitBugC2Converted() {
    if (bugC2ConvertedShape() >= 0) {
        _spellingOK = true;
        _spellingVowelOK = true;
    }
}

// The cue is whatever unconverted modifier is still in the buffer.
// Word-initial D9 has already collapsed, so Đrơng's cue is the 7 (or w).
// Ađrơng still has both cues. A missing cue means the buffer is already
// converted and the rewrite must not run again.
static bool bugC2CuePresent(int family, bool vni) {
    bool cue = false;
    bool internalD = false;
    for (int n = 0; n < _index; n++) {
        Uint16 ch = CHR(n);
        if (vni) {
            Uint16 digit = KEY_7;
            if (family == 6)
                digit = KEY_8;
            else if (family == 0 || family == 7 || family == 8)
                digit = KEY_6;
            if (ch == digit)
                cue = true;
            if (ch == KEY_9)
                internalD = true;
        } else if (family == 0 || family == 8) {
            if (n > 0 && ch == KEY_O && CHR(n - 1) == KEY_O && !(TypingWord[n] & (TONE_MASK | TONEW_MASK)))
                cue = true;
        } else if (family == 7) {
            if (n > 0 && ch == KEY_A && CHR(n - 1) == KEY_A && !(TypingWord[n] & (TONE_MASK | TONEW_MASK)))
                cue = true;
        } else if (ch == KEY_W) {
            cue = true;
        }
        if (!vni && n > 0 && ch == KEY_D && CHR(n - 1) == KEY_D)
            internalD = true;
    }
    if (!cue)
        return false;
    if (family == 4 && !internalD)
        return false;
    return true;
}

static void applyBugC2Rewrite() {
    bool vni = vKeyActiveConfig().inputType == vVNI;
    const Uint16 (*patterns)[8] = vni ? kBugC2Vni : kBugC2Telex;
    for (int f = 0; f < kBugC2RewriteCount; f++) {
        if (_stateIndex != kBugC2PatLen[f])
            continue;
        bool match = true;
        for (int n = 0; n < kBugC2PatLen[f]; n++) {
            if ((KeyStates[n] & CHAR_MASK) != patterns[f][n])
                match = false;
        }
        if (!match)
            continue;
        if (!bugC2CuePresent(f, vni))
            return;

        int old = _index;
        vector<Uint32> out;
        for (int n = 0; n < kBugC2PatLen[f]; n++) {
            Uint16 code = patterns[f][n];
            if (code == KEY_W || code == KEY_6 || code == KEY_7 || code == KEY_8)
                continue;
            if (code == KEY_9 || (code == KEY_D && n > 0 && patterns[f][n - 1] == KEY_D)) {
                out.back() |= TONE_MASK;
                continue;
            }
            if ((code == KEY_O || code == KEY_A) && n > 0 && patterns[f][n - 1] == code)
                continue;
            Uint32 v = KeyStates[n];
            if ((f == 0 || f == 8) && code == KEY_O)
                v |= TONE_MASK;
            if (f >= 1 && f <= 5 && code == KEY_O)
                v |= TONEW_MASK;
            if (f == 6 && code == KEY_A)
                v |= TONEW_MASK;
            if (f == 7 && n == 3)
                v |= TONE_MASK;
            out.push_back(v);
        }
        _index = (Byte)out.size();
        for (int n = 0; n < _index; n++)
            TypingWord[n] = out[n];
        hCode = vWillProcess;
        hBPC = (Byte)(old - 1);
        hNCC = _index;
        for (int n = 0; n < _index; n++)
            hData[_index - 1 - n] = GET(TypingWord[n]);
        _spellingOK = true;
        _spellingVowelOK = true;
        tempDisableKey = false;
        return;
    }
}

void checkSpelling(const bool& forceCheckVowel=false) {
    _spellingOK = false;
    _spellingVowelOK = true;
    _spellingEndIndex = _index;
    
    if (_index > 0 && CHR(_index-1) == KEY_RIGHT_BRACKET) {
        _spellingEndIndex = _index-1;
    }
    
    if (_spellingEndIndex > 0) {
        j = 0;
        //Check first consonant
        if (IS_CONSONANT(CHR(0))) {
            for (i = 0; i < _consonantTable.size(); i++) {
                _spellingFlag = false;
                if (_spellingEndIndex < _consonantTable[i].size())
                    _spellingFlag = true;
                for (j = 0; j < _consonantTable[i].size(); j++) {
                    if (_spellingEndIndex > j &&
                        (_consonantTable[i][j] & ~(vKeyActiveConfig().quickStartConsonant ? END_CONSONANT_MASK : 0)) != CHR(j) &&
                        (_consonantTable[i][j] & ~(vKeyActiveConfig().allowConsonantZFWJ ? CONSONANT_ALLOW_MASK : 0)) != CHR(j)) {
                        _spellingFlag = true;
                        break;
                    }
                }
                if (_spellingFlag)
                    continue;
                
                break;
            }
        }
        
        if (j == _spellingEndIndex){ //for "d" case
            _spellingOK = true;
        }
        
        //check next vowel
        k = j;
        VSI = static_cast<Byte>(k);
        //August 23rd, 2019: fix case "que't" (only when 'u' after 'q' is plain 'u', never 'ư'/'ú')
        if (CHR(VSI) == KEY_U && !(TypingWord[VSI] & (TONEW_MASK | TONE_MASK | MARK_MASK)) &&
            k > 0 && k < _spellingEndIndex-1 && CHR(VSI-1) == KEY_Q) {
            k = k + 1;
            j = k;
            VSI = static_cast<Byte>(k);
        } else if (_index >= 2 && CHR(0) == KEY_G && CHR(1) == KEY_I && IS_CONSONANT(CHR(2))) {
            k = j = 1;
            VSI = 1; //Sep 28th: fix gìn
        }
        for (l = 0; l < 3; l++) {
            if (k < _spellingEndIndex && !IS_CONSONANT(CHR(k))) {
                k++;
                VEI = static_cast<Byte>(k);
            }
        }
        if (k > j) { //has vowel,
            _spellingVowelOK = false;
            //check correct combined vowel
            if (k - j > 1 && forceCheckVowel) {
                vector<vector<Uint32>>& vowelSet = _vowelCombine[CHR(j)];
                for (l = 0; l < vowelSet.size(); l++) {
                    _spellingFlag = false;
                    for (ii = 1; ii < vowelSet[l].size(); ii++) {
                        if (j + ii - 1 < _spellingEndIndex && vowelSet[l][ii] != ((CHR(j + ii - 1) | (TypingWord[j + ii - 1] & TONEW_MASK) | (TypingWord[j + ii - 1] & TONE_MASK)))) {
                            _spellingFlag = true;
                            break;
                        }
                    }
                    if (_spellingFlag || (k < _spellingEndIndex && !vowelSet[l][0]) || (j + ii - 1 < _spellingEndIndex && !IS_CONSONANT(CHR(j + ii - 1))))
                        continue;
                    
                    _spellingVowelOK = true;
                    break;
                }
            } else if (!IS_CONSONANT(CHR(j))) {
                _spellingVowelOK = true;
            }
            if (j > 0 && CHR(j - 1) == KEY_Q && (CHR(j) != KEY_U || (TypingWord[j] & (TONEW_MASK | TONE_MASK | MARK_MASK)))) {
                _spellingVowelOK = false;
            }
            
            //continue check last consonant
            for (ii = 0; ii < _endConsonantTable.size(); ii++) {
                _spellingFlag = false;
   
                for (j = 0; j < _endConsonantTable[ii].size(); j++) {
                    if (_spellingEndIndex > k+j &&
                        (_endConsonantTable[ii][j] & ~(vKeyActiveConfig().quickEndConsonant ? END_CONSONANT_MASK : 0)) != CHR(k + j)) {
                        _spellingFlag = true;
                        break;
                    }
                }
                if (_spellingFlag)
                    continue;
                
                if (k + j >= _spellingEndIndex) {
                    _spellingOK = true;
                    break;
                }
            }
            
            //limit: end consonant "ch", "t" can not use with "~", "`", "?"
            if (_spellingOK) {
                if (_index >= 3 && CHR(_index-1) == KEY_H && CHR(_index-2) == KEY_C && !((TypingWord[_index-3] & MARK1_MASK) || (TypingWord[_index-3] & MARK5_MASK) || !(TypingWord[_index-3] & MARK_MASK))) {
                    _spellingOK = false;
                } else if (_index >= 2 && CHR(_index-1) == KEY_T && !((TypingWord[_index-2] & MARK1_MASK) || (TypingWord[_index-2] & MARK5_MASK) || !(TypingWord[_index-2] & MARK_MASK))) {
                    _spellingOK = false;
                }
            }
            // Part C: preserved literal k, two existing call levels.
            if (!_spellingOK && CHR(k) == KEY_K && k + 1 == _spellingEndIndex && k == VSI + 1) {
                const Uint32 unit = TypingWord[VSI];
                const Uint32 tone = unit & MARK_MASK;
                const bool stop = !tone || tone == MARK1_MASK || tone == MARK5_MASK;
                const bool breve = CHR(VSI) == KEY_A && (unit & TONEW_MASK) && !(unit & TONE_MASK);
                const bool plainA = CHR(VSI) == KEY_A && !(unit & (TONE_MASK | TONEW_MASK));
                const bool circumO = CHR(VSI) == KEY_O && (unit & TONE_MASK) && !(unit & TONEW_MASK);
                const bool plainU = CHR(VSI) == KEY_U && !(unit & (TONE_MASK | TONEW_MASK));
                const bool plainE = CHR(VSI) == KEY_E && !(unit & TONE_MASK);
                if ((breve && stop) || (plainA && !tone) || ((circumO || plainU || plainE) && stop && (!forceCheckVowel || tone)))
                    _spellingOK = true;
            }
        }
    } else {
        _spellingOK = true;
    }
    admitBugC2Converted();
    tempDisableKey = !(_spellingOK && _spellingVowelOK);
    
    //cout<<"spelling vowel: "<<(_spellingVowelOK ? "OK": "Err")<<endl;
    //cout<<"spelling: "<<(_spellingOK ? "OK": "Err")<<endl<<endl;
}

void checkGrammar(const int& deltaBackSpace) {
    if (_index <= 1 || _index >= MAX_BUFF)
        return;
    
    findAndCalculateVowel(true);
    if (vowelCount == 0)
        return;
    
    isCheckedGrammar = false;
    
    l = VSI;
    
    //if N key for case: "thuơn", "ưoi", "ưom", "ưoc"
    if (_index >= 3) {
        for (i = _index-1; i >= 0; i--) {
            if (CHR(i) == KEY_N || CHR(i) == KEY_C || CHR(i) == KEY_I ||
                CHR(i) == KEY_M || CHR(i) == KEY_P || CHR(i) == KEY_T) {
                if (i - 2 >= 0 && CHR(i - 1) == KEY_O && CHR(i - 2) == KEY_U) {
                    if ((TypingWord[i-1] & TONEW_MASK) ^ (TypingWord[i-2] & TONEW_MASK)) {
                        TypingWord[i - 2] |= TONEW_MASK;
                        TypingWord[i - 1] |= TONEW_MASK;
                        isCheckedGrammar = true;
                        break;
                    }
                }
            }
        }
    }
    
    //check mark
    if (_index >= 2) {
        for (i = l; i <= VEI; i++) {
            if (TypingWord[i] & MARK_MASK) {
                Uint32 mark = TypingWord[i] & MARK_MASK;
                TypingWord[i] &= ~MARK_MASK;
                insertMark(mark, false);
                if (i != vowelWillSetMark)
                    isCheckedGrammar = true;
                break;
            }
        }
    }
    
    //re-arrange data to sendback
    if (isCheckedGrammar) {
        if (hCode ==vDoNothing)
            hCode = vWillProcess;
        hBPC = 0;
        
        for (i = _index - 1; i >= l; i--) {
            hBPC++;
            hData[_index - 1 - i] = GET(TypingWord[i]);
        }
        hNCC = hBPC;
        hBPC = static_cast<Byte>(hBPC + deltaBackSpace);
        hExt = 4;
    }
}

void insertKey(const Uint16& keyCode, const bool& isCaps, const bool& isCheckSpelling=true) {
    if (_index >= MAX_BUFF) {
        _longWordHelper.push_back(TypingWord[0]); //save long word
        //left shift
        for (iii = 0; iii < MAX_BUFF - 1; iii++) {
            TypingWord[iii] = TypingWord[iii + 1];
        }
        setKeyData(_index-1, keyCode, isCaps);
    } else {
        setKeyData(_index++, keyCode, isCaps);
    }
    
    if (vKeyActiveConfig().checkSpelling && isCheckSpelling)
        checkSpelling();
    
    //allow d after consonant
    if (keyCode == KEY_D && _index - 2 >= 0 && IS_CONSONANT(CHR(_index - 2)))
        tempDisableKey = false;
    applyBugC2Rewrite();
}

void insertState(const Uint16& keyCode, const bool& isCaps) {
    if (_stateIndex >= MAX_BUFF) {
        //left shift
        for (iii = 0; iii < MAX_BUFF - 1; iii++) {
            KeyStates[iii] = KeyStates[iii + 1];
        }
        KeyStates[_stateIndex-1] = keyCode | (isCaps ? CAPS_MASK : 0);
    } else {
        KeyStates[_stateIndex++] = keyCode | (isCaps ? CAPS_MASK : 0);
    }
}

//Vietnamese mode keeps the last word for the mid-word tone key ("there"
//after English, "thể" after Vietnamese)
static void noteLastWord() {
    _lastWord.known = false;
    _lastWord.language = 0;
    _lastWord.allCaps = _index > 1;
    _lastWord.keys[0] = 0;
    if (_index == 0 || _index > MAX_BUFF)
        return;
    _lastWord.known = true;
    for (int n = 0; n < _index; n++)
        if (!(TypingWord[n] & CAPS_MASK))
            _lastWord.allCaps = false;
    for (int n = 0; n < _index; n++) {
        if (TypingWord[n] & (MARK_MASK | TONE_MASK | TONEW_MASK)) {
            _lastWord.language = -1;
            return;
        }
        Uint16 c = keyCodeToCharacter(CHR(n));
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        if (c < 'a' || c > 'z') {
            _lastWord.known = false;
            return;
        }
        _lastWord.keys[n] = (char)c;
    }
    _lastWord.keys[_index] = 0;
    if (_englishRestoreLatch || _rawKeys.size() != (size_t)_index)
        _lastWord.language = 1; //keys came back as typed
}

static int lastWordLanguage() {
    if (!_lastWord.known)
        return 0;
    if (_lastWord.language != 0)
        return _lastWord.language;
    int english = 0, vietnamese = 0;
    if (findMixedWord(_lastWord.keys, english, vietnamese) && english != vietnamese)
        return english > vietnamese ? 1 : -1;
    return 0;
}

void saveWord() {
    if (hCode != vReplaceMaro)
        noteLastWord();
    _englishRestoreLatch = false;
    _englishUndoPending = false;
    _toneMidWord = false;
    _toneKeptByDelete = _toneWasLast = false;
    _toneJustKept = _wordReopened = _toneTakenOff = false;
    _keptToneKeys.clear();
    //save word history
    if (hCode != vReplaceMaro) {
        if (_index > 0) {
            if (_longWordHelper.size() > 0) { //save long word first
                TypingState longState;
                for (i = 0; i < _longWordHelper.size(); i++) {
                    if (i != 0 && i % MAX_BUFF == 0) { //save if overflow
                        _typingStates.push_back(longState);
                        longState.typingWord.clear();
                    }
                    longState.typingWord.push_back(_longWordHelper[i]);
                }
                _typingStates.push_back(longState);
                _longWordHelper.clear();
            }
            
            //save current word
            TypingState state;
            for (i = 0; i < _index; i++) {
                state.typingWord.push_back(TypingWord[i]);
            }
            for (i = 0; i < _stateIndex; i++) {
                state.keyStates.push_back(KeyStates[i]);
            }
            state.rawKeys = _rawKeys;
            _typingStates.push_back(state);
        }
    } else { //save macro words
        TypingState macroState;
        for (i = 0; i < hMacroData.size(); i++) {
            if (i != 0 && i % MAX_BUFF == 0) { //break if overflow
                _typingStates.push_back(macroState);
                macroState.typingWord.clear();
            }
            macroState.typingWord.push_back(hMacroData[i]);
        }
        _typingStates.push_back(macroState);
    }
}

void saveWord(const Uint32& keyCode, const int& count) {
    TypingState state;
    for (i = 0; i < count; i++) {
        state.typingWord.push_back(keyCode);
    }
    _typingStates.push_back(state);
}

void saveSpecialChar() {
    TypingState state;
    for (i = 0; i < _specialChar.size(); i++) {
        state.typingWord.push_back(_specialChar[i]);
    }
    _typingStates.push_back(state);
    _specialChar.clear();
}

void restoreLastTypingState() {
    if (_typingStates.size() > 0) {
        TypingState state = _typingStates.back();
        _typingStates.pop_back();
        if (state.typingWord.size() > 0){
            if (state.typingWord[0] == KEY_SPACE) {
                _spaceCount = (int)state.typingWord.size();
                _index = 0;
                _stateIndex = 0;
                _rawKeys.clear();
            } else if (std::find(_charKeyCode.begin(), _charKeyCode.end(), (Uint16)state.typingWord[0]) != _charKeyCode.end()) {
                _index = 0;
                _stateIndex = 0;
                _rawKeys.clear();
                _specialChar = state.typingWord;
                checkSpelling();
            } else {
                for (i = 0; i < state.typingWord.size(); i++) {
                    TypingWord[i] = state.typingWord[i];
                }
                _index = (Byte)state.typingWord.size();
                for (i = 0; i < state.keyStates.size(); i++) {
                    KeyStates[i] = state.keyStates[i];
                }
                _stateIndex = (Byte)state.keyStates.size();
                _rawKeys = state.rawKeys;
                _wordReopened = true;
                _toneTakenOff = false;
                if (vKeyActiveConfig().checkSpelling)
                    checkSpelling();
            }
        }
    }
}

//the tone a key gives, 0 for any other key
static Uint32 toneMaskOf(const Uint32& rawKey) {
    const Uint16 pressed = (Uint16)(rawKey & CHAR_MASK);
    if (!IS_MARK_KEY(pressed))
        return 0;
    if (IS_KEY_S(pressed)) return MARK1_MASK;
    if (IS_KEY_F(pressed)) return MARK2_MASK;
    if (IS_KEY_R(pressed)) return MARK3_MASK;
    if (IS_KEY_X(pressed)) return MARK4_MASK;
    return MARK5_MASK;
}

//Backspace takes a letter off the screen, but a letter can stand for several keys ("ế" is e, e, s) and the
//key taken off the end of the history can belong to a letter that stays. Without this the keys of deleted
//letters came back when the word was restored as typed: "row", Backspace, "order" gave "roorder".
//Called with the last letter still in the word (_index not lowered yet): keeps the keys of the letters
//before it, with the marks they still carry
static void dropKeysOfLastLetter() {
    const int left = _index - 1;
    bool marked = false, tone = false, shaped = false;
    for (int n = 0; n < left; n++) {
        if (TypingWord[n] & (TONE_MASK | TONEW_MASK))
            shaped = true;
        if (TypingWord[n] & MARK_MASK)
            tone = true;
    }
    marked = tone || shaped;
    _englishUndoPending = false;
    if (!marked) {
        //plain letters: the word goes on as if just these had been typed
        bool literal = false; //letters that only stand here because marks were undone or turned off
        for (int n = 0; n < left; n++) {
            const Uint16 c = CHR(n);
            if (n > 0 && (IS_MARK_KEY(c) || c == KEY_W || c == CHR(n - 1)))
                literal = true;
            KeyStates[n] = TypingWord[n] & (CHAR_MASK | CAPS_MASK);
        }
        _rawKeys.assign(KeyStates, KeyStates + left);
        _stateIndex = (Byte)left;
        _toneMidWord = false;
        _toneKeptByDelete = _toneWasLast = false;
        if (!literal) {
            _englishRestoreLatch = false;
            tempDisableKey = false;
        }
        return;
    }

    //walk the keys along the letters: a key is the next letter, or a mark on the letters before it
    size_t kept = 0;
    int letter = 0;
    bool toneInside = false, toneSeen = false;
    for (size_t n = 0; n < _rawKeys.size(); n++) {
        const Uint32 raw = _rawKeys[n];
        const Uint16 pressed = (Uint16)(raw & CHAR_MASK);
        const bool isLetter = letter < _index && (CHR(letter) == pressed ||
            ((TypingWord[letter] & STANDALONE_MASK) && (pressed == KEY_W || IS_BRACKET_KEY(pressed))));
        bool keep;
        if (isLetter) {
            keep = letter++ < left;
            toneInside = toneInside || (keep && toneSeen);
        } else if (IS_MARK_KEY(pressed) || IS_KEY_Z(pressed)) {
            keep = tone;
            toneSeen = toneSeen || tone;
            _toneWasLast = tone && (_toneWasLast || letter > left);
        } else {
            //a mark on a letter: it stays while a letter that carries it does
            keep = false;
            for (int m = 0; m < left && m < letter; m++) {
                const Uint16 c = CHR(m);
                if (IS_KEY_D(pressed))
                    keep = keep || (c == KEY_D && (TypingWord[m] & TONE_MASK));
                else if (IS_KEY_W(pressed))
                    keep = keep || (TypingWord[m] & TONEW_MASK) || (c != KEY_D && (TypingWord[m] & TONE_MASK)); //auw is âu
                else
                    keep = keep || (c != KEY_D && (TypingWord[m] & TONE_MASK) && (c == pressed || pressed == KEY_6));
            }
        }
        if (keep)
            _rawKeys[kept++] = raw;
    }
    _rawKeys.resize(kept);
    _stateIndex = 0;
    for (size_t n = 0; n < kept && n < MAX_BUFF; n++)
        KeyStates[_stateIndex++] = _rawKeys[n];
    _toneMidWord = _toneMidWord && tone && !shaped && toneInside;
    _toneKeptByDelete = tone;
    _toneJustKept = false;
    _toneWasLast = _toneWasLast && tone;
}

//The tone key once more with letters in between ("tieesngs"): the tone is there already, that key is not
//the doubled key that undoes it. So too after Backspace took letters of a word that kept its tone ("toàn",
//twice Backspace: "tò") and people type the rest again with its tone key ("anf"), where it holds for one
//key. Not when the keys spell an English word ("tests", "resets")
static void putKeptToneKeysBack() {
    for (size_t n = 0; n < _keptToneKeys.size(); n++) {
        const size_t at = _keptToneKeys[n].first + n; //the ones before it are back already
        if (at > _rawKeys.size() || _rawKeys.size() >= MAX_BUFF)
            break;
        _rawKeys.insert(_rawKeys.begin() + at, _keptToneKeys[n].second);
    }
    _keptToneKeys.clear();
}

static bool isToneTypedAgain(const Uint16& data) {
    const bool doubled = _toneJustKept;
    _toneJustKept = false;
    const bool apart = !doubled && _rawKeys.size() >= 2 && IS_MARK_KEY(data) &&
        (_rawKeys[_rawKeys.size() - 2] & CHAR_MASK) != data;
    if ((!_toneKeptByDelete && !apart) || !IS_MARK_KEY(data) || tempDisableKey || _englishRestoreLatch || _index == 0)
        return false;
    bool same = false;
    for (int n = 0; n < _index; n++)
        same = same || (TypingWord[n] & MARK_MASK) == toneMaskOf(data);
    const bool keptByDelete = _toneKeptByDelete;
    _toneKeptByDelete = false;
    if (!same || vKeyActiveConfig().inputType == vVNI) //VNI keeps the tone by itself (insertMark)
        return false;
    string keys;
    for (Uint32 raw : _rawKeys) { //data is its last key
        Uint16 c = keyCodeToCharacter(raw & CHAR_MASK);
        keys += (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    }
    int english = 0, vietnamese = 0;
    if (findMixedWord(keys, english, vietnamese) && english > vietnamese)
        return false;
    if (keptByDelete)
        return true;
    //"roasts", "dests": a plural the list lacks. No Vietnamese word needs its tone key twice there
    keys.pop_back();
    if (findMixedWord(keys, english, vietnamese) && english > vietnamese)
        return false;
    //"surp" with hỏi: a word that ends in c, k, p or t takes only sắc and nặng
    const Uint16 last = CHR(_index - 1);
    if ((last == KEY_C || last == KEY_K || last == KEY_P || last == KEY_T) && !IS_KEY_S(data) && !IS_KEY_J(data))
        return false;
    bool shaped = false;
    for (int n = 0; n < _index; n++)
        shaped = shaped || (TypingWord[n] & (TONE_MASK | TONEW_MASK));
    return shaped || !(IS_KEY_S(data) && (CHR(_index - 1) == KEY_T || CHR(_index - 1) == KEY_P));
}

void startNewSession() {
    _index = 0;
    hBPC = 0;
    hNCC = 0;
    tempDisableKey = false;
    _englishRestoreLatch = false;
    _englishUndoPending = false;
    _toneMidWord = false;
    _toneKeptByDelete = _toneWasLast = false;
    _toneJustKept = _wordReopened = _toneTakenOff = false;
    _keptToneKeys.clear();
    _stateIndex = 0;
    _rawKeys.clear();
    _hasHandledMacro = false;
    _hasHandleQuickConsonant = false;
    _longWordHelper.clear();
}

void checkCorrectVowel(vector<vector<Uint16>>& charset, int& vowelIndex, int& wordIndex, const Uint16& markKey) {
    //ignore "qu" case
    if (_index >= 2 && CHR(_index-1) == KEY_U && CHR(_index-2) == KEY_Q) {
        isCorect = false;
        return;
    }
    wordIndex = _index - 1;
    for (j = (int)charset[vowelIndex].size() - 1; j >= 0; j--) {
        if ((charset[vowelIndex][j] & ~(vKeyActiveConfig().quickEndConsonant ? END_CONSONANT_MASK : 0)) != CHR(wordIndex)) {
            isCorect = false;
            return;
        }
        wordIndex--;
        if (wordIndex < 0)
            break;
    }
    
    //limit mark for end consonant: "C", "T"
    if (isCorect && charset[vowelIndex].size() > 1 && (IS_KEY_F(markKey) || IS_KEY_X(markKey) || IS_KEY_R(markKey))) {
        if (charset[vowelIndex][1] == KEY_C || charset[vowelIndex][1] == KEY_T || charset[vowelIndex][1] == KEY_K) {
            isCorect = false;
        } else if (charset[vowelIndex].size() > 2 && (charset[vowelIndex][2] == KEY_T)) {
            isCorect = false;
        }
    }
    
    if (isCorect && charset[vowelIndex].size() == 2 && charset[vowelIndex][1] == KEY_K && IS_MARK_KEY(markKey) && CHR(wordIndex+1) == KEY_A && !(TypingWord[wordIndex+1] & TONEW_MASK))
        isCorect = false;

    if (isCorect && wordIndex >= 0) {
        if (CHR(wordIndex) == CHR(wordIndex+1)) {
            isCorect = false;
        }
    }
}

Uint32 getCharacterCode(const Uint32& data, const int& codeTable) {
    capsElem = (data & CAPS_MASK) ? 0 : 1;
    key = data & CHAR_MASK;
    if (data & MARK_MASK) { //has mark
        markElem = -2;
        switch (data & MARK_MASK) {
            case MARK1_MASK:
                markElem = 0;
                break;
            case MARK2_MASK:
                markElem = 2;
                break;
            case MARK3_MASK:
                markElem = 4;
                break;
            case MARK4_MASK:
                markElem = 6;
                break;
            case MARK5_MASK:
                markElem = 8;
                break;
        }
        markElem += capsElem;
        
        switch (key) {
            case KEY_A:
            case KEY_O:
            case KEY_U:
            case KEY_E:
                if ((data & TONE_MASK) == 0 && (data & TONEW_MASK) == 0)
                    markElem += 4;
                break;
        }
        
        if (data & TONE_MASK) {
            key |= TONE_MASK;
        } else if (data & TONEW_MASK) {
            key |= TONEW_MASK;
        }
        if (_codeTable[codeTable].find(key) == _codeTable[codeTable].end())
            return data; //not found
        
        return _codeTable[codeTable][key][markElem] | CHAR_CODE_MASK;
    } else { //doesn't has mark
        if (_codeTable[codeTable].find(key) == _codeTable[codeTable].end())
            return data; //not found
        
        if (data & TONE_MASK) {
            return _codeTable[codeTable][key][capsElem] | CHAR_CODE_MASK;
        } else if (data & TONEW_MASK) {
            return _codeTable[codeTable][key][capsElem + 2] | CHAR_CODE_MASK;
        } else {
            return data; //not found
        }
    }
    
    return 0;
}

Uint32 getCharacterCode(const Uint32& data) {
    return getCharacterCode(data, vKeyActiveConfig().codeTable);
}

void findAndCalculateVowel(const bool& forGrammar) {
    vowelCount = 0;
    VSI = VEI = 0;
    for (iii = _index - 1; iii >= 0; iii--) {
        if (IS_CONSONANT(CHR(iii))) {
            if (vowelCount > 0)
                break;
        } else {  //is vowel
            if (vowelCount == 0)
                VEI = static_cast<Byte>(iii);
            if (!forGrammar) {
                if ((iii-1 >= 0 && (CHR(iii) == KEY_I && CHR(iii-1) == KEY_G)) ||
                    (iii-1 >= 0 && (CHR(iii) == KEY_U && CHR(iii-1) == KEY_Q))) {
                    break;
                }
            }
            VSI = static_cast<Byte>(iii);
            vowelCount++;
        }
    }
    //August 26th, 2019: don't count "u" at "q u" as a vowel
    if (VSI - 1 >= 0 && CHR(VSI) == KEY_U && CHR(VSI-1) == KEY_Q) {
        VSI++;
        vowelCount--;
    }
}

void removeMark() {
    findAndCalculateVowel(true);
    isChanged = false;
    if (_index > 0) {
        for (i = VSI; i <= VEI; i++) {
            if (TypingWord[i] & MARK_MASK) {
                TypingWord[i] &= ~MARK_MASK;
                isChanged = true;
            }
        }
    }
    if (isChanged) {
        hCode = vWillProcess;
        hBPC = 0;
        
        for (i = _index - 1; i >= VSI; i--) {
            hBPC++;
            hData[_index - 1 - i] = GET(TypingWord[i]);
        }
        hNCC = hBPC;
    } else {
        hCode = vDoNothing;
    }
}

bool canHasEndConsonant() {
    vector<vector<Uint32>>& vo = _vowelCombine[CHR(VSI)];
    for (ii = 0; ii < vo.size(); ii++) {
        kk = VSI;
        for (iii = 1; iii < vo[ii].size(); iii++) {
            if (kk > VEI || ((CHR(kk) | (TypingWord[kk] & TONE_MASK) | (TypingWord[kk] & TONEW_MASK)) != vo[ii][iii])) {
                break;
            }
            kk++;
        }
        if (iii >= vo[ii].size()) {
            return vo[ii][0] == 1;
        }
    }
    return false;
}

void handleModernMark() {
    //default
    VWSM = VEI;
    hBPC = (_index - VEI);
    
    //rule 2
    if (vowelCount == 3 && ((CHR(VSI) == KEY_O && CHR(VSI+1) == KEY_A && CHR(VSI+2) == KEY_I) ||
                            (CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_Y && CHR(VSI+2) == KEY_U) ||
                            (CHR(VSI) == KEY_O && CHR(VSI+1) == KEY_E && CHR(VSI+2) == KEY_O) ||
                            (CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_Y && CHR(VSI+2) == KEY_A))) {
        VWSM = VSI + 1;
        hBPC = _index - VWSM;
    } else if ((CHR(VSI) == KEY_O && CHR(VSI+1) == KEY_I) ||
               (CHR(VSI) == KEY_A && CHR(VSI+1) == KEY_I) ||
               (CHR(VSI)== KEY_U && CHR(VSI+1) == KEY_I) ) {
        
        VWSM = VSI;
        hBPC = _index - VWSM;
    } else if (CHR(VEI-1) == KEY_A && CHR(VEI) == KEY_Y) {
        VWSM = VEI - 1;
        hBPC = (_index - VEI) + 1;
    } else if (CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_O) {
        VWSM = VSI + 1;
        hBPC = _index - VWSM;
    } else if (CHR(VSI+1) == KEY_O || CHR(VSI+1) == KEY_U) {
        VWSM = VEI - 1;
        hBPC = (_index - VEI) + 1;
    } else if (CHR(VSI) == KEY_O || CHR(VSI) == KEY_U) {
        VWSM = VEI;
        hBPC = (_index - VEI);
    }
    
    //rule 3.1
    if ((CHR(VSI) == KEY_I && (TypingWord[VSI+1] & (KEY_E | TONE_MASK))) ||
        (CHR(VSI) == KEY_Y && (TypingWord[VSI+1] & (KEY_E | TONE_MASK))) ||
        (CHR(VSI) == KEY_U && (TypingWord[VSI+1] == (KEY_O | TONE_MASK))) ||
        ((TypingWord[VSI] == (KEY_U | TONEW_MASK)) && (TypingWord[VSI+1] == (KEY_O | TONEW_MASK)))){
        
        if (VSI+2 < _index) {
            if (CHR(VSI+2) == KEY_P || CHR(VSI+2) == KEY_T ||
                CHR(VSI+2) == KEY_M || CHR(VSI+2) == KEY_N ||
                CHR(VSI+2) == KEY_O || CHR(VSI+2) == KEY_U ||
                CHR(VSI+2) == KEY_I || CHR(VSI+2) == KEY_C ||
                (VSI+3 < _index && CHR(VSI+2) == KEY_C && CHR(VSI+2) == KEY_H) ||
                (VSI+3 < _index && CHR(VSI+2) == KEY_N && CHR(VSI+2) == KEY_H) ||
                (VSI+3 < _index && CHR(VSI+2) == KEY_N && CHR(VSI+2) == KEY_G)) {
                
                VWSM = VSI + 1;
                hBPC = _index - VWSM;
            } else {
                VWSM = VSI;
                hBPC = _index - VWSM;
            }
        } else {
            VWSM = VSI;
            hBPC = _index - VWSM;
        }
    }
    //rule 3.2
    // The former I/A, Y/A and U/A tests compared the same cell to two
    // distinct keys. They were always false; keep only the reachable arm.
    else if (CHR(VSI) == KEY_U && TypingWord[VSI+1] == (KEY_U | TONEW_MASK)) {
        
        VWSM = VSI;
        hBPC = _index - VWSM;
    }
    
    //rule 4
    if (vowelCount == 2) {
        if (((CHR(VSI) == KEY_I) && (CHR(VSI+1) == KEY_A)) ||
            ((CHR(VSI) == KEY_I) && (CHR(VSI+1) == KEY_U)) ||
            ((CHR(VSI) == KEY_I) && (CHR(VSI+1) == KEY_O))) {
            
            if (VSI == 0 || (CHR(VSI-1) != KEY_G)) { //dont have G
                VWSM = VSI;
                hBPC = _index - VWSM;
            } else {
                VWSM = VSI + 1;
                hBPC = _index - VWSM;
            }
        } else if ((CHR(VSI) == KEY_U) && (CHR(VSI+1) == KEY_A)) {
            if (VSI == 0 || (CHR(VSI-1) != KEY_Q)) { //dont have Q
                if (VEI + 1 >= _index || !canHasEndConsonant()) {
                    VWSM = VSI;
                    hBPC = _index - VWSM;
                }
            } else {
                VWSM = VSI + 1;
                hBPC = _index - VWSM;
            }
        } else if ((CHR(VSI) == KEY_O) && (CHR(VSI+1) == KEY_O)) { //thoong
            VWSM = VEI;
            hBPC = _index - VWSM;
        }
    }
}

void handleOldMark() {
    //default
    if (vowelCount == 0 && CHR(VEI) == KEY_I)
        VWSM = VEI;
    else
        VWSM = VSI;
    hBPC = (_index - VWSM);
    
    //rule 2
    if (vowelCount == 3 || (VEI + 1 < _index && IS_CONSONANT(CHR(VEI + 1)) && canHasEndConsonant())) {
        VWSM = VSI + 1;
        hBPC = _index - VWSM;
    }
    
    //rule 3
    for (ii = VSI; ii <= VEI; ii++) {
        if ((CHR(ii) == KEY_E && TypingWord[ii] & TONE_MASK) || (CHR(ii) == KEY_O && TypingWord[ii] & TONEW_MASK)) {
            VWSM = static_cast<Byte>(ii);
            hBPC = _index - VWSM;
            break;
        }
    }
    
    hNCC = hBPC;
}

void insertMark(const Uint32& markMask, const bool& canModifyFlag) {
    vowelCount = 0;
    
    if (canModifyFlag)
        hCode = vWillProcess;
    hBPC = hNCC = 0;
    
    findAndCalculateVowel();
    VWSM = 0;
    
    //detect mark position
    if (vowelCount == 1) {
        VWSM = VEI;
        hBPC = (_index - VEI);
    } else { //vowel = 2 or 3
        if (vKeyActiveConfig().useModernOrthography == 0)
            handleOldMark();
        else
            handleModernMark();
        if (TypingWord[VEI] & TONE_MASK || TypingWord[VEI] & TONEW_MASK)
            vowelWillSetMark = VEI;
    }
    
    //send data
    kk = _index - 1 - VSI;
    //if duplicate same mark -> restore (except VNI non-consecutive repeated tone digit: keep mark, consume digit)
    if (TypingWord[VWSM] & markMask) {
        if (vKeyActiveConfig().inputType == vVNI && canModifyFlag &&
            _rawKeys.size() >= 2 &&
            (_rawKeys[_rawKeys.size() - 2] & CHAR_MASK) != (_rawKeys.back() & CHAR_MASK)) {
            hCode = vWillProcess;
            hBPC = 0;
            hNCC = 0;
            return;
        }
        
        TypingWord[VWSM] &= ~MARK_MASK;
        if (canModifyFlag) {
            hCode = vRestore;
            for (ii = 0; _wordReopened && ii < _index; ii++) //"tieengs", back to it, "s": tiêngs, not its keys
                _toneTakenOff = _toneTakenOff || (TypingWord[ii] & (TONE_MASK | TONEW_MASK));
        }
        for (ii = VSI; ii < _index; ii++) {
            TypingWord[ii] &= ~MARK_MASK;
            hData[kk--] = GET(TypingWord[ii]);
        }
        //_index = 0;
        tempDisableKey = true;
    } else {
        //remove other mark
        TypingWord[VWSM] &= ~MARK_MASK;
        
        //add mark
        TypingWord[VWSM] |= markMask;
        for (ii = VSI; ii < _index; ii++) {
            if (ii != VWSM) { //remove mark for other vowel
                TypingWord[ii] &= ~MARK_MASK;
            }
            hData[kk--] = GET(TypingWord[ii]);
        }
        
        hBPC = _index - VSI;
    }
    hNCC = hBPC;
}

void insertD(const Uint16& /*data*/, const bool& /*isCaps*/) {
    hCode = vWillProcess;
    hBPC = 0;
    for (ii = _index - 1; ii >= 0; ii--) {
        hBPC++;
        if (CHR(ii) == KEY_D) { //reverse unicode char
            if (TypingWord[ii] & TONE_MASK) {
                //restore and disable temporary
                hCode = vRestore;
                TypingWord[ii] &= ~TONE_MASK;
                hData[_index - 1 - ii] = TypingWord[ii];
                tempDisableKey = true;
                break;
            } else {
                TypingWord[ii] |= TONE_MASK;
                hData[_index - 1 - ii] = GET(TypingWord[ii]);
            }
            break;
        } else { //preresent old char
            hData[_index - 1 - ii] = GET(TypingWord[ii]);
        }
    }
    hNCC = hBPC;
}

void insertAOE(const Uint16& data, const bool& /*isCaps*/) {
    findAndCalculateVowel();
    
    //remove W tone
    for (ii = VSI; ii <= VEI; ii++) {
        TypingWord[ii] &= ~TONEW_MASK;
    }
    
    hCode = vWillProcess;
    hBPC = 0;
    
    for (ii = _index - 1; ii >= 0; ii--) {
        hBPC++;
        if (CHR(ii) == data) { //reverse unicode char
            if (TypingWord[ii] & TONE_MASK) {
                //restore and disable temporary
                hCode = vRestore;
                TypingWord[ii] &= ~TONE_MASK;
                hData[_index - 1 - ii] = TypingWord[ii];
                //_index = 0;
                if (data != KEY_O) //case thoòng
                    tempDisableKey = true;
                break;
            } else {
                TypingWord[ii] |= TONE_MASK;
                if (!IS_KEY_D(data))
                    TypingWord[ii] &= ~TONEW_MASK;
                hData[_index - 1 - ii] = GET(TypingWord[ii]);
                
            }
            break;
        } else { //preresent old char
            hData[_index - 1 - ii] = GET(TypingWord[ii]);
        }
    }
    hNCC = hBPC;
}

void insertW(const Uint16& /*data*/, const bool& /*isCaps*/) {
    isRestoredW = false;
    
    findAndCalculateVowel();
    
    //remove ^ tone
    for (ii = VSI; ii <= VEI; ii++) {
        TypingWord[ii] &= ~TONE_MASK;
    }
    
    if (vowelCount > 1) {
        hBPC = _index - VSI;
        hNCC = hBPC;
        
        if (((TypingWord[VSI] & TONEW_MASK) && (TypingWord[VSI+1] & TONEW_MASK)) ||
            ((TypingWord[VSI] & TONEW_MASK) && CHR(VSI+1) == KEY_I) ||
            ((TypingWord[VSI] & TONEW_MASK) && CHR(VSI+1) == KEY_A)){
            //restore and disable temporary
            hCode = vRestore;
            
            for (ii = VSI; ii < _index; ii++) {
                TypingWord[ii] &= ~TONEW_MASK;
                hData[_index - 1 - ii] = GET(TypingWord[ii]) & ~STANDALONE_MASK;
            }
            isRestoredW = true;
            tempDisableKey = true;
        } else {
            hCode = vWillProcess;
            
            if (vKeyActiveConfig().inputType != vVNI && vowelCount == 2 && VEI == _index - 1 &&
                ((CHR(VSI) == KEY_A && CHR(VSI+1) == KEY_U) ||
                 (CHR(VSI) == KEY_E && CHR(VSI+1) == KEY_U))) {
                //au/eu + w: circumflex on the first vowel (the mark the aau/eeu doubling path gives)
                TypingWord[VSI] &= ~TONEW_MASK;
                TypingWord[VSI] |= TONE_MASK;
            } else if ((CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_O)) {
                if (VSI - 2 >= 0 && TypingWord[VSI - 2] == KEY_T && TypingWord[VSI - 1] == KEY_H) {
                    TypingWord[VSI+1] |= TONEW_MASK;
                    if (VSI + 2 < _index && CHR(VSI+2) == KEY_N) {
                        TypingWord[VSI] |= TONEW_MASK;
                    }
                } else if (VSI - 1 >= 0 && TypingWord[VSI - 1] == KEY_Q) {
                    TypingWord[VSI+1] |= TONEW_MASK;
                } else {
                    TypingWord[VSI] |= TONEW_MASK;
                    TypingWord[VSI+1] |= TONEW_MASK;
                }
            } else if ((CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_A) ||
                       (CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_I) ||
                       (CHR(VSI) == KEY_U && CHR(VSI+1) == KEY_U) ||
                       (CHR(VSI) == KEY_O && CHR(VSI+1) == KEY_I)) {
                TypingWord[VSI] |= TONEW_MASK;
            } else if ((CHR(VSI) == KEY_I && CHR(VSI+1) == KEY_O) ||
                       (CHR(VSI) == KEY_O && CHR(VSI+1) == KEY_A)) {
                TypingWord[VSI+1] |= TONEW_MASK;
            } else {
                //don't do anything
                tempDisableKey = true;
                isChanged = false;
                hCode = vDoNothing;
            }
            
            for (ii = VSI; ii < _index; ii++) {
                hData[_index - 1 - ii] = GET(TypingWord[ii]);
            }
        }
        
        return;
    }
    
    hCode = vWillProcess;
    hBPC = 0;
    
    for (ii = _index - 1; ii >= 0; ii--) {
        if (ii < VSI)
            break;
        hBPC++;
        switch (CHR(ii)) {
            case KEY_A:
            case KEY_U:
            case KEY_O:
                if (TypingWord[ii] & TONEW_MASK) {
                    //restore and disable temporary
                    if (TypingWord[ii] & STANDALONE_MASK) {
                        hCode = vWillProcess;
                        if (CHR(ii) == KEY_U){
                            TypingWord[ii] = KEY_W | ((TypingWord[ii] & CAPS_MASK) ? CAPS_MASK : 0);
                        } else if (CHR(ii) == KEY_O) {
                            hCode = vRestore;
                            TypingWord[ii] = KEY_O | ((TypingWord[ii] & CAPS_MASK) ? CAPS_MASK : 0);
                            isRestoredW = true;
                        }
                        hData[_index - 1 - ii] = TypingWord[ii];
                    } else {
                        hCode = vRestore;
                        TypingWord[ii] &= ~TONEW_MASK;
                        hData[_index - 1 - ii] = TypingWord[ii];
                        isRestoredW = true;
                        //_index++;
                    }
                    
                    tempDisableKey = true;
                } else {
                    TypingWord[ii] |= TONEW_MASK;
                    TypingWord[ii] &= ~TONE_MASK;
                    hData[_index - 1 - ii] = GET(TypingWord[ii]);
                }
                break;
                
            default:
                hData[_index - 1 - ii] = GET(TypingWord[ii]);
                break;
        }
    }
    hNCC = hBPC;
    
    if (isRestoredW) {
        //_index = 0;
    }
}

void reverseLastStandaloneChar(const Uint32& keyCode, const bool& isCaps) {
    hCode = vWillProcess;
    hBPC = 0;
    hNCC = 1;
    hExt = 4;
    TypingWord[_index - 1] = (keyCode | TONEW_MASK | STANDALONE_MASK | (isCaps ? CAPS_MASK : 0));
    hData[0] = GET(TypingWord[_index - 1]);
}

void checkForStandaloneChar(const Uint16& data, const bool& isCaps, const Uint32& keyWillReverse) {
    if (_index > 0 && CHR(_index - 1) == keyWillReverse && TypingWord[_index - 1] & TONEW_MASK) {
        hCode = vWillProcess;
        hBPC = 1;
        hNCC = 1;
        TypingWord[_index - 1] = data | (isCaps ? CAPS_MASK : 0);
        hData[0] = GET(TypingWord[_index - 1]);
        return;
    }
    
    //check standalone w -> ư
    
    if (_index > 0 && CHR(_index-1) == KEY_U && keyWillReverse == KEY_O) {
        insertKey(static_cast<Uint16>(keyWillReverse), isCaps);
        reverseLastStandaloneChar(keyWillReverse, isCaps);
        return;
    }
    
    if (_index == 0) { //zero char
        insertKey(data, isCaps, false);
        reverseLastStandaloneChar(keyWillReverse, isCaps);
        return;
    } else if (_index == 1) { //1 char
        for (i = 0; i < _standaloneWbad.size(); i++) {
            if (CHR(0) == _standaloneWbad[i]) {
                insertKey(data, isCaps);
                return;
            }
        }
        insertKey(data, isCaps, false);
        reverseLastStandaloneChar(keyWillReverse, isCaps);
        return;
    } else if (_index == 2) {
        for (i = 0; i < _doubleWAllowed.size(); i++) {
            if (CHR(0) == _doubleWAllowed[i][0] && CHR(1) == _doubleWAllowed[i][1]) {
                insertKey(data, isCaps, false);
                reverseLastStandaloneChar(keyWillReverse, isCaps);
                return;
            }
        }
        insertKey(data, isCaps);
        return;
    }
    
    insertKey(data, isCaps);
}

void upperCaseFirstCharacter() {
    if (!(TypingWord[0] & CAPS_MASK)) {
        hCode = vWillProcess;
        hBPC = 0;
        hNCC = 1;
        TypingWord[0] |= CAPS_MASK;
        hData[0] = GET(TypingWord[0]);
        _upperCaseStatus = 0;
        if (vKeyActiveConfig().useMacro)
            hMacroKey[0] |= CAPS_MASK;
    }
}

void handleMainKey(const Uint16& data, const bool& isCaps) {
    //if is Z key, remove mark
    if (IS_KEY_Z(data)) {
        removeMark();
        if (!isChanged) {
            insertKey(data, isCaps);
        }
        return;
    }
    
    if (data == KEY_LEFT_BRACKET) { //standalone key [
        checkForStandaloneChar(data, isCaps, KEY_O);
        return;
    }
    
    if (data == KEY_RIGHT_BRACKET) { //standalone key }
        checkForStandaloneChar(data, isCaps, KEY_U);
        return;
    }
    
    //if is D key
    if (IS_KEY_D(data)) {
        isCorect = false;
        isChanged = false;
        k = _index;
        for (i = 0; i < _consonantD.size(); i++) {
            if (_index < _consonantD[i].size())
                continue;
            isCorect = true;
            checkCorrectVowel(_consonantD, i, k, data);
            
            //allow d after consonant
            if (!isCorect && _index - 2 >= 0 && CHR(_index-1) == KEY_D && IS_CONSONANT(CHR(_index-2))) {
                isCorect = true;
            }
            if (isCorect) {
                isChanged = true;
                insertD(data, isCaps);
                break;
            }
        }
    
        if (!isChanged) {
            insertKey(data, isCaps);
        }
        return;
    }
    
    //if is mark key
    if (IS_MARK_KEY(data)) {
        // Blơh and Păh end in h, so no vowel-for-mark row matches them.
        // The guard is the shape itself: a new A+H or O+H row would also
        // tone pah and the other plain a+h words.
        int bugC2 = bugC2ConvertedShape();
        if (bugC2 == kBugC2Bloh || bugC2 == kBugC2Pah) {
            Uint32 mark = MARK5_MASK;
            if (IS_KEY_S(data))
                mark = MARK1_MASK;
            else if (IS_KEY_F(data))
                mark = MARK2_MASK;
            else if (IS_KEY_R(data))
                mark = MARK3_MASK;
            else if (IS_KEY_X(data))
                mark = MARK4_MASK;
            insertMark(mark);
            return;
        }
        for (auto& vowelEntry : _vowelForMark) {
            vector<vector<Uint16>>& charset = vowelEntry.second;
            isCorect = false;
            isChanged = false;
            k = _index;
            for (l = 0; l < charset.size(); l++) {
                if (_index < charset[l].size())
                    continue;
                isCorect = true;
                checkCorrectVowel(charset, l, k, data);

                if (isCorect) {
                    isChanged = true;
                    if (IS_KEY_S(data))
                        insertMark(MARK1_MASK);
                    else if (IS_KEY_F(data))
                        insertMark(MARK2_MASK);
                    else if (IS_KEY_R(data))
                        insertMark(MARK3_MASK);
                    else if (IS_KEY_X(data))
                        insertMark(MARK4_MASK);
                    else if (IS_KEY_J(data))
                        insertMark(MARK5_MASK);
                    break;
                }
            }

            if (isCorect) {
                break;
            }
        }

        if (!isChanged) {
            insertKey(data, isCaps);
        }

        return;
    }
    
    //check Vowel
    if (vKeyActiveConfig().inputType == vVNI) {
        for (i = _index-1; i >= 0; i--) {
            if (CHR(i) == KEY_O || CHR(i) == KEY_A || CHR(i) == KEY_E) {
                VEI = static_cast<Byte>(i);
                break;
            }
        }
    }
    
    keyForAEO = static_cast<Uint16>((vKeyActiveConfig().inputType != vVNI) ? data : ((data == KEY_7 || data == KEY_8 ? KEY_W : (data == KEY_6 ? TypingWord[VEI] : data))));
    //look the key up, never add it: in VNI a 6 after a word with no a, e or o
    //asks for a letter that has no row, and [] would leave an empty one behind
    static vector<vector<Uint16>> noVowels;
    const auto vowelRow = _vowel.find(keyForAEO);
    vector<vector<Uint16>>& charset = vowelRow != _vowel.end() ? vowelRow->second : noVowels;
    isCorect = false;
    isChanged = false;
    k = _index;
    for (i = 0; i < charset.size(); i++) {
        if (_index < charset[i].size())
            continue;
        isCorect = true;
        checkCorrectVowel(charset, i, k, data);
        
        if (isCorect) {
            isChanged = true;
            if (IS_KEY_DOUBLE(data)) {
                insertAOE(keyForAEO, isCaps);
            } else if (IS_KEY_W(data)) {
                if (vKeyActiveConfig().inputType == vVNI) {
                    for (j = _index-1; j >= 0; j--) {
                        if (CHR(j) == KEY_O || CHR(j) == KEY_U ||CHR(j) == KEY_A || CHR(j) == KEY_E) {
                            VEI = static_cast<Byte>(j);
                            break;
                        }
                    }
                    if ((data == KEY_7 && CHR(VEI) == KEY_A && (VEI-1>=0 ? CHR(VEI-1) != KEY_U : true)) || (data == KEY_8 && (CHR(VEI) == KEY_O || CHR(VEI) == KEY_U)))
                        break;
                }
                insertW(keyForAEO, isCaps);
            }
            break;
        }
    }
    
    if (!isChanged) {
        if (data == KEY_W && vKeyActiveConfig().inputType != vSimpleTelex1) {
            checkForStandaloneChar(data, isCaps, KEY_U);
        } else {
            insertKey(data, isCaps);
        }
    }
}

void handleQuickTelex(const Uint16& data, const bool& isCaps) {
    hCode = vWillProcess;
    hBPC = 1;
    hNCC = 2;
    hData[1] = _quickTelex[data][0] | (isCaps ? CAPS_MASK : 0);
    hData[0] = _quickTelex[data][1] | (isCaps ? CAPS_MASK : 0);
    insertKey(_quickTelex[data][1], isCaps, false);
}

//Telex: www keeps all three letters (w, ww gives back w, www gives ww), so a word with www is not Vietnamese.
//A doubled mark key (ass -> as, tesst -> test) stays undone: that is how Telex users type English words
static bool hasTripleW() {
    if (vKeyActiveConfig().inputType == vVNI)
        return false;
    for (ii = 2; ii < _stateIndex; ii++) {
        if ((KeyStates[ii] & CHAR_MASK) == KEY_W && (KeyStates[ii - 1] & CHAR_MASK) == KEY_W && (KeyStates[ii - 2] & CHAR_MASK) == KEY_W)
            return true;
    }
    return false;
}

//Syllable-validity gate (Cino refinement 2026-12-10 22:33-22:36): a
//shape conversion is ambiguous-accepted only when its output is a real
//Vietnamese syllable. At a word break, a converted syllable that is not
//in the Vietnamese syllable inventory restores raw - no English
//wordlist. Minimal inventory-gap rules (structure + named gaps):
//  a-final breve: "law" -> la-breve (breve never ends a syllable)
//  plain d + a-circumflex + t, unmarked or sắc: "data" -> dat-circumflex
//  ph + o-circumflex + t, unmarked: "photo" -> phot-circumflex
//  u-horn o-horn hook + ng: "wrong" -> uong-hook (not in inventory)
//A tone key followed by more letters ("test", "casch") is both English and
//Vietnamese typing order, so the word is settled at its break: the raw keys
//come back when they spell a known English word that is more common than
//its Vietnamese reading or very common on its own ("there", "test"; but
//"cast" is cát, "nest" is nét: Vietnamese first, owner ruling 2026-12-22),
//or when the converted word is no Vietnamese word.
//the keys are the word's own Telex keys with one tone key moved inside:
//"cast" for cát. Two tone keys ("cars": hỏi then sắc) or a letter that
//reshapes an earlier one ("defend": the last d makes đ) is not how anyone
//types the Vietnamese word, so such a word stays English
static bool plainToneTyping(const std::string& keys) {
    std::string standard;
    for (int n = 0; n < _index; n++) {
        Uint16 c = keyCodeToCharacter(CHR(n));
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        standard += (char)c;
        if (TypingWord[n] & TONE_MASK)
            standard += (char)c;
    }
    std::string typed;
    for (char c : keys)
        if (c != 'w')
            typed += c;
    if (typed.size() != standard.size() + 1)
        return false;
    for (size_t n = 0; n < typed.size(); n++) {
        const char c = typed[n];
        if ((c == 's' || c == 'f' || c == 'r' || c == 'x' || c == 'j') &&
            typed.substr(0, n) + typed.substr(n + 1) == standard)
            return true;
    }
    return false;
}

static bool rawKeysAllCaps() {
    for (const Uint32& rawKey : _rawKeys)
        if (!(rawKey & CAPS_MASK))
            return false;
    return !_rawKeys.empty();
}

static const int TONE_MID_ENGLISH_COMMON = 50; //Zipf x10: "there" 63, "test" 52, "cast" 48
static bool toneMidWordIsEnglish() {
    std::string keys;
    for (size_t n = 0; n < _rawKeys.size(); n++) {
        Uint16 c = keyCodeToCharacter(_rawKeys[n] & CHAR_MASK);
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        if (c < 'a' || c > 'z')
            return true;
        keys += (char)c;
    }
    int english = 0, vietnamese = 0;
    if (findMixedWord(keys, english, vietnamese)) {
        const int before = lastWordLanguage();
        //"ở USA": capitals in a line that is not all capitals. "asap" puts the tone key
        //between the two letters of â, which is no way to type "ấp"
        if (keys == "asap" || (keys == "usa" && !_lastWord.allCaps && rawKeysAllCaps()))
            return true;
        if (!plainToneTyping(keys) || before == 1)
            return true;
        if (before == 0 && (english > vietnamese || english >= TONE_MID_ENGLISH_COMMON))
            return true;
    }
    const bool savedDisable = tempDisableKey;
    checkSpelling(true);
    const bool invalid = tempDisableKey;
    tempDisableKey = savedDisable;
    return invalid;
}

//plain letters with some dropped by a doubled-key undo, over a listed English
//word this common ("los" over "loss"). "off" is how "of" is typed on purpose,
//"ass" is "as", "carr" is "car": the undone word stays when it is the more
//common one
static bool undoneWordIsRarer(const int& english) {
    std::string shown;
    for (int n = 0; n < _index; n++) {
        if (TypingWord[n] & (MARK_MASK | TONE_MASK | TONEW_MASK))
            return false;
        shown += (char)keyCodeToCharacter(CHR(n));
    }
    int shownEnglish = 0, vietnamese = 0;
    return !findMixedWord(shown, shownEnglish, vietnamese) || shownEnglish < english;
}

//Vietnamese mode: a listed English word whose Telex result is no Vietnamese
//word comes back as typed ("keep" is not kêp, "looks" not lốk, "miss" not
//mis). No Vietnamese word: a shape or tone on an invalid syllable, a stop
//final (c, ch, p, t) without sắc or nặng, a k final, or plain letters with
//some dropped by a doubled-key undo ("mis")
static bool englishWordNotVietnamese() {
    bool marked = false, tone = false;
    Uint32 toneMark = 0;
    for (int n = 0; n < _index; n++) {
        if (TypingWord[n] & (MARK_MASK | TONE_MASK | TONEW_MASK))
            marked = true;
        if (TypingWord[n] & MARK_MASK) {
            tone = true;
            toneMark = TypingWord[n] & MARK_MASK;
        }
    }
    bool changed = _index != (Byte)_rawKeys.size();
    for (int n = 0; !changed && n < _index; n++)
        changed = (TypingWord[n] & ~CAPS_MASK) != (_rawKeys[n] & ~CAPS_MASK); //an automatic capital is no change
    if (!changed)
        return false;
    std::string keys;
    for (size_t n = 0; n < _rawKeys.size(); n++) {
        Uint16 c = keyCodeToCharacter(_rawKeys[n] & CHAR_MASK);
        if (c < 'a' || c > 'z')
            return false;
        keys += (char)c;
    }
    int english = 0, vietnamese = 0;
    if (!findMixedWord(keys, english, vietnamese) || english == 0)
        return false;
    if (!marked)
        return undoneWordIsRarer(english);
    const Uint16 last = CHR(_index - 1);
    const bool stop = last == KEY_C || last == KEY_P || last == KEY_T || last == KEY_K ||
        (last == KEY_H && _index > 1 && CHR(_index - 2) == KEY_C);
    if (stop && !(tone && (toneMark == MARK1_MASK || toneMark == MARK5_MASK)))
        return true;
    if (last == KEY_K)
        return true; //no Vietnamese word ends in k
    const bool savedDisable = tempDisableKey;
    checkSpelling(true);
    const bool invalid = tempDisableKey;
    tempDisableKey = savedDisable;
    return invalid;
}

static bool isSpecialState(const TypingState& state) {
    if (state.typingWord.empty() || (state.typingWord[0] & CHAR_CODE_MASK))
        return false;
    return std::find(_charKeyCode.begin(), _charKeyCode.end(), (Uint16)state.typingWord[0]) != _charKeyCode.end();
}

static bool isSpaceState(const TypingState& state) {
    return !state.typingWord.empty() && state.typingWord[0] == KEY_SPACE;
}

//the word follows a slash that opens a chat command: "/theme", not "và/hoặc" or "//"
static bool followsCommandSlash() {
    auto state = _typingStates.rbegin();
    if (state == _typingStates.rend() || state->typingWord.size() != 1 || state->typingWord[0] != KEY_SLASH)
        return false;
    return ++state == _typingStates.rend() || isSpaceState(*state);
}

//the word is inside single quotes opened earlier in the line. An apostrophe between
//two words ("can't") neither opens nor closes them
static bool insideSingleQuotes() {
    const TypingState* after = nullptr;
    for (auto state = _typingStates.rbegin(); state != _typingStates.rend(); after = &*state, ++state) {
        if (!isSpecialState(*state) ||
            std::find(state->typingWord.begin(), state->typingWord.end(), (Uint32)KEY_QUOTE) == state->typingWord.end())
            continue;
        const auto before = std::next(state);
        if (before == _typingStates.rend() || isSpaceState(*before))
            return true;
        if (after && isSpaceState(*after))
            return false;
    }
    return false;
}

//commands the word list does not have
static bool isCommandName(const std::string& keys) {
    return keys == "gif" || keys == "docs" || keys == "hooks" || keys == "usr";
}

static const int COMMAND_ENGLISH_COMMON = 40; //Zipf x10: "theme" 46; "mas" 35 stays "má"

//Two places where a word is English even though Telex made a Vietnamese one of it:
//a chat command after its slash, and the part before an apostrophe
static bool englishByPunctuation() {
    const bool command = followsCommandSlash();
    if (!command && !_apostropheBreak)
        return false;
    bool changed = _index != (Byte)_rawKeys.size();
    for (int n = 0; !changed && n < _index; n++)
        changed = (TypingWord[n] & ~CAPS_MASK) != (_rawKeys[n] & ~CAPS_MASK); //an automatic capital is no change
    if (!changed)
        return false;
    std::string keys;
    for (const Uint32& rawKey : _rawKeys) {
        const Uint16 c = keyCodeToCharacter(rawKey & CHAR_MASK);
        if (c < 'a' || c > 'z')
            return false;
        keys += (char)c;
    }
    int english = 0, vietnamese = 0;
    findMixedWord(keys, english, vietnamese);
    if (command && (english >= COMMAND_ENGLISH_COMMON || isCommandName(keys)))
        return true;
    if (!_apostropheBreak || english == 0)
        return false;
    //a closing quote looks the same: 'có thể' after Vietnamese keeps its marks
    if (vietnamese > 0 && insideSingleQuotes()) {
        const int before = lastWordLanguage();
        return before == 1 || (before == 0 && english > vietnamese);
    }
    return true;
}

bool syllableGateInvalid() {
    if (vKeyActiveConfig().restoreIfWrongSpelling && vKeyActiveConfig().inputType != vVNI && !vKeyActiveConfig().mixedEnglish &&
        _index > 0 && _rawKeys.size() > 0 && _rawKeys.size() <= MAX_BUFF &&
        _longWordHelper.size() == 0 && englishWordNotVietnamese())
        return true;
    if (vKeyActiveConfig().restoreIfWrongSpelling && vKeyActiveConfig().inputType != vVNI &&
        _index > 0 && _rawKeys.size() > 0 && _rawKeys.size() <= MAX_BUFF &&
        _longWordHelper.size() == 0 && englishByPunctuation())
        return true;
    if (vKeyActiveConfig().freeMark || vKeyActiveConfig().inputType == vVNI)
        return false;
    if (_index == 0 || _rawKeys.size() == 0 || _rawKeys.size() > MAX_BUFF)
        return false;
    if (_toneMidWord && !vKeyActiveConfig().mixedEnglish && toneMidWordIsEnglish())
        return true;
    bool hasShape = false;
    int onsetEnd = 0;
    while (onsetEnd < _index && IS_CONSONANT(CHR(onsetEnd)))
        onsetEnd++;
    int nucleusEnd = onsetEnd;
    while (nucleusEnd < _index && !IS_CONSONANT(CHR(nucleusEnd))) {
        if (TypingWord[nucleusEnd] & (TONE_MASK | TONEW_MASK))
            hasShape = true;
        nucleusEnd++;
    }
    if (!hasShape || nucleusEnd == onsetEnd)
        return false;
    int codaLen = _index - nucleusEnd;
    //a-breve final: nucleus is a single a-breve, no coda
    if (nucleusEnd - onsetEnd == 1 && CHR(onsetEnd) == KEY_A &&
        (TypingWord[onsetEnd] & TONEW_MASK) && codaLen == 0)
        return true;
    //plain-d onset gap: d + a-circumflex + t, unmarked or with sắc ("data"). The
    //stroke of đ is TONE_MASK on KEY_D (CHAR_CODE_MASK never sits in TypingWord),
    //so "đất" passes, and so does "dật" (ẩn dật) with nặng
    if (onsetEnd == 1 && CHR(0) == KEY_D && !(TypingWord[0] & TONE_MASK) &&
        nucleusEnd - onsetEnd == 1 && codaLen == 1 &&
        CHR(onsetEnd) == KEY_A && (TypingWord[onsetEnd] & TONE_MASK) &&
        (TypingWord[onsetEnd] & MARK_MASK) != MARK5_MASK &&
        CHR(nucleusEnd) == KEY_T)
        return true;
    //ph onset gap: ph + o-circumflex + t without a mark ("photo"). With one it is
    //a word: "phốt" (bóc phốt)
    if (onsetEnd == 2 && CHR(0) == KEY_P && CHR(1) == KEY_H &&
        nucleusEnd - onsetEnd == 1 && codaLen == 1 &&
        CHR(onsetEnd) == KEY_O && (TypingWord[onsetEnd] & TONE_MASK) &&
        !(TypingWord[onsetEnd] & MARK_MASK) &&
        CHR(nucleusEnd) == KEY_T)
        return true;
    //uong with hook tone: nucleus u-horn o-horn, hook mark, coda ng
    if (onsetEnd == 0 && nucleusEnd == 2 && codaLen == 2 &&
        CHR(0) == KEY_U && (TypingWord[0] & TONEW_MASK) &&
        CHR(1) == KEY_O && (TypingWord[1] & TONEW_MASK) &&
        (TypingWord[1] & MARK_MASK) == MARK3_MASK &&
        CHR(2) == KEY_N && CHR(3) == KEY_G)
        return true;
    return false;
}

bool checkSyllableGate(const int& handleCode) {
    if (_toneTakenOff || !syllableGateInvalid())
        return false;
    putKeptToneKeysBack();
    hCode = static_cast<Byte>(handleCode);
    hBPC = _index;
    hNCC = (Byte)_rawKeys.size();
    _stateIndex = 0;
    for (i = 0; i < (int)_rawKeys.size(); i++)
        TypingWord[i] = KeyStates[_stateIndex++] = _rawKeys[i];
    _index = _stateIndex;
    for (i = 0; i < _index; i++)
        hData[_index - 1 - i] = GET(TypingWord[i]);
    return true;
}

bool checkRestoreIfWrongSpelling(const int& handleCode) {
    if (_stateIndex == 0 || _toneTakenOff) return false;
    bool undone = hasTripleW();
    for (ii = 0; ii < _index; ii++) {
        if (undone || (!IS_CONSONANT(CHR(ii)) &&
            (TypingWord[ii] & MARK_MASK || TypingWord[ii] & TONE_MASK || TypingWord[ii] & TONEW_MASK))) {
            
            if (!_keptToneKeys.empty() && _rawKeys.size() == _stateIndex) {
                putKeptToneKeysBack();
                _stateIndex = (Byte)_rawKeys.size();
                std::copy(_rawKeys.begin(), _rawKeys.end(), KeyStates);
            }
            hCode = static_cast<Byte>(handleCode);
            hBPC = _index;
            hNCC = _stateIndex;
            for (i = 0; i < _stateIndex; i++) {
                TypingWord[i] = KeyStates[i];
                hData[_stateIndex - 1 - i] = TypingWord[i];
            }
            _index = _stateIndex;
            return true;
        }
    }
    return false;
}

//mixed mode, at the end of a word: decide if it is English or Vietnamese from how common each reading is
//and from the language of the last words, then put back every key as typed for an English word ("this", not "thí").
//A word that is clearly one language also settles the one before it: "Thể are" turns into "There are"
//The decision itself lives in MixedModeDecider; this adapter gathers the
//engine-side inputs in the original order and executes the decision.
bool checkMixedEnglish(const int& handleCode, const bool& spaceFollows) {
    if (_toneTakenOff)
        return false;
    MixedWordInput in{};
    bool toneMidEnglish = false, toneMidShown = false;
    in.valid = !(_index == 0 || _rawKeys.size() == 0 || _rawKeys.size() > MAX_BUFF || _longWordHelper.size() > 0);
    in.spaceFollows = spaceFollows;
    if (in.valid) {
        if (!tempDisableKey && vKeyActiveConfig().checkSpelling)
            checkSpelling(true);
        in.spellingOk = !tempDisableKey;
        in.changed = _index != _rawKeys.size();
        for (ii = 0; !in.changed && ii < _index; ii++)
            in.changed = TypingWord[ii] != _rawKeys[ii];
        in.allCaps = _rawKeys.size() >= 2;
        for (ii = 0; ii < _rawKeys.size(); ii++) {
            Uint16 c = keyCodeToCharacter(_rawKeys[ii] & CHAR_MASK);
            if (c < 'a' || c > 'z') {
                in.keys.clear();
                in.allCaps = false;
                break;
            }
            if (!(_rawKeys[ii] & CAPS_MASK)) {
                in.allCaps = false;
            }
            in.keys += (char)c;
        }
        in.codeLike = isCodeLikeToken(_rawKeys, vKeyActiveConfig().inputType);
        in.fixLastEnabled = vKeyActiveConfig().mixedFixLast;
        in.doubleCode = IS_DOUBLE_CODE(vKeyActiveConfig().codeTable);
        in.rawKeys = _rawKeys.data();
        in.rawCount = _rawKeys.size();
        in.vietnamese = TypingWord;
        in.vietnameseCount = _index;
        in.shownLength = _index;
        //a tone key mid-word over a listed English word ("test", "there") is
        //English: the decider reads it as typed, and it is shown as typed. Any
        //other word with the tone mid-word ("mosm" is móm) is read as usual
        int english = 0, vietnamese = 0;
        //A doubled key that undid its mark counts too when the word on screen is the
        //rarer one: "loss" after Vietnamese stays "loss", not "los"
        const bool undone = in.changed && _index < (Byte)_rawKeys.size() && vKeyActiveConfig().inputType != vVNI;
        toneMidEnglish = (_toneMidWord || undone) && !in.keys.empty() &&
            findMixedWord(in.keys, english, vietnamese) && english > 0 &&
            (_toneMidWord || undoneWordIsRarer(english));
        if (toneMidEnglish) {
            toneMidShown = in.changed; //still shown converted: put the keys back
            in.changed = false;
            in.vietnamese = _rawKeys.data();
            in.vietnameseCount = _rawKeys.size();
        }
    }
    MixedDecision decision = _mixedDecider.decide(in);
    bool restore = decision.restore || toneMidShown;
    bool fixLast = decision.fixLast;
    if (restore || fixLast) {
        hCode = static_cast<Byte>(handleCode);
        hBPC = _index;
        if (restore) {
            putKeptToneKeysBack();
            _stateIndex = 0;
            for (i = 0; i < _rawKeys.size(); i++)
                TypingWord[i] = KeyStates[_stateIndex++] = _rawKeys[i];
            _index = _stateIndex;
        }
        vector<Uint32> text;
        if (fixLast) {
            hBPC += (Byte)(1 + decision.lastShownCount); //and the space
            for (i = 0; i < decision.lastText.size(); i++)
                text.push_back(GET(decision.lastText[i]));
            text.push_back(KEY_SPACE);
            //the line history keeps the last word, then the space: it is what backspace brings back
            auto it = _typingStates.end();
            if (_typingStates.size() >= 2 && (--it)->typingWord.size() == 1 && it->typingWord[0] == KEY_SPACE) {
                --it;
                it->typingWord = decision.lastText;
                it->keyStates.clear();
                it->rawKeys.clear();
            }
        }
        for (i = 0; i < _index; i++)
            text.push_back(GET(TypingWord[i]));
        hNCC = (Byte)text.size();
        for (i = 0; i < hNCC; i++)
            hData[hNCC - 1 - i] = text[i];
    }
    return restore || fixLast;
}

//Esc right after a word puts back the keys as typed: "vieejt" instead of "việt"
bool restoreRawKeys() {
    if (_index == 0 || _stateIndex == 0 ||
        (_longWordHelper.size() > 0 && !_englishRestoreLatch))
        return false;
    //after a space ("việt "): the spaces are on screen too, take them back and type them again.
    //Not once a shortcut replaced the word, nor where a letter may take two backspaces
    const int spaces = _spaceCount;
    if (spaces > 0 && (_hasHandledMacro || IS_DOUBLE_CODE(vKeyActiveConfig().codeTable) ||
        _index + spaces > MAX_BUFF || _stateIndex + spaces > MAX_BUFF))
        return false;
    bool changed = _index != _stateIndex;
    for (ii = 0; !changed && ii < _index; ii++)
        changed = TypingWord[ii] != KeyStates[ii];
    if (!changed) {
        //Esc-restore wins over the english-restore trigger: the word is
        //already raw because the trigger restored it, so Esc is still
        //the restore gesture - same packet and state clearing as a
        //successful restore, retyping the raw keys.
        if (!_englishRestoreLatch || spaces > 0)
            return false;
        Byte backspaceCount = _index, keyCount = _stateIndex;
        for (i = 0; i < keyCount; i++)
            hData[keyCount - 1 - i] = KeyStates[i];
        startNewSession();
        _specialChar.clear();
        _typingStates.clear();
        _mixedDecider.forgetLast();
        hMacroKey.clear();
        hCode = vWillProcess;
        hBPC = backspaceCount;
        hNCC = keyCount;
        hExt = 0;
        return true;
    }
    Byte backspaceCount = (Byte)(_index + spaces), keyCount = (Byte)(_stateIndex + spaces);
    for (i = 0; i < _stateIndex; i++)
        hData[keyCount - 1 - i] = KeyStates[i];
    for (i = 0; i < spaces; i++)
        hData[i] = KEY_SPACE;
    startNewSession();
    _spaceCount = 0;
    _specialChar.clear();
    _typingStates.clear();
    _mixedDecider.forgetLast();
    hMacroKey.clear();
    hCode = vWillProcess;
    hBPC = backspaceCount;
    hNCC = keyCount;
    hExt = 0;
    return true;
}

void vStartSentence() {
    if (vKeyActiveConfig().upperCaseFirstChar) {
        _upperCaseStatus = 2;
    }
}

bool checkQuickConsonant() {
    if (_index <= 1) return false;
    l = 0;
    if (_index > 0) {
        if (vKeyActiveConfig().quickStartConsonant && _index < MAX_BUFF &&
            _quickStartConsonant.find(CHR(0)) != _quickStartConsonant.end()) {
            //expansion needs one free slot; skip at MAX_BUFF so hNCC stays <= MAX_BUFF
            //and increment unconditionally below so every counted slot in hData is written
            hCode = vRestore;
            hBPC = _index;
            hNCC = _index + 1;
            _index++;
            //right shift
            for (i = _index-1; i >= 2; i--) {
                TypingWord[i] = TypingWord[i-1];
            }
            TypingWord[1] = _quickStartConsonant[CHR(0)][1] | ((TypingWord[0] & CAPS_MASK) && (TypingWord[2] & CAPS_MASK) ? CAPS_MASK : 0);
            TypingWord[0] = _quickStartConsonant[CHR(0)][0] | (TypingWord[0] & CAPS_MASK ? CAPS_MASK : 0);
            l = 1;;
        }
        if (vKeyActiveConfig().quickEndConsonant && _index < MAX_BUFF-1 &&
            (_index-2 >= 0 && !IS_CONSONANT(CHR(_index-2))) &&
            _quickEndConsonant.find(CHR(_index-1)) != _quickEndConsonant.end()) {
            //the expansion needs one free slot, so it does not apply at the buffer
            //cap (the _index < MAX_BUFF-1 condition above). The pair is read through
            //this iterator, never through operator[] with an index recomputed after
            //the increment below: when that increment used to be skipped at the cap,
            //the recomputed key was the second-to-last char - a vowel, never in the
            //map - and operator[] read element [1] of an empty vector (finding F4)
            const vector<Uint16>& quickEndPair = _quickEndConsonant.find(CHR(_index-1))->second;
            hCode = vRestore;
            if (l == 1) {
                hNCC++;
            } else {
                hBPC = 1;
                hNCC = 2;
            }
            _index++;
            TypingWord[_index-1] = quickEndPair[1] | (TypingWord[_index-2] & CAPS_MASK ? CAPS_MASK : 0);
            TypingWord[_index-2] = quickEndPair[0] | (TypingWord[_index-2] & CAPS_MASK ? CAPS_MASK : 0);
            
            l = 1;
        }
        if (l == 1) {
            _hasHandleQuickConsonant = true;
            for (i = _index - 1; i >= 0; i--) {
                hData[_index - 1 - i] = GET(TypingWord[i]);
            }
            return true;
        }
    }
    return false;
}
/*==========================================================================================================*/

void vEnglishMode(const vKeyEventState& state, const Uint16& data, const bool& isCaps, const bool& otherControlKey) {
    hCode = vDoNothing;
    if (state == vKeyEventState::MouseDown || (otherControlKey && !isCaps)) {
        hMacroKey.clear();
    } else if (data == KEY_SPACE || isMacroBoundaryKey(data | (isCaps ? CAPS_MASK : 0))) {
        if (!_hasHandledMacro && findMacroAtWordEnd()) {
            hCode = vReplaceMaro;
            hMacroKey.clear();
        }
        if (data == KEY_SPACE || data == KEY_RETURN)
            hMacroKey.clear();
        else
            hMacroKey.push_back(data | (isCaps ? CAPS_MASK : 0));
    } else if (data == KEY_DELETE) {
        if (hMacroKey.size() > 0) {
            hMacroKey.pop_back();
        }
    } else {
        if (isWordBreak(vKeyEvent::Keyboard, state, data) &&
            std::find(_charKeyCode.begin(), _charKeyCode.end(), data) == _charKeyCode.end()) {
            hMacroKey.clear();
        } else {
            hMacroKey.push_back(data | (isCaps ? CAPS_MASK : 0));
        }
    }
}

void vKeyHandleEvent(const vKeyEvent& event,
                     const vKeyEventState& state,
                     const Uint16& data,
                     const vKeyConfig& config,
                     const Uint8& capsStatus,
                     const bool& otherControlKey) {
	vKeySetConfig(config);
    _isCaps = (capsStatus == 1 || //shift
               capsStatus == 2); //caps lock
    if (data == KEY_ESC && state == KeyDown && vKeyActiveConfig().restoreOnEscape && !otherControlKey && restoreRawKeys())
        return;
#if _WIN32
    if (event == Keyboard && state == KeyDown && data == VK_CAPITAL) {
        hCode = vDoNothing; hBPC = 0; hNCC = 0; hExt = 1;
        if (_index > 0 || !_specialChar.empty()) {
            _specialChar.clear(); _typingStates.clear(); hMacroKey.clear();
            _spaceCount = 0; startNewSession();
        }
        return;
    }
#endif
#if _WIN32
    //volume and play keys touch neither the text nor the caret: the word goes on
    if (event == Keyboard && data >= VK_VOLUME_MUTE && data <= VK_MEDIA_PLAY_PAUSE) {
        hCode = vDoNothing; hBPC = 0; hNCC = 0; hExt = 0;
        return;
    }
    const bool numpadDigit = data >= VK_NUMPAD0 && data <= VK_NUMPAD9;
#else
    const bool numpadDigit = false;
#endif
    bool wordBreak = isWordBreak(event, state, data);
    bool numBreak = IS_NUMBER_KEY(data) && capsStatus == 1;
    _apostropheBreak = event == vKeyEvent::Keyboard && data == KEY_QUOTE && capsStatus != 1;
    if (vKeyActiveConfig().mixedEnglish && _index > 0) {
        if ((data == KEY_MINUS && capsStatus == 1) || (data == KEY_2 && capsStatus == 1)) {
            //"_ko_": the underscore closes a shortcut that another one opened
            const bool closesMacro = data == KEY_MINUS && vKeyActiveConfig().useMacro && !_hasHandledMacro &&
                hMacroKey.size() > 1 && hMacroKey[0] == (KEY_MINUS | CAPS_MASK) && findMacroAtWordEnd();
            wordBreak = closesMacro;
            numBreak = false;
        }
    }
    if (numBreak
        || otherControlKey || wordBreak || (_index == 0 && (IS_NUMBER_KEY(data) || numpadDigit))) {
        hCode = vDoNothing;
        hBPC = 0;
        hNCC = 0;
        hExt = 1; //word break
        
        //check macro feature
        if (vKeyActiveConfig().useMacro && event == vKeyEvent::Keyboard && isMacroBoundaryKey(data | (capsStatus == 1 ? CAPS_MASK : 0)) &&
            !_hasHandledMacro && findMacroAtWordEnd()) {
            hCode = vReplaceMaro;
            hMacroKey.clear(); //the next name starts after this boundary
            _hasHandledMacro = true;
        } else if (_spaceCount > 0) {
            //the space already settled the word: rewriting it now would count one
            //backspace too few ("this" + space + Enter gave "tthis")
        } else if ((vKeyActiveConfig().quickStartConsonant || vKeyActiveConfig().quickEndConsonant) && !tempDisableKey && isQuickConsonantBreakCode(data) && checkQuickConsonant()) {
            //a quick consonant was spelled out; when there was none, the word is settled as usual below
        } else if (!_hasHandledMacro && event != vKeyEvent::Mouse &&
                   (wordBreak || numBreak) &&
                   checkSyllableGate(vRestoreAndStartNewSession)) {
            //converted syllable not in inventory: raw keys back
        } else if (vKeyActiveConfig().mixedEnglish && !_hasHandledMacro && event != vKeyEvent::Mouse &&
                   (wordBreak || numBreak) &&
                   checkMixedEnglish(vRestoreAndStartNewSession, false)) {
            //an English word got its keys back, maybe the word before it changed too
        } else if (vKeyActiveConfig().restoreIfWrongSpelling && (isWordBreak(event, state, data) || (IS_NUMBER_KEY(data) && capsStatus == 1))) { //restore key if wrong spelling with break-key, also @ ! # ...
            if (!tempDisableKey && vKeyActiveConfig().checkSpelling) {
                checkSpelling(true); //force check spelling
            }
            if (tempDisableKey && !checkRestoreIfWrongSpelling(vRestoreAndStartNewSession)) {
                hCode = vDoNothing;
            }
        }
        
        //only a space may come between two words read together
        //a click or a Ctrl/Alt chord (Ctrl+T, Ctrl+L, Alt+D, Ctrl+A...): the caret may be somewhere
        //else now, maybe in another field, so the words before must not steer the next one
        if (event == vKeyEvent::Mouse || otherControlKey) {
            _mixedDecider.forgetAll();
            _lastWord.known = false;
        }
        else
            _mixedDecider.forgetLast();
        
        _isCharKeyCode = state == KeyDown && std::find(_charKeyCode.begin(), _charKeyCode.end(), data) != _charKeyCode.end();
        if (!_isCharKeyCode) { //clear all line cache
            _specialChar.clear();
            _typingStates.clear();
        } else { //check and save current word
            if (_spaceCount > 0) {
                saveWord(KEY_SPACE, _spaceCount);
                _spaceCount = 0;
            } else {
                saveWord();
            }
            _specialChar.push_back(data | (_isCaps ? CAPS_MASK : 0));
            hExt = 3;//normal word
        }
        
        if (hCode == vDoNothing) {
            startNewSession();
        } else if (hCode == vReplaceMaro || _hasHandleQuickConsonant) {
            _index = 0;
        }
        
        //insert key for macro function
        if (vKeyActiveConfig().useMacro) {
            if (_isCharKeyCode) {
                if (hCode == vRestoreAndStartNewSession && hBPC <= hMacroKey.size()) { //the keys that came back are what is shown now
                    hMacroKey.resize(hMacroKey.size() - hBPC);
                    for (i = hNCC; i > 0; i--)
                        hMacroKey.push_back(hData[i - 1]);
                }
                hMacroKey.push_back(data | (_isCaps ? CAPS_MASK : 0));
            } else {
                hMacroKey.clear();
            }
        }
        
        if (event == vKeyEvent::Mouse) {
            //a click repositions the caret to an unknown place, maybe
            //mid-word: it never starts a sentence, so it disarms the
            //capitalization a foreground commit just armed. Window
            //switches without a click (Alt-Tab) keep the armed status.
            _upperCaseStatus = 0;
        } else if (vKeyActiveConfig().upperCaseFirstChar) {
            if (data == KEY_DOT || (capsStatus == 1 && (data == KEY_SLASH || data == KEY_1))) //. ? !
                _upperCaseStatus = 1;
            else if (data == KEY_ENTER) //KEY_RETURN aliases KEY_ENTER on Windows and Linux.
                _upperCaseStatus = 2;
            else
                _upperCaseStatus = 0;
        }
    } else if (data == KEY_SPACE) {
        if (!tempDisableKey && vKeyActiveConfig().checkSpelling) {
            checkSpelling(true); //force check spelling
        }
        if (_spaceCount > 0) {
            _mixedDecider.forgetLast();
        }
        if (vKeyActiveConfig().useMacro && !_hasHandledMacro && findMacroAtWordEnd()) { //macro
            hCode = vReplaceMaro;
            _spaceCount++;
            _hasHandledMacro = true;
        } else if ((vKeyActiveConfig().quickStartConsonant || vKeyActiveConfig().quickEndConsonant) && !tempDisableKey && checkQuickConsonant()) {
            _spaceCount++;
        } else if (!_hasHandledMacro && _spaceCount == 0 && checkSyllableGate(vRestore)) { //converted syllable not in inventory: raw keys back
            _spaceCount++;
        } else if (vKeyActiveConfig().mixedEnglish && !_hasHandledMacro && _spaceCount == 0 && checkMixedEnglish(vRestore, true)) { //an English word gets its keys back
            _spaceCount++;
        } else if (vKeyActiveConfig().restoreIfWrongSpelling && tempDisableKey && !_hasHandledMacro) { //restore key if wrong spelling
            if (!checkRestoreIfWrongSpelling(vRestore)) {
                hCode = vDoNothing;
            }
            _spaceCount++;
        } else { //do nothing with SPACE KEY
            hCode = vDoNothing;
            _spaceCount++;
        }
        if (vKeyActiveConfig().useMacro) {
            hMacroKey.clear();
        }
        if (vKeyActiveConfig().upperCaseFirstChar && _upperCaseStatus == 1) {
            _upperCaseStatus = 2;
        }
        //save word
        if (_spaceCount == 1) {
            if (_specialChar.size() > 0) {
                saveSpecialChar();
            } else {
                saveWord();
            }
        }
    } else if (data == KEY_DELETE) {
        hCode = vDoNothing;
        hExt = 2; //delete
        _mixedDecider.forgetLast();
        if (_specialChar.size() > 0) {
            _specialChar.pop_back();
            if (_specialChar.size() == 0) {
                restoreLastTypingState();
            }
        } else if (_spaceCount > 0) { //previous char is space
            _spaceCount--;
            if (_spaceCount == 0) { //restore word
                restoreLastTypingState();
            }
        } else {
            if (_index > 0 && _rawKeys.size() > 0 && _rawKeys.size() <= MAX_BUFF && _longWordHelper.size() == 0) {
                dropKeysOfLastLetter();
            } else {
                if (_stateIndex > 0) {
                    _stateIndex--;
                }
                if (_rawKeys.size() > 0) {
                    _rawKeys.pop_back();
                }
            }
            if (_index > 0){
                _index--;
                if (_longWordHelper.size() > 0) {
                    //right shift
                    for (i = MAX_BUFF - 1; i > 0; i--) {
                        TypingWord[i] = TypingWord[i-1];
                    }
                    TypingWord[0] = _longWordHelper.back();
                    _longWordHelper.pop_back();
                    _index++;
                }
                if (vKeyActiveConfig().checkSpelling)
                    checkSpelling();
            }
            if (vKeyActiveConfig().useMacro && hMacroKey.size() > 0) {
                hMacroKey.pop_back();
            }
            
            hBPC = 0;
            hNCC = 0;
            hExt = 2; //delete key
            if (_index == 0) {
                startNewSession();
                _specialChar.clear();
                restoreLastTypingState();
            } else { //August 23rd continue check grammar
                checkGrammar(1);
            }
        }
    } else { //START AND CHECK KEY
        if (_index == 0)
            _hasHandledMacro = false; //a new word: a macro fired at the boundary before it does not cover it
        if (_spaceCount > 0) {
            hBPC = 0;
            hNCC = 0;
            hExt = 0;
            startNewSession();
            //continute save space
            saveWord(KEY_SPACE, _spaceCount);
            _spaceCount = 0;
        } else if (_specialChar.size() > 0) {
            saveSpecialChar();
        }

        insertState(data, _isCaps); //save state
        _rawKeys.push_back(data | (_isCaps ? CAPS_MASK : 0));

        //English restore (owner ruling 2026-12-10, refined 2026-12-22): with
        //freeMark off, a tone key followed by another letter is English
        //("test") or Vietnamese with the tone before the coda ("casch" is
        //cách). The word is settled at its break (toneMidWordIsEnglish),
        //or as soon as no Vietnamese word can come of it (below). In mixed
        //mode the decider settles it, reading a listed English word as typed
        //(checkMixedEnglish).
        //A restore puts the raw keys back and keeps the rest of the word
        //literal. A word already carrying a shape mark is
        //Vietnamese-shaped and stays converted ("dduowjc" is được, tone
        //before the coda). Exempt, by disposition: the Telex undo idioms
        //(z removes the mark, a doubled tone key undoes it - "asz",
        //"ass", "tesst" keep current behavior) and the LiteralK k-coda
        //("desk" is dék). A doubled tone key followed by a vowel is
        //plain English typing, not the idiom ("message", "office"):
        //the undo stands for one key, then the raw word comes back.
        bool englishRestored = false;
        if (!vKeyActiveConfig().freeMark && vKeyActiveConfig().inputType != vVNI &&
            !_englishRestoreLatch && _rawKeys.size() >= 2) {
            Uint16 typed = keyCodeToCharacter(data);
            bool isLetter = (typed >= 'a' && typed <= 'z') || (typed >= 'A' && typed <= 'Z');
            Uint16 prevKey = (Uint16)(_rawKeys[_rawKeys.size() - 2] & CHAR_MASK);
            bool hasTone = false, hasShape = false;
            for (i = 0; i < _index; i++) {
                if (TypingWord[i] & MARK_MASK)
                    hasTone = true;
                if (TypingWord[i] & (TONE_MASK | TONEW_MASK))
                    hasShape = true; //đ too: its stroke is TONE_MASK on KEY_D
            }
            bool fire = false;
            if (_englishUndoPending) {
                _englishUndoPending = false;
                //vowel after a doubled-mark undo: English, restore raw.
                //A consonant keeps the idiom ("tesst" is test).
                fire = isLetter && (data == KEY_A || data == KEY_E || data == KEY_I ||
                                    data == KEY_O || data == KEY_U || data == KEY_Y);
            } else if (isLetter && IS_MARK_KEY(prevKey) && hasTone && !hasShape &&
                       !IS_KEY_Z(data) && data != KEY_K) {
                if (data == prevKey)
                    _englishUndoPending = true; //doubled tone key: idiom undoes first
                else if (!_toneWasLast)
                    _toneMidWord = true; //"test" or "casch": settled at the word break

            }
            if (fire && _rawKeys.size() <= MAX_BUFF) { //longer than the buffers it is copied to: leave the word
                //restore from the raw key history, not KeyStates: a
                //doubled-mark undo already dropped its key from
                //KeyStates, and both letters must come back
                _englishRestoreLatch = true;
                englishRestored = true;
                putKeptToneKeysBack();
                hCode = vWillProcess;
                hBPC = _index;
                hNCC = (Byte)_rawKeys.size();
                hExt = 3; //normal key
                for (i = 0; i < (int)_rawKeys.size(); i++) {
                    TypingWord[i] = KeyStates[i] = _rawKeys[i];
                    hData[_rawKeys.size() - 1 - i] = TypingWord[i];
                }
                _index = _stateIndex = (Byte)_rawKeys.size();
            }
        }

        const Byte screenBefore = _index;
        const bool toneStoodInForDeleted = _toneKeptByDelete; //then the key replaces one Backspace dropped
        if (englishRestored) {
            //the packet above already carries the whole raw word
        } else if (isToneTypedAgain(data)) {
            _toneJustKept = true;
            hCode = vWillProcess; //the key is taken, the word on screen stays
            hBPC = 0;
            hNCC = 0;
            hExt = 3;
            _rawKeys.pop_back();
            _stateIndex--;
            while (!_keptToneKeys.empty() && _keptToneKeys.back().first > _rawKeys.size())
                _keptToneKeys.pop_back(); //Backspace took the letters around it
            if (!toneStoodInForDeleted)
                _keptToneKeys.emplace_back(_rawKeys.size(), data | (_isCaps ? CAPS_MASK : 0));
            return;
        } else if (!IS_SPECIALKEY(data) || tempDisableKey || _englishRestoreLatch) { //do nothing
            if (vKeyActiveConfig().quickTelex && _index >= 2 && _rawKeys.size() >= 3 &&
                (_rawKeys[_rawKeys.size() - 2] & CHAR_MASK) == data &&
                (_rawKeys[_rawKeys.size() - 3] & CHAR_MASK) == data &&
                _quickTelex.find(data) != _quickTelex.end() &&
                CHR(_index - 1) == _quickTelex[data][1] &&
                CHR(_index - 2) == _quickTelex[data][0]) {
                //undo quick telex on third repeat: e.g. pp -> ph, third p -> pp
                hCode = vWillProcess;
                hBPC = 2;
                hNCC = 2;
                hData[1] = data | (_rawKeys[_rawKeys.size() - 2] & CAPS_MASK);
                hData[0] = data | (_isCaps ? CAPS_MASK : 0);
                TypingWord[_index - 2] = hData[1];
                TypingWord[_index - 1] = hData[0];
                return;
            } else if (vKeyActiveConfig().quickTelex && IS_QUICK_TELEX_KEY(data)) {
                handleQuickTelex(data, _isCaps);
                return;
            } else {
                hCode = vDoNothing;
                hBPC = 0;
                hNCC = 0;
                hExt = 3; //normal key
                insertKey(data, _isCaps);
            }
        } else { //check and update key
            //restore state
            hCode = vDoNothing;
            hExt = 3; //normal key
            handleMainKey(data, _isCaps);
        }

        if (!IS_KEY_D(data) && !_englishRestoreLatch) {
            if (hCode == vDoNothing) {
                checkGrammar(-1);
            } else {
                checkGrammar(0);
            }
        }
        
        if (hCode == vRestore) {
            insertKey(data, _isCaps);
            _stateIndex--;
        }

        //a tone key sat mid-word and this letter leaves no Vietnamese word
        //to finish ("arpo", "phase"): the raw keys come back now, not at the
        //break, and the rest of the word stays literal
        if (_toneMidWord && !_englishRestoreLatch && !englishRestored &&
            _rawKeys.size() <= MAX_BUFF && _rawKeys.size() < 255) {
            const bool savedDisable = tempDisableKey;
            checkSpelling(true);
            const bool invalid = tempDisableKey;
            tempDisableKey = savedDisable;
            if (invalid) {
                _englishRestoreLatch = true;
                putKeptToneKeysBack();
                hCode = vWillProcess;
                hBPC = screenBefore;
                hNCC = (Byte)_rawKeys.size();
                hExt = 3; //normal key
                for (i = 0; i < (int)_rawKeys.size(); i++) {
                    TypingWord[i] = KeyStates[i] = _rawKeys[i];
                    hData[_rawKeys.size() - 1 - i] = TypingWord[i];
                }
                _index = _stateIndex = (Byte)_rawKeys.size();
            }
        }
        
        //insert or replace key for macro feature
        if (vKeyActiveConfig().useMacro) {
            if (hCode == vDoNothing && IS_BRACKET_KEY(data) && _index > 0 && CHR(_index - 1) == data &&
                !_hasHandledMacro && findMacroAtWordEnd()) {
                //the bracket stayed a bracket (Telex did not make it ơ/ư): it closes
                //the word like any other punctuation, and the macro before it expands
                hCode = vReplaceMaro;
                _hasHandledMacro = true;
                _index = 0;
                _stateIndex = 0;
                _rawKeys.clear();
                tempDisableKey = false;
                _longWordHelper.clear();
                _specialChar.clear();
                _typingStates.clear();
                hMacroKey.clear();
                hMacroKey.push_back(data | (_isCaps ? CAPS_MASK : 0));
            } else if (hCode == vDoNothing) {
                hMacroKey.push_back(data | (_isCaps ? CAPS_MASK : 0));
            } else if (hCode == vWillProcess || hCode == vRestore) {
                //the word on screen is TypingWord now: take the old one out and copy it whole.
                //A lone w or bracket that became ư or ơ replaces nothing, a doubled key
                //leaves its letter behind, so the packet's counts do not say what to copy
                hMacroKey.resize(hMacroKey.size() - std::min<size_t>(screenBefore, hMacroKey.size()));
                for (i = 0; i < _index; i++) {
                    hMacroKey.push_back(TypingWord[i]);
                }
            }
        }
        
        if (vKeyActiveConfig().upperCaseFirstChar) {
            if (_index == 1 && _upperCaseStatus == 2) {
                upperCaseFirstCharacter();
            }
            _upperCaseStatus = 0;
        }
        
        //case [ ]
        if (IS_BRACKET_KEY(data) && (( IS_BRACKET_KEY((Uint16)hData[0])) || vKeyActiveConfig().inputType == vSimpleTelex1 || vKeyActiveConfig().inputType == vSimpleTelex2)) {
            if (_index - (hCode == vWillProcess ? hBPC : 0) > 0) {
                _index--;
                saveWord();
            }
            _index = 0;
            tempDisableKey = false;
            _stateIndex = 0;
            _rawKeys.clear();
            hExt = 3;
            _specialChar.push_back(data | (_isCaps ? CAPS_MASK : 0));
        }
    }
    
    //Debug
    //cout<<"index "<<(int)_index<< ", stateIndex "<<(int)_stateIndex<<", word "<<_typingStates.size()<<", long word "<<_longWordHelper.size()<< endl;
    //cout<<"backspace "<<(int)hBPC<<endl;
    //cout<<"new char "<<(int)hNCC<<endl<<endl;
}
