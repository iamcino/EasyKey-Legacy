/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

Based on OpenKey - The Cross platform Open source Vietnamese
Keyboard application.
Copyright (C) 2019 Mai Vu Tuyen
Contact: maivutuyen.91@gmail.com
Github: https://github.com/tuyenvm/OpenKey

SPDX-License-Identifier: GPL-3.0-only

This file is part of EasyKey, a modified version of OpenKey,
released under the GNU General Public License version 3.
See LICENSE and NOTICE.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "AppDelegate.h"
#include "GameCandidateFinder.h"
#include "../../../app-core/GameModeState.h"
#include "../../../app-core/SettingsGroupState.h"
#include "../../../app-core/PasswordState.h"
#include "../../../app-core/ExeName.h"
#include "../../../app-core/DefaultGames.h"
#include "../../../app-core/ExcludedApps.h"
#include "../../../app-core/AppProfileState.h"
#include "../../../app-core/PacketDelivery.h"
#include "../../../app-core/ImeGate.h"
#include "../../../app-core/DebugLogTtl.h"
#include "SystemTrayHelper.h"
#include "../../../app-core/HeldKeyQueue.h"
#include "../../../app-core/HeldKeyAdmit.h"
#include "../../../app-core/EntryVkRead.h"
#ifdef EASYKEY_HOOK_PROFILE
#include "HookProfile.h"
#endif

static_assert(kEntryFlagInjected == LLKHF_INJECTED, "kEntryFlagInjected must be LLKHF_INJECTED");
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <memory>
#include <ole2.h>
#include <UIAutomation.h>
#include <oleacc.h>

#pragma comment(lib, "imm32")
#pragma comment(lib, "oleacc.lib")
#define IMC_GETOPENSTATUS 0x0005

#define MASK_SHIFT				0x01
#define MASK_CONTROL			0x02
#define MASK_ALT				0x04
#define MASK_CAPITAL			0x08
#define MASK_NUMLOCK			0x10
#define MASK_WIN				0x20
#define MASK_SCROLL				0x40

#define OTHER_CONTROL_KEY (_flag & MASK_ALT) || (_flag & MASK_CONTROL)
#define DYNA_DATA(macro, pos) (macro ? pData->macroData[pos] : pData->charData[pos])
#define EMPTY_HOTKEY 0xFE0000FE

//tag for events sent by EasyKey itself; other software (keyboard filter drivers, security suites)
//may set dwExtraInfo on real key events, so only skip events carrying this exact value
#define EASYKEY_EXTRA_INFO 0x4F4B4559
//hold-and-reinject (app-core/HeldKeyQueue): keys held while the password probe
//was pending come back with one of these. ENGINE: process as typed input (the
//raw path still applies if the state is PENDING or PASSWORD again). RAW: pass
//untouched, past the engine
#define EASYKEY_REPLAY_ENGINE 0x4F4B5245
#define EASYKEY_REPLAY_RAW 0x4F4B5257
//TEST-ONLY (app-core/HeldKeyAdmit.h): HKCU\SOFTWARE\EasyKey\TestOnlyRigAdmitInjected = 1,
//read at hook install, default OFF. When ON, injected keys stamped EASYKEY_RIG_MARKER
//are admitted to hold-and-reinject like physical keys; nothing else changes
static bool s_rigAdmitInjected = false;
static ImeGate::ImeOpenCache s_imeCache;
static bool s_imeCacheMouseUp = false;

static vector<string> _chromiumBrowser = {
	"chrome.exe", "brave.exe", "msedge.exe"
};

extern int vSendKeyStepByStep;
extern int vShowOnStartUp;
extern int vShowSwitchFlyout;
extern int vSwitchInputType;
extern int vInputTypeHotKey;
extern int vRunWithWindows;
extern int vPasswordFieldBypass;
extern int vPasswordFieldUIA;

static HHOOK hKeyboardHook;
static HHOOK hMouseHook;
static DWORD _lastHookTick = 0; //last time either hook ran, see checkHooks
//key presses from a real keyboard, counted by the keyboard hook and by raw input, see onRawKeyboard
static DWORD _rawKeyDowns = 0, _hookKeyDowns = 0;
static HWINEVENTHOOK hSystemEvent;
static HWINEVENTHOOK hFocusEvent;
enum PasswordStateSource {
	PW_SRC_NONE = 0,
	PW_SRC_WIN32 = 1,
	PW_SRC_UIA = 2,
	PW_SRC_MSAA = 3
};

//app-core/PasswordState works with hand-named copies of these values and of
//enum PasswordState (Engine.h); pin the two sides together
static_assert(kStateNormal == PW_NORMAL && kStatePassword == PW_PASSWORD && kStatePending == PW_PENDING,
	"app-core/PasswordState state values must match enum PasswordState in Engine.h");
static_assert(kSourceNone == PW_SRC_NONE && kSourceWin32 == PW_SRC_WIN32,
	"app-core/PasswordState source values must match enum PasswordStateSource");
static_assert(kEntryVkEscape == VK_ESCAPE,
	"app-core/EntryVkRead escape must match VK_ESCAPE");


//the state word codec and the next-state decisions live in app-core/PasswordState
static std::atomic<uint32_t> _passwordStateWord{ makePasswordStateWord(PW_NORMAL, PW_SRC_NONE) };

static std::atomic<uint64_t> _probeGen{ 0 };
//the last generation whose probe answered "not a password" (worker stores it);
//only an answer for the current generation sends held keys through the engine
static std::atomic<uint64_t> _resolvedNotPasswordGen{ ~0ull };
//unarmed until the worker begins the attempt for _pendingDeadlineGen
static std::atomic<uint64_t> _pendingDeadlineTick{ kPasswordPendingDeadlineUnarmed };
static std::atomic<uint64_t> _pendingDeadlineGen{ kPasswordPendingNoGeneration };
//stall bound for the generation in _pendingStallGen, armed when the probe is
//scheduled: a pending state ends there even if the worker, still inside a
//cross-process call for an older generation, never begins this one
static std::atomic<uint64_t> _pendingStallTick{ kPasswordPendingDeadlineUnarmed };
static std::atomic<uint64_t> _pendingStallGen{ kPasswordPendingNoGeneration };
static std::atomic<bool> _passwordStateDirty{ false };
static HANDLE _probeThread = NULL;
//shared with the worker, which may outlive the 200 ms join while a cross-process
//call hangs: the events close once both sides are done with them
struct PasswordProbeEvents {
	HANDLE stop = CreateEvent(NULL, TRUE, FALSE, NULL);
	HANDLE wake = CreateEvent(NULL, FALSE, FALSE, NULL);
	PasswordProbeEvents() = default;
	PasswordProbeEvents(const PasswordProbeEvents&) = delete;
	PasswordProbeEvents& operator=(const PasswordProbeEvents&) = delete;
	~PasswordProbeEvents() {
		if (stop)
			CloseHandle(stop);
		if (wake)
			CloseHandle(wake);
	}
};
static std::shared_ptr<PasswordProbeEvents> _probeEvents;
//false once EasyKeyFree ran: the watchdogs must not put the hooks back while a
//last notice is still pumping messages
static bool s_hooksWanted = false;
static constexpr DWORD PW_WORKER_SHUTDOWN_TIMEOUT_MS = 200;
static void stopPasswordProbeWorker();
static void wakeHeldKeysFromWorker();
static void flushHeldRawForTeardown();
static KBDLLHOOKSTRUCT* keyboardData;
static MSLLHOOKSTRUCT* mouseData;
static vKeyHookState* pData;
static vector<Uint16> _syncKey;
static Uint32 _flag = 0, _lastFlag = 0, _privateFlag;
static bool _flagChanged = false, _isFlagKey;
static Uint16 _keycode;
static Uint16 _newChar, _newCharHi;

static vector<Uint16> _newCharString;
static Uint16 _newCharSize;
static bool _willSendControlKey = false;

static Uint16 _uniChar[2];
static int _i, _j, _k;
static Uint32 _tempChar;

static string macroText, macroContent;
static int _languageTemp = 0; //use for smart switch key
static AppProfileState _appProfileState;
static vector<Byte> savedSmartSwitchKeyData; ////use for smart switch key

static bool _hasJustUsedHotKey = false;
//the engine takes its settings as a vKeyConfig (engine/Engine.h); this layer
//keeps owning the settings as globals and copies them into one persistent
//config immediately before every engine call, so the engine always sees the
//latest values at the moment of the event (plan point 2)
static vKeyConfig _engineConfig;
static bool notepadInFront() {
	return _stricmp(EasyKeyHelper::getLastAppExecuteName().c_str(), "notepad.exe") == 0;
}

static const vKeyConfig& currentEngineConfig() {
	_engineConfig.language = vLanguage;
	_engineConfig.mixedEnglish = vMixedEnglish;
	_engineConfig.mixedFixLast = vMixedFixLast;
	_engineConfig.inputType = vInputType;
	_engineConfig.freeMark = vFreeMark;
	_engineConfig.codeTable = vCodeTable;
	_engineConfig.switchKeyStatus = vSwitchKeyStatus;
	_engineConfig.checkSpelling = vCheckSpelling;
	_engineConfig.useModernOrthography = vUseModernOrthography;
	_engineConfig.quickTelex = vQuickTelex;
	_engineConfig.restoreIfWrongSpelling = vRestoreIfWrongSpelling;
	_engineConfig.fixRecommendBrowser = vFixRecommendBrowser;
	_engineConfig.useMacro = vUseMacro;
	_engineConfig.useMacroInEnglishMode = vUseMacroInEnglishMode;
	_engineConfig.autoCapsMacro = vAutoCapsMacro;
	_engineConfig.useSmartSwitchKey = vUseSmartSwitchKey;
	_engineConfig.upperCaseFirstChar = vUpperCaseFirstChar;
	_engineConfig.allowConsonantZFWJ = vAllowConsonantZFWJ;
	_engineConfig.quickStartConsonant = vQuickStartConsonant;
	_engineConfig.quickEndConsonant = vQuickEndConsonant;
	_engineConfig.rememberCode = vRememberCode;
	_engineConfig.otherLanguage = vOtherLanguage;
	_engineConfig.restoreOnEscape = vRestoreOnEscape;
	_engineConfig.passwordFieldBypass = vPasswordFieldBypass;
	return _engineConfig;
}

//declared in stdafx.h: store the current settings in the engine before an
//entry point that runs outside a key event (macro load/edit, vEnglishMode),
//so it converts and decides with the user's settings, not a stale copy
void syncEngineConfig() {
	vKeySetConfig(currentEngineConfig());
}

static bool isKnownCodeTable(const int& code) {
	return code >= 0 && code < (int)EasyKeyManager::getTableCode().size();
}

//game mode, see isGameApp; the binding/chat state machine itself lives in
//app-core/GameModeState (this layer keeps the HWND mapping and the side effects)
static vector<string> _gameApps;
static vector<string> _disabledDefaultGames;

//apps EasyKey stays out of (password managers by default, see app-core/ExcludedApps):
//while one is in front, every key reaches it untouched, as in a password field.
//Set when a foreground window is committed and read by the hook; both run on the hook thread
static vector<string> _excludedApps;
static vector<string> _disabledDefaultExcludedApps;
static std::atomic<bool> _foregroundExcluded{ false };

//newline-separated exe names, same bytes gameApps has always used
static void loadExeNameList(LPCTSTR key, vector<string>& out) {
	DWORD size = 0;
	BYTE* data = EasyKeyHelper::getRegBinary(key, size);
	if (!data || size == 0)
		return;
	string list((char*)data, size), name;
	for (char c : list) {
		if (c == '\n' || c == '\r') {
			if (!name.empty() && name.length() <= MAX_PATH)
				out.push_back(name);
			name.clear();
		} else if ((unsigned char)c >= 32 && (unsigned char)c != 127) {
			name += c;
		}
	}
	if (!name.empty() && name.length() <= MAX_PATH)
		out.push_back(name);
}

static void saveExeNameList(LPCTSTR key, const vector<string>& names) {
	string list;
	for (const string& name : names)
		list += name + "\n";
	EasyKeyHelper::setRegBinary(key, (BYTE*)list.data(), (int)list.size());
}

static GameModeState _game;
static uint64_t gameWindowId(HWND hwnd) { return (uint64_t)(uintptr_t)hwnd; }
static HWND gameBoundHwnd() { return (HWND)(uintptr_t)_game.windowId; }
static string exeNameOfProcessId(DWORD processId);

static HANDLE _gameProcessHandle = NULL;
static DWORD _failedOpenProcessPid = 0;

static void closeGameProcessHandle() {
	if (_gameProcessHandle != NULL) {
		CloseHandle(_gameProcessHandle);
		_gameProcessHandle = NULL;
	}
	_failedOpenProcessPid = 0;
}

static void ensureGameProcessHandle(DWORD pid) {
	if (!pid || pid == GetCurrentProcessId())
		return;
	if (pid == _failedOpenProcessPid)
		return; // Point 1: Already failed for this PID, do not retry OpenProcess on every click/key!
	if (_gameProcessHandle != NULL && pid == _game.processId)
		return; // Already holding a valid handle for this PID

	if (_gameProcessHandle != NULL) {
		CloseHandle(_gameProcessHandle);
		_gameProcessHandle = NULL;
	}
	_gameProcessHandle = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (_gameProcessHandle == NULL) {
		_failedOpenProcessPid = pid;
	}
}

static bool isGameProcessAlive(bool boundWindowAlive) {
	if (_game.processId == 0)
		return false;
	if (_gameProcessHandle == NULL) {
		if (_failedOpenProcessPid == _game.processId) {
			// Review Point 2: Failed opening process before (anti-cheat/privilege),
			// do NOT retry OpenProcess on every key! Fallback to bound window alive.
			return boundWindowAlive;
		}
		_gameProcessHandle = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, _game.processId);
		if (_gameProcessHandle == NULL) {
			_failedOpenProcessPid = _game.processId;
			return boundWindowAlive;
		}
	}
	DWORD res = WaitForSingleObject(_gameProcessHandle, 0);
	if (res == WAIT_OBJECT_0) {
		closeGameProcessHandle();
		return false;
	}
	return true;
}

// Foreground candidate cache {rootHwnd, pid} -> exeIsGame. Updated once when
// the root foreground window changes; avoids OpenProcess on every key. The
// lobby-filter eligibility bit and its child-window scan are gone (A4-1):
// a saved game wins over the filter, so nothing read the bit.
struct ForegroundGameCandidateCache {
	HWND rootHwnd = NULL;
	DWORD pid = 0;
	bool exeIsGame = false;
};
static ForegroundGameCandidateCache s_fgCandidateCache;

static void updateForegroundCandidateCache(HWND fg) {
	if (!fg || !IsWindow(fg)) {
		s_fgCandidateCache.rootHwnd = NULL;
		s_fgCandidateCache.pid = 0;
		s_fgCandidateCache.exeIsGame = false;
		return;
	}
	HWND root = GetAncestor(fg, GA_ROOT);
	if (root == NULL)
		root = fg;

	DWORD pid = 0;
	GetWindowThreadProcessId(root, &pid);

	if (s_fgCandidateCache.rootHwnd == root && s_fgCandidateCache.pid == pid) {
		return; // Already cached for this root window
	}

	// Root changed: invalidate and scan once
	s_fgCandidateCache.rootHwnd = root;
	s_fgCandidateCache.pid = pid;
	s_fgCandidateCache.exeIsGame = false;

	if (pid == 0 || pid == GetCurrentProcessId()) {
		return;
	}

	// exeIsGame is a fact about the process, independent of the lobby filter.
	// The pid shortcut still skips the exe lookup for the already-bound game.
	if (_game.processId != 0 && pid == _game.processId) {
		s_fgCandidateCache.exeIsGame = true;
	} else {
		string exe = exeNameOfProcessId(pid);
		s_fgCandidateCache.exeIsGame = isGameApp(exe);
	}

}

//Esc that put back the typed keys: its key up is swallowed too, web chats (Facebook...) act on it
static bool _escapeRestored = false;

static INPUT backspaceEvent[2];
static INPUT keyEvent[2];
static DWORD s_hookThreadId = 0; //recorded where the keyboard hook is installed (Part A thread invariant)

static int vDebugKeyLog = 0;
static FILE* _debugLogFile = NULL;
static int _debugLogCount = 0;
static bool openDebugLog();
void writeDebugProfileSave(const string& exe, int8_t packed);
void closeDebugLog();
static void writeDebugLine(const char* text);
static void payOwedUpsAtTeardown();
static bool s_teardownPayConsumed = false; //Part A teardown pay runs once per process

#define WM_DEFERRED_FOREGROUND (WM_USER + 2030)
static HWND s_rawInputWindow = NULL;

