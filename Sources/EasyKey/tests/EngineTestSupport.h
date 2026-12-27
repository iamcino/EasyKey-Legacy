// Shared test driver. Test-only; no product code.
#pragma once
//
//  EngineTests.cpp
//  EasyKey
//  Copyright (C) 2026 Cino
//  SPDX-License-Identifier: GPL-3.0-only
//
//  Unit tests for the shared typing engine: feed key strokes into
//  vKeyHandleEvent and check the text an application would end up with.
//

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <tuple>
#include <vector>
#include "../engine/Engine.h"
#include "../engine/ConvertTool.h"
#include "../engine/MixedWords.h"
#include "../app-core/GameModeState.h"
#include "../app-core/PasswordState.h"
#include "../app-core/ExeName.h"
#include "../app-core/VersionInfo.h"
#include "../app-core/AppProfileState.h"
#include "../app-core/ImeGate.h"
#include "../app-core/CmdLineToken.h"
#include "../app-core/DebugLogTtl.h"
#include "../app-core/DefaultGames.h"

//engine settings: the engine now takes a vKeyConfig on every vKeyHandleEvent
//call (see Engine.h). The suite keeps one shared config, initialized with the
//values these tests have always run with (not the app defaults), and cases
//adjust fields on it between runs.
inline vKeyConfig& testCfg() {
    static vKeyConfig c = [] {
        vKeyConfig cfg;
        cfg.language = 1;
        cfg.mixedEnglish = 0;
        cfg.mixedFixLast = 0;
        cfg.inputType = 0;
        cfg.freeMark = 0;
        cfg.codeTable = 0;
        cfg.checkSpelling = 1;
        cfg.useModernOrthography = 1;
        cfg.quickTelex = 0;
        cfg.switchKeyStatus = 0;
        cfg.restoreIfWrongSpelling = 1;
        cfg.fixRecommendBrowser = 0;
        cfg.useMacro = 0;
        cfg.useMacroInEnglishMode = 0;
        cfg.autoCapsMacro = 0;
        cfg.useSmartSwitchKey = 0;
        cfg.upperCaseFirstChar = 0;
        cfg.allowConsonantZFWJ = 0;
        cfg.quickStartConsonant = 0;
        cfg.quickEndConsonant = 0;
        cfg.rememberCode = 0;
        cfg.otherLanguage = 0;
        cfg.restoreOnEscape = 1;
        cfg.passwordFieldBypass = 1;
        return cfg;
    }();
    return c;
}

inline vKeyHookState* pData;
inline int failures = 0;
inline int total = 0;

inline Uint16 charToKeyCode(char c) {
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    switch (c) {
        case 'A': return KEY_A; case 'B': return KEY_B; case 'C': return KEY_C; case 'D': return KEY_D;
        case 'E': return KEY_E; case 'F': return KEY_F; case 'G': return KEY_G; case 'H': return KEY_H;
        case 'I': return KEY_I; case 'J': return KEY_J; case 'K': return KEY_K; case 'L': return KEY_L;
        case 'M': return KEY_M; case 'N': return KEY_N; case 'O': return KEY_O; case 'P': return KEY_P;
        case 'Q': return KEY_Q; case 'R': return KEY_R; case 'S': return KEY_S; case 'T': return KEY_T;
        case 'U': return KEY_U; case 'V': return KEY_V; case 'W': return KEY_W; case 'X': return KEY_X;
        case 'Y': return KEY_Y; case 'Z': return KEY_Z;
        case '0': return KEY_0; case '1': return KEY_1; case '2': return KEY_2; case '3': return KEY_3;
        case '4': return KEY_4; case '5': return KEY_5; case '6': return KEY_6; case '7': return KEY_7;
        case '8': return KEY_8; case '9': return KEY_9;
        case ' ': return KEY_SPACE;
        case '<': return KEY_DELETE; //backspace
        case '~': return KEY_ESC;
        case '.': return KEY_DOT;
        case '?': return KEY_SLASH; //with Shift
        case '!': return KEY_1; //with Shift
        case '@': return KEY_2; //with Shift
        case '_': return KEY_MINUS; //with Shift
        case '-': return KEY_MINUS;
        case ':': return KEY_SEMICOLON; //with Shift
        case ';': return KEY_SEMICOLON;
        case '/': return KEY_SLASH;
        case ',': return KEY_COMMA;
        case '\'': return KEY_QUOTE;
        case '"': return KEY_QUOTE; //with Shift
    }
    return 0;
}

