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
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "AppProfileState.h"

/*
 * Legacy's settings in the neutral file the new EasyKey can import
 * (%LOCALAPPDATA%\EasyKey Legacy\settings-export.json). The format says what
 * a setting does, never how Legacy stores it. A setting whose meaning does
 * not fit the format is left out: the reader then keeps its own value.
 * This header does no IO. Every string is UTF-8.
 */
struct SettingsSnapshot {
	std::string appVersion;
	int inputType = 0;    //0 Telex, 1 VNI, 2 Simple Telex
	int codeTable = 0;    //0 Unicode, 1 TCVN3, 2 VNI Windows, 3 Unicode combining, 4 CP 1258
	int typingMode = 1;   //0 English, 1 Vietnamese, 2 mixed
	bool freeMark = false, modernMarks = false;
	bool checkSpelling = true, restoreWrongSpelling = true;
	bool escRestore = true;
	bool quickTelex = false, quickStart = false, quickEnd = false;
	bool sentenceCaps = false;
	bool macros = true, macrosInEnglish = false, macroCase = false;
	bool perAppMode = true, perAppCode = true;
	bool twoModesOnly = false;
	std::vector<std::pair<std::string, std::string>> shortcuts;  //what is typed, what it becomes
	std::vector<std::pair<std::string, int8_t>> apps;            //exe name in lower case, stored profile
};

inline void appendJsonString(std::string& out, const std::string& text) {
	out += '"';
	for (char c : text) {
		switch (c) {
		case '"': out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n"; break;
		case '\r': out += "\\r"; break;
		case '\t': out += "\\t"; break;
		default:
			if ((unsigned char)c < 0x20) {
				char code[8];
				snprintf(code, sizeof(code), "\\u%04x", (unsigned)(unsigned char)c);
				out += code;
			} else {
				out += c;
			}
		}
	}
	out += '"';
}

//NULL for an encoding the format has no name for (CP 1258)
inline const char* exportedEncoding(const int& codeTable) {
	static const char* const names[] = { "unicode", "tcvn3", "vni_windows", "unicode_combining" };
	return codeTable >= 0 && codeTable < 4 ? names[codeTable] : nullptr;
}

inline const char* exportedMode(const int& typingMode) {
	return typingMode == 0 ? "english" : typingMode == 2 ? "mixed" : "vietnamese";
}

inline std::string settingsToJson(const SettingsSnapshot& s) {
	std::string out = "{\n  \"format\": \"easykey-settings\",\n  \"version\": 1";
	auto text = [&out](const char* key, const std::string& value) {
		out += std::string(",\n  \"") + key + "\": ";
		appendJsonString(out, value);
	};
	auto flag = [&out](const char* key, const bool& value) {
		out += std::string(",\n  \"") + key + "\": " + (value ? "true" : "false");
	};
	text("app_version", s.appVersion);
	static const char* const methods[] = { "telex", "vni", "simple_telex" };
	if (s.inputType >= 0 && s.inputType < 3)
		text("input_method", methods[s.inputType]);
	if (exportedEncoding(s.codeTable))
		text("encoding", exportedEncoding(s.codeTable));
	text("mode", exportedMode(s.typingMode));
	flag("free_mark", s.freeMark);
	flag("modern_marks", s.modernMarks);
	//one switch in Settings; an older version could store the two halves apart
	if (s.checkSpelling == s.restoreWrongSpelling)
		flag("smart_typing", s.checkSpelling);
	flag("esc_restore", s.escRestore);
	flag("quick_typing", s.quickTelex);
	flag("first_consonants", s.quickStart);
	flag("last_consonants", s.quickEnd);
	flag("sentence_caps", s.sentenceCaps);
	flag("shortcuts_enabled", s.macros);
	flag("shortcuts_in_english", s.macrosInEnglish);
	flag("match_shortcut_case", s.macroCase);

	out += ",\n  \"shortcuts\": [";
	bool first = true;
	for (const auto& shortcut : s.shortcuts) {
		out += first ? "\n    { \"from\": " : ",\n    { \"from\": ";
		first = false;
		appendJsonString(out, shortcut.first);
		out += ", \"to\": ";
		appendJsonString(out, shortcut.second);
		out += " }";
	}
	out += first ? "]" : "\n  ]";

	flag("per_app_mode", s.perAppMode);
	out += ",\n  \"apps\": [";
	first = true;
	std::set<std::string> seen;
	for (const auto& app : s.apps) {
		if (app.first.empty() || app.second == -1)
			continue;
		const AppProfileCodec::UnpackedProfile profile = AppProfileCodec::unpack(app.second, 0, s.twoModesOnly);
		//an entry from before mixed mode does not say which of the two Vietnamese modes it means
		const bool modeKnown = profile.language == 0 || profile.hasMixedInfo || s.twoModesOnly;
		//the stored encoding counts only while Legacy restores it
		const char* encoding = s.perAppCode ? exportedEncoding(profile.codeTable) : nullptr;
		if ((!modeKnown && !encoding) || !seen.insert(app.first).second)
			continue;
		out += first ? "\n    { \"app\": " : ",\n    { \"app\": ";
		first = false;
		appendJsonString(out, app.first);
		if (modeKnown)
			out += std::string(", \"mode\": \"") + exportedMode(profile.language ? (profile.mixedEnglish ? 2 : 1) : 0) + "\"";
		if (encoding)
			out += std::string(", \"encoding\": \"") + encoding + "\"";
		out += " }";
	}
	out += first ? "]" : "\n  ]";
	return out + "\n}\n";
}
