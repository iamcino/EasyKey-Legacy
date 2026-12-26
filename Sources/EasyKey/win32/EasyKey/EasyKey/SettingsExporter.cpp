/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "SettingsExporter.h"
#include "../../../app-core/SettingsExport.h"
#include "../../../engine/Macro.h"
#include "../../../engine/SmartSwitchKey.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <shlobj.h>
#pragma comment(lib, "normaliz.lib")

//going back and forth between apps with different modes counts as a change each time
#define MIN_WRITE_INTERVAL 30000
#define MAX_UPDATE_LOG (256 * 1024)

static std::atomic<bool> changed(true); //the start writes once
static ULONGLONG lastWrite = 0;
static std::atomic<bool> stopped(false);
static std::mutex fileLock;

void SettingsExporter::markChanged() {
	changed = true;
}

//Elevated, a write below the user's own folder could be led elsewhere by a planted
//junction, so it is done with the rights of the desktop's own user
class DesktopRights {
	HANDLE token = NULL;
	bool impersonating = false;
	bool allowed = false;
public:
	DesktopRights() {
		if (!IsUserAnAdmin()) {
			allowed = true;
			return;
		}
		DWORD processId = 0;
		GetWindowThreadProcessId(GetShellWindow(), &processId);
		HANDLE process = processId ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId) : NULL;
		HANDLE shellToken = NULL;
		if (process && OpenProcessToken(process, TOKEN_QUERY | TOKEN_DUPLICATE, &shellToken) &&
			DuplicateTokenEx(shellToken, TOKEN_QUERY | TOKEN_IMPERSONATE | TOKEN_DUPLICATE, NULL, SecurityImpersonation, TokenImpersonation, &token))
			allowed = impersonating = ImpersonateLoggedOnUser(token) != FALSE;
		if (shellToken)
			CloseHandle(shellToken);
		if (process)
			CloseHandle(process);
	}
	~DesktopRights() {
		if (impersonating)
			RevertToSelf();
		if (token)
			CloseHandle(token);
	}
	bool ok() const { return allowed; }
	HANDLE user() const { return token; }
};

static wstring exportFolder(const DesktopRights& rights) {
	PWSTR local = NULL;
	wstring folder;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, rights.user(), &local)))
		folder = wstring(local) + L"\\EasyKey Legacy";
	CoTaskMemFree(local);
	return folder;
}

static string readFile(const wstring& path) {
	string data;
	HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return data;
	char part[16384];
	DWORD size = 0;
	while (ReadFile(file, part, sizeof(part), &size, NULL) && size > 0)
		data.append(part, size);
	CloseHandle(file);
	return data;
}

//precomposed letters, and no byte that is not UTF-8
static string cleanText(const string& text) {
	wstring wide = utf8ToWideString(text);
	int size = wide.empty() ? 0 : NormalizeString(NormalizationC, wide.c_str(), (int)wide.size(), NULL, 0);
	if (size > 0) {
		wstring composed(size, L'\0');
		size = NormalizeString(NormalizationC, wide.c_str(), (int)wide.size(), &composed[0], size);
		if (size > 0) {
			composed.resize(size);
			wide = composed;
		}
	}
	return wideStringToUtf8(wide);
}