LRESULT CALLBACK keyboardHookProcess(int nCode, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK mouseHookProcess(int nCode, WPARAM wParam, LPARAM lParam);
VOID CALLBACK winEventProcCallback(HWINEVENTHOOK hWinEventHook, DWORD dwEvent, HWND hwnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime);
static void watchRawKeyboard();
static void syncModifierMask();
static bool SetModifierMask(const Uint16& vkCode);
static bool UnsetModifierMask(const Uint16& vkCode);
[[maybe_unused]] static void enterGameState();
[[maybe_unused]] static void leaveGameState();
static void clearGameBinding();
static void bindGameWindow(HWND hwnd, bool confirmed);

void EasyKeyFree() {
	s_hooksWanted = false;
	flushHeldRawForTeardown();
	stopPasswordProbeWorker();
	invalidatePasswordFieldCache();
	clearGameBinding();
	UnhookWindowsHookEx(hMouseHook);
	UnhookWindowsHookEx(hKeyboardHook);
	UnhookWinEvent(hSystemEvent);
	UnhookWinEvent(hFocusEvent);
	EasyKeyHelper::giveClipboardBack();
	//Part A: settle a Shift release still owed by SendCombineKey, after every
	//hook is down so no handler can observe it. Once per process: the updater
	//restart path calls EasyKeyFree twice, and the second call must not send
	//again even if the first pay fell short (the flag is set before the send).
	if (!s_teardownPayConsumed) {
		s_teardownPayConsumed = true;
		payOwedUpsAtTeardown();
	}
}

static void loadOptions() {
	APP_GET_DATA(vLanguage, 1);
	vLanguage = vLanguage ? 1 : 0; //older versions could save the code table bits here too
	APP_GET_DATA(vMixedEnglish, 0);
	APP_GET_DATA(vMixedFixLast, 0);
	APP_GET_DATA(vTwoModesOnly, 0);
	//vSettingsGroupOpen and vSettingsAdvancedOpen are not read: since
	//the 1.2.7 restore the expander state is session-only and Settings
	//opens compact on every launch. The stored values stay untouched
	//in the registry for older builds.
	if (vTwoModesOnly && vMixedEnglish)
		vMixedEnglish = 0;
	APP_GET_DATA(vInputType, 0);
	APP_GET_DATA(vFreeMark, 0);
	APP_GET_DATA(vCodeTable, 0);
	if (!isKnownCodeTable(vCodeTable))
		vCodeTable = 0; //the tables are indexed with it
	APP_GET_DATA(vCheckSpelling, 1);
	APP_GET_DATA(vUseModernOrthography, 0);
	APP_GET_DATA(vQuickTelex, 0);
	APP_GET_DATA(vSwitchKeyStatus, 0x5A00025A); //Alt + Z, same as the default config (0x7A000206 was a macOS key code)
	APP_GET_DATA(vRestoreIfWrongSpelling, 1);
	APP_GET_DATA(vUseMacro, 1);
	APP_GET_DATA(vUseMacroInEnglishMode, 0);
	APP_GET_DATA(vAutoCapsMacro, 0);
	APP_GET_DATA(vSendKeyStepByStep, 1);
	vShowOnStartUp = 0; //no longer an option, OpenKey's copied settings often had it on; open EasyKey again to show Settings
	APP_GET_DATA(vShowSwitchFlyout, 1);
	APP_GET_DATA(vSwitchInputType, 0);
	APP_GET_DATA(vInputTypeHotKey, EMPTY_HOTKEY);
	APP_GET_DATA(vUiLanguage, 0);
	APP_GET_DATA(vThemeMode, 0);
	APP_GET_DATA(vAccentColor, 0);
	APP_GET_DATA(vAccentLight, RGB(0x4F, 0x46, 0xE5));
	APP_GET_DATA(vAccentDark, RGB(0xA5, 0xB4, 0xFC));
	APP_GET_DATA(vAccentAutoDark, 1);
	APP_GET_DATA(vSurfaceStyle, 0);
	APP_GET_DATA(vRunWithWindows, 1);
	APP_GET_DATA(vUseSmartSwitchKey, 1);
	APP_GET_DATA(vUpperCaseFirstChar, 0);
	APP_GET_DATA(vAllowConsonantZFWJ, 0);
	APP_GET_DATA(vQuickStartConsonant, 0);
	APP_GET_DATA(vQuickEndConsonant, 0);
	APP_GET_DATA(vRunAsAdmin, 0);
	APP_GET_DATA(vCreateDesktopShortcut, 0);
	APP_GET_DATA(vCheckNewVersion, 1);
	APP_GET_DATA(vRememberCode, 1);
	APP_GET_DATA(vOtherLanguage, 1);
	APP_GET_DATA(vRestoreOnEscape, 1);
	APP_GET_DATA(vWarnOtherKeyboards, 1);
	APP_GET_DATA(vPasswordFieldBypass, 1);
	APP_GET_DATA(vPasswordFieldUIA, 1);
	APP_GET_DATA(vLastVersion, 0);
	//the browser fixes are always on; vFixBrowserOff = 1 in the registry turns them off for an app they break
	int vFixBrowserOff;
	APP_GET_DATA(vFixBrowserOff, 0);
	vFixRecommendBrowser = vFixChromiumBrowser = vFixBrowserOff ? 0 : 1;

	//init convert tool
	APP_GET_DATA(convertToolDontAlertWhenCompleted, 0);
	APP_GET_DATA(convertToolToAllCaps, 0);
	APP_GET_DATA(convertToolToAllNonCaps, 0);
	APP_GET_DATA(convertToolToCapsFirstLetter, 0);
	APP_GET_DATA(convertToolToCapsEachWord, 0);
	APP_GET_DATA(convertToolRemoveMark, 0);
	APP_GET_DATA(convertToolFromCode, 1); //TCVN3 to Unicode, the usual case
	APP_GET_DATA(convertToolToCode, 0);
	if (!isKnownCodeTable(convertToolFromCode))
		convertToolFromCode = 1;
	if (!isKnownCodeTable(convertToolToCode))
		convertToolToCode = 0;
	APP_GET_DATA(convertToolHotKey, EMPTY_HOTKEY);
	if (convertToolHotKey == 0) {
		convertToolHotKey = EMPTY_HOTKEY;
	}

	APP_GET_DATA(vDebugKeyLog, 0);
}

//the shortcuts and the modes remembered per app
static void loadLists() {
	//init and load macro data; loading converts the contents with the code
	//table, so the engine must hold the user's settings before the first key
	syncEngineConfig();
	DWORD macroDataSize;
	BYTE* macroData = EasyKeyHelper::getRegBinary(_T("macroData"), macroDataSize);
	initMacroMap((Byte*)macroData, (int)macroDataSize);
	bool changed = false;
	if (EasyKeyHelper::isFirstRun() && !macroData) {
		//a few common shortcuts to start with, so "ko → không" in Settings works out of the box
		addStarterMacros();
		changed = true;
	} else {
		changed = repairStarterMacros();
	}
	if (changed) {
		vector<Byte> macros;
		getMacroSaveData(macros);
		EasyKeyHelper::setRegBinary(_T("macroData"), macros.data(), (int)macros.size());
	}

	//init and load smart switch key data
	DWORD smartSwitchKeySize;
	BYTE* data = EasyKeyHelper::getRegBinary(_T("smartSwitchKey"), smartSwitchKeySize);
	initSmartSwitchKey((Byte*)data, (int)smartSwitchKeySize);
}

//everything the user set up; starts nothing
void loadSettings() {
	loadOptions();
	loadLists();
}

void EasyKeyInit() {
	loadOptions();
	EasyKeyHelper::registerRunOnStartup(vRunWithWindows, true);

	pData = (vKeyHookState*)vKeyInit();

	//pre-create back key
	backspaceEvent[0].type = INPUT_KEYBOARD;
	backspaceEvent[0].ki.dwFlags = 0;
	backspaceEvent[0].ki.wVk = VK_BACK;
	backspaceEvent[0].ki.wScan = 0;
	backspaceEvent[0].ki.time = 0;
	backspaceEvent[0].ki.dwExtraInfo = EASYKEY_EXTRA_INFO;

	backspaceEvent[1].type = INPUT_KEYBOARD;
	backspaceEvent[1].ki.dwFlags = KEYEVENTF_KEYUP;
	backspaceEvent[1].ki.wVk = VK_BACK;
	backspaceEvent[1].ki.wScan = 0;
	backspaceEvent[1].ki.time = 0;
	backspaceEvent[1].ki.dwExtraInfo = EASYKEY_EXTRA_INFO;

	//get key state
	_flag = 0;
	syncModifierMask();
	if (GetKeyState(VK_NUMLOCK) < 0) _flag |= MASK_NUMLOCK;
	if (GetKeyState(VK_SCROLL) < 0) _flag |= MASK_SCROLL;

	loadLists();

	//game mode apps, exe names separated by new lines.
	//disabledDefaultGames is the same shape: built-in names the user switched off.
	//No such value means every built-in is on.
	loadExeNameList(_T("gameApps"), _gameApps);
	loadExeNameList(_T("disabledDefaultGames"), _disabledDefaultGames);
	//apps EasyKey stays out of, same shape: names the user added, and built-ins switched off
	loadExeNameList(_T("excludedApps"), _excludedApps);
	loadExeNameList(_T("disabledDefaultExcludedApps"), _disabledDefaultExcludedApps);

	//init hook
#ifdef EASYKEY_TEST_RIG
	//test rigs only: a shipped build never reads this switch, so no registry
	//value can make it admit injected keys
	s_rigAdmitInjected = rigAdmitSwitchFromRegValue(EasyKeyHelper::getRegInt(_T("TestOnlyRigAdmitInjected"), 0));
#endif
	HINSTANCE hInstance = GetModuleHandle(NULL);
	hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, keyboardHookProcess, hInstance, 0);
	s_hookThreadId = GetCurrentThreadId();
	hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, mouseHookProcess, hInstance, 0);
	s_hooksWanted = true;
	hSystemEvent = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, winEventProcCallback, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
	hFocusEvent = SetWinEventHook(EVENT_OBJECT_FOCUS, EVENT_OBJECT_FOCUS, NULL, winEventProcCallback, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
	updatePasswordFieldState(GetForegroundWindow());
	watchRawKeyboard();
}

//exe name of a process id
static string exeNameOfProcessId(DWORD processId) {
	if (!processId)
		return "";
	HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
	if (!process)
		return "";
	TCHAR path[MAX_PATH];
	DWORD size = MAX_PATH;
	string name;
	if (QueryFullProcessImageName(process, 0, path, &size)) {
		LPCTSTR file = _tcsrchr(path, '\\');
		name = wideStringToUtf8(file ? file + 1 : path);
	}
	CloseHandle(process);
	return name;
}

//exe name of a window, without the cache of getFrontMostAppExecuteName that keeps the previous app for Explorer
static string exeNameOfWindow(const HWND& hWnd) {
	DWORD processId = 0;
	GetWindowThreadProcessId(hWnd, &processId);
	return exeNameOfProcessId(processId);
}

const vector<string>& getGameApps() {
	return _gameApps;
}

bool isGameApp(const string& exe) {
	return isGameApp(exe, _gameApps, _disabledDefaultGames);
}

struct FindGameWindowCtx {
	const string* targetExe = nullptr;
	DWORD selfPid = 0;
	HWND found = NULL;
};

static BOOL CALLBACK findGameWindowEnumProc(HWND hwnd, LPARAM lParam) {
	if (!IsWindowVisible(hwnd) || IsIconic(hwnd))
		return TRUE;
	FindGameWindowCtx* ctx = reinterpret_cast<FindGameWindowCtx*>(lParam);
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid || pid == ctx->selfPid)
		return TRUE;
	if (isSameExe(exeNameOfWindow(hwnd), *ctx->targetExe)) {
		ctx->found = hwnd;
		return FALSE;
	}
	return TRUE;
}

static HWND findRunningWindowForExe(const string& exe) {
	if (exe.empty())
		return NULL;
	FindGameWindowCtx ctx{ &exe, GetCurrentProcessId(), NULL };
	EnumWindows(findGameWindowEnumProc, reinterpret_cast<LPARAM>(&ctx));
	return ctx.found;
}

void setGameApp(const string& exe, const bool& on, HWND candidateHwnd) {
	if (exe.empty() || exe.length() > MAX_PATH)
		return;
	for (char ch : exe) {
		if ((unsigned char)ch < 32 || (unsigned char)ch == 127)
			return;
	}
	const char* canonicalDefault = defaultGameCanonicalName(exe);
	if (canonicalDefault) {
		_disabledDefaultGames.erase(std::remove_if(_disabledDefaultGames.begin(), _disabledDefaultGames.end(), [&](const string& item) {
			return isSameExe(item, exe);
		}), _disabledDefaultGames.end());
		if (!on)
			_disabledDefaultGames.push_back(canonicalDefault);
		saveExeNameList(_T("disabledDefaultGames"), _disabledDefaultGames);
		//a saved copy would still count, so switching a built-in off drops it
		if (!on) {
			_gameApps.erase(std::remove_if(_gameApps.begin(), _gameApps.end(), [&](const string& item) {
				return isSameExe(item, exe);
			}), _gameApps.end());
			saveExeNameList(_T("gameApps"), _gameApps);
		}
	} else {
		_gameApps.erase(std::remove_if(_gameApps.begin(), _gameApps.end(), [&](const string& item) {
			return isSameExe(item, exe);
		}), _gameApps.end());
		if (on)
			_gameApps.push_back(exe);
		saveExeNameList(_T("gameApps"), _gameApps);
	}
	if (on) {
		HWND fg = GetForegroundWindow();
		if (fg && isSameExe(exeNameOfWindow(fg), exe)) {
			bindGameWindow(fg, true);
			return;
		}
		if (candidateHwnd && IsWindow(candidateHwnd)) {
			bindGameWindow(candidateHwnd, false);
			return;
		}
		HWND lastFg = GameCandidateFinder::getLastRealForeground();
		if (lastFg && IsWindow(lastFg) && isSameExe(exeNameOfWindow(lastFg), exe)) {
			bindGameWindow(lastFg, false);
			return;
		}
		HWND found = findRunningWindowForExe(exe);
		if (found) {
			bindGameWindow(found, false);
			return;
		}
		if (_game.windowId != 0 && IsWindow(gameBoundHwnd()) && isGameApp(exeNameOfWindow(gameBoundHwnd()))) {
			return;
		}
		bool boundAlive = (_game.windowId != 0 && IsWindow(gameBoundHwnd()));
		if (_game.processId != 0 && isGameProcessAlive(boundAlive) && isGameApp(exeNameOfProcessId(_game.processId))) {
			return;
		}
		clearGameBinding();
		return;
	}
	bool boundAlive = (_game.windowId != 0 && IsWindow(gameBoundHwnd()));
	if (_game.processId != 0 && (!isGameProcessAlive(boundAlive) || !isGameApp(exeNameOfProcessId(_game.processId)))) {
		clearGameBinding();
	} else if (_game.windowId != 0 && (!IsWindow(gameBoundHwnd()) || !isGameApp(exeNameOfWindow(gameBoundHwnd())))) {
		if (!isGameProcessAlive(false)) {
			clearGameBinding();
		}
	}
}

bool isPasswordFieldActive() {
	return getPasswordState(_passwordStateWord.load(std::memory_order_acquire)) != PW_NORMAL;
}

static HWND getFocusedControlHandle(HWND foregroundHwnd) {
	if (!foregroundHwnd || !IsWindow(foregroundHwnd))
		return NULL;

	DWORD threadId = GetWindowThreadProcessId(foregroundHwnd, NULL);
	if (!threadId)
		return foregroundHwnd;

	GUITHREADINFO gti = { sizeof(GUITHREADINFO) };
	if (GetGUIThreadInfo(threadId, &gti) && gti.hwndFocus) {
		return gti.hwndFocus;
	}
	return foregroundHwnd;
}

static bool isWin32PasswordField(HWND hwnd) {
	if (!hwnd || !IsWindow(hwnd))
		return false;

	TCHAR cls[64] = { 0 };
	if (!GetClassName(hwnd, cls, 64))
		return false;

	if (_tcsicmp(cls, _T("Edit")) != 0)
		return false;

	LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
	if (style & ES_PASSWORD)
		return true;

	DWORD_PTR passChar = 0;
	if (SendMessageTimeout(hwnd, EM_GETPASSWORDCHAR, 0, 0,
		SMTO_ABORTIFHUNG | SMTO_BLOCK, 50, &passChar) && passChar != 0) {
		return true;
	}

	return false;
}


struct PasswordFocusKey {
	HWND hwnd = NULL;
	DWORD pid = 0;
	LONG idObject = 0;
	LONG idChild = 0;

	bool operator==(const PasswordFocusKey& other) const {
		return hwnd == other.hwnd &&
			pid == other.pid &&
			idObject == other.idObject &&
			idChild == other.idChild;
	}

	bool operator!=(const PasswordFocusKey& other) const {
		return !(*this == other);
	}
};


static constexpr uint64_t PW_NAVIGATION_SIGNAL_TTL_MS = 250;
static constexpr uint64_t PW_MOUSE_REPROBE_THROTTLE_MS = 100;
static constexpr DWORD PW_MOUSE_REPROBE_DEBOUNCE_MS = 40;
static constexpr DWORD PW_PROBE_RETRY_DELAY_MS = 10;
//how long the worker waits before re-probing a cold accessibility tree:
//the first query activates it, the tree itself is built on the browser's
//own thread a moment later
static constexpr DWORD PW_PROBE_COLD_RETRY_DELAY_MS = 30;
static PasswordFocusKey _lastFocusKey{};
static PasswordFocusKey _lastCharFocusKey{};
//the field a typed key went to while the password state was normal: known not
//to be a password field, see passwordFocusReturnsToTypingField
static PasswordFocusKey _lastNormalTypingKey{};
//hook thread only: a key press or click went past the engine while a probe was
//pending (or in a password field), so the engine's word no longer matches the
//screen and the session restarts before the next key the engine sees
static bool _inputBypassedEngine = false;
static uint64_t _lastCharKeyTick = 0;
static bool _webInputContext = false;
static bool _hadNavigationSignal = false;
static uint64_t _lastNavigationTick = 0;
static uint64_t _lastProbeTick = 0;
static std::atomic<uintptr_t> _probeTargetHwnd{ 0 };
static std::atomic<LONG> _probeTargetObjectId{ 0 };
static std::atomic<LONG> _probeTargetChildId{ 0 };
//when the debounce of the request ends; part of it, so reading it takes nothing away
static std::atomic<uint64_t> _probeNotBefore{ 0 };
//where focus sits inside Chromium (app-core/PacketDelivery.h, ChromiumFocus),
//read by the probe worker from the UIA focused element and cached for the
//hook, which must never make a cross-process UIA call. The verdict is only
//for the window it was probed in; a new focus clears it back to Unknown,
//which sends plain backspaces rather than selecting into a page (issue 134)
//One word: the window (a handle has 32 significant bits), the verdict, and the
//generation of the focus it is for. The worker may only fill in the empty word of
//its own request, so a late verdict, or a worker already replaced, changes nothing
static std::atomic<uint64_t> _chromiumFocusWord{ 0 };

static uint64_t makeChromiumFocusWord(HWND hwnd, ChromiumFocus focus, uint64_t gen) {
	return (uint64_t)(uint32_t)(uintptr_t)hwnd | ((uint64_t)((int)focus & 0xFF) << 32) | ((gen & 0xFFFFFF) << 40);
}

static void clearChromiumFocusVerdict(uint64_t gen) {
	_chromiumFocusWord.store(makeChromiumFocusWord(NULL, ChromiumFocus::Unknown, gen), std::memory_order_release);
}

static void publishChromiumFocusVerdict(HWND hwnd, ChromiumFocus focus, uint64_t gen) {
	uint64_t empty = makeChromiumFocusWord(NULL, ChromiumFocus::Unknown, gen);
	_chromiumFocusWord.compare_exchange_strong(empty, makeChromiumFocusWord(hwnd, focus, gen), std::memory_order_acq_rel);
}

//focus is back in the field being typed in, with no new probe. A verdict already there
//stays; one the worker still has on its way is for the field focus just left
static void dropPendingChromiumFocusVerdict() {
	if ((uint32_t)_chromiumFocusWord.load(std::memory_order_acquire) == 0)
		clearChromiumFocusVerdict(_probeGen.load(std::memory_order_acquire) + 1);
}

static void recordNavigationSignal(uint64_t nowTick) {
	_hadNavigationSignal = true;
	_lastNavigationTick = nowTick;
}

static void clearNavigationSignal() {
	_hadNavigationSignal = false;
	_lastNavigationTick = 0;
}

