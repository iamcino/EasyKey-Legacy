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
#include <string>

/*
 * The offer to move from EasyKey Legacy to the new EasyKey.
 *
 * The switch is remote: the version.json the update check already reads
 * carries an optional block
 *     "moveOffer": { "enabled": true }
 * Only that one boolean comes from the host. The words of the offer and
 * the page it opens are part of the binary, so a wrong or tampered
 * version.json can show the offer at most, never other text or another
 * site. Anything but a well-formed block with "enabled": true reads as
 * off, which also makes "enabled": false the kill switch for new moves.
 *
 * The user's answer is kept in the registry as a MoveState:
 *     unset -> legacy             stay; never asked again
 *     unset -> moving -> moved    move; Legacy retires once the new
 *                                 EasyKey is installed
 * A user who installs the new EasyKey without the offer is asked the same
 * question once it is there, whatever the remote switch says:
 *     unset -> legacy | moved
 * Closing the offer is not an answer: it comes back on a later run, at
 * most once per run. Legacy never moves by itself.
 */
enum MoveState {
	MOVE_UNSET = 0,
	MOVE_LEGACY = 1,
	MOVE_MOVING = 2,
	MOVE_MOVED = 3
};

//a stored value read back from the registry; anything unknown is unset
inline MoveState moveStateFromInt(const int& value) {
	return value >= MOVE_LEGACY && value <= MOVE_MOVED ? (MoveState)value : MOVE_UNSET;
}

//true only for "moveOffer": { ... "enabled": true ... } with the object closed
inline bool parseMoveOfferEnabled(const std::string& data) {
	size_t pos = data.find("\"moveOffer\"");
	if (pos == std::string::npos)
		return false;
	pos = data.find_first_not_of(" \t\r\n", pos + 11);
	if (pos == std::string::npos || data[pos] != ':')
		return false;
	pos = data.find_first_not_of(" \t\r\n", pos + 1);
	if (pos == std::string::npos || data[pos] != '{')
		return false;
	size_t end = data.find('}', pos);
	if (end == std::string::npos)
		return false;
	std::string block = data.substr(pos + 1, end - pos - 1);
	//a nested object would end the block early; refuse instead of guessing
	if (block.find('{') != std::string::npos)
		return false;
	size_t key = block.find("\"enabled\"");
	if (key == std::string::npos || block.find("\"enabled\"", key + 1) != std::string::npos)
		return false;
	size_t value = block.find_first_not_of(" \t\r\n", key + 9);
	if (value == std::string::npos || block[value] != ':')
		return false;
	value = block.find_first_not_of(" \t\r\n", value + 1);
	if (value == std::string::npos || block.compare(value, 4, "true") != 0)
		return false;
	size_t after = value + 4;
	return after == block.size() || block.find_first_of(" \t\r\n,", after) == after;
}

//whether a finished update check may show the offer now
inline bool shouldShowMoveOffer(const MoveState& state, const bool& enabled, const bool& shownThisRun) {
	return enabled && state == MOVE_UNSET && !shownThisRun;
}

//whether to ask which of the two to use: the new EasyKey is installed and the user never answered
inline bool shouldAskWhichToUse(const MoveState& state, const bool& successorInstalled, const bool& shownThisRun) {
	return successorInstalled && state == MOVE_UNSET && !shownThisRun;
}

//what Legacy does at start, before it hooks the keyboard
enum MoveStartAction {
	MOVE_START_RUN,     //run as usual
	MOVE_START_RETIRE,  //the new EasyKey is installed: drop autostart, say so once, exit
	MOVE_START_STAY     //moved, but the new EasyKey is gone again: run, and count as staying
};

inline MoveStartAction moveStartAction(const MoveState& state, const bool& successorInstalled) {
	if (state == MOVE_MOVING || state == MOVE_MOVED)
		return successorInstalled ? MOVE_START_RETIRE : (state == MOVE_MOVED ? MOVE_START_STAY : MOVE_START_RUN);
	return MOVE_START_RUN;
}
