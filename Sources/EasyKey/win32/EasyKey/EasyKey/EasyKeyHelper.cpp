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
#include "EasyKeyHelper.h"
#include "SettingsExporter.h"
#include "../../../app-core/AutostartPlan.h"
#include "../../../app-core/LegacyIdentity.h"
#include <dwmapi.h>
#include "../../../app-core/AppProfileState.h"
#include <stdarg.h>
#include <cwctype>
#include <Shlobj.h>
#include <tlhelp32.h>
#include <map>
#include <taskschd.h>
#include <comutil.h>
#define SECURITY_WIN32
#include <security.h>

#pragma comment(lib, "version.lib")
#pragma comment(lib, "taskschd.lib")
#pragma comment(lib, "comsuppw.lib")
#pragma comment(lib, "secur32.lib")

static BYTE* _regData = 0;

static LPCTSTR sk = LEGACY_SETTINGS_KEY;
static LPCTSTR _openKeyRegPath = TEXT("SOFTWARE\\TuyenMai\\OpenKey"); //settings of OpenKey, copied once on first run
static HKEY hKey;
static bool _firstRun = false;
//EasyKey was removed from Windows and is about to exit: nothing may put its
//settings key or startup entry back
static bool _removed = false;
static LPCTSTR _runOnStartupKeyPath = _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run");

static const char* _noAppYet = "TheEasyKeyProject"; //until the user switches to an app
static string _unknownProgram = "UnknownProgram";
static string _lastStableExe = "";
static bool _lastStableIsGame = false;

int CF_RTF = RegisterClipboardFormat(_T("Rich Text Format"));
int CF_HTML = RegisterClipboardFormat(_T("HTML Format"));
int CF_EASYKEY = RegisterClipboardFormat(_T("EasyKey Format"));

static bool keyExists(const HKEY& root, LPCTSTR path, const REGSAM& view = 0) {
	HKEY key;
	if (RegOpenKeyEx(root, path, 0, KEY_READ | view, &key) != ERROR_SUCCESS)
		return false;
	RegCloseKey(key);
	return true;
}

bool EasyKeyHelper::isSuccessorInstalled() {
	//the new EasyKey's installer is per-machine and x64: its Uninstall key is in the 64-bit view
	return keyExists(HKEY_LOCAL_MACHINE, SUCCESSOR_UNINSTALL_KEY, KEY_WOW64_64KEY);
}

void EasyKeyHelper::openRegKey() {
	LONG nError = RegOpenKeyEx(HKEY_CURRENT_USER, sk, NULL, KEY_ALL_ACCESS, &hKey);
	if (nError == ERROR_FILE_NOT_FOUND) 	{
		SettingsMove move = settingsMove(false, keyExists(HKEY_CURRENT_USER, OLD_SETTINGS_KEY), isSuccessorInstalled());
		nError = RegCreateKeyEx(HKEY_CURRENT_USER, sk, NULL, NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL);
		if (nError == ERROR_SUCCESS) {
			if (move == SETTINGS_FIRST_RUN) {
				_firstRun = true;
				//first run: keep the settings and macros of an existing OpenKey install
				RegCopyTree(HKEY_CURRENT_USER, _openKeyRegPath, hKey);
			} else if (RegCopyTree(HKEY_CURRENT_USER, OLD_SETTINGS_KEY, hKey) == ERROR_SUCCESS && move == SETTINGS_MOVE_OLD) {
				//1.6.0 and later keep their settings under "EasyKey Legacy"; the old key is
				//left to the new EasyKey, and deleted only once its copy is complete
				RegDeleteTree(HKEY_CURRENT_USER, OLD_SETTINGS_KEY);
			}
		}
	}
	if (nError) {
		LOG(L"result %d\n", nError);
	}
}

void EasyKeyHelper::setRegInt(LPCTSTR key, const int & val) {
	if (_removed)
		return;
	openRegKey();
	RegSetValueEx(hKey, key, 0, REG_DWORD, (LPBYTE)&val, sizeof(val));
	RegCloseKey(hKey);
	SettingsExporter::markChanged();
}

