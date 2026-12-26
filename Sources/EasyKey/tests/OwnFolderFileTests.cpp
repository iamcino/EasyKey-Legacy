/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../win32/EasyKey/EasyKey/OwnFolderFile.h"

static int total = 0, failures = 0;
static void check(bool ok, const char* label) {
	++total;
	if (!ok) {
		++failures;
		std::printf("FAIL [%s] error %lu\n", label, GetLastError());
	}
}

static bool exists(const std::wstring& path) {
	return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

//a directory junction, which needs no special rights: what an unprivileged program can plant
static bool makeJunction(const std::wstring& link, const std::wstring& target) {
	if (!CreateDirectoryW(link.c_str(), NULL))
		return false;
	const std::wstring substitute = L"\\??\\" + target;
	const WORD subBytes = (WORD)(substitute.size() * 2), printBytes = (WORD)(target.size() * 2);
	const WORD pathBytes = subBytes + 2 + printBytes + 2;
	std::vector<BYTE> buffer(16 + pathBytes);
	const DWORD tag = IO_REPARSE_TAG_MOUNT_POINT;
	const WORD dataLength = 8 + pathBytes, printOffset = subBytes + 2;
	std::memcpy(&buffer[0], &tag, 4);
	std::memcpy(&buffer[4], &dataLength, 2);
	std::memcpy(&buffer[10], &subBytes, 2);
	std::memcpy(&buffer[12], &printOffset, 2);
	std::memcpy(&buffer[14], &printBytes, 2);
	std::memcpy(&buffer[16], substitute.data(), subBytes);
	std::memcpy(&buffer[16 + printOffset], target.data(), printBytes);
	HANDLE dir = CreateFileW(link.c_str(), GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
		FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
	if (dir == INVALID_HANDLE_VALUE)
		return false;
	DWORD done = 0;
	const bool ok = DeviceIoControl(dir, FSCTL_SET_REPARSE_POINT, buffer.data(), (DWORD)buffer.size(), NULL, 0, &done, NULL) != FALSE;
	CloseHandle(dir);
	return ok;
}

int main() {
	wchar_t temp[MAX_PATH] = {}, unique[MAX_PATH] = {};
	GetTempPathW(MAX_PATH, temp);
	if (!GetTempFileNameW(temp, L"eko", 0, unique))
		return 1;
	DeleteFileW(unique);
	const std::wstring root = unique, base = root + L"\\base", other = root + L"\\other";
	CreateDirectoryW(root.c_str(), NULL);
	CreateDirectoryW(base.c_str(), NULL);
	CreateDirectoryW(other.c_str(), NULL);
	const std::wstring own = base + L"\\Own App";
	std::string data;

	check(!readOwnFile(base, L"Own App", L"a.json", data), "a missing file reads as nothing");
	check(writeOwnFile(base, L"Own App", L"a.json", "one") && readOwnFile(base, L"Own App", L"a.json", data) && data == "one",
		"the folder is made and the file written");
	check(writeOwnFile(base, L"Own App", L"a.json", "second") && readOwnFile(base, L"Own App", L"a.json", data) && data == "second",
		"an existing file is replaced");
	HANDLE left = CreateFileW((own + L"\\a.json.tmp").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
	CloseHandle(left);
	check(writeOwnFile(base, L"Own App", L"a.json", std::string(300000, 'x')) && readOwnFile(base, L"Own App", L"a.json", data) &&
		data.size() == 300000 && !exists(own + L"\\a.json.tmp"), "a leftover part does not stop the next write");

	//another name for the file: what is behind it is not taken for our own
	check(CreateHardLinkW((own + L"\\link.log").c_str(), (own + L"\\a.json").c_str(), NULL) != FALSE, "hard link made");
	check(!readOwnFile(base, L"Own App", L"link.log", data) && data.empty(), "a hard link is not read");
	check(writeOwnFile(base, L"Own App", L"link.log", "log") && readOwnFile(base, L"Own App", L"a.json", data) && data.size() == 300000,
		"writing over a hard link leaves the other file alone");

	//the folder planted as a junction
	const bool planted = makeJunction(base + L"\\Planted", other);
	check(planted, "junction made");
	if (planted) {
		check(writeOwnFile(root, L"other", L"b.json", "theirs"), "the target holds a file");
		check(!writeOwnFile(base, L"Planted", L"b.json", "ours"), "nothing is written through a junction");
		check(!readOwnFile(base, L"Planted", L"b.json", data), "nothing is read through a junction");
		check(readOwnFile(root, L"other", L"b.json", data) && data == "theirs" && !exists(other + L"\\b.json.tmp"),
			"the target is unchanged");
		check(makeJunction(root + L"\\moved", base) && writeOwnFile(root + L"\\moved", L"Own App", L"a.json", "moved") &&
			readOwnFile(base, L"Own App", L"a.json", data) && data == "moved", "a base that is itself moved still works");
		RemoveDirectoryW((root + L"\\moved").c_str());
	}
	RemoveDirectoryW((base + L"\\Planted").c_str());
	DeleteFileW((other + L"\\b.json").c_str());
	DeleteFileW((own + L"\\a.json").c_str());
	DeleteFileW((own + L"\\link.log").c_str());
	RemoveDirectoryW(own.c_str());
	RemoveDirectoryW(base.c_str());
	RemoveDirectoryW(other.c_str());
	check(RemoveDirectoryW(root.c_str()) != FALSE, "nothing is left behind");

	std::printf("%d/%d own folder file tests passed\n", total - failures, total);
	return failures ? 1 : 0;
}