static bool hasFreshNavigationSignal(uint64_t nowTick) {
	return _hadNavigationSignal &&
		nowTick >= _lastNavigationTick &&
		(nowTick - _lastNavigationTick) < PW_NAVIGATION_SIGNAL_TTL_MS;
}

static bool isAcceptedFocusObjectId(LONG idObject) {
	return idObject == OBJID_WINDOW ||
		idObject == OBJID_CLIENT ||
		idObject < -12;
}

static bool isKnownWebContentWidgetClass(HWND hwnd) {
	if (!hwnd || !IsWindow(hwnd))
		return false;

	TCHAR cls[64] = { 0 };
	if (!GetClassName(hwnd, cls, 64))
		return false;

	return _tcsicmp(cls, _T("Chrome_RenderWidgetHostHWND")) == 0 ||
		_tcsicmp(cls, _T("MozillaWindowClass")) == 0;
}

//where focus sits inside Chromium, from the probe worker's cached UIA
//verdict. The focus window cannot answer this: GUITHREADINFO reports the
//top-level Chrome_WidgetWin_1 for the page and the address bar alike, and
//Chrome_RenderWidgetHostHWND never takes keyboard focus, so the class check
//that shipped in 1.4.0 (PR 228) never saw a page and Shift+Left kept eating
//letters in the TikTok LIVE chat (issue 134)
static ChromiumFocus chromiumFocusVerdict() {
	HWND foreground = GetForegroundWindow();
	const uint64_t word = _chromiumFocusWord.load(std::memory_order_acquire);
	if (!foreground || (uint32_t)(uintptr_t)foreground != (uint32_t)word)
		return ChromiumFocus::Unknown;
	return (ChromiumFocus)((word >> 32) & 0xFF);
}

static bool isKnownWebBrowserContainerClass(HWND hwnd) {
	if (!hwnd || !IsWindow(hwnd))
		return false;

	TCHAR cls[64] = { 0 };
	if (!GetClassName(hwnd, cls, 64))
		return false;

	return _tcsicmp(cls, _T("Chrome_WidgetWin_1")) == 0 ||
		_tcsicmp(cls, _T("Chrome_WidgetWin_0")) == 0;
}

//the two grades of web context for a focus key (app-core/PasswordState):
//suppression-grade needs DOM element indicators (idObject < -12, a
//Chromium accessibility node id, or a DOM child index in idChild), which
//Chromium only sends once its accessibility tree is active; probe-grade is
//any accepted focus on a browser window, because the probe itself is the
//client that activates the tree
static PasswordWebContext webContextForKey(const PasswordFocusKey& key) {
	return passwordWebContext(isKnownWebContentWidgetClass(key.hwnd),
		isKnownWebBrowserContainerClass(key.hwnd),
		isAcceptedFocusObjectId(key.idObject),
		key.idObject < -12,
		key.idChild != CHILDID_SELF);
}

static bool isFocusNavigationKey(DWORD vkCode) {
	switch (vkCode) {
	case VK_TAB:
	case VK_RETURN:
	case VK_ESCAPE:
	case VK_UP:
	case VK_DOWN:
	case VK_LEFT:
	case VK_RIGHT:
	case VK_PRIOR:
	case VK_NEXT:
	case VK_HOME:
	case VK_END:
		return true;
	default:
		return false;
	}
}

static bool isPrintableContentKey(DWORD vkCode) {
	if (vkCode >= '0' && vkCode <= '9') return true;
	if (vkCode >= 'A' && vkCode <= 'Z') return true;
	if (vkCode >= VK_NUMPAD0 && vkCode <= VK_DIVIDE) return true;
	if (vkCode >= VK_OEM_1 && vkCode <= VK_OEM_3) return true;
	if (vkCode >= VK_OEM_4 && vkCode <= VK_OEM_8) return true;
	if (vkCode == VK_SPACE || vkCode == VK_BACK) return true;
	return false;
}

static HRESULT queryUIAIsPassword(IUIAutomation* pUIA, IUIAutomationCacheRequest* pCacheReq, bool* outIsPass, bool* outWindowLevel) {
	*outIsPass = false;
	*outWindowLevel = false;
	if (!pUIA)
		return E_POINTER;

	IUIAutomationElement* pEl = NULL;
	HRESULT hr = E_FAIL;
	if (pCacheReq) {
		hr = pUIA->GetFocusedElementBuildCache(pCacheReq, &pEl);
		if (SUCCEEDED(hr) && pEl) {
			BOOL isPass = FALSE;
			if (SUCCEEDED(pEl->get_CachedIsPassword(&isPass)) && isPass) {
				*outIsPass = true;
			}
			CONTROLTYPEID controlType = 0;
			if (SUCCEEDED(pEl->get_CachedControlType(&controlType))) {
				*outWindowLevel = controlType == UIA_WindowControlTypeId;
			}
			pEl->Release();
			return hr;
		}
	}
	hr = pUIA->GetFocusedElement(&pEl);
	if (SUCCEEDED(hr) && pEl) {
		BOOL isPass = FALSE;
		if (SUCCEEDED(pEl->get_CurrentIsPassword(&isPass)) && isPass) {
			*outIsPass = true;
		}
		CONTROLTYPEID controlType = 0;
		if (SUCCEEDED(pEl->get_CurrentControlType(&controlType))) {
			*outWindowLevel = controlType == UIA_WindowControlTypeId;
		}
		pEl->Release();
	}
	return hr;
}

//read where Chromium focus sits from the UIA focused element: a Document
//ancestor is the page, the omnibox class or a toolbar ancestor is the
//browser's own controls (probe evidence in issue 134). Worker thread only
static ChromiumFocus queryUIAChromiumFocus(IUIAutomation* pUIA) {
	if (!pUIA)
		return ChromiumFocus::Unknown;
	IUIAutomationElement* pEl = NULL;
	if (FAILED(pUIA->GetFocusedElement(&pEl)) || !pEl)
		return ChromiumFocus::Unknown;
	bool documentAncestor = false;
	bool omniboxClass = false;
	bool toolbarAncestor = false;
	IUIAutomationTreeWalker* pWalker = NULL;
	pUIA->get_ControlViewWalker(&pWalker);
	IUIAutomationElement* pCur = pEl;
	//perf guard (app-core/PacketDelivery.h): first focus into a cold
	//Chromium activates its accessibility tree and each ancestor read is a
	//cross-process call that can stall. Past the budget the verdict is
	//Unknown, which sends plain backspaces, instead of a late verdict for
	//a focus the user may have left
	uint64_t walkStartTick = GetTickCount64();
	for (int depth = 0; pCur && depth < 12; depth++) {
		if (depth > 0 && chromiumFocusWalkExpired(walkStartTick, GetTickCount64())) {
			documentAncestor = false;
			omniboxClass = false;
			toolbarAncestor = false;
			break;
		}
		CONTROLTYPEID controlType = 0;
		if (SUCCEEDED(pCur->get_CurrentControlType(&controlType))) {
			//the page root: nothing above it is page content, so stop here
			//(a toolbar seen below it is the page's own, ARIA role="toolbar")
			if (controlType == UIA_DocumentControlTypeId) {
				documentAncestor = true;
				break;
			}
			if (controlType == UIA_ToolBarControlTypeId)
				toolbarAncestor = true;
		}
		BSTR className = NULL;
		if (SUCCEEDED(pCur->get_CurrentClassName(&className)) && className) {
			if (wcscmp(className, L"OmniboxViewViews") == 0)
				omniboxClass = true;
			if (wcscmp(className, L"ToolbarView") == 0 || wcscmp(className, L"LocationBarView") == 0)
				toolbarAncestor = true;
			SysFreeString(className);
		}
		if (chromiumFocusWalkDone(documentAncestor, omniboxClass))
			break;
		if (!pWalker)
			break;
		IUIAutomationElement* pParent = NULL;
		if (FAILED(pWalker->GetParentElement(pCur, &pParent)))
			pParent = NULL;
		if (pCur != pEl)
			pCur->Release();
		pCur = pParent;
	}
	if (pCur && pCur != pEl)
		pCur->Release();
	pEl->Release();
	if (pWalker)
		pWalker->Release();
	return classifyChromiumFocus(documentAncestor, omniboxClass, toolbarAncestor);
}

static HRESULT queryMSAAProtected(HWND hwnd, LONG idObject, LONG idChild, bool* outIsPass) {
	*outIsPass = false;
	if (!hwnd || !IsWindow(hwnd))
		return E_INVALIDARG;

	IAccessible* pAcc = NULL;
	VARIANT varChild;
	VariantInit(&varChild);
	HRESULT hr = AccessibleObjectFromEvent(hwnd, idObject, idChild, &pAcc, &varChild);
	if (SUCCEEDED(hr) && pAcc) {
		VARIANT varState;
		VariantInit(&varState);
		hr = pAcc->get_accState(varChild, &varState);
		if (SUCCEEDED(hr) && varState.vt == VT_I4) {
			if ((varState.lVal & STATE_SYSTEM_PROTECTED) != 0) {
				*outIsPass = true;
			}
		}
		VariantClear(&varState);
		pAcc->Release();
	}
	VariantClear(&varChild);
	return hr;
}

//record a not-password answer for gen only while that generation is still
//current, and never replace a record for a later generation. The fast path
//and the worker both publish here, so a stale worker result cannot clear
//the generation the fast path just recorded
static void publishNotPasswordGeneration(uint64_t gen) {
	uint64_t cur = _resolvedNotPasswordGen.load(std::memory_order_acquire);
	for (;;) {
		if (_probeGen.load(std::memory_order_acquire) != gen)
			return;
		//~0ull is "no answer", not a generation
		if (cur == gen || (cur != ~uint64_t{0} && cur > gen))
			return;
		if (_resolvedNotPasswordGen.compare_exchange_weak(cur, gen, std::memory_order_acq_rel, std::memory_order_acquire))
			return;
	}
}

static void applyPasswordProbeResultFromWorker(uint64_t resultGen, bool isPass, PasswordStateSource source) {
	if (resultGen != _probeGen.load(std::memory_order_acquire))
		return;

	uint32_t oldWord = _passwordStateWord.load(std::memory_order_acquire);
	for (;;) {
		//checked against the word being replaced, not only once above: focus may
		//move between the two, and the new focus's pending word has the same state
		if (resultGen != _probeGen.load(std::memory_order_acquire) || !passwordWordAcceptsAnswer(oldWord, resultGen))
			return;
		//the decision itself is pure (app-core/PasswordState); this loop only
		//races it against the atomic word. PW_PASSWORD never reaches a change:
		//sticky password on same focus key/generation, do not downgrade
		PasswordTransition transition = passwordAfterProbeResult(getPasswordState(oldWord), isPass, source);
		if (!transition.changesWord)
			break;
		uint32_t nextWord = makePasswordStateWord(transition.nextState, transition.nextSource, resultGen);
		if (_passwordStateWord.compare_exchange_weak(oldWord, nextWord, std::memory_order_acq_rel)) {
			if (transition.markDirty)
				_passwordStateDirty.store(true, std::memory_order_release);
			break;
		}
	}
	if (!isPass && getPasswordState(_passwordStateWord.load(std::memory_order_acquire)) == PW_NORMAL) {
		publishNotPasswordGeneration(resultGen);
	}
	wakeHeldKeysFromWorker();
}

// Note: UIA GetFocusedElementBuildCache and MSAA AccessibleObjectFromEvent are synchronous
// cross-process COM calls on this background worker thread. If a target accessibility provider
// hangs, this worker thread may block on IPC; however, the keyboard hook thread never blocks.
// The 60 ms pending deadline is armed below, when this thread begins the attempt for the
// current generation, and then expires PW_PENDING -> PW_NORMAL, incrementing _probeGen so
// any late completion is discarded. A generation this thread has not started does not time out.
static DWORD WINAPI passwordProbeWorkerProc(LPVOID data) {
	//this thread's own reference: the globals may already belong to a newer worker
	std::unique_ptr<std::shared_ptr<PasswordProbeEvents>> owned(static_cast<std::shared_ptr<PasswordProbeEvents>*>(data));
	const std::shared_ptr<PasswordProbeEvents> events = *owned;
	HRESULT hrCom = CoInitializeEx(NULL, COINIT_MULTITHREADED);
	bool comInitialized = SUCCEEDED(hrCom);

	IUIAutomation* pUIA = NULL;
	IUIAutomationCacheRequest* pCacheReq = NULL;
	if (comInitialized) {
		if (SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation, NULL, CLSCTX_INPROC_SERVER, IID_IUIAutomation, (void**)&pUIA)) && pUIA) {
			if (SUCCEEDED(pUIA->CreateCacheRequest(&pCacheReq)) && pCacheReq) {
				pCacheReq->AddProperty(UIA_IsPasswordPropertyId);
			pCacheReq->AddProperty(UIA_ControlTypePropertyId);
				pCacheReq->put_TreeScope(TreeScope_Element);
				pCacheReq->put_AutomationElementMode(AutomationElementMode_None);
			}
		}
	}

	HANDLE waitHandles[2] = { events->stop, events->wake };
	for (;;) {
		DWORD waitResult = WaitForMultipleObjects(2, waitHandles, FALSE, INFINITE);
		if (waitResult == WAIT_OBJECT_0 || waitResult != WAIT_OBJECT_0 + 1) {
			break;
		}

		// The newest request, also one scheduled during the debounce: the generation it was
		// scheduled as, never the current one, which a move to a field that needs no probe
		// also advances. Read again after the rest, it shows that they belong together
		uint64_t gen;
		HWND targetHwnd;
		LONG targetObj, targetChild;
		bool stopped = false, current = false;
		for (;;) {
			gen = _pendingStallGen.load();
			targetHwnd = (HWND)_probeTargetHwnd.load();
			targetObj = _probeTargetObjectId.load();
			targetChild = _probeTargetChildId.load();
			const uint64_t notBefore = _probeNotBefore.load();
			// Another request is being written (it wakes this thread again), or focus moved on
			current = _pendingStallGen.load() == gen && gen == _probeGen.load();
			if (!current)
				break;
			const uint64_t now = GetTickCount64();
			// Checked last: after a stop the request is for the worker that came after
			stopped = WaitForSingleObject(events->stop, now < notBefore ? (DWORD)(notBefore - now) : 0) == WAIT_OBJECT_0;
			if (stopped || now >= notBefore)
				break;
		}
		if (stopped)
			break;
		if (!current)
			continue;

		//arm the 60 ms deadline for the generation this attempt is about to run,
		//not for a generation that was only scheduled. Deadline first, then the
		//generation it belongs to, so a reader that sees the generation also
		//sees this tick. A newer probe disarms both before it bumps _probeGen.
		if (gen == _probeGen.load(std::memory_order_acquire)) {
			_pendingDeadlineTick.store(passwordPendingDeadlineOnAttemptStart(GetTickCount64()), std::memory_order_release);
			_pendingDeadlineGen.store(gen, std::memory_order_release);
		}

		bool isPass = false;
		PasswordStateSource passSource = PW_SRC_NONE;
		PasswordProbeFinal probeFinal = PasswordProbeFinal::Retry;
		for (int attempt = 0; attempt < 2; attempt++) {
			if (gen != _probeGen.load(std::memory_order_acquire))
				break;

			bool uiaPass = false;
			bool uiaWindowLevel = false;
			HRESULT hrUia = queryUIAIsPassword(pUIA, pCacheReq, &uiaPass, &uiaWindowLevel);

			// MSAA STATE_SYSTEM_PROTECTED is the fallback and, for a DOM
			// child target, an answer of its own. A password answer from UIA
			// already settles it, and the pending deadline is running
			bool msaaPass = false;
			HRESULT hrMsaa = uiaPass ? E_FAIL : queryMSAAProtected(targetHwnd, targetObj, targetChild, &msaaPass);

			bool targetDomIds = targetObj < -12 ||
				(targetChild != CHILDID_SELF);
			PasswordProbeOutcome outcome = passwordProbeOutcome(SUCCEEDED(hrUia), uiaPass,
				uiaWindowLevel, SUCCEEDED(hrMsaa), msaaPass, targetDomIds);
			probeFinal = passwordProbeFinalDecision(outcome, attempt == 1);
			if (probeFinal == PasswordProbeFinal::Password) {
				isPass = true;
				passSource = uiaPass ? PW_SRC_UIA : PW_SRC_MSAA;
				break;
			}
			if (probeFinal == PasswordProbeFinal::NotPassword)
				break;
			if (probeFinal == PasswordProbeFinal::UnknownFailSafe) {
				//unknown focus: no answer either query could give for this
				//element. Fail safe raw until focus moves (source UIA, so
				//disabling UIA resets it) instead of publishing the
				//not-password answer the old fall-through invented
				isPass = true;
				passSource = PW_SRC_UIA;
				break;
			}

			// a cold tree or a plain error: probe once more after a short
			// wait, unless stopped. The first query is what activates a
			// cold Chromium tree, so the second one can see the field
			if (attempt == 0) {
				DWORD retryDelay = outcome == PasswordProbeOutcome::RetryColdTree
					? PW_PROBE_COLD_RETRY_DELAY_MS : PW_PROBE_RETRY_DELAY_MS;
				if (WaitForSingleObject(events->stop, retryDelay) == WAIT_OBJECT_0) {
					break;
				}
			}
		}

		//a password answer goes out at once: the walk below is a dozen more
		//cross-process calls, long enough for the pending state to time out to
		//normal with the password being typed. Raw keys need no verdict; for any
		//other field the verdict must be there before the keys it is for
		if (!isPass && gen == _probeGen.load(std::memory_order_acquire)) {
			ChromiumFocus focus = queryUIAChromiumFocus(pUIA);
			publishChromiumFocusVerdict(targetHwnd, focus, gen);
		}
		applyPasswordProbeResultFromWorker(gen, isPass, passSource);
	}

	if (pCacheReq) {
		pCacheReq->Release();
	}
	if (pUIA) {
		pUIA->Release();
	}
	if (comInitialized) {
		CoUninitialize();
	}
	return 0;
}

static void startPasswordProbeWorkerIfNeeded() {
	if (!vPasswordFieldBypass || !vPasswordFieldUIA)
		return;
	if (_probeThread != NULL)
		return;
	std::shared_ptr<PasswordProbeEvents> events = std::make_shared<PasswordProbeEvents>();
	if (!events->stop || !events->wake)
		return;
	std::unique_ptr<std::shared_ptr<PasswordProbeEvents>> forWorker(new std::shared_ptr<PasswordProbeEvents>(events));
	_probeThread = CreateThread(NULL, 0, passwordProbeWorkerProc, forWorker.get(), 0, NULL);
	if (_probeThread) {
		forWorker.release();
		_probeEvents = events;
	}
}