int EasyKeyHelper::getRegInt(LPCTSTR key, const int & defaultValue) {
	if (_removed)
		return defaultValue;
	openRegKey();
	int val = defaultValue;
	DWORD size = sizeof(val), type = 0;
	if (ERROR_SUCCESS != RegQueryValueEx(hKey, key, 0, &type, (LPBYTE)&val, &size) || type != REG_DWORD || size != sizeof(val)) {
		val = defaultValue;
	}
	RegCloseKey(hKey);
	return val;
}

void EasyKeyHelper::setRegBinary(LPCTSTR key, const BYTE * pData, const int & size) {
	if (_removed)
		return;
	openRegKey();
	RegSetValueEx(hKey, key, 0, REG_BINARY, pData, size);
	RegCloseKey(hKey);
	SettingsExporter::markChanged();
}

BYTE * EasyKeyHelper::getRegBinary(LPCTSTR key, DWORD& outSize) {
	outSize = 0;
	if (_removed)
		return NULL;
	openRegKey();
	if (_regData) {
		delete[] _regData;
		_regData = NULL;
	}
	DWORD size = 0;
	RegQueryValueEx(hKey, key, 0, 0, 0, &size);
	_regData = new BYTE[size];
	if (ERROR_SUCCESS != RegQueryValueEx(hKey, key, 0, 0, _regData, &size)) {
		delete[] _regData;
		_regData = NULL;
	}
	outSize = size;
	RegCloseKey(hKey);
	return _regData;
}

static void deleteAdminTask() {
	//the task of an older Legacy was named "EasyKey"; once the new EasyKey is
	//installed that name may be its own, and Legacy leaves it alone
	if (EasyKeyHelper::isSuccessorInstalled())
		return;
	HRESULT comInit = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	ITaskService* service = NULL;
	ITaskFolder* folder = NULL;
	if (SUCCEEDED(CoCreateInstance(CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER, IID_ITaskService, (void**)&service)) &&
		SUCCEEDED(service->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t())) &&
		SUCCEEDED(service->GetFolder(_bstr_t(L"\\"), &folder))) {
		folder->DeleteTask(_bstr_t(L"EasyKey"), 0); //fails when there is no task, that's fine
	}
	if (folder) folder->Release();
	if (service) service->Release();
	if (SUCCEEDED(comInit))
		CoUninitialize();
}

//whether a Run value starts this exe, and nothing else
static bool runValueStarts(const HKEY& runKey, LPCTSTR name, const wstring& exePath) {
	TCHAR value[MAX_PATH * 2];
	DWORD size = sizeof(value), type = 0;
	if (RegQueryValueEx(runKey, name, NULL, &type, (BYTE*)value, &size) != ERROR_SUCCESS || type != REG_SZ)
		return false;
	size_t count = size / sizeof(TCHAR);
	value[count < MAX_PATH * 2 ? count : MAX_PATH * 2 - 1] = 0;
	return runValueIsOurs(value, exePath);
}

static void writeRunValue(const HKEY& runKey) {
	//quoted, or a path with spaces (C:\Users\Nguyen Van A\...) makes Windows try C:\Users\Nguyen.exe first
	wstring path = L"\"" + EasyKeyHelper::getFullPath() + L"\"";
	RegSetValueEx(runKey, LEGACY_RUN_VALUE, 0, REG_SZ, (BYTE*)path.c_str(), ((DWORD)path.size() + 1) * sizeof(TCHAR));
}

static void setRunValue(const bool& on) {
	HKEY runKey;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, _runOnStartupKeyPath, NULL, KEY_ALL_ACCESS, &runKey) != ERROR_SUCCESS)
		return;
	//the Run value an older Legacy wrote as "EasyKey", removed only while it still starts this exe
	if (runValueStarts(runKey, OLD_RUN_VALUE, EasyKeyHelper::getFullPath()))
		RegDeleteValue(runKey, OLD_RUN_VALUE);
	if (on)
		writeRunValue(runKey);
	else
		RegDeleteValue(runKey, LEGACY_RUN_VALUE);
	RegCloseKey(runKey);
}

