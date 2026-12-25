//Tests for the settings file the new EasyKey can import: read back, every
//value is the one in use, every shortcut survives its quotes, backslashes
//and line breaks, and a setting the format cannot say is left out.
#include <cstdio>
#include <map>
#include <string>
#include "../app-core/SettingsExport.h"

static int failures = 0, total = 0;
static void check(const bool& cond, const char* name) {
	total++;
	if (!cond) {
		failures++;
		printf("FAIL %s\n", name);
	}
}

//a strict reader for the JSON the exporter writes: every value under its path,
//such as "shortcuts.0.to"; ok turns false on anything malformed or repeated
struct Reader {
	const std::string& in;
	size_t at = 0;
	bool ok = true;
	std::map<std::string, std::string> values;

	explicit Reader(const std::string& text) : in(text) {
		value("");
		space();
		ok = ok && at == in.size();
	}
	void space() {
		while (at < in.size() && (in[at] == ' ' || in[at] == '\n'))
			at++;
	}
	bool take(const char& c) {
		space();
		if (at < in.size() && in[at] == c) {
			at++;
			return true;
		}
		return false;
	}
	std::string text() {
		std::string out;
		if (!take('"'))
			ok = false;
		while (ok && at < in.size() && in[at] != '"') {
			unsigned char c = in[at++];
			if (c < 0x20)
				ok = false;
			if (c != '\\') {
				out += (char)c;
				continue;
			}
			const char escape = at < in.size() ? in[at++] : ' ';
			if (escape == 'u') {
				unsigned code = 0;
				ok = ok && at + 4 <= in.size() && sscanf(in.substr(at, 4).c_str(), "%4x", &code) == 1 && code < 0x20;
				at += 4;
				out += (char)code;
			} else if (escape == 'n') out += '\n';
			else if (escape == 'r') out += '\r';
			else if (escape == 't') out += '\t';
			else if (escape == '"' || escape == '\\') out += escape;
			else ok = false;
		}
		if (at++ >= in.size())
			ok = false;
		return out;
	}
	void value(const std::string& path) {
		space();
		if (!ok || at >= in.size()) {
			ok = false;
		} else if (in[at] == '{' || in[at] == '[') {
			const bool object = in[at++] == '{';
			const char close = object ? '}' : ']';
			int n = 0;
			if (take(close))
				return;
			do {
				std::string key = std::to_string(n++);
				if (object) {
					key = text();
					ok = ok && take(':');
				}
				value(path.empty() ? key : path + "." + key);
			} while (ok && take(','));
			ok = ok && take(close);
		} else {
			std::string v;
			if (in[at] == '"') {
				v = "\"" + text();
			} else {
				while (at < in.size() && (isalnum((unsigned char)in[at]) || in[at] == '-'))
					v += in[at++];
				ok = ok && (v == "true" || v == "false" || v == "1");
			}
			ok = ok && values.emplace(path, v).second;
		}
	}
	bool is(const char* path, const char* expected) {
		auto it = values.find(path);
		return it != values.end() && it->second == expected;
	}
	bool has(const char* path) { return values.count(path) > 0; }
};

