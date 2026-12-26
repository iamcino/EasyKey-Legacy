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

//Small files in a folder of EasyKey's own, below a base folder the user controls
//(%LOCALAPPDATA%). EasyKey may run as administrator, and a junction planted in place of
//that folder would lead its writes elsewhere. So every open file is asked where it really
//is, and nothing is written or renamed unless that is base\folder\name.

//false when the file is missing, somewhere else, or also has another name (a hard link)
bool readOwnFile(const std::wstring& base, const std::wstring& folder, const std::wstring& name, std::string& data);

//the whole file goes to name.tmp and takes the name only when complete
bool writeOwnFile(const std::wstring& base, const std::wstring& folder, const std::wstring& name, const std::string& data);