inline wchar_t keyCodeToChar(Uint32 data) {
    Uint16 key = (Uint16)data;
    const char* letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
    for (const char* p = letters; *p; p++) {
        if (charToKeyCode(*p) == key) {
            if (*p >= 'A' && *p <= 'Z' && !(data & CAPS_MASK))
                return (wchar_t)(*p - 'A' + 'a');
            return (wchar_t)*p;
        }
    }
    return L'?';
}

//apply engine output the same way the Windows hook does (Unicode code table, send key step by step)
inline void sendKeyCode(wstring& text, Uint32 data) {
    if (data & CHAR_CODE_MASK)
        text += (wchar_t)(Uint16)data;
    else if (keyCodeToCharacter(data))
        text += (wchar_t)keyCodeToCharacter(data); //like the Windows hook: punctuation, Shift + digit
    else
        text += keyCodeToChar(data);
}

inline wstring typeKeysWith(const string& keys, const vKeyConfig& config);
inline wstring typeKeys(const string& keys) { return typeKeysWith(keys, testCfg()); }

inline wstring typeKeysWith(const string& keys, const vKeyConfig& config) {
    startNewSession();
    wstring text;
    for (char c : keys) {
        Uint16 keyCode = charToKeyCode(c);
        bool isPunctuation = c == '.' || c == '?' || c == '!' || c == '@';
        bool isCaps = (c >= 'A' && c <= 'Z') || c == '?' || c == '!' || c == '@' || c == '_' || c == ':' || c == '"';
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyCode, config, isCaps ? 1 : 0, false);
        if (pData->code == vDoNothing) {
            //the key is passed through to the application
            if (keyCode == KEY_DELETE) {
                if (!text.empty()) text.pop_back();
            } else if (keyCode == KEY_ESC) {
                text += L'|'; //Esc reached the application
            } else if (keyCodeToCharacter(keyCode | (isCaps ? CAPS_MASK : 0))) {
                text += (wchar_t)keyCodeToCharacter(keyCode | (isCaps ? CAPS_MASK : 0));
            } else if (isPunctuation) {
                text += (wchar_t)c;
            } else {
                text += keyCodeToChar(keyCode | (isCaps ? CAPS_MASK : 0));
            }
        } else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
            for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
                text.pop_back();
            for (int i = pData->newCharCount - 1; i >= 0; i--)
                sendKeyCode(text, pData->charData[i]);
            if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession)
                sendKeyCode(text, keyCode | (isCaps ? CAPS_MASK : 0));
            if (pData->code == vRestoreAndStartNewSession)
                startNewSession();
        }
    }
    return text;
}