//the worker only. The password state is the caller's: a Win32 password field is
//known without the worker and must survive this
static void stopPasswordProbeWorker() {
	if (!_probeThread)
		return;
	SetEvent(_probeEvents->stop);
	_probeGen.fetch_add(1, std::memory_order_acq_rel); //a late answer is stale
	WaitForSingleObject(_probeThread, PW_WORKER_SHUTDOWN_TIMEOUT_MS);
	CloseHandle(_probeThread);
	_probeThread = NULL;
	_probeEvents.reset();
}

bool isExcludedApp(const string& exe) {
	return isExcludedApp(exe, _excludedApps, _disabledDefaultExcludedApps);
}

void setExcludedApp(const string& exe, const bool& on) {
	if (exe.empty() || exe.length() > MAX_PATH)
		return;
	for (char ch : exe) {
		if ((unsigned char)ch < 32 || (unsigned char)ch == 127)
			return;
	}
	auto drop = [&](vector<string>& list) {
		list.erase(std::remove_if(list.begin(), list.end(), [&](const string& item) {
			return isSameExe(item, exe);
		}), list.end());
	};
	const char* canonicalDefault = defaultExcludedCanonicalName(exe);
	if (canonicalDefault) {
		drop(_disabledDefaultExcludedApps);
		if (!on)
			_disabledDefaultExcludedApps.push_back(canonicalDefault);
		saveExeNameList(_T("disabledDefaultExcludedApps"), _disabledDefaultExcludedApps);
		//a saved copy would still count, so switching a built-in off drops it
		if (!on) {
			drop(_excludedApps);
			saveExeNameList(_T("excludedApps"), _excludedApps);
		}
	} else {
		drop(_excludedApps);
		if (on)
			_excludedApps.push_back(exe);
		saveExeNameList(_T("excludedApps"), _excludedApps);
	}
	//the app in front may be the one just changed
	HWND fg = GetForegroundWindow();
	if (fg)
		_foregroundExcluded.store(isExcludedApp(exeNameOfWindow(fg)), std::memory_order_release);
}

static void resetTypingSessionOnHookThread() {
	exitGameChat();
	_escapeRestored = false;
	_lastFlag = 0;
	_hasJustUsedHotKey = false;
	startNewSession();
	if (IS_DOUBLE_CODE(vCodeTable)) {
		_syncKey.clear();
	}
}

//defined with the hold-and-reinject helpers below; the timeout decision
//needs it, and that decision runs before those helpers are defined
static HeldKeyQueue s_heldKeys;

static bool isPasswordRawActiveOnHookThread(uint64_t nowTick) {
	uint32_t word = _passwordStateWord.load(std::memory_order_acquire);
	int state = getPasswordState(word);
	if (state == PW_PENDING) {
		uint64_t deadlineGen = _pendingDeadlineGen.load(std::memory_order_acquire);
		uint64_t deadline = _pendingDeadlineTick.load(std::memory_order_acquire);
		uint64_t probeGen = _probeGen.load(std::memory_order_acquire);
		//keys still held for this probe: clear PENDING, leave the generation
		//so the answer can be applied. The bump waits for that answer or for
		//the queue's retirement bound.
		bool keysHeldForProbe = !s_heldKeys.empty() && s_heldKeys.heldWhilePending();
		PasswordTransition transition = passwordAfterPendingTimeoutForAttempt(
			state, nowTick, deadline, deadlineGen, probeGen, keysHeldForProbe);
		if (!transition.changesWord) {
			//the worker may be stuck in an older generation's call and never
			//begin this one: without this, every key (the switch key too)
			//passed raw until it came back, e.g. in Codex right after sign-in
			uint64_t stallGen = _pendingStallGen.load(std::memory_order_acquire);
			uint64_t stallTick = _pendingStallTick.load(std::memory_order_acquire);
			transition = passwordAfterPendingStall(state, nowTick, stallTick, stallGen, probeGen, keysHeldForProbe);
			if (transition.changesWord && vDebugKeyLog)
				writeDebugLine("password probe stalled, pending cleared");
		}
		if (transition.changesWord) {
			uint32_t expected = word;
			//with the generation the bump below moves to, so the answer being
			//given up cannot slip in between the exchange and the bump
			uint32_t normalWord = makePasswordStateWord(transition.nextState, transition.nextSource,
				probeGen + (transition.bumpGeneration ? 1 : 0));
			if (_passwordStateWord.compare_exchange_strong(expected, normalWord, std::memory_order_acq_rel)) {
				if (transition.bumpGeneration)
					_probeGen.fetch_add(1, std::memory_order_acq_rel);
				if (transition.answerStillInFlight)
					s_heldKeys.armAnswerInFlight(nowTick);
				if (transition.markDirty)
					_passwordStateDirty.store(true, std::memory_order_release);
				state = transition.nextState;
			} else {
				state = getPasswordState(_passwordStateWord.load(std::memory_order_acquire));
			}
		}
	}
	bool resetSession = _passwordStateDirty.exchange(false, std::memory_order_acq_rel);
	if (state == PW_NORMAL && _inputBypassedEngine) {
		_inputBypassedEngine = false;
		resetSession = true;
	}
	if (resetSession) {
		resetTypingSessionOnHookThread();
	}
	return state != PW_NORMAL;
}

//---- hold-and-reinject ----
//Hook thread only: keyboardHookProcess, mouseHookProcess and the thread timer
//below all run on s_hookThreadId, so the queue needs no lock.
//s_heldKeys is defined above isPasswordRawActiveOnHookThread.
static std::atomic<UINT_PTR> s_heldTimerId{ 0 };
static constexpr UINT HELD_TIMER_MS = 10;

static void assertHeldKeyThread() {
	assert(s_hookThreadId == 0 || GetCurrentThreadId() == s_hookThreadId);
}

static HeldResolution heldResolutionNow();

//the retirement bound passed with the answer still unconfirmed: bump once,
//so the late answer is stale, then poll raw-flushes. A not-password or
//password answer is the decision and does not bump.
static HeldFlush pollHeldKeys(uint64_t now) {
	if (s_heldKeys.takeRetirementBump(heldResolutionNow(), now)) {
		//the word takes the next generation first, so the worker's exchange fails from
		//here on. When the worker was faster, its password answer stands
		uint32_t word = _passwordStateWord.load(std::memory_order_acquire);
		const uint32_t retired = makePasswordStateWord(PW_NORMAL, PW_SRC_NONE, _probeGen.load(std::memory_order_acquire) + 1);
		bool stillNormal = getPasswordState(word) == PW_NORMAL;
		while (stillNormal && !_passwordStateWord.compare_exchange_weak(word, retired, std::memory_order_acq_rel))
			stillNormal = getPasswordState(word) == PW_NORMAL;
		if (stillNormal)
			_probeGen.fetch_add(1, std::memory_order_acq_rel);
	}
	return s_heldKeys.poll(heldResolutionNow(), now);
}

static HeldResolution heldResolutionNow() {
	//the decision is pure (app-core/PasswordState); the atomics stay here
	switch (passwordResolution(getPasswordState(_passwordStateWord.load(std::memory_order_acquire)),
			_resolvedNotPasswordGen.load(std::memory_order_acquire),
			_probeGen.load(std::memory_order_acquire))) {
	case PasswordResolution::Pending:
		return HeldResolution::Pending;
	case PasswordResolution::Password:
		return HeldResolution::Password;
	case PasswordResolution::NotPasswordAnswered:
		return HeldResolution::NotPasswordAnswered;
	case PasswordResolution::NormalUnconfirmed:
	default:
		return HeldResolution::NormalUnconfirmed;
	}
}

static VOID CALLBACK heldFlushTimerProc(HWND, UINT, UINT_PTR, DWORD);

static void updateHeldTimer() {
	UINT_PTR id = s_heldTimerId.load(std::memory_order_acquire);
	if (s_heldKeys.wantsTimer()) {
		if (id == 0)
			s_heldTimerId.store(SetTimer(NULL, 0, HELD_TIMER_MS, heldFlushTimerProc), std::memory_order_release);
	} else if (id != 0) {
		s_heldTimerId.store(0, std::memory_order_release);
		KillTimer(NULL, id);
	}
}

static size_t sendHeldKeys(const std::vector<HeldKey>& keys, ULONG_PTR marker) {
	if (keys.empty())
		return 0;
	std::vector<INPUT> inputs(keys.size());
	for (size_t i = 0; i < keys.size(); i++) {
		INPUT& in = inputs[i];
		ZeroMemory(&in, sizeof(in));
		in.type = INPUT_KEYBOARD;
		in.ki.wVk = (WORD)keys[i].vkCode;
		in.ki.wScan = (WORD)keys[i].scanCode;
		in.ki.dwFlags = (keys[i].keyUp ? KEYEVENTF_KEYUP : 0) | ((keys[i].flags & LLKHF_EXTENDED) ? KEYEVENTF_EXTENDEDKEY : 0);
		in.ki.dwExtraInfo = marker;
	}
	return SendInput((UINT)inputs.size(), inputs.data(), sizeof(INPUT));
}

static void flushHeld(const HeldFlush& flush) {
	assertHeldKeyThread();
	if (flush.route != HeldRoute::None && !flush.keys.empty()) {
		ULONG_PTR marker = flush.route == HeldRoute::Engine ? EASYKEY_REPLAY_ENGINE : EASYKEY_REPLAY_RAW;
		size_t sent = sendHeldKeys(flush.keys, marker);
		if (sent < flush.keys.size()) {
			//a short send (a full input queue, UIPI): one immediate retry of
			//the tail, then the loss stops being silent (A2-1)
			std::vector<HeldKey> tail(flush.keys.begin() + sent, flush.keys.end());
			size_t resent = sendHeldKeys(tail, marker);
			if (resent < tail.size()) {
				tail.erase(tail.begin(), tail.begin() + resent);
				//the engine's word no longer matches the screen either way
				_inputBypassedEngine = true;
				if (flush.route == HeldRoute::Engine)
					s_heldKeys.requeueUnsent(tail, GetTickCount64());
				//a raw short-send is the last resort failing: drop the tail,
				//the resync above keeps the next word honest
			}
		}
	}
	updateHeldTimer();
}

static VOID CALLBACK heldFlushTimerProc(HWND, UINT, UINT_PTR, DWORD) {
	uint64_t now = GetTickCount64();
	isPasswordRawActiveOnHookThread(now); //applies the 60 ms pending timeout
	flushHeld(pollHeldKeys(now));
}

//worker thread: the probe answered. The timer is armed whenever keys are held,
//so post its own WM_TIMER (a registered timer, so DispatchMessage calls the
//proc) to flush now instead of up to one tick later. Nothing held: no timer, no post.
static void wakeHeldKeysFromWorker() {
	UINT_PTR id = s_heldTimerId.load(std::memory_order_acquire);
	if (id != 0 && s_hookThreadId != 0)
		PostThreadMessage(s_hookThreadId, WM_TIMER, id, (LPARAM)heldFlushTimerProc);
}

//teardown: held keys go out raw, never lost
static void flushHeldRawForTeardown() {
	if (s_hookThreadId != 0 && GetCurrentThreadId() != s_hookThreadId)
		return;
	flushHeld(s_heldKeys.takeRawForClick(GetTickCount64()));
	UINT_PTR id = s_heldTimerId.exchange(0, std::memory_order_acq_rel);
	if (id != 0)
		KillTimer(NULL, id);
}

static HeldKeyKind heldKeyKindOf(DWORD vkCode) {
	if (vkCode == VK_SHIFT || vkCode == VK_LSHIFT || vkCode == VK_RSHIFT)
		return HeldKeyKind::Shift;
	if (vkCode != VK_BACK && isPrintableContentKey(vkCode))
		return HeldKeyKind::Printable;
	return HeldKeyKind::Other;
}

static bool chordModifierDown() {
	return (GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_MENU) & 0x8000)
		|| (GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000);
}

void applyPasswordFeatureConfigChanges() {
	static uint64_t _lastRegCheckTick = 0;
	uint64_t now = GetTickCount64();
	if (_lastRegCheckTick == 0 || (now - _lastRegCheckTick) > 200) {
		_lastRegCheckTick = now;
		vPasswordFieldUIA = EasyKeyHelper::getRegInt(_T("vPasswordFieldUIA"), 1);
		vPasswordFieldBypass = EasyKeyHelper::getRegInt(_T("vPasswordFieldBypass"), 1);
	}

	if (!vPasswordFieldBypass) {
		stopPasswordProbeWorker();
		invalidatePasswordFieldCache();
		return;
	}

	if (!vPasswordFieldUIA) {
		stopPasswordProbeWorker();
		uint32_t oldWord = _passwordStateWord.load(std::memory_order_acquire);
		for (;;) {
			int state = getPasswordState(oldWord);
			int src = getPasswordSource(oldWord);
			if (passwordResetWhenUiaDisabled(state, src)) {
				uint64_t gen = _probeGen.fetch_add(1, std::memory_order_acq_rel) + 1;
				uint32_t normalWord = makePasswordStateWord(PW_NORMAL, PW_SRC_NONE, gen);
				if (_passwordStateWord.compare_exchange_weak(oldWord, normalWord, std::memory_order_acq_rel)) {
					_passwordStateDirty.store(true, std::memory_order_release);
					break;
				}
			} else {
				break;
			}
		}
	}
}

static bool schedulePasswordProbeIfNeeded(const PasswordFocusKey& key, bool force, DWORD preDelayMs = 0) {
	if (!vPasswordFieldBypass || !vPasswordFieldUIA)
		return false;
	if (!webContextForKey(key).probeGrade)
		return false;

	startPasswordProbeWorkerIfNeeded();
	if (!_probeThread || !_probeEvents)
		return false;

	int oldState = getPasswordState(_passwordStateWord.load(std::memory_order_acquire));
	uint64_t nowTick = GetTickCount64();
	PasswordSchedule schedule = passwordOnProbeScheduled(oldState, force, nowTick);
	if (!schedule.schedule) {
		// Sticky password on same focus key: do not downgrade
		return true;
	}

	_lastProbeTick = nowTick;
	//no request while the target changes: the worker reads this, the target, and this again
	_pendingStallGen.store(kPasswordPendingNoGeneration);
	_probeTargetHwnd.store((uintptr_t)key.hwnd);
	_probeTargetObjectId.store(key.idObject);
	_probeTargetChildId.store(key.idChild);
	_probeNotBefore.store(nowTick + preDelayMs);
	//disarm before the bump, so the new generation has no deadline until the
	//worker begins its attempt. A deadline the worker then stores for the
	//generation it already loaded does not match this one.
	_pendingDeadlineGen.store(kPasswordPendingNoGeneration, std::memory_order_release);
	_pendingDeadlineTick.store(schedule.deadline, std::memory_order_release);
	//the stall bound starts now, tick first, then the generation it belongs to
	_pendingStallTick.store(passwordStallDeadlineOnSchedule(nowTick, preDelayMs), std::memory_order_release);
	uint64_t scheduledGen = _probeGen.fetch_add(1, std::memory_order_acq_rel) + 1;
	clearChromiumFocusVerdict(scheduledGen);
	_pendingStallGen.store(scheduledGen, std::memory_order_release);

	uint32_t pendingWord = makePasswordStateWord(PW_PENDING, PW_SRC_NONE, scheduledGen);
	uint32_t prevWord = _passwordStateWord.exchange(pendingWord, std::memory_order_acq_rel);
	if (passwordScheduleMarksDirty(getPasswordState(prevWord))) {
		_passwordStateDirty.store(true, std::memory_order_release);
	}

	SetEvent(_probeEvents->wake);
	return true;
}

static void scheduleMouseUpReprobeIfNeeded(uint64_t nowTick, POINT pt) {
	if (!vPasswordFieldBypass || !vPasswordFieldUIA)
		return;

	// Sticky password on same focus key: never downgrade on mouse click (e.g. "Show password")
	if (getPasswordState(_passwordStateWord.load(std::memory_order_acquire)) == PW_PASSWORD)
		return;

	// Throttle mouse-up reprobes to at most 1 per PW_MOUSE_REPROBE_THROTTLE_MS (100 ms)
	if (_lastProbeTick != 0 && nowTick >= _lastProbeTick &&
		(nowTick - _lastProbeTick) < PW_MOUSE_REPROBE_THROTTLE_MS) {
		return;
	}

	HWND hClicked = WindowFromPoint(pt);
	if (!hClicked || !IsWindow(hClicked))
		return;

	// A click on the container itself may still land in page content:
	// Chromium reports the container as the window under the point while
	// its accessibility tree is cold. The probe reads the focused element
	// and decides; a toolbar click answers not-password
	if (!isKnownWebContentWidgetClass(hClicked) && !isKnownWebBrowserContainerClass(hClicked))
		return;

	DWORD pid = 0;
	GetWindowThreadProcessId(hClicked, &pid);
	PasswordFocusKey targetKey{ hClicked, pid, OBJID_CLIENT, 0 };

	schedulePasswordProbeIfNeeded(targetKey, false, PW_MOUSE_REPROBE_DEBOUNCE_MS);
}

void invalidatePasswordFieldCache() {
	_lastFocusKey = PasswordFocusKey{};
	_lastCharFocusKey = PasswordFocusKey{};
	_lastNormalTypingKey = PasswordFocusKey{};
	_lastCharKeyTick = 0;
	_lastProbeTick = 0;
	_webInputContext = false;
	clearNavigationSignal();
	uint64_t gen = _probeGen.fetch_add(1, std::memory_order_acq_rel) + 1;
	clearChromiumFocusVerdict(gen);
	uint32_t normalWord = makePasswordStateWord(PW_NORMAL, PW_SRC_NONE, gen);
	uint32_t prevWord = _passwordStateWord.exchange(normalWord, std::memory_order_acq_rel);
	if (getPasswordState(prevWord) != PW_NORMAL) {
		_passwordStateDirty.store(true, std::memory_order_release);
	}
}