void EasyKeyHelper::registerRunOnStartup(const int& val, bool duringInit) {
	if (_removed)
		return;
	//autostart is always the unelevated Run value; the elevated logon task an
	//older version may have registered is deleted here, on the first run of
	//this build. Admin mode still starts: the unelevated instance relaunches
	//itself elevated after verifying its signature (Updater::launchElevatedVerified)
	AutostartPlan plan = autostartPlan(val != 0);
	setRunValue(plan.runValue);
	if (!plan.deleteAdminTask)
		return;
	if (duringInit) {
		// Scheduler RPC can stall hook installation at logon. The worker owns
		// its COM objects. Exit waits for it a little; what it did not get to is
		// done on the next start.
		struct StartupCleanup {
			static DWORD WINAPI run(void*) {
				deleteAdminTask();
				return 0;
			}
			HANDLE worker = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
			~StartupCleanup() {
				if (worker) {
					WaitForSingleObject(worker, 3000);
					CloseHandle(worker);
				}
			}
		};
		static StartupCleanup cleanup;
		if (cleanup.worker)
			return;
		// Thread creation failed. Still remove the legacy elevated task.
	}
	deleteAdminTask();
}

const string& EasyKeyHelper::getLastStableAppExecuteName() {
	return _lastStableExe;
}

void EasyKeyHelper::setLastStableApp(const string& exe, bool isGame) {
	if (!exe.empty() && !AppProfileState::isShellTransitionExe(exe)) {
		_lastStableExe = exe;
		_lastStableIsGame = isGame;
	}
}

bool EasyKeyHelper::isLastStableGame() {
	return _lastStableIsGame;
}

string EasyKeyHelper::getFrontMostAppExecuteName() {
	if (!_lastStableExe.empty())
		return _lastStableExe;
	return _noAppYet;
}

string EasyKeyHelper::getLastAppExecuteName() {
	return getFrontMostAppExecuteName();
}

bool EasyKeyHelper::isRealApp(const string& exe) {
	return !exe.empty() && exe != _unknownProgram && exe != _noAppYet;
}

bool EasyKeyHelper::isWindowCloaked(HWND hWnd) {
	if (!hWnd || !IsWindow(hWnd)) return false;
	DWORD cloaked = 0;
	if (SUCCEEDED(DwmGetWindowAttribute(hWnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked)))) {
		return cloaked != 0;
	}
	return false;
}

string EasyKeyHelper::queryProcessExe(DWORD pid) {
	if (pid == 0 || pid == GetCurrentProcessId()) return "";
	string name;
	HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (process) {
		TCHAR path[MAX_PATH];
		DWORD size = MAX_PATH;
		if (QueryFullProcessImageName(process, 0, path, &size)) {
			LPCTSTR file = _tcsrchr(path, '\\');
			name = wideStringToUtf8(file ? file + 1 : path);
		}
		CloseHandle(process);
	}
	return name;
}

bool EasyKeyHelper::queryWindowContext(HWND hwnd, HWND& outRoot, DWORD& outPid, string& outExe, bool& outIsAppFrameWithoutCore) {
	outRoot = NULL;
	outPid = 0;
	outExe.clear();
	outIsAppFrameWithoutCore = false;

	if (!hwnd || !IsWindow(hwnd)) return false;
	outRoot = GetAncestor(hwnd, GA_ROOT);
	if (!outRoot) outRoot = hwnd;

	TCHAR className[64] = { 0 };
	if (GetClassName(outRoot, className, 64) && lstrcmp(className, _T("ApplicationFrameWindow")) == 0) {
		HWND core = FindWindowEx(outRoot, NULL, _T("Windows.UI.Core.CoreWindow"), NULL);
		if (core && IsWindow(core)) {
			GetWindowThreadProcessId(core, &outPid);
		} else {
			outIsAppFrameWithoutCore = true;
			GetWindowThreadProcessId(outRoot, &outPid);
			return false;
		}
	} else {
		GetWindowThreadProcessId(outRoot, &outPid);
	}

	if (outPid == 0 || outPid == GetCurrentProcessId()) {
		return false;
	}

	static HWND s_cachedRoot = NULL;
	static DWORD s_cachedPid = 0;
	static string s_cachedExe = "";

	if (s_cachedRoot == outRoot && s_cachedPid == outPid && !s_cachedExe.empty()) {
		outExe = s_cachedExe;
	} else {
		outExe = queryProcessExe(outPid);
		if (!outExe.empty()) {
			s_cachedRoot = outRoot;
			s_cachedPid = outPid;
			s_cachedExe = outExe;
		}
	}

	return !outExe.empty();
}