int main() {
	{
		SettingsSnapshot s;
		s.appVersion = "1.6.8";
		Reader r(settingsToJson(s));
		check(r.ok, "defaults parse");
		check(r.is("format", "\"easykey-settings") && r.is("version", "1") && r.is("app_version", "\"1.6.8"), "header");
		check(r.is("input_method", "\"telex") && r.is("encoding", "\"unicode") && r.is("mode", "\"vietnamese"), "default typing");
		check(r.is("smart_typing", "true") && r.is("esc_restore", "true") && r.is("shortcuts_enabled", "true") && r.is("per_app_mode", "true"), "defaults on");
		check(r.is("free_mark", "false") && r.is("modern_marks", "false") && r.is("quick_typing", "false") && r.is("first_consonants", "false") &&
			r.is("last_consonants", "false") && r.is("sentence_caps", "false") && r.is("shortcuts_in_english", "false") && r.is("match_shortcut_case", "false"), "defaults off");
		check(r.values.size() == 18, "no other key");
	}
	{
		//each switch moves its own key and no other
		struct { bool SettingsSnapshot::* field; const char* key; } flags[] = {
			{ &SettingsSnapshot::freeMark, "free_mark" }, { &SettingsSnapshot::modernMarks, "modern_marks" },
			{ &SettingsSnapshot::escRestore, "esc_restore" }, { &SettingsSnapshot::quickTelex, "quick_typing" },
			{ &SettingsSnapshot::quickStart, "first_consonants" }, { &SettingsSnapshot::quickEnd, "last_consonants" },
			{ &SettingsSnapshot::sentenceCaps, "sentence_caps" }, { &SettingsSnapshot::macros, "shortcuts_enabled" },
			{ &SettingsSnapshot::macrosInEnglish, "shortcuts_in_english" }, { &SettingsSnapshot::macroCase, "match_shortcut_case" },
			{ &SettingsSnapshot::perAppMode, "per_app_mode" },
		};
		const auto before = Reader(settingsToJson(SettingsSnapshot())).values;
		for (auto& flag : flags) {
			SettingsSnapshot s;
			s.*flag.field = !(s.*flag.field);
			auto after = Reader(settingsToJson(s)).values;
			auto expected = before;
			expected[flag.key] = s.*flag.field ? "true" : "false";
			check(after == expected, flag.key);
		}
	}
	{
		const char* methods[] = { "\"telex", "\"vni", "\"simple_telex" };
		const char* codes[] = { "\"unicode", "\"tcvn3", "\"vni_windows", "\"unicode_combining" };
		const char* modes[] = { "\"english", "\"vietnamese", "\"mixed" };
		SettingsSnapshot s;
		for (int n = 0; n < 4; n++) {
			s.inputType = n < 3 ? n : 0;
			s.codeTable = n;
			s.typingMode = n < 3 ? n : 0;
			Reader r(settingsToJson(s));
			check(r.ok && r.is("input_method", methods[s.inputType]) && r.is("encoding", codes[n]) && r.is("mode", modes[s.typingMode]), "typing choice");
		}
		//what the format has no word for is left out, never guessed
		s.inputType = 3;
		s.codeTable = 4;
		s.checkSpelling = true;
		s.restoreWrongSpelling = false;
		Reader r(settingsToJson(s));
		check(r.ok && !r.has("input_method") && !r.has("encoding") && !r.has("smart_typing"), "unknown left out");
		s.checkSpelling = false;
		check(Reader(settingsToJson(s)).is("smart_typing", "false"), "smart typing off");
	}
	{
		SettingsSnapshot s;
		s.shortcuts = { { "ko", "không" }, { "q\"", "\"trích\" \\ hết\\" }, { "dc", "Số 1\r\nĐường A\tB\x01" }, { "", "" } };
		Reader r(settingsToJson(s));
		check(r.ok, "shortcuts parse");
		for (size_t n = 0; n < s.shortcuts.size(); n++) {
			const std::string at = "shortcuts." + std::to_string(n);
			check(r.values[at + ".from"] == "\"" + s.shortcuts[n].first && r.values[at + ".to"] == "\"" + s.shortcuts[n].second, "shortcut unchanged");
		}
	}
	{
		using namespace AppProfileCodec;
		SettingsSnapshot s;
		s.apps = {
			{ "code.exe", pack(0, 0, 0, false, -1) }, { "word.exe", pack(1, 1, 0, false, -1) },
			{ "chrome.exe", pack(1, 0, 1, false, -1) }, { "chrome.exe", pack(0, 0, 0, false, -1) },
			{ "old.exe", 1 }, { "cp.exe", (int8_t)(1 | (4 << 1)) }, { "none.exe", -1 }, { "", 1 },
		};
		Reader r(settingsToJson(s));
		check(r.ok, "apps parse");
		check(r.is("apps.0.app", "\"code.exe") && r.is("apps.0.mode", "\"english") && r.is("apps.0.encoding", "\"unicode"), "english app");
		check(r.is("apps.1.mode", "\"vietnamese") && r.is("apps.1.encoding", "\"tcvn3"), "vietnamese app");
		check(r.is("apps.2.app", "\"chrome.exe") && r.is("apps.2.mode", "\"mixed"), "mixed app, the first of two spellings");
		check(r.is("apps.3.app", "\"old.exe") && !r.has("apps.3.mode") && r.is("apps.3.encoding", "\"unicode"), "old entry: mode unknown");
		check(!r.has("apps.4.app"), "nothing known, nothing written");
		s.perAppCode = false;
		Reader noCode(settingsToJson(s));
		check(noCode.ok && !noCode.has("apps.0.encoding") && noCode.is("apps.2.mode", "\"mixed") && !noCode.has("apps.3.app"), "encodings not remembered");
		s.twoModesOnly = true;
		check(Reader(settingsToJson(s)).is("apps.2.mode", "\"vietnamese"), "two modes only: no mixed");
	}
	printf("%d/%d settings export tests passed\n", total - failures, total);
	return failures ? 1 : 0;
}