static void writeSnapshot(SettingsSnapshot& snapshot) {
	std::lock_guard<std::mutex> lock(fileLock);
	for (auto& shortcut : snapshot.shortcuts) {
		shortcut.first = cleanText(shortcut.first);
		shortcut.second = cleanText(shortcut.second);
	}
	for (auto& app : snapshot.apps) {
		wstring name = utf8ToWideString(app.first);
		if (!name.empty())
			CharLowerBuff(&name[0], (DWORD)name.size());
		app.first = wideStringToUtf8(name);
	}
	const string json = settingsToJson(snapshot);

	DesktopRights rights;
	wstring folder = rights.ok() ? exportFolder(rights) : L"";
	if (folder.empty() || stopped)
		return;
	const wstring path = folder + L"\\settings-export.json", part = path + L".tmp";
	if (readFile(path) == json)
		return;
	CreateDirectory(folder.c_str(), NULL);
	HANDLE file = CreateFile(part.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return;
	DWORD written = 0;
	bool whole = WriteFile(file, json.data(), (DWORD)json.size(), &written, NULL) && written == json.size() && FlushFileBuffers(file);
	CloseHandle(file);
	if (!whole || !MoveFileEx(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
		DeleteFile(part.c_str());
}

static std::unique_ptr<SettingsSnapshot> takeSnapshot() {
	std::unique_ptr<SettingsSnapshot> s(new SettingsSnapshot());
	s->appVersion = wideStringToUtf8(EasyKeyHelper::getVersionString());
	s->inputType = vInputType;
	s->codeTable = vCodeTable;
	s->typingMode = TYPING_MODE;
	s->freeMark = vFreeMark != 0;
	s->modernMarks = vUseModernOrthography != 0;
	s->checkSpelling = vCheckSpelling != 0;
	s->restoreWrongSpelling = vRestoreIfWrongSpelling != 0;
	s->escRestore = vRestoreOnEscape != 0;
	s->quickTelex = vQuickTelex != 0;
	s->quickStart = vQuickStartConsonant != 0;
	s->quickEnd = vQuickEndConsonant != 0;
	s->sentenceCaps = vUpperCaseFirstChar != 0;
	s->macros = vUseMacro != 0;
	s->macrosInEnglish = vUseMacroInEnglishMode != 0;
	s->macroCase = vAutoCapsMacro != 0;
	s->perAppMode = vUseSmartSwitchKey != 0;
	s->perAppCode = vRememberCode != 0;
	s->twoModesOnly = vTwoModesOnly != 0;
	vector<vector<Uint32>> keys;
	vector<string> names, contents;
	getAllMacro(keys, names, contents);
	s->shortcuts.reserve(names.size());
	for (size_t n = 0; n < names.size(); n++)
		s->shortcuts.emplace_back(std::move(names[n]), std::move(contents[n]));
	getAllAppProfiles(s->apps);
	return s;
}

static DWORD WINAPI writeJob(LPVOID data) {
	std::unique_ptr<SettingsSnapshot> snapshot((SettingsSnapshot*)data);
	writeSnapshot(*snapshot);
	return 0;
}

void SettingsExporter::tick() {
	const ULONGLONG now = GetTickCount64();
	if (!changed || stopped || (lastWrite != 0 && now - lastWrite < MIN_WRITE_INTERVAL))
		return;
	std::unique_ptr<SettingsSnapshot> snapshot = takeSnapshot();
	HANDLE thread = CreateThread(NULL, 0, writeJob, snapshot.get(), 0, NULL);
	if (!thread)
		return;
	snapshot.release();
	CloseHandle(thread);
	changed = false;
	lastWrite = now;
}

void SettingsExporter::flush() {
	if (!changed || stopped)
		return;
	changed = false;
	writeSnapshot(*takeSnapshot());
}

//one line at a time; past the limit the older half goes
void SettingsExporter::logUpdate(const wstring& line) {
	std::lock_guard<std::mutex> lock(fileLock);
	DesktopRights rights;
	const wstring folder = rights.ok() ? exportFolder(rights) : L"";
	if (folder.empty() || stopped)
		return;
	CreateDirectory(folder.c_str(), NULL);
	const wstring path = folder + L"\\update.log";
	SYSTEMTIME now = {};
	GetLocalTime(&now);
	wchar_t time[32];
	swprintf_s(time, L"%04d-%02d-%02d %02d:%02d:%02d ", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
	string text = readFile(path);
	const bool full = text.size() > MAX_UPDATE_LOG;
	if (full)
		text = text.substr(text.find('\n', text.size() / 2) + 1);
	else
		text.clear();
	text += wideStringToUtf8(time + line) + "\r\n";
	HANDLE file = CreateFile(path.c_str(), full ? GENERIC_WRITE : FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
		full ? CREATE_ALWAYS : OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return;
	DWORD written = 0;
	WriteFile(file, text.data(), (DWORD)text.size(), &written, NULL);
	CloseHandle(file);
}

void SettingsExporter::remove() {
	stopped = true;
	std::lock_guard<std::mutex> lock(fileLock);
	DesktopRights rights;
	const wstring folder = rights.ok() ? exportFolder(rights) : L"";
	if (folder.empty())
		return;
	DeleteFile((folder + L"\\settings-export.json").c_str());
	DeleteFile((folder + L"\\update.log").c_str());
	RemoveDirectory(folder.c_str()); //only when nothing else is in it
}
