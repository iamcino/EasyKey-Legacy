//Tests for the move of Legacy's names off "EasyKey" (1.6.0): a Run value is
//removed only when it starts this exe, and the old settings key is moved
//only while the new EasyKey is not installed.
#include <cstdio>
#include <string>
#include "../app-core/LegacyIdentity.h"

static int failures = 0, total = 0;
static void check(const bool& cond, const char* name) {
	total++;
	if (!cond) {
		failures++;
		printf("FAIL %s\n", name);
	}
}

int main() {
	const std::wstring exe = L"C:\\Users\\Nguyen Van A\\Tools\\EasyKey.exe";
	check(runValueIsOurs(L"\"C:\\Users\\Nguyen Van A\\Tools\\EasyKey.exe\"", exe), "quoted path is ours");
	check(runValueIsOurs(L"C:\\Users\\Nguyen Van A\\Tools\\EasyKey.exe", exe), "bare path is ours");
	check(runValueIsOurs(L"  \"c:\\users\\nguyen van a\\tools\\easykey.exe\" ", exe), "case and spaces ignored");
	check(!runValueIsOurs(L"\"C:\\Program Files\\EasyKey\\EasyKey.exe\"", exe), "another exe is not ours");
	check(!runValueIsOurs(L"\"C:\\Users\\Nguyen Van A\\Tools\\EasyKey.exe\" --tray", exe), "arguments: not ours");
	check(!runValueIsOurs(L"\"C:\\Users\\Nguyen Van A\\Tools\\EasyKey.exe", exe), "unbalanced quote: not ours");
	check(!runValueIsOurs(L"", exe), "empty value");
	check(!runValueIsOurs(L"\"\"", exe), "empty quotes");
	check(!runValueIsOurs(exe, L""), "unknown exe path");

	check(settingsMove(true, true, false) == SETTINGS_KEEP, "Legacy key exists: keep");
	check(settingsMove(true, false, true) == SETTINGS_KEEP, "Legacy key exists, successor: keep");
	check(settingsMove(false, true, false) == SETTINGS_MOVE_OLD, "old key only: move");
	check(settingsMove(false, true, true) == SETTINGS_COPY_OLD, "old key, successor installed: copy, leave it");
	check(settingsMove(false, false, false) == SETTINGS_FIRST_RUN, "nothing: first run");
	check(settingsMove(false, false, true) == SETTINGS_FIRST_RUN, "nothing, successor: first run");

	printf("%d/%d passed\n", total - failures, total);
	return failures ? 1 : 0;
}
