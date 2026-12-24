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
 *   - program file  EasyKey.exe                  -> EasyKey Legacy.exe
 * From 1.6.7 the release page offers the program as EasyKey-Legacy.exe, and
 * the updater downloads that. The same file also stays there as EasyKey.exe:
 * the updater of every release up to 1.6.6 knows no other name. An update is
 * swapped in under the name the program already runs as, so a program file
 * still named EasyKey.exe renames itself, in the
 * same folder, on its first start (EasyKeyHelper::takeLegacyFileName).
 *
 * An old name is only cleaned up while it is still Legacy's own. Once the
 * new EasyKey is installed (its Uninstall key, below) the old names may be
 * its, and Legacy leaves them alone.
 */
#define LEGACY_SETTINGS_KEY L"SOFTWARE\\EasyKey Legacy"
#define OLD_SETTINGS_KEY L"SOFTWARE\\EasyKey"
#define LEGACY_RUN_VALUE L"EasyKey Legacy"
#define OLD_RUN_VALUE L"EasyKey"
#define LEGACY_EXE_NAME L"EasyKey Legacy.exe"
#define OLD_EXE_NAME L"EasyKey.exe"
//the names a release offers the program under, in the order the updater tries them;
//the checksum file is the name + ".sha256"
static const wchar_t* const RELEASE_EXE_NAMES[] = { L"EasyKey-Legacy.exe", OLD_EXE_NAME };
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

//where an exe still named EasyKey.exe moves to: "EasyKey Legacy.exe" in the same
//folder. Empty for any other name: a file the user named is left as it is
inline std::wstring legacyExePath(const std::wstring& exePath) {
	size_t slash = exePath.find_last_of(L"\\/");
	if (slash == std::wstring::npos)
		return L"";
	const std::wstring oldName = OLD_EXE_NAME;
	if (exePath.size() - slash - 1 != oldName.size())
		return L"";
	for (size_t i = 0; i < oldName.size(); i++)
		if (std::towlower(exePath[slash + 1 + i]) != std::towlower(oldName[i]))
			return L"";
	return exePath.substr(0, slash + 1) + LEGACY_EXE_NAME;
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