void updatePasswordFieldState(HWND hwnd, LONG idObject, LONG idChild, bool isForegroundChange) {
	applyPasswordFeatureConfigChanges();

	if (!vPasswordFieldBypass) {
		invalidatePasswordFieldCache();
		return;
	}

	HWND focusedControl = getFocusedControlHandle(hwnd);
	DWORD pid = 0;
	if (focusedControl) {
		GetWindowThreadProcessId(focusedControl, &pid);
	}

	PasswordFocusKey currentKey{ focusedControl, pid, idObject, idChild };
	PasswordWebContext webCtx = webContextForKey(currentKey);
	//a probe-grade focus event is never dropped for an unchanged key:
	//while a browser tree is cold every field shares one key, so the event
	//itself is the only sign focus may have moved, and the probe reads the
	//focused element to decide
	if (!isForegroundChange && currentKey == _lastFocusKey && !webCtx.probeGrade)
		return;

	bool isWin32Pass = isWin32PasswordField(focusedControl);
	if (isWin32Pass) {
		_lastFocusKey = currentKey;
		_webInputContext = false;
		clearNavigationSignal();
		uint64_t gen = _probeGen.fetch_add(1, std::memory_order_acq_rel) + 1;
		clearChromiumFocusVerdict(gen);
		uint32_t win32PassWord = makePasswordStateWord(PW_PASSWORD, PW_SRC_WIN32, gen);
		uint32_t prevWord = _passwordStateWord.exchange(win32PassWord, std::memory_order_acq_rel);
		if (getPasswordState(prevWord) != PW_PASSWORD) {
			_passwordStateDirty.store(false, std::memory_order_release);
			resetTypingSessionOnHookThread();
		}
		return;
	}

	//the typing-field comparisons keep the suppression grade; the probe
	//runs on the probe grade. _webInputContext remembers the probe grade
	//so re-enabling UIA in settings re-probes a cold browser too
	bool isWebCtx = webCtx.suppressionGrade;
	_webInputContext = webCtx.probeGrade;

	uint64_t nowTick = GetTickCount64();
	//Chromium moves focus to a new tab's page and back to the address bar, and both
	//events look like web content: back in the field being typed in, no probe
	if (passwordFocusReturnsToTypingField(getPasswordState(_passwordStateWord.load(std::memory_order_acquire)),
			isForegroundChange, hasFreshNavigationSignal(nowTick), isWebCtx, currentKey == _lastNormalTypingKey)) {
		_lastFocusKey = currentKey;
		uint32_t pendingWord = _passwordStateWord.load(std::memory_order_acquire);
		//the generation the bump below moves to: the page's answer is already stale
		uint32_t normalWord = makePasswordStateWord(PW_NORMAL, PW_SRC_NONE, _probeGen.load(std::memory_order_acquire) + 1);
		if (getPasswordState(pendingWord) == PW_PENDING &&
			_passwordStateWord.compare_exchange_strong(pendingWord, normalWord, std::memory_order_acq_rel)) {
			//drop the result of the probe the page's event started, and record
			//the generation just bumped to as a not-password answer so keys
			//held across this drop flush through the engine
			uint64_t generationBeforeBump = _probeGen.fetch_add(1, std::memory_order_acq_rel);
			publishNotPasswordGeneration(passwordFastPathNotPasswordGeneration(generationBeforeBump));
			clearChromiumFocusVerdict(generationBeforeBump + 1); //it was for the page
		} else {
			dropPendingChromiumFocusVerdict();
		}
		return;
	}
	//the suppression covers churn on the control being typed in only; a
	//script move to another control in this host window is probed (A5-1)
	bool sameControlAsLastChar = (_lastCharFocusKey.hwnd != NULL &&
		currentKey == _lastCharFocusKey);
	bool suppressContinuousTyping = passwordSuppressProbeForTyping(sameControlAsLastChar,
		isForegroundChange, hasFreshNavigationSignal(nowTick), isWebCtx, nowTick, _lastCharKeyTick);

	_lastFocusKey = currentKey;
	if (suppressContinuousTyping) {
		return;
	}

	clearNavigationSignal();

	if (webCtx.probeGrade && vPasswordFieldUIA) {
		if (schedulePasswordProbeIfNeeded(currentKey, true)) {
			return;
		}
	}

	uint64_t leaveGen = _probeGen.fetch_add(1, std::memory_order_acq_rel) + 1;
	clearChromiumFocusVerdict(leaveGen);
	uint32_t normalWord = makePasswordStateWord(PW_NORMAL, PW_SRC_NONE, leaveGen);
	uint32_t prevWord = _passwordStateWord.exchange(normalWord, std::memory_order_acq_rel);
	if (passwordFocusLeaveMarksDirty(getPasswordState(prevWord))) {
		_passwordStateDirty.store(false, std::memory_order_release);
		resetTypingSessionOnHookThread();
	}
}

void setPasswordFieldBypass(bool enabled) {
	vPasswordFieldBypass = enabled ? 1 : 0;
	applyPasswordFeatureConfigChanges();
	invalidatePasswordFieldCache();
	HWND fg = GetForegroundWindow();
	updatePasswordFieldState(fg, OBJID_WINDOW, CHILDID_SELF, true);
	resetTypingSessionOnHookThread();
}

void setPasswordFieldUIA(bool enabled) {
	vPasswordFieldUIA = enabled ? 1 : 0;
	applyPasswordFeatureConfigChanges();
	if (vPasswordFieldBypass && vPasswordFieldUIA && _webInputContext && _lastFocusKey.hwnd != NULL) {
		schedulePasswordProbeIfNeeded(_lastFocusKey, true);
	}
}

static void applyGameEffects(const GameModeEffects& fx);

void exitGameChat() {
	applyGameEffects(_game.closeChat());
}

static void resetModifierState() {
	syncModifierMask();
	_lastFlag = 0;
	_isFlagKey = false;
	_hasJustUsedHotKey = false;
	_keycode = 0;
}

static void updateModifierMaskOnly(WPARAM wParam, DWORD entryVkCode) {
	//Same two reads as the main path. The game path must consume the entry
	//copy: a nested keyup overwrites keyboardData and does not restore it.
	const EntryVkConsumption sites = consumeEntryVk(entryVkCode);
	if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
		SetModifierMask((Uint16)sites.setModifierMask);
		if (sites.keyDownEscape)
			_escapeRestored = false;
	} else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
		UnsetModifierMask((Uint16)sites.unsetModifierMask);
		if (sites.keyUpEscape)
			_escapeRestored = false;
	}
}

//runs the side effects a game state transition asks for, in the order the
//original code ran them: the chat-close session reset, then the enter/leave
//reset (modifier state included), then the chat-open session start
static void applyGameEffects(const GameModeEffects& fx) {
	if (fx.chatClosed) {
		startNewSession();
		vStartSentence();
		if (IS_DOUBLE_CODE(vCodeTable)) {
			_syncKey.clear();
		}
	}
	if (fx.sessionReset) {
		resetModifierState();
		startNewSession();
		vStartSentence();
		if (IS_DOUBLE_CODE(vCodeTable)) {
			_syncKey.clear();
		}
	}
	if (fx.chatOpened) {
		startNewSession();
	}
	if (fx.bindingCleared) {
		closeGameProcessHandle();
	}
}

[[maybe_unused]] static void enterGameState() {
	applyGameEffects(_game.enterGame());
}

[[maybe_unused]] static void leaveGameState() {
	applyGameEffects(_game.leaveGame());
}

static void clearGameBinding() {
	closeGameProcessHandle();
	applyGameEffects(_game.clearBinding());
}

static void bindGameWindow(HWND hwnd, bool confirmed) {
	if (!hwnd || !IsWindow(hwnd))
		return;
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid || pid == GetCurrentProcessId())
		return;
	ensureGameProcessHandle(pid);
	applyGameEffects(_game.bind(gameWindowId(hwnd), pid, confirmed, GetTickCount64(), GetForegroundWindow() == hwnd));
}

void saveSmartSwitchKeyData() {
	getSmartSwitchKeySaveData(savedSmartSwitchKeyData);
	EasyKeyHelper::setRegBinary(_T("smartSwitchKey"), savedSmartSwitchKeyData.data(), (int)savedSmartSwitchKeyData.size());
}

static void InsertKeyLength(const Uint8& len) {
	_syncKey.push_back(len);
}

static inline void prepareKeyEvent(INPUT& input, const Uint16& keycode, const bool& isPress, const DWORD& flag=0) {
	input.type = INPUT_KEYBOARD;
	input.ki.dwFlags = isPress ? flag : flag|KEYEVENTF_KEYUP;
	input.ki.wVk = keycode;
	input.ki.wScan = 0;
	input.ki.time = 0;
	input.ki.dwExtraInfo = EASYKEY_EXTRA_INFO;
}

//a hotkey with Alt or Win eats its key, so the app sees Alt or Win pressed alone and opens its menu
//(or Start) when it is released. A key that does nothing, sent in between, stops that, as AutoHotkey does
static void maskMenuKey() {
	if (!(_flag & (MASK_ALT | MASK_WIN)))
		return;
	INPUT mask[2];
	prepareKeyEvent(mask[0], 0xE8, true); //0xE8 is unassigned
	prepareKeyEvent(mask[1], 0xE8, false);
	SendInput(2, mask, sizeof(INPUT));
}

static inline void prepareUnicodeEvent(INPUT& input, const Uint16& unicode, const bool& isPress) {
	input.type = INPUT_KEYBOARD;
	input.ki.wVk = 0;
	input.ki.wScan = unicode;
	input.ki.time = 0;
	input.ki.dwFlags = (isPress ? 0 : KEYEVENTF_KEYUP) | KEYEVENTF_UNICODE;
	input.ki.dwExtraInfo = EASYKEY_EXTRA_INFO;
}

//Part A owed-up ledger for SendCombineKey. A short SendInput can leave an
//injected key logically down: its press landed, its release did not. The
//residue is a set of unpaired injected downs, held in two file-scope slots
//beside this function and shared by both callers: an owed key2 up (virtual
//key and flags of the key2 that was inserted) and an owed Shift up (virtual
//key and flags of the Shift that was inserted). Per call, cleanup is
//attempted once in-call; what does not land stays in the slots and is
//reconciled at the next call, before that call samples or sends anything,
//or paid once at teardown. Whether SendInput returns a leading prefix
//count on a short send is a hypothesis; the ledger is built so that only
//counts inside 0..requested are ever read as a prefix, and an out-of-range
//count infers nothing. All events built here are tagged EASYKEY_EXTRA_INFO
//by prepareKeyEvent, so the hook never sees its own sends.
//
//Thread invariant: both callers are reached from keyboardHookProcess, and
//EasyKeyFree is dispatched on the same thread that installed the hook.
//Debug builds record that thread where the hook is installed and assert
//it on every read and write of the slots, including the teardown pay.
static bool s_owedKey2Up = false;
static Uint16 s_owedKey2 = 0;
static DWORD s_owedKey2Flag = 0;
static bool s_owedShiftUp = false;
static Uint16 s_owedShift = 0;
static DWORD s_owedShiftFlag = 0;

static void assertCombineKeyThread() {
#ifdef _DEBUG
	assert(s_hookThreadId == 0 || GetCurrentThreadId() == s_hookThreadId);
#endif
}

static void logCombineKey(const char* phase, UINT requested, UINT returned, DWORD err) {
	if (!vDebugKeyLog)
		return;
	char buf[256];
	char slots[96] = "";
	if (s_owedKey2Up) {
		char part[48];
		sprintf_s(part, "key2(vk=%u,flag=%lu) ", s_owedKey2, s_owedKey2Flag);
		strcat_s(slots, part);
	}
	if (s_owedShiftUp) {
		char part[48];
		sprintf_s(part, "shift(vk=%u,flag=%lu)", s_owedShift, s_owedShiftFlag);
		strcat_s(slots, part);
	}
	sprintf_s(buf, "combinekey %s req=%u ret=%u err=%lu slots=%s", phase, requested, returned, err, slots);
	writeDebugLine(buf);
}

//failure record for a primary batch or its in-call cleanup: the phase,
//this call's requested/returned counts and GetLastError, the primary's
//sent/n, ownership and diagnostic samples, and the slots remaining after
//the call's cleanup outcome is known
static void logCombineKeyPrimary(const char* phase, UINT requested, UINT returned, DWORD err,
                                 UINT sent, UINT n, bool owned, bool shiftSample, bool key2Sample) {
	if (!vDebugKeyLog)
		return;
	char buf[256];
	sprintf_s(buf, "combinekey %s req=%u ret=%u err=%lu sent=%u n=%u owned=%d shiftSample=%d key2Sample=%d slots=%s%s",
		phase, requested, returned, err, sent, n, owned ? 1 : 0, shiftSample ? 1 : 0, key2Sample ? 1 : 0,
		s_owedKey2Up ? "key2 " : "", s_owedShiftUp ? "shift" : "");
	writeDebugLine(buf);
}

//build the owed ups in send order (key2 up before Shift up); slotOf[i] is
//0 for the key2 slot, 1 for the Shift slot
static UINT buildOwedUps(INPUT (&ups)[2], int (&slotOf)[2]) {
	UINT owed = 0;
	if (s_owedKey2Up) {
		prepareKeyEvent(ups[owed], s_owedKey2, false, s_owedKey2Flag);
		slotOf[owed] = 0;
		owed++;
	}
	if (s_owedShiftUp) {
		prepareKeyEvent(ups[owed], s_owedShift, false, s_owedShiftFlag);
		slotOf[owed] = 1;
		owed++;
	}
	return owed;
}

//the first `landed` ups in send order are paid; the suffix stays owed
static void applyOwedPrefix(const int (&slotOf)[2], UINT landed) {
	for (UINT i = 0; i < landed; i++) {
		if (slotOf[i] == 0)
			s_owedKey2Up = false;
		else
			s_owedShiftUp = false;
	}
}

//Reconcile before the latch: if either slot is set, the owed ups go out as
//one SendInput. Returns false when residue remains (short or invalid
//count): the caller must not sample and must not start a new batch.
static bool reconcileOwedUps() {
	assertCombineKeyThread();
	if (!s_owedKey2Up && !s_owedShiftUp)
		return true;
	INPUT ups[2];
	int slotOf[2];
	UINT owed = buildOwedUps(ups, slotOf);
	SetLastError(0);
	UINT sent = SendInput(owed, ups, sizeof(INPUT));
	DWORD err = GetLastError();
	if (sent > owed) {
		//invalid count: infer no prefix, retain the entire owed set
		logCombineKey("reconcile-oor", owed, sent, err);
		return false;
	}
	applyOwedPrefix(slotOf, sent);
	if (sent < owed) {
		logCombineKey("reconcile", owed, sent, err);
		return false;
	}
	return true;
}

//Teardown pay, the last statement of EasyKeyFree: once per process, and
//only when a slot is set. On the tray-quit path the debug log is already
//closed, so this send does not log; its remainder is the key state.
static void payOwedUpsAtTeardown() {
	assertCombineKeyThread();
	if (!s_owedKey2Up && !s_owedShiftUp)
		return;
	INPUT ups[2];
	int slotOf[2];
	UINT owed = buildOwedUps(ups, slotOf);
	UINT sent = SendInput(owed, ups, sizeof(INPUT));
	if (sent <= owed)
		applyOwedPrefix(slotOf, sent);
}

static void SendCombineKey(const Uint16& key1, const Uint16& key2, const DWORD& flagKey1=0, const DWORD& flagKey2 = 0) {
	assertCombineKeyThread();
	if (!reconcileOwedUps())
		return; //residue remains: no sample, no new batch
	//entry latch: is a Shift physically down right now? The aggregate async
	//state is the only honest source here; the per-thread queue state can be
	//stale, and the engine packet carries no physical Shift state
	bool sampled = false;
	if (key1 == VK_SHIFT || key1 == VK_LSHIFT || key1 == VK_RSHIFT)
		sampled = GetAsyncKeyState(VK_SHIFT) < 0;
	//the key2 high bit is sampled once, for failure diagnostics only; it
	//never changes ownership or the batch
	bool key2Sample = GetAsyncKeyState(key2) < 0;
	//one batched send: borrow the held Shift (its own press and release stay
	//the user's), or supply the full chord
	INPUT out[4];
	UINT n;
	if (sampled) {
		prepareKeyEvent(out[0], key2, true, flagKey2);
		prepareKeyEvent(out[1], key2, false, flagKey2);
		n = 2;
	} else {
		prepareKeyEvent(out[0], key1, true, flagKey1);
		prepareKeyEvent(out[1], key2, true, flagKey2);
		prepareKeyEvent(out[2], key2, false, flagKey2);
		prepareKeyEvent(out[3], key1, false, flagKey1);
		n = 4;
	}
	SetLastError(0);
	UINT sent = SendInput(n, out, sizeof(INPUT));
	DWORD err = GetLastError();
	if (sent == n)
		return;
	if (sent > n) {
		//out-of-range primary return: a failure with no guessed cleanup and
		//no new debt; this branch alone carries the primary-oor tag
		logCombineKeyPrimary("primary-oor", n, sent, err, sent, n, !sampled, sampled, key2Sample);
		return;
	}
	if (sent == 0) {
		//nothing was delivered: no cleanup, no new debt
		logCombineKeyPrimary("primary", n, sent, err, sent, n, !sampled, sampled, key2Sample);
		return;
	}
	//0 < sent < n: clean up only the unpaired injected downs, once, in this
	//order. The batch is not replayed.
	INPUT clean[2];
	bool cleanIsKey2[2];
	UINT m = 0;
	if (sampled) { //borrowed, sent == 1 of 2: key2 is down
		prepareKeyEvent(clean[m], key2, false, flagKey2);
		cleanIsKey2[m] = true; m++;
	} else if (sent == 1) { //owned: only the Shift press landed
		prepareKeyEvent(clean[m], key1, false, flagKey1);
		cleanIsKey2[m] = false; m++;
	} else if (sent == 2) { //owned: Shift and key2 are down
		prepareKeyEvent(clean[m], key2, false, flagKey2);
		cleanIsKey2[m] = true; m++;
		prepareKeyEvent(clean[m], key1, false, flagKey1);
		cleanIsKey2[m] = false; m++;
	} else { //owned, sent == 3: only the Shift release is missing
		prepareKeyEvent(clean[m], key1, false, flagKey1);
		cleanIsKey2[m] = false; m++;
	}
	SetLastError(0);
	UINT c = SendInput(m, clean, sizeof(INPUT));
	DWORD cerr = GetLastError();
	if (c > m) {
		//invalid cleanup count: infer no prefix; the entire cleanup set
		//stays owed
		for (UINT j = 0; j < m; j++) {
			if (cleanIsKey2[j]) { s_owedKey2Up = true; s_owedKey2 = key2; s_owedKey2Flag = flagKey2; }
			else { s_owedShiftUp = true; s_owedShift = key1; s_owedShiftFlag = flagKey1; }
		}
		logCombineKeyPrimary("cleanup-oor", m, c, cerr, sent, n, !sampled, sampled, key2Sample);
		logCombineKeyPrimary("primary", n, sent, err, sent, n, !sampled, sampled, key2Sample);
		return;
	}
	//the first c cleanup ups landed; the unpaid suffix stays owed
	for (UINT j = c; j < m; j++) {
		if (cleanIsKey2[j]) { s_owedKey2Up = true; s_owedKey2 = key2; s_owedKey2Flag = flagKey2; }
		else { s_owedShiftUp = true; s_owedShift = key1; s_owedShiftFlag = flagKey1; }
	}
	if (c < m)
		logCombineKeyPrimary("cleanup", m, c, cerr, sent, n, !sampled, sampled, key2Sample);
	//every in-range short primary is a failure record, even when its
	//cleanup fully landed: a successful release does not mean the missing
	//chord completed. The line is written last so its slots describe the
	//residue this call actually leaves behind.
	logCombineKeyPrimary("primary", n, sent, err, sent, n, !sampled, sampled, key2Sample);
}

