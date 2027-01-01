/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include "UpdateCleanup.h"
#include <cwctype>
#include <vector>

bool cleanupOldUpdateFile(const std::wstring& path, DWORD attempts, DWORD retryDelayMs) {
    for (DWORD i = 0; i < attempts; ++i) {
        if (DeleteFileW(path.c_str()))
            return true;
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
            return true;
        if (error == ERROR_ACCESS_DENIED) {
            DWORD attributes = GetFileAttributesW(path.c_str());
            if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) &&
                !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
                DWORD writable = attributes & ~FILE_ATTRIBUTE_READONLY;
                if (SetFileAttributesW(path.c_str(), writable ? writable : FILE_ATTRIBUTE_NORMAL) &&
                    DeleteFileW(path.c_str()))
                    return true;
            }
        }
        if (i + 1 < attempts)
            Sleep(retryDelayMs);
    }
    return false;
}

bool moveRunningExeAside(const std::wstring& path, const std::wstring& folder, std::wstring& backup, DWORD& error) {
    error = ERROR_ALREADY_EXISTS;
    for (int n = 0; n < 100; ++n) {
        const std::wstring name = folder + (n == 0 ? L"EasyKey.old.exe" : L"EasyKey.old." + std::to_wstring(n) + L".exe");
        cleanupOldUpdateFile(name, 1, 0);
        if (GetFileAttributesW(name.c_str()) != INVALID_FILE_ATTRIBUTES)
            continue;
        // A name whose deletion is still pending answers ACCESS_DENIED here
        error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND)
            continue;
        if (MoveFileExW(path.c_str(), name.c_str(), 0)) {
            backup = name;
            error = ERROR_SUCCESS;
            return true;
        }
        error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS && error != ERROR_FILE_EXISTS)
            return false;
    }
    return false;
}

bool putBackupBack(const std::wstring& backup, const std::wstring& path, DWORD attempts, DWORD retryDelayMs) {
    for (DWORD i = 0; i < attempts; ++i) {
        if (MoveFileExW(backup.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
            return true;
        if (i + 1 < attempts)
            Sleep(retryDelayMs);
    }
    return false;
}

// "EasyKey.old.exe", "EasyKey.old.<digits>.exe" and "EasyKey.new.<32 hex digits>.exe"
static bool isUpdateFile(const std::wstring& name, bool& isNew) {
    if (name.size() < 15 || _wcsnicmp(name.c_str(), L"EasyKey.", 8) != 0 || _wcsicmp(name.c_str() + name.size() - 4, L".exe") != 0)
        return false;
    isNew = _wcsnicmp(name.c_str() + 8, L"new", 3) == 0;
    if (!isNew && _wcsnicmp(name.c_str() + 8, L"old", 3) != 0)
        return false;
    const std::wstring middle = name.substr(11, name.size() - 15);
    if (middle.empty())
        return !isNew;
    if (middle.size() < 2 || middle[0] != L'.' || (isNew && middle.size() != 33) || (!isNew && middle.size() > 3))
        return false;
    for (size_t i = 1; i < middle.size(); ++i)
        if (!(isNew ? iswxdigit(middle[i]) : iswdigit(middle[i])))
            return false;
    return true;
}

void cleanupUpdateFiles(const std::wstring& folder, DWORD attempts, DWORD retryDelayMs) {
    std::vector<std::wstring> backups;
    WIN32_FIND_DATAW found = {};
    HANDLE search = FindFirstFileW((folder + L"EasyKey.*.exe").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE)
        return;
    do {
        bool isNew = false;
        if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !isUpdateFile(found.cFileName, isNew))
            continue;
        if (isNew)
            cleanupOldUpdateFile(folder + found.cFileName, 1, 0);
        else
            backups.push_back(folder + found.cFileName);
    } while (FindNextFileW(search, &found));
    FindClose(search);
    for (const std::wstring& path : backups)
        cleanupOldUpdateFile(path, attempts, retryDelayMs);
}
