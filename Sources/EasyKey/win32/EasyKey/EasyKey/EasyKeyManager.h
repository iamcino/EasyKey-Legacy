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

class EasyKeyManager {
public:
	static unsigned short _lastKeyCode;
	static vector<LPCTSTR>& getInputType();
	static vector<LPCTSTR>& getTableCode();

	static void initEngine();
	static void freeEngine();


	static void createDesktopShortcut();
	static void removeDesktopShortcut();
	static bool hasDesktopShortcut();
	//after the exe was renamed: the desktop shortcuts that start oldExePath start the new name
	static void updateDesktopShortcut(const wstring& oldExePath);
};
//the diagnostic key log: real open state for the tray indicator, and the
//30-minute stop the house timer drives
bool isDebugKeyLogOpen();
void checkDebugLogTtl();