static void SendKeyCode(Uint32 data) {
	_newChar = (Uint16)data;
	if (!(data & CHAR_CODE_MASK)) {
		if (IS_DOUBLE_CODE(vCodeTable)) //VNI
			InsertKeyLength(1);

		_newChar = keyCodeToCharacter(data);
		if (_newChar == 0) {
			_newChar = (Uint16)data;
			prepareKeyEvent(keyEvent[0], _newChar, true);
			prepareKeyEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		} else {
			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		}
	} else {
		if (vCodeTable == 0) { //unicode 2 bytes code
			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		} else if (vCodeTable == 1 || vCodeTable == 2 || vCodeTable == 4) { //others such as VNI Windows, TCVN3: 1 byte code
			_newCharHi = HIBYTE(_newChar);
			_newChar = LOBYTE(_newChar);

			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));

			if (_newCharHi > 32) {
				if (vCodeTable == 2) //VNI
					InsertKeyLength(2);
				prepareUnicodeEvent(keyEvent[0], _newCharHi, true);
				prepareUnicodeEvent(keyEvent[1], _newCharHi, false);
				SendInput(2, keyEvent, sizeof(INPUT));
			} else {
				if (vCodeTable == 2) //VNI
					InsertKeyLength(1);
			}
		} else if (vCodeTable == 3) { //Unicode Compound
			_newCharHi = (_newChar >> 13);
			_newChar &= 0x1FFF;
			_uniChar[0] = _newChar;
			_uniChar[1] = _newCharHi > 0 ? (_unicodeCompoundMark[_newCharHi - 1]) : 0;
			InsertKeyLength(_newCharHi > 0 ? 2 : 1);
			prepareUnicodeEvent(keyEvent[0], _uniChar[0], true);
			prepareUnicodeEvent(keyEvent[1], _uniChar[0], false);
			SendInput(2, keyEvent, sizeof(INPUT));
			if (_newCharHi > 0) {
				prepareUnicodeEvent(keyEvent[0], _uniChar[1], true);
				prepareUnicodeEvent(keyEvent[1], _uniChar[1], false);
				SendInput(2, keyEvent, sizeof(INPUT));
			}
		}
	}
}

static void SendBackspace() {
	SendInput(2, backspaceEvent, sizeof(INPUT));
	if (IS_DOUBLE_CODE(vCodeTable) && !_syncKey.empty()) { //VNI or Unicode Compound
		if (_syncKey.back() > 1) {
			/*if (!(vCodeTable == 3 && containUnicodeCompoundApp(FRONT_APP))) {
				SendInput(2, backspaceEvent, sizeof(INPUT));
			}*/
			SendInput(2, backspaceEvent, sizeof(INPUT));
		}
		_syncKey.pop_back();
	}
}

static void SendEmptyCharacter() {
	if (IS_DOUBLE_CODE(vCodeTable)) //VNI or Unicode Compound
		InsertKeyLength(1);

	_newChar = 0x202F; //empty char

	prepareUnicodeEvent(keyEvent[0], _newChar, true);
	prepareUnicodeEvent(keyEvent[1], _newChar, false);
	SendInput(2, keyEvent, sizeof(INPUT));
}

//keepClipboard: a shortcut pasted into Notepad, with the key that ended it, and the clipboard given back after
static void SendNewCharString(const bool& dataFromMacro = false, const bool& keepClipboard = false) {
	_j = 0;
	_newCharSize = dataFromMacro ? (Uint16)pData->macroData.size() : pData->newCharCount;
	//a letter may take two characters (VNI Windows, Unicode combining); one more for the key that ends
	//the word and one for the terminator
	if (_newCharString.size() < _newCharSize * 2u + 2) {
		_newCharString.resize(_newCharSize * 2u + 2);
	}
	_willSendControlKey = false;
	
	if (_newCharSize > 0) {
		for (_k = dataFromMacro ? 0 : pData->newCharCount - 1;
			dataFromMacro ? _k < pData->macroData.size() : _k >= 0;
			dataFromMacro ? _k++ : _k--) {

			_tempChar = DYNA_DATA(dataFromMacro, _k);
			if (_tempChar & PURE_CHARACTER_MASK) {
				_newCharString[_j++] = static_cast<Uint16>(_tempChar);
				if (IS_DOUBLE_CODE(vCodeTable)) {
					InsertKeyLength(1);
				}
			} else if (!(_tempChar & CHAR_CODE_MASK)) {
				if (IS_DOUBLE_CODE(vCodeTable)) //VNI
					InsertKeyLength(1);
				_newCharString[_j++] = keyCodeToCharacter(_tempChar);
			} else {
				_newChar = static_cast<Uint16>(_tempChar);
				if (vCodeTable == 0) {  //unicode 2 bytes code
					_newCharString[_j++] = _newChar;
				} else if (vCodeTable == 1 || vCodeTable == 2 || vCodeTable == 4) { //others such as VNI Windows, TCVN3: 1 byte code
					_newCharHi = HIBYTE(_newChar);
					_newChar = LOBYTE(_newChar);
					_newCharString[_j++] = _newChar;

					if (_newCharHi > 32) {
						if (vCodeTable == 2) //VNI
							InsertKeyLength(2);
						_newCharString[_j++] = _newCharHi;
						_newCharSize++;
					}
					else {
						if (vCodeTable == 2) //VNI
							InsertKeyLength(1);
					}
				} else if (vCodeTable == 3) { //Unicode Compound
					_newCharHi = (_newChar >> 13);
					_newChar &= 0x1FFF;

					InsertKeyLength(_newCharHi > 0 ? 2 : 1);
					_newCharString[_j++] = _newChar;
					if (_newCharHi > 0) {
						_newCharSize++;
						_newCharString[_j++] = _unicodeCompoundMark[_newCharHi - 1];
					}

				}
			}
		}//end for
	}

	if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession) { //if is restore
		if (keyCodeToCharacter(_keycode) != 0) {
			_newCharSize++;
			_newCharString[_j++] = keyCodeToCharacter(_keycode | (restoreKeyIsCaps((_flag & MASK_SHIFT) != 0, (_flag & MASK_CAPITAL) != 0) ? CAPS_MASK : 0));
		} else {
			_willSendControlKey = true;
		}
	}
	if (pData->code == vRestoreAndStartNewSession) {
		startNewSession();
	}

	if (keepClipboard) {
		const Uint16 ending = _keycode == VK_SPACE ? (Uint16)' ' : keyCodeToCharacter(_keycode | (_flag & MASK_SHIFT ? CAPS_MASK : 0));
		if (ending != 0) {
			_newCharString[_newCharSize++] = ending;
			if (IS_DOUBLE_CODE(vCodeTable))
				InsertKeyLength(1);
		} else {
			_willSendControlKey = true;
		}
	}
	_newCharString[_newCharSize] = 0;

	const bool onClipboard = keepClipboard
		? EasyKeyHelper::borrowClipboard(wstring((LPCTSTR)_newCharString.data(), _newCharSize))
		: EasyKeyHelper::setClipboardText((LPCTSTR)_newCharString.data(), _newCharSize + 1, CF_UNICODETEXT);
	if (!onClipboard) {
		//the clipboard can't be used right now: type it, as in any other app. Pasting
		//would put in whatever another program left there
		for (int c = 0; c < _newCharSize; c++) {
			prepareUnicodeEvent(keyEvent[0], _newCharString[c], true);
			prepareUnicodeEvent(keyEvent[1], _newCharString[c], false);
			SendInput(2, keyEvent, sizeof(INPUT));
		}
		if (_willSendControlKey)
			SendKeyCode(_keycode);
		return;
	}

	//Send shift + insert
	SendCombineKey(KEY_LEFT_SHIFT, VK_INSERT, 0, KEYEVENTF_EXTENDEDKEY);
	
	//the case when hCode is vRestore or vRestoreAndStartNewSession,
	//the word is invalid and last key is control key such as TAB, LEFT ARROW, RIGHT ARROW,...
	if (_willSendControlKey) {
		SendKeyCode(_keycode);
	}
}

bool checkHotKey(int hotKeyData, bool checkKeyCode = true) {
	if ((hotKeyData & (~0x8000)) == EMPTY_HOTKEY)
		return false;
	if (HAS_CONTROL(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_CONTROL))
		return false;
	if (HAS_OPTION(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_ALT))
		return false;
	if (HAS_COMMAND(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_WIN))
		return false;
	if (HAS_SHIFT(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_SHIFT))
		return false;
	if (checkKeyCode) {
		if (GET_SWITCH_KEY(hotKeyData) != _keycode)
			return false;
	}
	return true;
}

//Vietnamese, English and Vietnamese mixed, English in turn, the order of the Settings buttons
void switchLanguage() {
	if (vTwoModesOnly) {
		if (vLanguage == 0) {
			vLanguage = 1;
			vMixedEnglish = 0;
		} else {
			vLanguage = 0;
			vMixedEnglish = 0;
		}
	} else {
		if (vLanguage == 0) {
			vLanguage = 1;
			vMixedEnglish = 0;
		} else if (!vMixedEnglish) {
			vMixedEnglish = 1;
		} else {
			vLanguage = 0;
		}
	}
	if (HAS_BEEP(vSwitchKeyStatus))
		MessageBeep(MB_OK);
	AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
	AppDelegate::getInstance()->showSwitchFlyout();
	if (vUseSmartSwitchKey && !_game.inGame) {
		saveProfileForApp();
	}
	startNewSession();
}

//Telex, VNI, Simple Telex in turn; only while typing Vietnamese
static bool isInputTypeHotKey(const bool& checkKeyCode) {
	return vSwitchInputType && checkHotKey(vInputTypeHotKey, checkKeyCode && GET_SWITCH_KEY(vInputTypeHotKey) != 0xFE);
}

void switchInputType() {
	vInputType = (vInputType + 1) % (int)EasyKeyManager::getInputType().size();
	if (HAS_BEEP(vSwitchKeyStatus))
		MessageBeep(MB_OK);
	AppDelegate::getInstance()->onInputTypeFromHotKey();
	startNewSession();
}

static void SendPureCharacter(const Uint16& ch) {
	if (ch < 128)
		SendKeyCode(ch);
	else {
		prepareUnicodeEvent(keyEvent[0], ch, true);
		prepareUnicodeEvent(keyEvent[1], ch, false);
		SendInput(2, keyEvent, sizeof(INPUT));
		if (IS_DOUBLE_CODE(vCodeTable)) {
			InsertKeyLength(1);
		}
	}
}

//the modifiers as syncModifierMask read them at this key down, see app-core/PacketDelivery.h
static bool packetMayBeInjected() {
	return canInjectPacket((_flag & MASK_CONTROL) != 0, (_flag & MASK_ALT) != 0, (_flag & MASK_WIN) != 0);
}

static void handleMacro() {
	const bool paste = vSendKeyStepByStep && shortcutNeedsPaste(pData->macroData.size(), notepadInFront());
	//fix autocomplete; Notepad suggests nothing
	if (vFixRecommendBrowser && !paste) {
		SendEmptyCharacter();
		pData->backspaceCount++;
	}

	//send backspace
	if (pData->backspaceCount > 0) {
		for (int i = 0; i < pData->backspaceCount; i++) {
			SendBackspace();
		}
	}
	//send real data
	if (paste) {
		SendNewCharString(true, true); //with the key that ended the word
		return;
	}
	if (!vSendKeyStepByStep) {
		SendNewCharString(true);
	} else {
		for (int i = 0; i < pData->macroData.size(); i++) {
			if (pData->macroData[i] & PURE_CHARACTER_MASK) {
				SendPureCharacter(static_cast<Uint16>(pData->macroData[i]));
			} else {
				SendKeyCode(pData->macroData[i]);
			}
		}
	}
	SendKeyCode(_keycode | (_flag & MASK_SHIFT ? CAPS_MASK : 0));
}

//Shift, Ctrl, Alt, Win and Caps Lock as they really are now. The hook follows them from their own key
//events, but it never sees a key up while it is gone (removed by Windows until the watchdog puts it back,
//an elevated window or the lock screen in front): a Shift left down that way made every rewritten letter
//upper case, "giÚP tÔi hOÀN thIỆN" in Firefox. The hook runs before the key changes the async state, so
//this is right for any key but the modifier being pressed.
static void syncModifierMask() {
	_flag &= ~(MASK_SHIFT | MASK_CONTROL | MASK_ALT | MASK_WIN | MASK_CAPITAL);
	if (GetAsyncKeyState(VK_SHIFT) < 0) _flag |= MASK_SHIFT;
	if (GetAsyncKeyState(VK_CONTROL) < 0) _flag |= MASK_CONTROL;
	if (GetAsyncKeyState(VK_MENU) < 0) _flag |= MASK_ALT;
	if (GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0) _flag |= MASK_WIN;
	// For caps lock case, toggling the flag isn't enough. We need to check the actual state, which should be done before each key press.
	// Example: the caps lock state can be changed without the key being pressed, or the key toggle is made with admin privilege, making the app not able to detect the change.
	if (GetKeyState(VK_CAPITAL) & 1) _flag |= MASK_CAPITAL;
}

static bool SetModifierMask(const Uint16& vkCode) {
	if (vkCode == VK_LSHIFT || vkCode == VK_RSHIFT) _flag |= MASK_SHIFT;
	else if (vkCode == VK_LCONTROL || vkCode == VK_RCONTROL) _flag |= MASK_CONTROL;
	else if (vkCode == VK_LMENU || vkCode == VK_RMENU) _flag |= MASK_ALT;
	else if (vkCode == VK_LWIN || vkCode == VK_RWIN) _flag |= MASK_WIN;
	else if (vkCode == VK_NUMLOCK) _flag |= MASK_NUMLOCK;
	else if (vkCode == VK_SCROLL) _flag |= MASK_SCROLL;
	else { 
		syncModifierMask();
		_isFlagKey = false;
		return false; 
	}
	_isFlagKey = true;
	return true;
}

static bool UnsetModifierMask(const Uint16& vkCode) {
	if (vkCode == VK_LSHIFT || vkCode == VK_RSHIFT) _flag &= ~MASK_SHIFT;
	else if (vkCode == VK_LCONTROL || vkCode == VK_RCONTROL) _flag &= ~MASK_CONTROL;
	else if (vkCode == VK_LMENU || vkCode == VK_RMENU) _flag &= ~MASK_ALT;
	else if (vkCode == VK_LWIN || vkCode == VK_RWIN) _flag &= ~MASK_WIN;
	else if (vkCode == VK_NUMLOCK) _flag &= ~MASK_NUMLOCK;
	else if (vkCode == VK_SCROLL) _flag &= ~MASK_SCROLL;
	else { 
		_isFlagKey = false;
		return false; 
	}
	_isFlagKey = true;
	return true;
}

//diagnostic log, enabled by setting registry value vDebugKeyLog = 1. It keeps going so a rare
//wrong word can be caught: every 2000 lines the file moves to EasyKeyKeyLog.old.txt
static uint64_t _debugLogOpenedAt = 0;

static bool openDebugLog() {
	if (_debugLogFile != NULL && _debugLogCount < 2000)
		return true;
	WCHAR path[MAX_PATH], oldPath[MAX_PATH];
	const DWORD length = GetTempPath(MAX_PATH, path);
	// Reserve room for the longer suffix before copying the suffixes, including their terminators.
	if (length == 0 || length > MAX_PATH - _countof(L"EasyKeyKeyLog.old.txt"))
		return false;
	memcpy(oldPath, path, length * sizeof(WCHAR));
	memcpy(path + length, L"EasyKeyKeyLog.txt", sizeof(L"EasyKeyKeyLog.txt"));
	memcpy(oldPath + length, L"EasyKeyKeyLog.old.txt", sizeof(L"EasyKeyKeyLog.old.txt"));
	if (_debugLogFile != NULL) {
		fclose(_debugLogFile);
		_debugLogFile = NULL;
		MoveFileEx(path, oldPath, MOVEFILE_REPLACE_EXISTING);
	}
	_debugLogCount = 0;
	bool opened = _wfopen_s(&_debugLogFile, path, L"w") == 0;
	if (opened && _debugLogOpenedAt == 0) {
		//the TTL runs from the first open; rotation keeps the same clock
		_debugLogOpenedAt = GetTickCount64();
		SystemTrayHelper::updateData();
	}
	return opened;
}

bool isDebugKeyLogOpen() {
	return _debugLogFile != NULL;
}

//stops the key log at its TTL: sentinel line, file closed, registry switch
//back to 0 so a restart does not resume recording, tray dot off
void checkDebugLogTtl() {
	if (_debugLogFile == NULL || !debugLogTtlExpired(_debugLogOpenedAt, GetTickCount64()))
		return;
	fprintf(_debugLogFile, "t=%lu logging stopped (ttl)\n", GetTickCount());
	fflush(_debugLogFile);
	closeDebugLog();
	APP_SET_DATA(vDebugKeyLog, 0);
	SystemTrayHelper::updateData();
}

static bool debugLogAlive() {
	checkDebugLogTtl();
	return vDebugKeyLog != 0;
}

static void writeDebugLine(const char* text) {
	if (!openDebugLog())
		return;
	fprintf(_debugLogFile, "t=%lu %s\n", GetTickCount(), text);
	fflush(_debugLogFile);
	_debugLogCount++;
}

static void writeDebugKeyLog(WPARAM wParam, DWORD_PTR isImeON, DWORD entryVkCode,
	DWORD entryScanCode, DWORD entryFlags, ULONG_PTR entryExtraInfo) {
	if (!debugLogAlive() || !openDebugLog())
		return;
	fprintf(_debugLogFile, "t=%lu msg=%04X vk=%02X scan=%02X flags=%02X injected=%d extra=%llX ime=%d mods=%X lang=%d app=%s\n",
		GetTickCount(), (unsigned)wParam, entryVkCode, entryScanCode, entryFlags,
		(entryFlags & LLKHF_INJECTED) ? 1 : 0, (unsigned long long)entryExtraInfo,
		(int)isImeON, _flag, vLanguage, EasyKeyHelper::getLastAppExecuteName().c_str());
	fflush(_debugLogFile);
	_debugLogCount++;
}