//Windows keeps answering GetModuleFileName with the name the process started under
static wstring _renamedPath;

//elevated through UAC, maybe as another account: the Run value of the user who logs on
//is then out of reach, and would be left pointing at a file that is gone
static bool isElevatedByUac() {
	HANDLE token = NULL;
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
		return true;
	TOKEN_ELEVATION_TYPE type = TokenElevationTypeFull;
	DWORD size = 0;
	bool known = GetTokenInformation(token, TokenElevationType, &type, sizeof(type), &size) != FALSE;
	CloseHandle(token);
	return !known || type == TokenElevationTypeFull;
}

wstring EasyKeyHelper::takeLegacyFileName() {
	wstring oldPath = getFullPath(), newPath = legacyExePath(oldPath);
	if (newPath.empty() || isElevatedByUac())
		return L"";
	//Windows lets a running exe be renamed. An existing "EasyKey Legacy.exe" is never replaced.
	//Antivirus may still hold the file right after an update: try for half a second,
	//then keep the old name until the next start
	bool renamed = false;
	for (int i = 0; i < 5 && !renamed; i++) {
		if (i > 0)
			Sleep(100);
		renamed = MoveFileEx(oldPath.c_str(), newPath.c_str(), 0) != FALSE;
		if (!renamed && GetLastError() != ERROR_SHARING_VIOLATION && GetLastError() != ERROR_ACCESS_DENIED)
			break;
	}
	if (!renamed)
		return L"";
	_renamedPath = newPath;

	//at once, not at the end of the start: a Run value left behind would start nothing at the next logon
	HKEY runKey;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, _runOnStartupKeyPath, NULL, KEY_ALL_ACCESS, &runKey) == ERROR_SUCCESS) {
		bool started = runValueStarts(runKey, LEGACY_RUN_VALUE, oldPath), startedOld = runValueStarts(runKey, OLD_RUN_VALUE, oldPath);
		if (started || startedOld)
			writeRunValue(runKey);
		if (startedOld)
			RegDeleteValue(runKey, OLD_RUN_VALUE);
		RegCloseKey(runKey);
	}
	return oldPath;
}

wstring EasyKeyHelper::getFullPath() {
	if (!_renamedPath.empty())
		return _renamedPath;
	HMODULE hModule = GetModuleHandle(NULL);
	TCHAR path[MAX_PATH];
	GetModuleFileName(hModule, path, MAX_PATH);
	wstring rs(path);
	return rs;
}

wstring EasyKeyHelper::getClipboardText(const int& type) {
	// Try opening the clipboard
	if (!OpenClipboard(nullptr)) {
		return _T("");
	}

	// Every way out below closes the clipboard: no other program can use it while it is open
	wstring text;
	HANDLE hData = GetClipboardData(type);
	wchar_t * pszText = hData ? static_cast<wchar_t*>(GlobalLock(hData)) : nullptr;
	if (pszText != nullptr) {
		text = pszText;
		GlobalUnlock(hData);
	}

	// Release the clipboard
	CloseClipboard();
	
	return text;
}

// The clipboard owns a handle only after SetClipboardData succeeds.
// Made before the clipboard is emptied, so running out of memory loses nothing in it.
static HGLOBAL clipboardMemory(const void* data, SIZE_T bytes) {
	HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
	void* locked = memory ? GlobalLock(memory) : nullptr;
	if (locked) {
		memcpy(locked, data, bytes);
		GlobalUnlock(memory);
		return memory;
	}
	if (memory) GlobalFree(memory);
	return NULL;
}

