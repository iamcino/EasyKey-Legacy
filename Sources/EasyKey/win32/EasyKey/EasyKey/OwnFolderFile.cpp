/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include "OwnFolderFile.h"
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <vector>

static std::wstring finalPath(HANDLE file) {
	std::wstring path(MAX_PATH, L'\0');
	DWORD length = GetFinalPathNameByHandleW(file, &path[0], (DWORD)path.size(), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
	if (length >= path.size()) {
		path.resize(length + 1);
		length = GetFinalPathNameByHandleW(file, &path[0], (DWORD)path.size(), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
	}
	path.resize(length < path.size() ? length : 0);
	return path;
}

//base itself may be reached through a junction (a profile moved to another drive)
static bool isInOwnFolder(HANDLE file, const std::wstring& base, const std::wstring& folder, const std::wstring& name) {
	HANDLE root = CreateFileW(base.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
	if (root == INVALID_HANDLE_VALUE)
		return false;
	const std::wstring rootPath = finalPath(root), path = finalPath(file);
	CloseHandle(root);
	return !rootPath.empty() && !path.empty() && _wcsicmp(path.c_str(), (rootPath + L"\\" + folder + L"\\" + name).c_str()) == 0;
}

bool readOwnFile(const std::wstring& base, const std::wstring& folder, const std::wstring& name, std::string& data) {
	data.clear();
	HANDLE file = CreateFileW((base + L"\\" + folder + L"\\" + name).c_str(), GENERIC_READ,
		FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	BY_HANDLE_FILE_INFORMATION info = {};
	bool ok = GetFileInformationByHandle(file, &info) && info.nNumberOfLinks == 1 && isInOwnFolder(file, base, folder, name);
	char part[16384];
	DWORD size = 0;
	while (ok && (ok = ReadFile(file, part, sizeof(part), &size, NULL) != FALSE) && size > 0)
		data.append(part, size);
	CloseHandle(file);
	if (!ok)
		data.clear();
	return ok;
}

bool writeOwnFile(const std::wstring& base, const std::wstring& folder, const std::wstring& name, const std::string& data) {
	const std::wstring path = base + L"\\" + folder + L"\\" + name, part = path + L".tmp";
	CreateDirectoryW((base + L"\\" + folder).c_str(), NULL);
	DeleteFileW(part.c_str()); //left by a run that was cut off
	//always a new file, so an existing one or a link to one is never written into
	HANDLE file = CreateFileW(part.c_str(), GENERIC_WRITE | DELETE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	//while this file is open its folder is not empty and cannot be renamed, so what is
	//found here still holds for the rename below
	DWORD written = 0;
	bool ok = isInOwnFolder(file, base, folder, name + L".tmp") &&
		WriteFile(file, data.data(), (DWORD)data.size(), &written, NULL) && written == data.size() && FlushFileBuffers(file);
	if (ok) {
		const DWORD bytes = (DWORD)(path.size() * sizeof(wchar_t));
		std::vector<BYTE> buffer(offsetof(FILE_RENAME_INFO, FileName) + bytes + sizeof(wchar_t));
		FILE_RENAME_INFO* rename = reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
		rename->ReplaceIfExists = TRUE;
		rename->FileNameLength = bytes;
		std::memcpy(rename->FileName, path.data(), bytes);
		ok = SetFileInformationByHandle(file, FileRenameInfo, rename, (DWORD)buffer.size()) != FALSE;
	}
	if (!ok) {
		FILE_DISPOSITION_INFO gone = { TRUE };
		SetFileInformationByHandle(file, FileDispositionInfo, &gone, sizeof(gone));
	}
	CloseHandle(file);
	return ok;
}
