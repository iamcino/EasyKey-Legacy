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
#pragma once
#include "stdafx.h"

extern int CF_RTF;
extern int CF_HTML;
extern int CF_EASYKEY;

class EasyKeyHelper {
private:
	static void openRegKey();
public:
	static void setRegInt(LPCTSTR key, const int& val);
	static int getRegInt(LPCTSTR key, const int& defaultValue);

	static void setRegBinary(LPCTSTR key, const BYTE* pData, const int& size);
	static BYTE* getRegBinary(LPCTSTR key, DWORD& outSize);

	static void registerRunOnStartup(const int& val, bool duringInit = false);

	static bool isWindowCloaked(HWND hWnd);
	static string queryProcessExe(DWORD pid);
	static bool queryWindowContext(HWND hwnd, HWND& outRoot, DWORD& outPid, string& outExe, bool& outIsAppFrameWithoutCore);
	static const string& getLastStableAppExecuteName();
	static void setLastStableApp(const string& exe, bool isGame);
	static bool isLastStableGame();

	static string getFrontMostAppExecuteName();
	//false for the placeholders getFrontMostAppExecuteName gives before any app was used
	static bool isRealApp(const string& exe);
	static string getLastAppExecuteName();

	//the file this process runs from, also after takeLegacyFileName renamed it
	static wstring getFullPath();
	//an exe still named EasyKey.exe becomes "EasyKey Legacy.exe" in the same folder, and the
	//Run value follows. Returns the old path, empty when nothing was renamed. Call it only
	//while no other EasyKey runs: that one would go on using the old path
	static wstring takeLegacyFileName();

	static wstring getClipboardText(const int& type);
	//false: nothing was put there, the clipboard is busy
	static bool setClipboardText(LPCTSTR data, const int& len, const int& type);
	//put text on the clipboard for one paste; what was there comes back a second later. Hook thread only.
	//false: nothing changed, the clipboard is busy or holds something that could not be put back
	static bool borrowClipboard(const wstring& text);
	static void giveClipboardBack();

	static bool quickConvert();

	static DWORD getVersionNumber();
	static wstring getVersionString();

	//"Ctrl + Shift + Z" for a hotkey stored like vSwitchKeyStatus, empty if none is set
	static wstring getHotKeyString(const int& hotKey);

	//vUiLanguage resolved; when it is 0, Vietnamese for Vietnamese Windows or the Vietnam region
	static bool isEnglishUi();
	//true when the window belongs to a process with a higher integrity level than EasyKey,
	//whose keystrokes the keyboard hook never sees
	static bool isWindowElevated(const HWND& hWnd);
	//remove what EasyKey added to Windows: startup entry, admin task, shortcut and settings
	static void removeFromSystem();
	//true when this start created the EasyKey settings key
	static bool isFirstRun();

	//the new EasyKey is installed: its installer wrote its Uninstall key, last, after registering
	static bool isSuccessorInstalled();
	//name of another Vietnamese keyboard that is running, such as UniKey, or empty
	static wstring findOtherKeyboard();
};

//raw keyboard watch for a lost low-level hook. Off while the Shortcut list is
//in front: a process registered for raw keyboard input does not receive its
//own WH_KEYBOARD_LL calls, so Vietnamese would never reach those edits.
void setRawKeyboardWatch(bool enable);