static bool giveToClipboard(UINT format, HGLOBAL memory) {
	if (memory && SetClipboardData(format, memory)) return true;
	if (memory) GlobalFree(memory);
	return false;
}

static __declspec(noinline) bool copyToClipboard(UINT format, const void* data, SIZE_T bytes) {
	return giveToClipboard(format, clipboardMemory(data, bytes));
}

bool EasyKeyHelper::setClipboardText(LPCTSTR data, const int & len, const int& type) {
	HGLOBAL memory = len > 0 && data ? clipboardMemory(data, len * sizeof(WCHAR)) : NULL;
	if (!memory) return false;
	if (!OpenClipboard(0)) {
		GlobalFree(memory);
		return false;
	}
	EmptyClipboard();
	const bool copied = giveToClipboard(type, memory);
	CloseClipboard();
	return copied;
}

struct SavedClipboardData {
	UINT format;
	vector<BYTE> bytes;
};
static vector<SavedClipboardData> s_savedClipboard;
static constexpr size_t SAVED_FORMATS_MAX = 3; //the longest list in saveClipboard
static bool s_clipboardBorrowed = false;
static DWORD s_borrowedSequence = 0;
static UINT_PTR s_clipboardTimer = 0;
static constexpr UINT CLIPBOARD_BORROW_MS = 1000;
static constexpr ULONGLONG CLIPBOARD_SAVE_BUDGET_MS = 100;
static constexpr SIZE_T CLIPBOARD_SAVE_MAX_BYTES = 32 * 1024 * 1024;

//keep the borrowed text, and the old content put back, out of the clipboard history and the cloud
static void markClipboardPrivate() {
	static const UINT history = RegisterClipboardFormat(_T("CanIncludeInClipboardHistory"));
	static const UINT cloud = RegisterClipboardFormat(_T("CanUploadToCloudClipboard"));
	static const UINT monitors = RegisterClipboardFormat(_T("ExcludeClipboardContentFromMonitorProcessing"));
	const DWORD no = 0;
	copyToClipboard(history, &no, sizeof(no));
	copyToClipboard(cloud, &no, sizeof(no));
	copyToClipboard(monitors, &no, sizeof(no));
}

//the clipboard is open. Text with its formatting, or files, or a picture: asking for every format could
//make a slow program (a big Excel range) render them all while the hook waits
static void saveClipboard() {
	static const UINT png = RegisterClipboardFormat(_T("PNG"));
	static const UINT dropEffect = RegisterClipboardFormat(_T("Preferred DropEffect"));
	s_savedClipboard.clear();
	vector<UINT> formats;
	if (IsClipboardFormatAvailable(CF_UNICODETEXT))
		formats = { CF_UNICODETEXT, (UINT)CF_HTML, (UINT)CF_RTF };
	else if (IsClipboardFormatAvailable(CF_HDROP))
		formats = { CF_HDROP, dropEffect };
	else
		formats = { CF_DIB, png };
	const ULONGLONG start = GetTickCount64();
	for (UINT format : formats) {
		if (GetTickCount64() - start > CLIPBOARD_SAVE_BUDGET_MS)
			break;
		if (!IsClipboardFormatAvailable(format))
			continue;
		HANDLE data = GetClipboardData(format);
		const SIZE_T size = data ? GlobalSize(data) : 0;
		if (size == 0 || size > CLIPBOARD_SAVE_MAX_BYTES)
			continue;
		if (const BYTE* bytes = static_cast<const BYTE*>(GlobalLock(data))) {
			s_savedClipboard.push_back({ format, vector<BYTE>(bytes, bytes + size) });
			GlobalUnlock(data);
		}
	}
}

static VOID CALLBACK clipboardTimerProc(HWND, UINT, UINT_PTR, DWORD) {
	EasyKeyHelper::giveClipboardBack();
}