static void reinstallHooks(const char* reason) {
	if (!s_hooksWanted)
		return;
	HINSTANCE hInstance = GetModuleHandle(NULL);
	UnhookWindowsHookEx(hKeyboardHook);
	UnhookWindowsHookEx(hMouseHook);
	hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, keyboardHookProcess, hInstance, 0);
	s_hookThreadId = GetCurrentThreadId();
	hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, mouseHookProcess, hInstance, 0);
	_lastHookTick = GetTickCount();
	if ((int)(_rawKeyDowns - _hookKeyDowns) > 0)
		_hookKeyDowns = _rawKeyDowns;
	//the keys typed while the hook was gone reached the app as they were, start over
	startNewSession();
	syncModifierMask();
	if (vDebugKeyLog)
		writeDebugLine(reason);
}

void writeDebugProfileSave(const string& exe, int8_t packed) {
	if (!debugLogAlive() || !openDebugLog())
		return;
	fprintf(_debugLogFile, "FG_WRITE t=%llu exe=%s packed=0x%02X\n", (unsigned long long)GetTickCount64(), exe.c_str(), (unsigned char)packed);
	_debugLogCount++;
}

void closeDebugLog() {
	if (_debugLogFile != NULL) {
		fclose(_debugLogFile);
		_debugLogFile = NULL;
		_debugLogCount = 0;
		_debugLogOpenedAt = 0;
	}
}

static void writeDebugForegroundLog(HWND eventHwnd, HWND rootHwnd, const char* className, DWORD pid,
	const string& exe, HWND currentFg, const char* decision,
	const string& exeRead, const string& exeWritten, bool inGame)
{
	if (!debugLogAlive() || !openDebugLog())
		return;
	fprintf(_debugLogFile, "FG t=%llu evtHwnd=%p root=%p class=%s pid=%lu exe=%s curFg=%p dec=%s readProf=%s writeProf=%s inGame=%d\n",
		(unsigned long long)GetTickCount64(), eventHwnd, rootHwnd, className ? className : "", pid,
		exe.c_str(), currentFg, decision ? decision : "", exeRead.c_str(), exeWritten.c_str(), inGame ? 1 : 0);
	_debugLogCount++;
}

static void applyProfileForApp(const string& exe, bool fromHook, string& exeRead, string& exeWritten) {
	if (!vUseSmartSwitchKey && !vRememberCode)
		return;
	exeRead = exe;
	int8_t raw = (int8_t)peekAppInputMethodStatus(exe);
	if (raw != -1) {
		AppProfileCodec::UnpackedProfile prof = AppProfileCodec::unpack(raw, vMixedEnglish, vTwoModesOnly != 0);
		if (vUseSmartSwitchKey) {
			if (prof.language != vLanguage || (prof.hasMixedInfo && prof.mixedEnglish != vMixedEnglish)) {
				vLanguage = prof.language;
				if (!vTwoModesOnly && prof.hasMixedInfo) {
					vMixedEnglish = prof.mixedEnglish;
				} else if (vTwoModesOnly) {
					vMixedEnglish = 0;
				}
				if (!fromHook) {
					AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
				}
			}
		}
		if (vRememberCode && prof.codeTable != vCodeTable && isKnownCodeTable(prof.codeTable)) {
			if (fromHook) {
				vCodeTable = prof.codeTable;
			} else {
				APP_SET_DATA(vCodeTable, prof.codeTable);
				AppDelegate::getInstance()->onTableCode(prof.codeTable, false, false, exe);
			}
		}
	} else {
		// New app without profile! Remember current configuration as initial profile
		if (AppProfileState::shouldSaveProfile(exe, false)) {
			int8_t packed = AppProfileCodec::pack(vLanguage, vCodeTable, vMixedEnglish, vTwoModesOnly != 0, -1);
			setAppInputMethodStatus(exe, packed);
			exeWritten = exe;
			writeDebugProfileSave(exe, packed);
			if (!fromHook) {
				saveSmartSwitchKeyData();
			}
		}
	}
}

static void commitForegroundWindow(HWND hwnd, bool fromHook) {
	HWND curFg = GetForegroundWindow();
	if (!hwnd)
		hwnd = curFg;
	if (!hwnd)
		return;

	uint64_t nowTick = GetTickCount64();
	recordNavigationSignal(nowTick);

	if (!fromHook) {
		GameCandidateFinder::recordForeground(hwnd);
		if (EasyKeyHelper::isWindowElevated(hwnd))
			AppDelegate::getInstance()->onElevatedWindow(hwnd);
		updatePasswordFieldState(hwnd, OBJID_WINDOW, CHILDID_SELF, true);
	}

	HWND root = NULL;
	DWORD pid = 0;
	string exe;
	bool isAppFrameWithoutCore = false;
	EasyKeyHelper::queryWindowContext(hwnd, root, pid, exe, isAppFrameWithoutCore);
	if (!root)
		root = hwnd;

	HWND curFgRoot = curFg ? GetAncestor(curFg, GA_ROOT) : NULL;
	if (!curFgRoot)
		curFgRoot = curFg;

	bool isWindow = root && IsWindow(root);
	bool isVisible = root && IsWindowVisible(root);
	bool isIconic = root && IsIconic(root);
	bool isCloaked = root && EasyKeyHelper::isWindowCloaked(root);
	bool isEasyKey = (pid == GetCurrentProcessId());
	bool isGame = isGameApp(exe);

	AppProfileState::Decision decision = _appProfileState.onForegroundEvent(
		(uint64_t)root,
		(uint64_t)curFgRoot,
		isWindow,
		isVisible,
		isIconic,
		isCloaked,
		isEasyKey,
		isAppFrameWithoutCore,
		exe,
		isGame
	);

	char className[64] = { 0 };
	if (root)
		GetClassNameA(root, className, sizeof(className));

	const char* decStr = "Unknown";
	switch (decision) {
	case AppProfileState::Decision::AlreadyCommitted: decStr = "AlreadyCommitted"; break;
	case AppProfileState::Decision::IgnoreStale: decStr = "IgnoreStale"; break;
	case AppProfileState::Decision::IgnoreShellTransition: decStr = "IgnoreShellTransition"; break;
	case AppProfileState::Decision::IgnoreUwpWithoutCore: decStr = "IgnoreUwpWithoutCore"; break;
	case AppProfileState::Decision::IgnoreUnknownExe: decStr = "IgnoreUnknownExe"; break;
	case AppProfileState::Decision::CommitGame: decStr = "CommitGame"; break;
	case AppProfileState::Decision::CommitApp: decStr = "CommitApp"; break;
	}

	string exeRead = "";
	string exeWritten = "";

	if (decision == AppProfileState::Decision::AlreadyCommitted) {
		// Already active foreground window, keep active typing session completely intact!
	} else if (decision == AppProfileState::Decision::CommitGame) {
		_foregroundExcluded.store(isExcludedApp(exe), std::memory_order_release);
		updateForegroundCandidateCache(root);
		// CommitGame already means the exe is a saved game. Bind it and enter
		// combat whether or not the lobby filter accepts the window. Session
		// reset and the game profile match the eligible path.
		startNewSession();
		vStartSentence();
		EasyKeyHelper::setLastStableApp(exe, true);
		bindGameWindow(root, true);
		_game.forceInGame();

		if (fromHook && s_rawInputWindow) {
			PostMessage(s_rawInputWindow, WM_DEFERRED_FOREGROUND, (WPARAM)hwnd, 0);
		}
	} else if (decision == AppProfileState::Decision::CommitApp) {
		_foregroundExcluded.store(isExcludedApp(exe), std::memory_order_release);
		startNewSession();
		vStartSentence();
		EasyKeyHelper::setLastStableApp(exe, false);
		bool boundAlive = (_game.windowId != 0 && IsWindow(gameBoundHwnd()));
		bool procAlive = isGameProcessAlive(boundAlive);
		applyGameEffects(_game.onForegroundChangedAway(nowTick, procAlive, boundAlive));

		// Point 2: Shared profile application
		applyProfileForApp(exe, fromHook, exeRead, exeWritten);

		if (fromHook) {
			if (s_rawInputWindow) {
				PostMessage(s_rawInputWindow, WM_DEFERRED_FOREGROUND, (WPARAM)hwnd, 0);
			}
		} else {
			SystemTrayHelper::updateData();
		}
	}

	if (vDebugKeyLog) {
		writeDebugForegroundLog(hwnd, root, className, pid, exe, curFg, decStr, exeRead, exeWritten, _game.inGame);
	}
}

//Windows silently removes a low-level hook that once answered too slowly (LowLevelHooksTimeout),
//after which keys reach the app untouched ("chaats" instead of "chất") until the hook is back.
//Raw keyboard input (onRawKeyboard) finds a lost keyboard hook on the next key; this timer is
//the fallback: input that keeps arriving without reaching the hooks means they are gone.
void checkHooks() {
	LASTINPUTINFO info = { sizeof(info) };
	if (!GetLastInputInfo(&info))
		return;
	DWORD now = GetTickCount();
	if (now - info.dwTime > 3000 || (int)(info.dwTime - _lastHookTick) < 1000)
		return;
	//an elevated window gets input the hooks are not allowed to see
	HWND foreground = GetForegroundWindow();
	if (foreground && EasyKeyHelper::isWindowElevated(foreground))
		return;
	reinstallHooks("hooks reinstalled (timer)");
}

//raw input gets every key from a keyboard, hook or not. Windows calls the low-level hooks before
//it makes the raw input, so a key press the hook did not see means the keyboard hook is gone.
//checkHooks alone missed it while the mouse moved: the mouse hook still ran and looked alive
static void onRawKeyboard(HRAWINPUT input) {
	RAWINPUT raw;
	UINT size = sizeof(raw);
	if (GetRawInputData(input, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1 ||
		raw.header.dwType != RIM_TYPEKEYBOARD || raw.header.hDevice == NULL) //no device: sent by software
		return;
	if (raw.data.keyboard.Message != WM_KEYDOWN && raw.data.keyboard.Message != WM_SYSKEYDOWN)
		return;
	//the hook runs first, so its count is ahead or equal unless it missed keys; allow one to be safe
	if ((int)(++_rawKeyDowns - _hookKeyDowns) < 2)
		return;
	//an elevated window gets input the hooks are not allowed to see
	HWND foreground = GetForegroundWindow();
	if (foreground && EasyKeyHelper::isWindowElevated(foreground)) {
		_hookKeyDowns = _rawKeyDowns;
		return;
	}
	reinstallHooks("hooks reinstalled (raw input)");
}

static LRESULT CALLBACK rawInputProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	if (message == WM_INPUT) {
		onRawKeyboard((HRAWINPUT)lParam);
	} else if (message == WM_DEFERRED_FOREGROUND && s_hooksWanted) {
		HWND fgHwnd = (HWND)wParam;
		if (fgHwnd && IsWindow(fgHwnd)) {
			GameCandidateFinder::recordForeground(fgHwnd);
			if (EasyKeyHelper::isWindowElevated(fgHwnd))
				AppDelegate::getInstance()->onElevatedWindow(fgHwnd);
			//this finds out what the focused field is and replaces the old answer;
			//clearing it afterwards let a password field be typed in as normal.
			//Another window in front by now has its own event
			if (GetForegroundWindow() == fgHwnd)
				updatePasswordFieldState(fgHwnd, OBJID_WINDOW, CHILDID_SELF, true);
		}
		EasyKeyHelper::setRegInt(_T("vCodeTable"), vCodeTable);
		AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
		SystemTrayHelper::updateData();
		saveSmartSwitchKeyData();
	}
	return DefWindowProc(hWnd, message, wParam, lParam);
}

static void registerRawKeyboardDevice(bool enable) {
	if (!s_rawInputWindow)
		return;
	//only the hook counted while the watch was off: start even, or that lead
	//hides a lost hook for as many keys
	if (enable)
		_hookKeyDowns = _rawKeyDowns;
	RAWINPUTDEVICE device = {};
	device.usUsagePage = 0x01; //generic desktop
	device.usUsage = 0x06;     //keyboard
	//RIDEV_REMOVE requires a null target. While the device is removed, Windows
	//calls this process's low-level keyboard hook for its own windows again.
	device.dwFlags = enable ? RIDEV_INPUTSINK : RIDEV_REMOVE;
	device.hwndTarget = enable ? s_rawInputWindow : NULL;
	RegisterRawInputDevices(&device, 1, sizeof(device));
}

static void watchRawKeyboard() {
	WNDCLASS wc = {};
	wc.lpfnWndProc = rawInputProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpszClassName = _T("EasyKeyRawInput");
	RegisterClass(&wc);
	HWND window = CreateWindow(wc.lpszClassName, NULL, 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, wc.hInstance, NULL);
	s_rawInputWindow = window;
	if (!window)
		return;
	registerRawKeyboardDevice(true);
}

void setRawKeyboardWatch(bool enable) {
	if (enable && !s_rawInputWindow) {
		watchRawKeyboard();
		return;
	}
	registerRawKeyboardDevice(enable);
}

LRESULT CALLBACK keyboardHookProcess(int nCode, WPARAM wParam, LPARAM lParam) {
#ifdef EASYKEY_HOOK_PROFILE
	HookProfile::Scope hookProfile(nCode, wParam, lParam, s_rigAdmitInjected);
#endif
	if (nCode < 0)
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);

	_lastHookTick = GetTickCount();
	keyboardData = (KBDLLHOOKSTRUCT *)lParam;
	//Taken at entry. A nested keyup stores its own lParam in keyboardData and does not restore it.
	//After the first possible SendInput, shared hook data is stale by construction -
	//only entry copies may be read, including in helpers called from this hook.
	const DWORD entryVkCode = keyboardData->vkCode;
	const DWORD entryScanCode = keyboardData->scanCode;
	const DWORD entryFlags = keyboardData->flags;
	const ULONG_PTR entryExtraInfo = keyboardData->dwExtraInfo;
	if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) && !(keyboardData->flags & LLKHF_INJECTED))
		_hookKeyDowns++;
	//ignore my event
	if (keyboardData->dwExtraInfo == EASYKEY_EXTRA_INFO) {
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}
	//hold-and-reinject replays (wiring step 1): never held again
	bool isReplay = false;
	if (keyboardData->dwExtraInfo == EASYKEY_REPLAY_RAW && (keyboardData->flags & LLKHF_INJECTED)) {
		s_heldKeys.onReplayReturned();
		if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)
			_inputBypassedEngine = true;
		flushHeld(pollHeldKeys(GetTickCount64()));
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}
	if (keyboardData->dwExtraInfo == EASYKEY_REPLAY_ENGINE && (keyboardData->flags & LLKHF_INJECTED)) {
		s_heldKeys.onReplayReturned();
		isReplay = true; //processed as typed input below
	}

	HWND currentFg = GetForegroundWindow();
	HWND currentFgRoot = currentFg ? GetAncestor(currentFg, GA_ROOT) : NULL;
	if (!currentFgRoot) currentFgRoot = currentFg;
	static HWND s_lastHookFgRoot = NULL;
	if (currentFgRoot && currentFgRoot != (HWND)_appProfileState.getCommittedRoot()) {
		if (currentFgRoot != s_lastHookFgRoot) {
			s_lastHookFgRoot = currentFgRoot;
			commitForegroundWindow(currentFg, true);
		}
	}

	uint64_t nowTick = GetTickCount64();
#ifdef EASYKEY_HOOK_PROFILE
	hookProfile.mark(0);
#endif
	if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) && !(keyboardData->flags & LLKHF_INJECTED)) {
		if (isFocusNavigationKey(keyboardData->vkCode)) {
			recordNavigationSignal(nowTick);
		} else if (!(OTHER_CONTROL_KEY) && isPrintableContentKey(keyboardData->vkCode)) {
			_lastCharKeyTick = nowTick;
			_lastCharFocusKey = _lastFocusKey;
			clearNavigationSignal();
		}
	}

	bool passwordRaw = isPasswordRawActiveOnHookThread(nowTick);
	//an app EasyKey stays out of: keys pass raw, as in a password field. Entering
	//one drops the word in progress, so nothing typed there is carried out of it
	bool excludedRaw = _foregroundExcluded.load(std::memory_order_acquire);
	static bool s_wasExcludedRaw = false;
	if (excludedRaw != s_wasExcludedRaw) {
		s_wasExcludedRaw = excludedRaw;
		if (excludedRaw)
			resetTypingSessionOnHookThread();
		if (vDebugKeyLog)
			writeDebugLine(excludedRaw ? "keys pass raw: excluded app" : "keys back to the engine (excluded app left)");
	}
	flushHeld(pollHeldKeys(nowTick));
#ifdef EASYKEY_HOOK_PROFILE
	hookProfile.mark(1);
