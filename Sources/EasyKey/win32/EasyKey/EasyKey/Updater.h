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
#include "stdafx.h"

/*
 * Updates the exe in place, whatever its name (the release file is EasyKey-Legacy.exe, see LegacyIdentity.h), from the GitHub or GitLab release (whichever answers). The new exe is downloaded
 * over HTTPS, checked against the SHA-256 published next to it and against the
 * pinned EasyKey Authenticode certificate (UpdateSignature.h). The running
 * exe is renamed to EasyKey.old.exe (or EasyKey.old.<n>.exe while that one is locked), the new one takes its name and starts, and
 * the old file is deleted in the background once the next start is up. Nothing is installed without asking.
 */
//result of an Updater::checkInline, delivered to the About window
enum InlineCheckResult { INLINE_UP_TO_DATE, INLINE_UPDATE_AVAILABLE, INLINE_FAILED };
//what became of an install offer, delivered to AppDelegate::onUpdateStage so the
//About window can follow it: the download started, the user chose Later, the
//download or install failed (its dialog follows), or the new exe is in place
//but EasyKey could not restart into it
enum UpdateStage { UPDATE_STAGE_DOWNLOADING, UPDATE_STAGE_DECLINED, UPDATE_STAGE_FAILED, UPDATE_STAGE_RESTART_NEEDED };

class Updater {
public:
	//latest version from version.json, true when it is newer than this exe.
	//failed is set when version.json could not be read (offline, blocked)
	//moveOffer, when given, is set from the same version.json: whether the
	//offer to move to the new EasyKey is switched on (MoveOffer.h)
	static bool check(string& newVersion, bool& failed, bool* moveOffer = NULL);
	//check, then ask and install, in the background. With silent, say nothing when already up to date or offline
	static void checkAndOffer(const HWND& owner, const bool& silent);
	//check in the background and report the result to the owner through
	//AppDelegate::onInlineCheckResult instead of notices or the offer
	//dialog (the About window's inline status). False while another
	//updater job is already running.
	static bool checkInline(const HWND& owner);
	//offer the newer version a check already found, with the same dialog as
	//checkAndOffer but without checking again. False while another updater
	//job is running or no newer version is known.
	static bool offerAvailable(const HWND& owner);
	//check in the background without asking; a newer version shows in the tray and Settings
	static void checkQuietly();
	//true while a check, a download or an update dialog is under way
	static bool isBusy();
	//the newer version a check found, empty while EasyKey is up to date
	static const string& availableVersion();
	//release notes of a version, on the host that answered the check
	static wstring releaseNotesUrl(const wstring& version);
	//on start, after an update: wait for the previous EasyKey to exit
	static void finishPreviousUpdate();
	//once the engine and tray are up: delete the old exes in the background
	static void cleanupPreviousUpdate();
	//before the process ends: an install that is changing the program file is let finish,
	//and none begins after this. Stopped halfway, no file would have the program's name
	static void finishInstall();
	//start the EasyKey at path, which waits for this one, and exit.
	//heldFile is the verified install handle, kept open across
	//CreateProcess so the file cannot be swapped between verify and
	//exec; restartAs closes it. INVALID_HANDLE_VALUE when not held.
	static void restartAs(const wstring& path, HANDLE heldFile);
	//relaunch this exe elevated after verifying its signature against
	//the pinned certificate, holding the verified handle across
	//ShellExecuteEx. False when verification or the launch fails;
	//nothing is elevated unverified.
	static bool launchElevatedVerified();
	//restart into the EasyKey at path (a fresh copy of this exe) after
	//verifying it against the pinned certificate and holding the
	//verified handle across CreateProcess. False when verification
	//fails; the current instance keeps running.
	static bool restartAsVerified(const wstring& path);
};