bool EasyKeyHelper::borrowClipboard(const wstring& text) {
	HGLOBAL memory = text.empty() ? NULL : clipboardMemory(text.c_str(), (text.size() + 1) * sizeof(wchar_t));
	if (!memory)
		return false;
	if (!OpenClipboard(nullptr)) {
		GlobalFree(memory);
		return false;
	}
	//a second shortcut before the first one gave the clipboard back: the content saved then is still the user's
	if (!s_clipboardBorrowed || GetClipboardSequenceNumber() != s_borrowedSequence) {
		s_clipboardBorrowed = false;
		saveClipboard();
		if (s_savedClipboard.empty() && CountClipboardFormats() > 0) {
			CloseClipboard();
			GlobalFree(memory);
			return false;
		}
	}
	EmptyClipboard();
	const bool copied = giveToClipboard(CF_UNICODETEXT, memory);
	markClipboardPrivate();
	CloseClipboard();
	s_clipboardBorrowed = true;
	s_borrowedSequence = GetClipboardSequenceNumber();
	s_clipboardTimer = SetTimer(nullptr, s_clipboardTimer, CLIPBOARD_BORROW_MS, clipboardTimerProc);
	return copied;
}

void EasyKeyHelper::giveClipboardBack() {
	if (s_clipboardBorrowed && GetClipboardSequenceNumber() == s_borrowedSequence) {
		HGLOBAL memory[SAVED_FORMATS_MAX] = {};
		const size_t count = s_savedClipboard.size();
		bool ready = true;
		for (size_t n = 0; n < count && ready; n++) {
			memory[n] = clipboardMemory(s_savedClipboard[n].bytes.data(), s_savedClipboard[n].bytes.size());
			ready = memory[n] != NULL;
		}
		ready = ready && OpenClipboard(nullptr);
		//asked again with the clipboard held: another program may have copied until now
		const bool ours = ready && GetClipboardSequenceNumber() == s_borrowedSequence;
		if (ours) {
			EmptyClipboard();
			for (size_t n = 0; n < count; n++)
				giveToClipboard(s_savedClipboard[n].format, memory[n]);
			if (count > 0)
				markClipboardPrivate();
		} else {
			for (HGLOBAL block : memory)
				if (block) GlobalFree(block);
		}
		if (!ready)
			return; //no memory, or busy: the timer asks again
		CloseClipboard();
	} //else something new was copied meanwhile: that stays
	s_clipboardBorrowed = false;
	s_savedClipboard.clear();
	if (s_clipboardTimer) {
		KillTimer(nullptr, s_clipboardTimer);
		s_clipboardTimer = 0;
	}
}

bool EasyKeyHelper::quickConvert() {
	//read data from clipboard
	//support Unicode raw string, Rich Text Format and HTML

	if (!OpenClipboard(nullptr)) {
		return false;
	}

	string dataHTML, dataRTF;
	wstring dataUnicode;

	bool hasHTML = false, hasUnicode = false;

	//HTML: the size is the clipboard's word, a terminator is not promised
	HANDLE hData = GetClipboardData(CF_HTML);
	if (const char* pHTML = hData ? static_cast<const char*>(GlobalLock(hData)) : nullptr) {
		dataHTML.assign(pHTML, strnlen(pHTML, GlobalSize(hData)));
		GlobalUnlock(hData);
		dataHTML = convertUtil(dataHTML);
		hasHTML = true;
	}

	//UNICODE
	hData = GetClipboardData(CF_UNICODETEXT);
	if (const wchar_t* pUnicode = hData ? static_cast<const wchar_t*>(GlobalLock(hData)) : nullptr) {
		dataUnicode.assign(pUnicode, wcsnlen(pUnicode, GlobalSize(hData) / sizeof(wchar_t)));
		GlobalUnlock(hData);
		dataUnicode = utf8ToWideString(convertUtil(wideStringToUtf8(dataUnicode)));
		hasUnicode = true;
	}

	//a picture or files: nothing to convert, and the clipboard stays as it is
	if (!hasHTML && !hasUnicode) {
		CloseClipboard();
		return false;
	}

	HGLOBAL html = hasHTML ? clipboardMemory(dataHTML.c_str(), dataHTML.size() + 1) : NULL;
	HGLOBAL unicode = hasUnicode ? clipboardMemory(dataUnicode.c_str(), (dataUnicode.size() + 1) * sizeof(wchar_t)) : NULL;
	if ((hasHTML && !html) || (hasUnicode && !unicode)) {
		if (html) GlobalFree(html);
		if (unicode) GlobalFree(unicode);
		CloseClipboard();
		return false;
	}
	EmptyClipboard();
	bool copied = !hasHTML || giveToClipboard(CF_HTML, html);
	if (hasUnicode)
		copied = giveToClipboard(CF_UNICODETEXT, unicode) && copied;
	CloseClipboard();
	return copied;
}

