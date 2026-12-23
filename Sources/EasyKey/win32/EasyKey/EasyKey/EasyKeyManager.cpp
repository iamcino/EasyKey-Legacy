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
#include "EasyKeyManager.h"
#include <shlobj.h>
#include "../../../app-core/LegacyIdentity.h"

static vector<LPCTSTR> _inputType = {
	_T("Telex"),
	_T("VNI"),
	_T("Simple Telex"),
};

static vector<LPCTSTR> _tableCode = {
	_T("Unicode"),
	_T("TCVN3 (ABC)"),
	_T("VNI Windows"),
	_T("Unicode Tổ hợp"),
	_T("Vietnamese Locale CP 1258")
};

/*-----------------------------------------------------------------------*/

extern void EasyKeyInit();
extern void EasyKeyFree();

unsigned short  EasyKeyManager::_lastKeyCode = 0;

vector<LPCTSTR>& EasyKeyManager::getInputType() {
	return _inputType;
}

vector<LPCTSTR>& EasyKeyManager::getTableCode() {
	return _tableCode;
}

void EasyKeyManager::initEngine() {
	EasyKeyInit();
}

void EasyKeyManager::freeEngine() {
	EasyKeyFree();
}

static wstring desktopShortcutPath(LPCWSTR name = LEGACY_SHORTCUT_NAME) {
	TCHAR desktop[MAX_PATH];
	if (FAILED(SHGetFolderPath(NULL, CSIDL_DESKTOP, NULL, 0, desktop)))
		return L"";
	return wstring(desktop) + L"\\" + name;
}

//the shortcut an older Legacy made, counted as Legacy's only while the new EasyKey is not installed
static wstring oldDesktopShortcutPath() {
	return EasyKeyHelper::isSuccessorInstalled() ? L"" : desktopShortcutPath(OLD_SHORTCUT_NAME);
}

static bool fileExists(const wstring& path) {
	return !path.empty() && GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool EasyKeyManager::hasDesktopShortcut() {
	return fileExists(desktopShortcutPath()) || fileExists(oldDesktopShortcutPath());
}

void EasyKeyManager::removeDesktopShortcut() {
	wstring path = desktopShortcutPath();
	if (!path.empty())
		DeleteFile(path.c_str());
	path = oldDesktopShortcutPath();
	if (!path.empty())
		DeleteFile(path.c_str());
}

//the program a shortcut starts, empty when it cannot be read
static wstring shortcutTarget(const wstring& path) {
	wstring target;
	if (!fileExists(path) || FAILED(CoInitialize(NULL)))
		return target;
	IShellLink* link = NULL;
	if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_ALL, IID_IShellLink, (void**)&link))) {
		IPersistFile* file = NULL;
		if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, (void**)&file))) {
			TCHAR buffer[MAX_PATH] = { 0 };
			if (SUCCEEDED(file->Load(path.c_str(), STGM_READ)) && link->GetPath(buffer, MAX_PATH, NULL, 0) == S_OK)
				target = buffer;
			file->Release();
		}
		link->Release();
	}
	CoUninitialize();
	return target;
}

void EasyKeyManager::updateDesktopShortcut(const wstring& oldExePath) {
	const wstring current = desktopShortcutPath(), old = oldDesktopShortcutPath();
	const bool currentIsOurs = runValueIsOurs(shortcutTarget(current), oldExePath);
	const bool oldIsOurs = runValueIsOurs(shortcutTarget(old), oldExePath);
	if (currentIsOurs || (oldIsOurs && !fileExists(current)))
		createDesktopShortcut();
	if (oldIsOurs && fileExists(current))
		DeleteFile(old.c_str());
}

void EasyKeyManager::createDesktopShortcut() {
	const HRESULT initialized = CoInitialize(NULL);
	if (FAILED(initialized)) return;
	IShellLink* pShellLink = NULL;
	HRESULT hres;
	hres = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_ALL,
							IID_IShellLink, (void**)&pShellLink);
	if (SUCCEEDED(hres)) {
		wstring path = EasyKeyHelper::getFullPath();
		pShellLink->SetPath(path.c_str());
		pShellLink->SetDescription(_T("EasyKey Legacy - Bộ gõ Tiếng Việt"));
		pShellLink->SetIconLocation(path.c_str(), 0);

		IPersistFile* pPersistFile;
		hres = pShellLink->QueryInterface(IID_IPersistFile, (void**)&pPersistFile);

		if (SUCCEEDED(hres)) {
			hres = pPersistFile->Save(desktopShortcutPath().c_str(), TRUE);
			pPersistFile->Release();
			pShellLink->Release();
		}
	}
	CoUninitialize();
}
