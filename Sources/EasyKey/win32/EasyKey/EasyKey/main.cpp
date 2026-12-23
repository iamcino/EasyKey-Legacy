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
#include "stdafx.h"
#include "AppDelegate.h"
#include "Updater.h"
#include "EasyKeyHelper.h"
#include "EasyKeyManager.h"
#include <Shlobj.h>

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
						_In_opt_ HINSTANCE hPrevInstance,
						_In_ LPWSTR    lpCmdLine,
						_In_ int       /*nCmdShow*/)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	//after an update the previous EasyKey is still closing
	Updater::finishPreviousUpdate();
	//before the restart as administrator, so that one starts from the new name too
	if (!FindWindow(APP_CLASS, NULL)) {
		wstring oldPath = EasyKeyHelper::takeLegacyFileName();
		if (!oldPath.empty())
			EasyKeyManager::updateDesktopShortcut(oldPath);
	}

#if NDEBUG
	//check the program is run as administrator mode
	APP_GET_DATA(vRunAsAdmin, 0);
	if (vRunAsAdmin && !IsUserAnAdmin()) {
		//create admin process, but only after the exe verifies against the
		//pinned certificate; an unverified file is never elevated
		if (Updater::launchElevatedVerified())
			return 1;
		MessageBoxW(NULL, TR("EasyKey Legacy không xác minh được chữ ký của chính nó nên sẽ chạy không có quyền Admin.",
			"EasyKey Legacy could not verify its own signature and will run without administrator rights."),
			L"EasyKey Legacy", MB_OK | MB_ICONWARNING);
	}
#endif
	AppDelegate app;
	return app.run(hInstance);
}