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
#include "OwnFolderFile.h"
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
#define FLUSH_WAIT 3000
#define MAX_UPDATE_LOG (256 * 1024)

static std::atomic<bool> changed(true); //the start writes once
static ULONGLONG lastWrite = 0;
static std::atomic<bool> stopped(false);
static std::mutex fileLock;

void SettingsExporter::markChanged() {
	changed = true;
}

#define OWN_FOLDER L"EasyKey Legacy"
#define EXPORT_FILE L"settings-export.json"
#define UPDATE_LOG_FILE L"update.log"

static wstring localAppData() {
	PWSTR local = NULL;
	wstring folder;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, NULL, &local)))
		folder = local;
	CoTaskMemFree(local);
	return folder;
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

//false when the file should hold this and does not
static bool writeSnapshot(SettingsSnapshot& snapshot) {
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

	const wstring base = localAppData();
	string old;
	if (base.empty() || stopped || (readOwnFile(base, OWN_FOLDER, EXPORT_FILE, old) && old == json))
		return true;
	return writeOwnFile(base, OWN_FOLDER, EXPORT_FILE, json);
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
	if (!writeSnapshot(*snapshot))
		changed = true; //tried again at the next interval
	return 0;
}

//one job at a time: two could reach the file in the wrong order and leave the older settings
static HANDLE job = NULL;

static bool jobFinished(const DWORD& wait) {
	if (!job)
		return true;
	if (WaitForSingleObject(job, wait) == WAIT_TIMEOUT)
		return false;
	CloseHandle(job);
	job = NULL;
	return true;
}

static void startJob() {
	//before the snapshot and the job: a later change, or a failed write, sets it again
	changed = false;
	std::unique_ptr<SettingsSnapshot> snapshot = takeSnapshot();
	job = CreateThread(NULL, 0, writeJob, snapshot.get(), 0, NULL);
	if (job)
		snapshot.release();
	else
		changed = true;
}

void SettingsExporter::tick() {
	const ULONGLONG now = GetTickCount64();
	if (!changed || stopped || (lastWrite != 0 && now - lastWrite < MIN_WRITE_INTERVAL) || !jobFinished(0))
		return;
	startJob();
	if (job)
		lastWrite = now;
}

void SettingsExporter::flush() {
	if (stopped)
		return;
	//the process ends after this, and a job still writing with it. One that takes longer is
	//stuck on the disk, and closing must not wait for that: the next start writes the file again
	const ULONGLONG start = GetTickCount64();
	if (!jobFinished(FLUSH_WAIT) || !changed)
		return;
	startJob();
	const ULONGLONG used = GetTickCount64() - start;
	jobFinished(used < FLUSH_WAIT ? (DWORD)(FLUSH_WAIT - used) : 0);
}

//one line at a time; past the limit the older half goes
void SettingsExporter::logUpdate(const wstring& line) {
	std::lock_guard<std::mutex> lock(fileLock);
	const wstring base = localAppData();
	if (base.empty() || stopped)
		return;
	SYSTEMTIME now = {};
	GetLocalTime(&now);
	wchar_t time[32];
	swprintf_s(time, L"%04d-%02d-%02d %02d:%02d:%02d ", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
	string text;
	readOwnFile(base, OWN_FOLDER, UPDATE_LOG_FILE, text);
	if (text.size() > MAX_UPDATE_LOG)
		text.erase(0, text.find('\n', text.size() / 2) + 1);
	text += wideStringToUtf8(time + line) + "\r\n";
	writeOwnFile(base, OWN_FOLDER, UPDATE_LOG_FILE, text);
}

void SettingsExporter::remove() {
	stopped = true;
	std::lock_guard<std::mutex> lock(fileLock);
	const wstring base = localAppData(), folder = base + L"\\" OWN_FOLDER;
	const DWORD attributes = GetFileAttributes(folder.c_str());
	if (base.empty() || attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
		return;
	DeleteFile((folder + L"\\" EXPORT_FILE).c_str());
	DeleteFile((folder + L"\\" UPDATE_LOG_FILE).c_str());
	RemoveDirectory(folder.c_str()); //only when nothing else is in it
}