DWORD EasyKeyHelper::getVersionNumber() {
	// get the filename of the executable containing the version resource
	const wstring path = getFullPath();
	LPCTSTR szFilename = path.c_str();

	// allocate a block of memory for the version info
	DWORD dummy;
	UINT dwSize = GetFileVersionInfoSize(szFilename, &dummy);
	if (dwSize == 0) {
		return 0;
	}
	std::vector<BYTE> data(dwSize);

	// load the version info
	if (!GetFileVersionInfo(szFilename, NULL, dwSize, &data[0])) {
		return 0;
	}

	LPBYTE lpBuffer = NULL;

	if (VerQueryValue(&data[0], _T("\\"), (VOID FAR * FAR*) & lpBuffer, &dwSize)) {
		if (dwSize) {
			VS_FIXEDFILEINFO* verInfo = (VS_FIXEDFILEINFO*)lpBuffer;
			if (verInfo->dwSignature == 0xfeef04bd) {
				return ((verInfo->dwFileVersionMS >> 16) & 0xffff) |
					(((verInfo->dwFileVersionMS >> 0) & 0xffff) << 8) |
					(((verInfo->dwFileVersionLS >> 16) & 0xffff) << 16);
			}
		}
	}

	return 0;
}

wstring EasyKeyHelper::getVersionString() {
	TCHAR versionBuffer[MAX_PATH];
	DWORD ver = getVersionNumber();
	wsprintfW(versionBuffer, _T("%lu.%lu.%lu"), ver & 0xFF, (ver>>8) & 0xFF, (ver >> 16) & 0xFF);
	return wstring(versionBuffer);
}

wstring EasyKeyHelper::getHotKeyString(const int& hotKey) {
	wstring text;
	static const struct { int mask; LPCTSTR name; } modifiers[] = {
		{ 0x100, _T("Ctrl") }, { 0x200, _T("Alt") }, { 0x400, _T("Win") }, { 0x800, _T("Shift") }
	};
	for (int i = 0; i < 4; i++) {
		if (hotKey & modifiers[i].mask) {
			if (!text.empty())
				text += _T(" + ");
			text += modifiers[i].name;
		}
	}
	unsigned short key = GET_SWITCH_KEY(hotKey);
	if (key != 0xFE && key != 0) {
		if (!text.empty())
			text += _T(" + ");
		if (key == VK_SPACE) {
			text += _T("Space");
		} else if (wchar_t c = (wchar_t)keyCodeToCharacter(key)) {
			text += (wchar_t)towupper(c);
		} else {
			TCHAR name[32] = { 0 };
			GetKeyNameText(MapVirtualKey(key, MAPVK_VK_TO_VSC) << 16, name, 32);
			text += name[0] ? name : _T("?");
		}
	}
	return text;
}

bool EasyKeyHelper::isEnglishUi() {
	if (vUiLanguage == 1)
		return false;
	if (vUiLanguage == 2)
		return true;
	//Vietnamese Windows, or English Windows set to Vietnam (region or formats) as most PCs in Vietnam are
	static int windowsVietnamese = -1;
	if (windowsVietnamese < 0)
		windowsVietnamese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_VIETNAMESE ||
			GetUserGeoID(GEOCLASS_NATION) == 251 || //Vietnam
			PRIMARYLANGID(LANGIDFROMLCID(GetUserDefaultLCID())) == LANG_VIETNAMESE;
	return !windowsVietnamese;
}

