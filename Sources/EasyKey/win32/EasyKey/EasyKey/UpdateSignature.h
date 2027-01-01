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

// The caller keeps this file handle open (and denies write/delete sharing) until
// the verified file is installed. The pin is DER from the compiled-in resource.
bool verifyUpdateSignature(const std::wstring& path, HANDLE file,
    const BYTE* pinnedDer, DWORD pinnedSize);

// Opens path share-read (denying other writers and deleters, so the file
// cannot be renamed or replaced meanwhile), verifies it, and on success
// hands the still-open handle to the caller: the elevation path holds it
// across ShellExecuteEx, closing the verify-to-exec window. On failure
// heldFile is INVALID_HANDLE_VALUE and nothing stays open.
bool openVerifiedImage(const std::wstring& path, const BYTE* pinnedDer,
    DWORD pinnedSize, HANDLE& heldFile);

// Where the open file really is. The handle keeps the file from being moved, but a
// junction on the way to it can still be pointed elsewhere, so a verified file is
// started from here. path itself when there is no junction; empty when Windows cannot
// tell, and then nothing may be started.
std::wstring verifiedImagePath(HANDLE heldFile, const std::wstring& path);
