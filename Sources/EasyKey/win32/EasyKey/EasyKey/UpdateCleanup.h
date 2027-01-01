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
#include <windows.h>
#include <string>

// Runs on the cleanup worker, never on the keyboard-hook/UI thread. A locked
// backup is retained on timeout and retried on the next successful startup.
bool cleanupOldUpdateFile(const std::wstring& path, DWORD attempts = 120, DWORD retryDelayMs = 500);

// Renames the running exe to EasyKey.old.exe in folder (which ends with a backslash).
// A backup that cannot be deleted, because something still runs or reads it, is left
// alone and the next free name is taken: EasyKey.old.1.exe and so on. backup is the
// name used. On failure path is untouched and error is the Windows error.
bool moveRunningExeAside(const std::wstring& path, const std::wstring& folder, std::wstring& backup, DWORD& error);

// Gives the backup its old name back, over whatever took that name meanwhile. An antivirus
// may hold either file for a moment, so it is tried again. On failure both files stay.
bool putBackupBack(const std::wstring& backup, const std::wstring& path, DWORD attempts = 20, DWORD retryDelayMs = 250);

// Every backup in folder, and new exes an interrupted update left behind (one try
// each: an update of another Windows account may be using its file right now).
void cleanupUpdateFiles(const std::wstring& folder, DWORD attempts = 120, DWORD retryDelayMs = 500);
