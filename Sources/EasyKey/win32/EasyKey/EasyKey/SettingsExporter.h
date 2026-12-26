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

//Keeps %LOCALAPPDATA%\EasyKey Legacy\settings-export.json up to date for the
//new EasyKey to import (format: app-core/SettingsExport.h). Nothing is sent
//anywhere, a failure is silent, and the file is written off the hook thread.
class SettingsExporter {
public:
	//a setting was saved; the next tick writes the file
	static void markChanged();
	//called every couple of seconds on the main thread
	static void tick();
	//writes now if something changed, before the program exits
	static void flush();
	//adds a line to update.log beside that file: how an update went, never sent anywhere.
	//It is here because writing below the user's folder needs the same care when elevated
	static void logUpdate(const wstring& line);
	//deletes both files and writes no more: Legacy is being removed
	static void remove();
};
