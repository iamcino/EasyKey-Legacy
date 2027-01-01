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
#include <cstdio>
#include <string>
#include "../win32/EasyKey/EasyKey/UpdateCleanup.h"

static int total = 0, failures = 0;
static void check(bool ok, const char* label) {
    ++total;
    if (!ok) {
        ++failures;
        std::printf("FAIL [%s]\n", label);
    }
}

struct CleanupJob {
    std::wstring path;
    HANDLE started;
    bool removed = false;
};

static DWORD WINAPI runCleanup(LPVOID param) {
    auto job = static_cast<CleanupJob*>(param);
    SetEvent(job->started);
    job->removed = cleanupOldUpdateFile(job->path, 200, 10);
    return 0;
}

int main() {
    wchar_t temp[MAX_PATH] = {}, name[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    if (!GetTempFileNameW(temp, L"eko", 0, name)) return 1;
    const std::wstring path = name;
    check(cleanupOldUpdateFile(path, 1, 0), "ordinary backup removed");
    check(cleanupOldUpdateFile(path, 1, 0), "already absent backup is success");

    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(file != INVALID_HANDLE_VALUE, "locked backup created");
    if (file != INVALID_HANDLE_VALUE) {
        check(!cleanupOldUpdateFile(path, 2, 1) && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES,
            "timeout preserves locked backup for next startup");
        CleanupJob job = {path, CreateEventW(nullptr, TRUE, FALSE, nullptr)};
        HANDLE thread = job.started ? CreateThread(nullptr, 0, runCleanup, &job, 0, nullptr) : nullptr;
        check(thread != nullptr, "background cleanup started");
        if (thread) {
            WaitForSingleObject(job.started, INFINITE);
            // Keep the lock through several failed delete attempts.
            Sleep(80);
            CloseHandle(file);
            file = INVALID_HANDLE_VALUE;
            bool finished = WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0;
            check(finished && job.removed && GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES,
                "backup removed after transient lock released");
            // Keep stack-owned job alive until the worker is definitely done.
            if (!finished) WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
        }
        if (job.started) CloseHandle(job.started);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    }
    DeleteFileW(path.c_str());

    file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(file != INVALID_HANDLE_VALUE, "read-only fixture created");
    if (file != INVALID_HANDLE_VALUE) {
        CloseHandle(file);
        bool readOnly = SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY) != FALSE;
        check(readOnly && cleanupOldUpdateFile(path, 1, 0), "read-only backup removed");
    }
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileW(path.c_str());
    bool directory = CreateDirectoryW(path.c_str(), nullptr) != FALSE;
    check(directory && !cleanupOldUpdateFile(path, 1, 0), "directory is never recursively removed");
    if (directory) RemoveDirectoryW(path.c_str());

    // an update while the backup of the one before is still held
    const std::wstring folder = path + L".d\\";
    check(CreateDirectoryW(folder.c_str(), nullptr) != FALSE, "update folder created");
    auto make = [&](const wchar_t* leaf, DWORD share) {
        return CreateFileW((folder + leaf).c_str(), GENERIC_WRITE, share, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    };
    auto exists = [&](const wchar_t* leaf) {
        return GetFileAttributesW((folder + leaf).c_str()) != INVALID_FILE_ATTRIBUTES;
    };
    const std::wstring exe = folder + L"EasyKey Legacy.exe";
    std::wstring backup;
    DWORD error = 0;
    CloseHandle(make(L"EasyKey Legacy.exe", 0));
    CloseHandle(make(L"EasyKey.old.exe", 0));
    check(moveRunningExeAside(exe, folder, backup, error) && backup == folder + L"EasyKey.old.exe", "a free backup name is reused");
    HANDLE held = make(L"EasyKey.old.exe", FILE_SHARE_READ), held1 = make(L"EasyKey.old.1.exe", FILE_SHARE_READ);
    CloseHandle(make(L"EasyKey Legacy.exe", 0));
    check(moveRunningExeAside(exe, folder, backup, error) && backup == folder + L"EasyKey.old.2.exe" &&
        !exists(L"EasyKey Legacy.exe"), "held backups do not stop the update");
    HANDLE running = make(L"EasyKey Legacy.exe", 0);
    check(!moveRunningExeAside(exe, folder, backup, error) && error == ERROR_SHARING_VIOLATION && exists(L"EasyKey Legacy.exe"),
        "an exe that cannot be renamed stays, with its error");
    CloseHandle(running);
    auto size = [&](const wchar_t* leaf) {
        WIN32_FILE_ATTRIBUTE_DATA data = {};
        return GetFileAttributesExW((folder + leaf).c_str(), GetFileExInfoStandard, &data) ? (int)data.nFileSizeLow : -1;
    };
    const std::wstring good = folder + L"EasyKey.old.7.exe";
    HANDLE goodFile = make(L"EasyKey.old.7.exe", 0);
    DWORD written = 0;
    WriteFile(goodFile, "good", 4, &written, nullptr);
    CloseHandle(goodFile);
    HANDLE foreign = make(L"EasyKey Legacy.exe", FILE_SHARE_READ);
    check(!putBackupBack(good, exe, 2, 1) && size(L"EasyKey.old.7.exe") == 4 && size(L"EasyKey Legacy.exe") == 0,
        "a backup that cannot go back is kept");
    CloseHandle(foreign);
    check(putBackupBack(good, exe, 2, 1) && size(L"EasyKey.old.7.exe") == -1 && size(L"EasyKey Legacy.exe") == 4,
        "a backup goes back over a file that took its name");
    CloseHandle(make(L"EasyKey.new.0123456789abcdef0123456789abcdef.exe", 0));
    CloseHandle(make(L"EasyKey.new.mine.exe", 0));
    CloseHandle(make(L"EasyKey.old.copy.exe", 0));
    CloseHandle(held1);
    cleanupUpdateFiles(folder, 2, 1);
    check(exists(L"EasyKey.old.exe") && !exists(L"EasyKey.old.1.exe") && !exists(L"EasyKey.old.2.exe") &&
        !exists(L"EasyKey.new.0123456789abcdef0123456789abcdef.exe"), "every free leftover goes, a held one waits");
    check(exists(L"EasyKey Legacy.exe") && exists(L"EasyKey.new.mine.exe") && exists(L"EasyKey.old.copy.exe"), "other files stay");
    CloseHandle(held);
    cleanupUpdateFiles(folder, 2, 1);
    check(!exists(L"EasyKey.old.exe"), "the held backup goes later");
    for (const wchar_t* leaf : {L"EasyKey Legacy.exe", L"EasyKey.new.mine.exe", L"EasyKey.old.copy.exe"})
        DeleteFileW((folder + leaf).c_str());
    RemoveDirectoryW(folder.c_str());

    std::printf("%d/%d updater cleanup tests passed\n", total - failures, total);
    return failures ? 1 : 0;
}
