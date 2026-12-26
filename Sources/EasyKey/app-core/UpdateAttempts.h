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

//What became of a download and install. The first ones are the host's fault, in rising
//order of what they tell the user: another host or another try may still work. From
//UPDATE_INSTALL_FAILED on it is this PC, and downloading again changes nothing.
enum UpdateResult {
	UPDATE_OK,
	UPDATE_NO_CONNECTION, //no answer, or the transfer broke off
	UPDATE_NO_FILE,       //the host answered without the file: the release is not complete yet
	UPDATE_MISMATCH,      //the file is not the one its checksum describes
	UPDATE_BAD_SIGNATURE, //not signed by the pinned EasyKey certificate
	UPDATE_INSTALL_FAILED, //the program folder refused the new file
	UPDATE_FILE_REMOVED,   //the new file was blocked or taken away, most likely by an antivirus
};

//Tries every host in turn, starting with the one that answered the check, for a few
//rounds. A broken or badly signed file moves on to the next host like a lost connection
//does. wait(round) runs before each round but the first. Returns the most telling
//reason seen when nothing worked.
template <class TryHost, class Wait>
int runUpdateAttempts(int first, int hostCount, int rounds, TryHost tryHost, Wait wait) {
	int reason = UPDATE_NO_CONNECTION;
	for (int round = 0; round < rounds; round++) {
		if (round > 0)
			wait(round);
		bool retry = false;
		for (int attempt = 0; attempt < hostCount; attempt++) {
			const int result = tryHost((first + attempt) % hostCount);
			if (result == UPDATE_OK || result >= UPDATE_INSTALL_FAILED)
				return result;
			retry = retry || result != UPDATE_NO_FILE;
			if (result > reason)
				reason = result;
		}
		if (!retry) //every host answered, none has the file
			break;
	}
	return reason;
}

//Milliseconds until a check that failed is tried again: 1, 5, then 30 minutes. 0 leaves
//it to the regular interval. The PC often starts before its network does.
inline unsigned long updateRecheckDelay(int failures) {
	return failures == 1 ? 60000UL : failures == 2 ? 300000UL : failures == 3 ? 1800000UL : 0UL;
}
