/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#pragma once
#include <string>
#include <cwctype>

/*
 * From 1.6.0 this program is EasyKey Legacy, and the name "EasyKey" belongs
 * to the new EasyKey. Every name Legacy leaves on the machine moves to
 * "EasyKey Legacy" so the two never write over each other:
 *   - settings      HKCU\SOFTWARE\EasyKey        -> HKCU\SOFTWARE\EasyKey Legacy
 *   - autostart     Run value "EasyKey"          -> Run value "EasyKey Legacy"
 *   - shortcut      Desktop\EasyKey.lnk          -> Desktop\EasyKey Legacy.lnk
 * The exe keeps its name, EasyKey.exe: the updater of every older release
 * downloads and swaps a file of that name.
 *
 * An old name is only cleaned up while it is still Legacy's own. Once the
 * new EasyKey is installed (its Uninstall key, below) the old names may be
 * its, and Legacy leaves them alone.
 */
#define LEGACY_SETTINGS_KEY L"SOFTWARE\\EasyKey Legacy"
#define OLD_SETTINGS_KEY L"SOFTWARE\\EasyKey"
#define LEGACY_RUN_VALUE L"EasyKey Legacy"
#define OLD_RUN_VALUE L"EasyKey"
#define LEGACY_SHORTCUT_NAME L"EasyKey Legacy.lnk"
#define OLD_SHORTCUT_NAME L"EasyKey.lnk"
//written last by the new EasyKey's per-machine installer, once its text
//service is registered, and removed first when it is uninstalled (64-bit view)
#define SUCCESSOR_UNINSTALL_KEY L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\EasyKey"

//a Run value is Legacy's when it starts this exe: the path, quoted or not,
//compared without regard to case, with nothing after it
inline bool runValueIsOurs(const std::wstring& value, const std::wstring& exePath) {
	if (exePath.empty())
		return false;
	std::wstring path = value;
	size_t first = path.find_first_not_of(L" \t");
	if (first == std::wstring::npos)
		return false;
	path = path.substr(first);
	size_t last = path.find_last_not_of(L" \t");
	path = path.substr(0, last + 1);
	if (path.size() >= 2 && path.front() == L'"') {
		if (path.back() != L'"')
			return false;
		path = path.substr(1, path.size() - 2);
	}
	if (path.size() != exePath.size())
		return false;
	for (size_t i = 0; i < path.size(); i++)
		if (std::towlower(path[i]) != std::towlower(exePath[i]))
			return false;
	return true;
}

//whether the first run of a Legacy build moves the old settings key:
//only when the new key is not there yet, the old one is, and the new
//EasyKey is not installed (then the old key may be its own)
enum SettingsMove {
	SETTINGS_KEEP,        //the Legacy key exists: nothing to do
	SETTINGS_MOVE_OLD,    //copy the old key into the Legacy key, then delete the old one
	SETTINGS_COPY_OLD,    //copy the old key, leave it in place
	SETTINGS_FIRST_RUN    //no settings at all: a first run
};

inline SettingsMove settingsMove(const bool& legacyKeyExists, const bool& oldKeyExists, const bool& successorInstalled) {
	if (legacyKeyExists)
		return SETTINGS_KEEP;
	if (!oldKeyExists)
		return SETTINGS_FIRST_RUN;
	return successorInstalled ? SETTINGS_COPY_OLD : SETTINGS_MOVE_OLD;
}
