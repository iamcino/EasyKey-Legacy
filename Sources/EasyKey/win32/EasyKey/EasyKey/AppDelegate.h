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
#include "SettingsWindow.h"
#include "FlyoutWindow.h"
#include "FluentWindow.h"

class AppDelegate {
private:
	HINSTANCE hInstance;
	SettingsWindow* settingsWindow = NULL;
	FlyoutWindow* flyout = NULL;
	FluentWindow* aboutWindow = NULL, *macroWindow = NULL, *convertWindow = NULL;
	//closed, deleted by the main message loop once none of their code is running
	vector<FluentWindow*> closedWindows;
	vector<SettingsWindow*> closedSettings;
	bool uninstalling = false;
private:
	void deleteClosedWindows();
	//once at start: a welcome notice, what is new after an update, other Vietnamese keyboards
	void greet();
	void warnOtherKeyboard(const wstring& name);
	//true when EasyKey moved itself and is exiting
	bool offerToMoveApp();
	//at start: false when the user moved to the new EasyKey, it is installed, and Legacy should exit
	bool retireForSuccessor();
	//the new EasyKey is installed and the user never chose: false when Legacy should exit now
	bool askWhichToUse();
	void showWhatsNew();
public:
	AppDelegate();
	static AppDelegate* getInstance();
	int run(HINSTANCE hInstance);
	void createMainDialog();
	void closeWindow(FluentWindow* window);
	void closeSettingsWindow();
	bool isUninstalling() const { return uninstalling; }
public: //event
	void onInputMethodChangedFromHotKey();
	void onInputTypeFromHotKey();
	void showSwitchFlyout();
	//the popup with the input method, after it changed from the hotkey, the tray menu or Settings
	void showInputTypeFlyout();
	//the popup with the code table, after it was picked in the tray menu or Settings
	void showCodeTableFlyout();
	//the foreground window runs with more rights than EasyKey, so typing there is not seen
	void onElevatedWindow(const HWND& hWnd);
	//display language or accent color changed
	void onAppearanceChanged();
	//a setting changed outside the settings window
	void onSettingsChanged();
	//a short notice in the flyout
	void showNotice(const wstring& title, const wstring& detail);
	//a background check found a newer version: mark the tray icon, the tray menu and Settings
	void onUpdateAvailable(const int& notice);
	//a check read the switch of the move offer (MoveOffer.h); updaterBusy while an update dialog of its own is open
	void onMoveOfferSwitch(const bool& enabled, const bool& updaterBusy);
	//on a timer: once the new EasyKey is installed, Legacy steps aside if the user chose to
	//move, or asks which of the two to use if they never answered
	void watchForSuccessor();
	void onUninstall();
	void onDefaultConfig();

	//the tray icon was clicked: the next typing mode, in the order of the switch key
	void onNextTypingMode();
	//TYPING_MODE: 0 English, 1 Vietnamese, 2 English and Vietnamese mixed
	void setTypingMode(const int& mode);

	void onMacroTable();
	void onConvertTool();
	void onQuickConvert();

	void onInputType(const int& type);
	//showFlyout is off when EasyKey restores the code table remembered for an app
	void onTableCode(const int& code, const bool& showFlyout = true, const bool& saveToProfile = true, const string& targetApp = "");

	void onControlPanel();
	void onEasyKeyAbout();
	//the tray menu's manual check: with a known update it offers the
	//install as before; otherwise it opens About and runs the check
	//with the result written inline there
	void onTrayCheckForUpdates();
	//an Updater::checkInline finished: forward the result to About
	void onInlineCheckResult(const int& result, const string& version);
	//an install offer moved on (UpdateStage): forward it to About
	void onUpdateStage(const int& stage, const string& version);
	//convert the clipboard text once, without any notice; the caller
	//reports the outcome in its own surface
	bool runQuickConvert();
	void onEasyKeyExit();
};