#endif
	//Post-flush reads consume the entry copies. SendInput inside flushHeld
	//re-enters the hook and overwrites keyboardData.
	const PostFlushConsumption postFlush = consumePostFlushEntry(entryVkCode, entryScanCode, entryFlags, (uint64_t)entryExtraInfo);
	//physical keys only: our replays are never held again, and keys other
	//tools inject are typed input as today (the test-only rig switch adds
	//injected keys stamped EASYKEY_RIG_MARKER, HeldKeyAdmit.h). Combat game mode never holds.
	//The injected bit and dwExtraInfo are the entry copies. A replay left in
	//the global slot must not change this decision.
	if (!isReplay && !excludedRaw && heldKeyAdmissible(postFlush.admitInjected, postFlush.admitExtra, s_rigAdmitInjected)
		&& (!_game.inGame || _game.chatOpen)) {
		HeldKey held;
		held.vkCode = postFlush.heldVk;
		held.scanCode = postFlush.heldScan;
		held.flags = postFlush.heldFlags;
		held.keyUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);
		bool pending = getPasswordState(_passwordStateWord.load(std::memory_order_acquire)) == PW_PENDING;
		HeldAdmit admitted = s_heldKeys.admit(held, heldKeyKindOf(held.vkCode), chordModifierDown(), pending, nowTick);
		if (admitted == HeldAdmit::Hold) {
			updateHeldTimer();
			return 1;
		}
		if (admitted == HeldAdmit::FlushThenInject) {
			flushHeld(s_heldKeys.takeRawForChord(nowTick));
			const std::vector<HeldKey> trailing{ held };
			if (sendHeldKeys(trailing, EASYKEY_REPLAY_ENGINE) == 1 || sendHeldKeys(trailing, EASYKEY_REPLAY_ENGINE) == 1)
				return 1;
			//Windows refused the copy twice: let the real key through rather than
			//lose it. The copy counted as on its way never comes back
			s_heldKeys.onReplayReturned();
		}
	}

	//the key log stops at this return, so say once when keys start and stop
	//passing raw for a password field (no key is written here)
	static int s_loggedPasswordRaw = -1;
	if (vDebugKeyLog && s_loggedPasswordRaw != (passwordRaw ? 1 : 0)) {
		s_loggedPasswordRaw = passwordRaw ? 1 : 0;
		int pwState = getPasswordState(_passwordStateWord.load(std::memory_order_acquire));
		char line[96];
		if (passwordRaw)
			sprintf_s(line, "keys pass raw: password state=%d", pwState);
		else
			sprintf_s(line, "keys back to the engine (password state=%d)", pwState);
		writeDebugLine(line);
	}
	if (passwordRaw || excludedRaw) {
		if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)
			_inputBypassedEngine = true;
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}
	if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) && isPrintableContentKey(postFlush.printableVk))
		_lastNormalTypingKey = _lastFocusKey;

	//fast-path game window binding check (confirmed bindings persist for the lifetime of the game window/process;
	//only unconfirmed armed bindings expire after the armed TTL)
	HWND fg = NULL;
	if (_game.processId != 0 || _game.windowId != 0) {
		HWND fgHwnd = GetForegroundWindow();
		updateForegroundCandidateCache(fgHwnd);

		bool boundAlive = (_game.windowId != 0 && IsWindow(gameBoundHwnd()));
		bool processAlive = isGameProcessAlive(boundAlive);
		uint64_t fgId = gameWindowId(fgHwnd);
		DWORD fgPid = s_fgCandidateCache.pid;
		bool candidateEligible = false; //lobby-filter bit removed (A4-1); GameModeState ignores it
		bool candidateExeIsGame = s_fgCandidateCache.exeIsGame;

		GameModeState::BindingCheck check = _game.onKeyboardBindingCheck(
			nowTick,
			processAlive,
			boundAlive,
			fgId,
			fgPid,
			candidateEligible,
			candidateExeIsGame
		);
		applyGameEffects(check.effects);
		if (check.rebindOccurred && fgHwnd != NULL && fgPid != 0) {
			ensureGameProcessHandle(fgPid);
		}
		if (check.useForeground)
			fg = fgHwnd;
	}

	//game mode: keys go straight to the game (skills on Q, W, E, R, Alt+W...) until Enter opens the chat;
	//Enter (send) or Esc (close) ends the chat. In game chat, typing keys flow through to the Vietnamese typing engine.
	struct GameChatCloseScope {
		bool armed = false;
		~GameChatCloseScope() {
			if (armed) {
				applyGameEffects(_game.closeChat());
			}
		}
	} gameChatCloser;

	if (_game.inGame) {
		if (!_game.chatOpen) {
			// Combat mode: all keys go straight to the game raw; language hotkeys are suppressed
			updateModifierMaskOnly(wParam, entryVkCode);
			_lastFlag = 0;
			_hasJustUsedHotKey = false;
			if (wParam != WM_KEYDOWN && wParam != WM_SYSKEYDOWN) {
				return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
			}
			if (!_isFlagKey)
				_keycode = (Uint16)postFlush.combatKeycode;
			GameModeState::KeyInput keyInput;
			keyInput.vkCode = _keycode;
			keyInput.altOrCtrl = (_flag & (MASK_ALT | MASK_CONTROL)) != 0;
			applyGameEffects(_game.onGameKeyDown(keyInput));
			return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
		}

		// Game chat is active:
		if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
			//this key, whatever the one before it was: _isFlagKey still describes
			//the previous event here, and after a Shift it hid an Enter or a "/"
			GameModeState::KeyInput keyInput;
			keyInput.vkCode = (Uint16)postFlush.chatKeycode;
			keyInput.altOrCtrl = (_flag & (MASK_ALT | MASK_CONTROL)) != 0;

			if (_game.isKeyRawPassThrough(keyInput)) {
				// Esc (cancel & return to combat), or /command tokens go raw
				applyGameEffects(_game.onGameKeyDown(keyInput));
				return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
			}

			if (keyInput.vkCode == GameModeState::kVkReturn && !keyInput.altOrCtrl) {
				// Enter in game chat finishes the last word through the engine first (e.g. English restore
				// see -> see, smart typing afk -> afk), then closes the chat when this hook call completes!
				gameChatCloser.armed = true;
			} else {
				// In-game Vietnamese chat typing key: advance state machine token tracking and fall through to typing engine!
				applyGameEffects(_game.onGameKeyDown(keyInput));
			}
		}
		// Key-up events and regular chat typing keys fall through to modifier mask and Vietnamese typing engine
	}

	//ignore if IME pad is open when typing Japanese/Chinese...
	HWND hWnd = (fg != NULL) ? fg : GetForegroundWindow();
	DWORD_PTR isImeON = 0;
	DWORD foregroundProcess = 0;
	DWORD foregroundThread = GetWindowThreadProcessId(hWnd, &foregroundProcess);
	//EasyKey's own windows (the shortcut list) take Vietnamese and never an IME
	if (foregroundProcess != GetCurrentProcessId()) {
		uint16_t langId = (uint16_t)LOWORD((DWORD_PTR)GetKeyboardLayout(foregroundThread));
		//the open-status answer is cached per foreground thread and layout:
		//the query is a cross-process message on the hook path, and the
		//answer only changes with the foreground, the layout, an IME toggle
		//key, or a mouse toggle on the language bar
		bool toggleKey = entryVkCode == VK_PROCESSKEY ||
			(entryVkCode == VK_SPACE && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) ||
			(entryVkCode == VK_OEM_3 && (GetAsyncKeyState(VK_MENU) & 0x8000));
		ImeGate::ImeCacheEvent event = s_imeCacheMouseUp ? ImeGate::ImeCacheEvent::MouseUp
			: toggleKey ? ImeGate::ImeCacheEvent::ToggleKey : ImeGate::ImeCacheEvent::None;
		s_imeCacheMouseUp = false;
		//only an open IME on a CJK or Windows Vietnamese keyboard is composing and
		//needs the keys; PowerPoint reports the IME as open on a plain en-US
		//layout. On any other layout the answer is not used, so it is not asked
		//for: that is a cross-process message on the hook path
		if (!ImeGate::shouldBypassForIme(true, langId)) {
			s_imeCache = {};
		} else if (ImeGate::imeCacheNeedsQuery(s_imeCache, foregroundThread, langId, event)) {
			HWND hIME = ImmGetDefaultIMEWnd(hWnd);
			DWORD_PTR open = 0;
			//don't block the hook on a hung window, Windows removes hooks that exceed LowLevelHooksTimeout
			SendMessageTimeout(hIME, WM_IME_CONTROL, IMC_GETOPENSTATUS, 0, SMTO_ABORTIFHUNG, 50, &open);
			s_imeCache = {foregroundThread, langId, true, open != 0};
		}
		isImeON = s_imeCache.open ? 1 : 0;
	}
	if (vDebugKeyLog) {
		writeDebugKeyLog(wParam, isImeON, entryVkCode, entryScanCode, entryFlags, entryExtraInfo);
	}
	if (isImeON) {
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	//check modifier key. These four sites consume the entry copy. A nested
	//keyup overwrites keyboardData and does not restore it.
	const EntryVkConsumption sites = consumeEntryVk(entryVkCode);
	if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
		SetModifierMask((Uint16)sites.setModifierMask);
		if (sites.keyDownEscape)
			_escapeRestored = false;
	} else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
		UnsetModifierMask((Uint16)sites.unsetModifierMask);
		if (_flag == 0 && !_isFlagKey) {
			_lastFlag = 0;
			_hasJustUsedHotKey = false;
		}
		if (sites.keyUpEscape && _escapeRestored) {
			_escapeRestored = false;
			return -1;
		}
	}
	if (!_isFlagKey && wParam != WM_KEYUP && wParam != WM_SYSKEYUP)
		_keycode = (Uint16)entryVkCode;

	//switch language shortcut; convert hotkey
	if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) && !_isFlagKey && _keycode != 0) {
		if (GET_SWITCH_KEY(vSwitchKeyStatus) != _keycode && GET_SWITCH_KEY(convertToolHotKey) != _keycode &&
			!(vSwitchInputType && GET_SWITCH_KEY(vInputTypeHotKey) == _keycode)) {
			_lastFlag = 0;
		} else {
			if (GET_SWITCH_KEY(vSwitchKeyStatus) == _keycode && checkHotKey(vSwitchKeyStatus, GET_SWITCH_KEY(vSwitchKeyStatus) != 0xFE)) {
				switchLanguage();
				maskMenuKey();
				_hasJustUsedHotKey = true;
				_keycode = 0;
				return -1;
			}
			if (GET_SWITCH_KEY(convertToolHotKey) == _keycode && checkHotKey(convertToolHotKey, GET_SWITCH_KEY(convertToolHotKey) != 0xFE)) {
				AppDelegate::getInstance()->onQuickConvert();
				maskMenuKey();
				_hasJustUsedHotKey = true;
				_keycode = 0;
				return -1;
			}
			if (GET_SWITCH_KEY(vInputTypeHotKey) == _keycode && isInputTypeHotKey(true)) {
				switchInputType();
				maskMenuKey();
				_hasJustUsedHotKey = true;
				_keycode = 0;
				return -1;
			}
		}
		_hasJustUsedHotKey = _lastFlag != 0;
	} else if (_isFlagKey) {
		if (_lastFlag == 0 || _lastFlag < _flag)
			_lastFlag = _flag;
		else if (_lastFlag > _flag) {
			//check switch
			if (checkHotKey(vSwitchKeyStatus, GET_SWITCH_KEY(vSwitchKeyStatus) != 0xFE)) {
				switchLanguage();
				_hasJustUsedHotKey = true;
			}
			if (checkHotKey(convertToolHotKey, GET_SWITCH_KEY(convertToolHotKey) != 0xFE)) {
				AppDelegate::getInstance()->onQuickConvert();
				_hasJustUsedHotKey = true;
			}
			if (isInputTypeHotKey(true)) {
				switchInputType();
				_hasJustUsedHotKey = true;
			}
			_lastFlag = _flag;
			_hasJustUsedHotKey = false;
		}
		_keycode = 0;
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	//if is in english mode
	if (vLanguage == 0) {
		if (vUseMacro && vUseMacroInEnglishMode && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
			syncEngineConfig(); //vEnglishMode runs outside vKeyHandleEvent
			vEnglishMode(((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) ? vKeyEventState::KeyDown : vKeyEventState::MouseDown),
				_keycode,
				(_flag & MASK_SHIFT) || (_flag & MASK_CAPITAL),
				OTHER_CONTROL_KEY);

			if (pData->code == vReplaceMaro && packetMayBeInjected()) { //handle macro in english mode
				handleMacro(); //sends the key that ended the word too
				return -1;
			}
		}
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	//handle keyboard
	if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
		//send event signal to Engine
#ifdef EASYKEY_HOOK_PROFILE
		hookProfile.mark(2);
#endif
		vKeyHandleEvent(vKeyEvent::Keyboard,
						vKeyEventState::KeyDown,
						_keycode,
						currentEngineConfig(),
						(_flag & MASK_SHIFT && _flag & MASK_CAPITAL) ? 0 : (_flag & MASK_SHIFT ? 1 : (_flag & MASK_CAPITAL ? 2 : 0)),
						OTHER_CONTROL_KEY);
#ifdef EASYKEY_HOOK_PROFILE
		hookProfile.mark(3);
#endif
		if (pData->code == vDoNothing) { //do nothing
			if (IS_DOUBLE_CODE(vCodeTable)) { //VNI
				if (pData->extCode == 1) { //break key
					_syncKey.clear();
				} else if (pData->extCode == 2) { //delete key
					if (_syncKey.size() > 0) {
						if (_syncKey.back() > 1 && (vCodeTable == 2 || vCodeTable == 3)) {
							//send one more backspace
							SendInput(2, backspaceEvent, sizeof(INPUT));
						}
						_syncKey.pop_back();
					}
				} else if (pData->extCode == 3) { //normal key
					InsertKeyLength(1);
				}
			}
			return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
		} else if (!packetMayBeInjected()) {
			//Bug D: with Ctrl, Alt or Win down the packet's backspaces would reach the app as Ctrl+Backspace
			//(a whole word each) or Alt+Backspace (undo), see app-core/PacketDelivery.h. Send nothing, let
			//the user's own chord through and forget the word: the engine has already rewritten its buffer
			//for a packet that never reached the screen
			startNewSession();
			if (IS_DOUBLE_CODE(vCodeTable))
				_syncKey.clear();
			return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
		} else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) { //handle result signal
			_escapeRestored = _keycode == VK_ESCAPE;
			//a count past the engine window cannot be honored; drop the whole
			//packet rather than send its text without its backspaces
			if (!packetHonorable(pData->backspaceCount, pData->newCharCount, MAX_BUFF)) {
				startNewSession();
				return -1; //consume event
			}
			//fix autocomplete (app-core/PacketDelivery.h, browserSuggestionFix)
			if (vFixRecommendBrowser && pData->extCode != 4) {
				bool chromium = vFixChromiumBrowser &&
					std::find(_chromiumBrowser.begin(), _chromiumBrowser.end(), EasyKeyHelper::getLastAppExecuteName()) != _chromiumBrowser.end();
				switch (browserSuggestionFix(true, true, chromium, chromium ? chromiumFocusVerdict() : ChromiumFocus::Unknown,
					pData->backspaceCount, MAX_BUFF)) {
				case BrowserSuggestionFix::SelectLast:
					//select the last character so the backspace takes the suggestion with it; with nothing to delete
					//(e.g. upper case first char) selecting would eat the character before the caret.
					//Always send the backspaces: pages that track keys themselves (typing tests) ignore the
					//selection, so typing over it would leave the old letter there ("so6" gave "soô")
					//only when the backspaces below are really sent, or the selection would stay behind.
					//Web pages get plain backspaces: the TikTok LIVE chat deleted the selection and one more letter
					SendCombineKey(KEY_LEFT_SHIFT, KEY_LEFT, 0, KEYEVENTF_EXTENDEDKEY);
					break;
				case BrowserSuggestionFix::EmptyChar:
					SendEmptyCharacter();
					pData->backspaceCount++;
					break;
				case BrowserSuggestionFix::None:
					break;
				}
			}
			
			//send backspace (the honorable check above bounds the count to the
			//engine window; the empty-character fix may have added one more)
			if (pData->backspaceCount > 0) {
				for (_i = 0; _i < pData->backspaceCount; _i++) {
					SendBackspace();
				}
			}

			//send new character
			if (!vSendKeyStepByStep) {
				if (pData->newCharCount > 0 || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
					SendNewCharString();
				}
			} else {
				if (pData->newCharCount > 0 && pData->newCharCount <= MAX_BUFF) {
					for (int i = pData->newCharCount - 1; i >= 0; i--) {
						SendKeyCode(pData->charData[i]);
					}
				}
				if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
					SendKeyCode(_keycode | (restoreKeyIsCaps((_flag & MASK_SHIFT) != 0, (_flag & MASK_CAPITAL) != 0) ? CAPS_MASK : 0));
				}
				if (pData->code == vRestoreAndStartNewSession) {
					startNewSession();
				}
			}
		} else if (pData->code == vReplaceMaro) { //MACRO
			handleMacro();
		}
		return -1; //consume event
	}
	return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

LRESULT CALLBACK mouseHookProcess(int nCode, WPARAM wParam, LPARAM lParam) {
	if (nCode < 0)
		return CallNextHookEx(hMouseHook, nCode, wParam, lParam);

	_lastHookTick = GetTickCount();
	mouseData = (MSLLHOOKSTRUCT *)lParam;

	uint64_t nowTick = GetTickCount64();
	if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN || wParam == WM_LBUTTONUP) {
		recordNavigationSignal(nowTick);
	}
	if (wParam == WM_LBUTTONUP || wParam == WM_RBUTTONUP || wParam == WM_MBUTTONUP)
		s_imeCacheMouseUp = true; //the language bar toggles the IME by mouse
	if (wParam == WM_LBUTTONUP) {
		scheduleMouseUpReprobeIfNeeded(nowTick, mouseData->pt);
	}
	if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN || wParam == WM_XBUTTONDOWN) {
		flushHeld(s_heldKeys.takeRawForClick(nowTick)); //held keys go raw before the click passes
	}

	if (isPasswordRawActiveOnHookThread(nowTick)) {
		if (wParam != WM_MOUSEMOVE && wParam != WM_MOUSEWHEEL && wParam != WM_MOUSEHWHEEL)
			_inputBypassedEngine = true; //a click the engine did not see: the caret may have moved
		return CallNextHookEx(hMouseHook, nCode, wParam, lParam);
	}

	if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN) {
		if (_game.processId != 0 || _game.windowId != 0) {
			HWND fg = GetForegroundWindow();
			updateForegroundCandidateCache(fg);

			bool boundAlive = (_game.windowId != 0 && IsWindow(gameBoundHwnd()));
			bool processAlive = isGameProcessAlive(boundAlive);
			uint64_t fgId = gameWindowId(fg);
			DWORD fgPid = s_fgCandidateCache.pid;
			bool candidateEligible = false; //lobby-filter bit removed (A4-1); GameModeState ignores it
			bool candidateExeIsGame = s_fgCandidateCache.exeIsGame;

			GameModeEffects fx = _game.onMouseBindingCheck(
				nowTick,
				processAlive,
				boundAlive,
				fgId,
				fgPid,
				candidateEligible,
				candidateExeIsGame
			);
			applyGameEffects(fx);
			if (_game.inGame && fg != NULL && fgPid != 0) {
				ensureGameProcessHandle(fgPid);
			}
		}
	}

	//game mode: click to exit chat
	if (_game.inGame && _game.chatOpen) {
		if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN) {
			exitGameChat();
		}
		// In game chat, do not forward other mouse events (XBUTTON, button-up) to typing engine
	} else {
		switch (wParam) {
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
		case WM_MBUTTONDOWN:
		case WM_XBUTTONDOWN:
		case WM_NCXBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
		case WM_MBUTTONUP:
		case WM_XBUTTONUP:
		case WM_NCXBUTTONUP:
			//send event signal to Engine
			vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0, currentEngineConfig());
			if (IS_DOUBLE_CODE(vCodeTable)) { //VNI
				_syncKey.clear();
			}
			break;
		}
	}
	return CallNextHookEx(hMouseHook, nCode, wParam, lParam);
}

VOID CALLBACK winEventProcCallback(HWINEVENTHOOK /*hWinEventHook*/, DWORD dwEvent, HWND hwnd, LONG idObject, LONG idChild, DWORD /*dwEventThread*/, DWORD /*dwmsEventTime*/) {
	if (dwEvent == EVENT_SYSTEM_FOREGROUND) {
		commitForegroundWindow(hwnd, false);
	} else if (dwEvent == EVENT_OBJECT_FOCUS) {
		if (isAcceptedFocusObjectId(idObject)) {
			updatePasswordFieldState(hwnd, idObject, idChild, false);
		}
	}
}