bool EasyKeyHelper::isWindowElevated(const HWND& hWnd) {
	static DWORD cachedProcess = 0;
	static bool cachedResult = false;
	DWORD processId = 0;
	GetWindowThreadProcessId(hWnd, &processId);
	if (processId == 0 || processId == GetCurrentProcessId())
		return false;
	if (processId == cachedProcess)
		return cachedResult;

	auto integrity = [](const HANDLE& process, DWORD& level) {
		HANDLE token = NULL;
		if (!OpenProcessToken(process, TOKEN_QUERY, &token))
			return false;
		BYTE buffer[64];
		DWORD size = 0;
		bool ok = GetTokenInformation(token, TokenIntegrityLevel, buffer, sizeof(buffer), &size) != 0;
		if (ok) {
			PSID sid = ((TOKEN_MANDATORY_LABEL*)buffer)->Label.Sid;
			level = *GetSidSubAuthority(sid, *GetSidSubAuthorityCount(sid) - 1);
		}
		CloseHandle(token);
		return ok;
	};
	DWORD own = 0, other = 0;
	integrity(GetCurrentProcess(), own);
	bool elevated = false;
	HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
	if (!process) {
		elevated = GetLastError() == ERROR_ACCESS_DENIED;
	} else {
		//a token we may not even read belongs to a more privileged process
		elevated = integrity(process, other) ? other > own : GetLastError() == ERROR_ACCESS_DENIED;
		CloseHandle(process);
	}
	cachedProcess = processId;
	cachedResult = elevated;
	return elevated;
}

void EasyKeyHelper::removeFromSystem() {
	registerRunOnStartup(false);
	_removed = true;
	TCHAR desktop[MAX_PATH], shortcut[MAX_PATH];
	if (SUCCEEDED(SHGetFolderPath(NULL, CSIDL_DESKTOP, NULL, 0, desktop))) {
		wsprintf(shortcut, _T("%s\\%s"), desktop, LEGACY_SHORTCUT_NAME);
		DeleteFile(shortcut);
		//the shortcut of an older Legacy, while the name cannot be the new EasyKey's yet
		if (!isSuccessorInstalled()) {
			wsprintf(shortcut, _T("%s\\%s"), desktop, OLD_SHORTCUT_NAME);
			DeleteFile(shortcut);
		}
	}
	RegDeleteTree(HKEY_CURRENT_USER, sk);
	SettingsExporter::remove();
}

bool EasyKeyHelper::isFirstRun() {
	return _firstRun;
}

wstring EasyKeyHelper::findOtherKeyboard() {
	//exe names start with these: UniKeyNT.exe, EVKey64.exe, OpenKey64.exe...
	static const struct { LPCTSTR prefix, name; } keyboards[] = {
		{ _T("unikey"), _T("UniKey") }, { _T("evkey"), _T("EVKey") }, { _T("openkey"), _T("OpenKey") },
		{ _T("gotiengviet"), _T("GoTiengViet") }, { _T("vietkey"), _T("Vietkey") },
	};
	wstring found;
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot != INVALID_HANDLE_VALUE) {
		PROCESSENTRY32 entry = { sizeof(entry) };
		for (BOOL ok = Process32First(snapshot, &entry); ok && found.empty(); ok = Process32Next(snapshot, &entry)) {
			wstring exe = entry.szExeFile;
			for (wchar_t& c : exe)
				c = towlower(c);
			for (auto& keyboard : keyboards) {
				if (exe.compare(0, lstrlen(keyboard.prefix), keyboard.prefix) == 0)
					found = keyboard.name;
			}
		}
		CloseHandle(snapshot);
	}
	if (found.empty()) {
		//a Vietnamese keyboard of Windows (a TSF input method) also adds marks to what is typed
		HWND foreground = GetForegroundWindow();
		HKL layout = GetKeyboardLayout(foreground ? GetWindowThreadProcessId(foreground, NULL) : 0);
		if (LOWORD((UINT_PTR)layout) == MAKELANGID(LANG_VIETNAMESE, SUBLANG_VIETNAMESE_VIETNAM))
			found = TR("Bàn phím tiếng Việt của Windows", "The Windows Vietnamese keyboard");
	}
	return found;
}