inline string toUtf8(const wstring& s) {
    string out;
    for (wchar_t wc : s) {
        Uint32 c = (Uint32)wc;
        if (c < 0x80) {
            out += (char)c;
        } else if (c < 0x800) {
            out += (char)(0xC0 | (c >> 6));
            out += (char)(0x80 | (c & 0x3F));
        } else {
            out += (char)(0xE0 | (c >> 12));
            out += (char)(0x80 | ((c >> 6) & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        }
    }
    return out;
}

inline void expectTyping(const char* inputName, const string& keys, const wstring& expected) {
    total++;
    wstring actual = typeKeys(keys);
    if (actual != expected) {
        failures++;
        printf("FAIL [%s] \"%s\": expected \"%s\", got \"%s\"\n", inputName, keys.c_str(),
               toUtf8(expected).c_str(), toUtf8(actual).c_str());
    }
}


//Package 0 (MixedModeDecider characterization): drive a key string with an
//explicit config and capture the hook packet published at one event index,
//so a test can pin the exact boundary packet (code, backspaces, new chars),
//not just the final screen text. The applicator mirrors typeKeysWith.
inline int g_pktTuple[4] = {0, 0, 0, 0};
inline bool g_pktCaptured = false;

inline wstring driveCapture(const string& keys, const vKeyConfig& config, int captureIndex) {
    startNewSession();
    wstring text;
    g_pktCaptured = false;
    int eventIndex = 0;
    for (char c : keys) {
        Uint16 keyCode = charToKeyCode(c);
        bool isPunctuation = c == '.' || c == '?' || c == '!' || c == '@';
        bool isCaps = (c >= 'A' && c <= 'Z') || c == '?' || c == '!' || c == '@' || c == '_' || c == ':' || c == '"';
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, keyCode, config, isCaps ? 1 : 0, false);
        if (eventIndex == captureIndex) {
            g_pktTuple[0] = pData->code;
            g_pktTuple[1] = pData->extCode;
            g_pktTuple[2] = pData->backspaceCount;
            g_pktTuple[3] = pData->newCharCount;
            g_pktCaptured = true;
        }
        eventIndex++;
        if (pData->code == vDoNothing) {
            if (keyCode == KEY_DELETE) {
                if (!text.empty()) text.pop_back();
            } else if (keyCode == KEY_ESC) {
                text += L'|';
            } else if (keyCodeToCharacter(keyCode | (isCaps ? CAPS_MASK : 0))) {
                text += (wchar_t)keyCodeToCharacter(keyCode | (isCaps ? CAPS_MASK : 0));
            } else if (isPunctuation) {
                text += (wchar_t)c;
            } else {
                text += keyCodeToChar(keyCode | (isCaps ? CAPS_MASK : 0));
            }
        } else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
            for (int i = 0; i < pData->backspaceCount && !text.empty(); i++)
                text.pop_back();
            for (int i = pData->newCharCount - 1; i >= 0; i--)
                sendKeyCode(text, pData->charData[i]);
            if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession)
                sendKeyCode(text, keyCode | (isCaps ? CAPS_MASK : 0));
            if (pData->code == vRestoreAndStartNewSession)
                startNewSession();
        }
    }
    return text;
}

inline void expectPacket(const char* name, const string& keys, const vKeyConfig& config, int captureIndex,
                         int code, int bs, int nc) {
    total++;
    driveCapture(keys, config, captureIndex);
    if (!g_pktCaptured || g_pktTuple[0] != code || g_pktTuple[2] != bs || g_pktTuple[3] != nc) {
        failures++;
        printf("FAIL [%s] \"%s\" event %d: expected packet (code %d, bs %d, nc %d), got (%d, %d, %d) captured=%d\n",
               name, keys.c_str(), captureIndex, code, bs, nc,
               g_pktTuple[0], g_pktTuple[2], g_pktTuple[3], (int)g_pktCaptured);
    }
}

inline void expectPacketCode(const char* name, const string& keys, const vKeyConfig& config, int captureIndex, int code) {
    total++;
    driveCapture(keys, config, captureIndex);
    if (!g_pktCaptured || g_pktTuple[0] != code) {
        failures++;
        printf("FAIL [%s] \"%s\" event %d: expected packet code %d, got %d captured=%d\n",
               name, keys.c_str(), captureIndex, code, g_pktTuple[0], (int)g_pktCaptured);
    }
}


inline void expectRobust(const char* name, bool ok) {
    total++;
    if (!ok) {
        failures++;
        printf("FAIL [%s]\n", name);
    }
}

void testTelex();
void testSyllableSweep();
void testBackspaceKeys();
void testMixed();
void testTrailingW();
void testMixedChar();
void testVNI();
void testConvert();
void testUtf8Conversion();
void testMacroSerialization();
void testMacroFileIO();
void testMacroBoundary();
void testMacroApostrophe();
void testEnglishRestore();
void testGameMode();
void testPasswordField();
void testVersionInfo();
void testParserRobustness();
void testParserTruncation();
void testQuickEndConsonant();
void testQuickStartConsonantCap();
void testCodeTableInvariants();
void testMixedWordsParser();
void testSaveDataLimits();
void testGameModeState();
void testGameModeStateExtended();
void testTftRollKey();
void testPasswordState();
void testConfigIndependence();
void testConfigStoredCopy();
int renderWords();
void testAppProfileState();
void testCmdLineToken();
void testDebugLogTtl();
void testImeGate();
void testDefaultGames();
void testLiteralK();
void testCapsLock();
void runBugC2Tests();
void testFreeMarkEquivalence();
void testVniRepeatedTone();
void testToneCorrection();
void testEnglishByPunctuation();
