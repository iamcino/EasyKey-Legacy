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
//GDI+ needs the full windows.h and objidl.h, include them before stdafx.h trims windows.h down
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <oleacc.h>
#include <Shlobj.h>
#include <cmath>
#include <cwctype>
#include "SettingsWindow.h"
#include "../../../app-core/SettingsGroupState.h"
#include "../../../app-core/UiTextScale.h"
#include "GameCandidateFinder.h"
#include <commdlg.h>
#include "AppDelegate.h"
#include "MessageWindow.h"
#include "Updater.h"
#include "ThemeHelper.h"
#include "../../../app-core/AppProfileState.h"
#include "../../../app-core/DefaultGames.h"

#pragma comment(lib, "oleacc.lib")

//a screen reader asked for a row's default action, run it outside of the call: wParam kind, lParam id
#define WM_SETTINGS_ACC_ACTION (WM_APP + 130)

//cut the screen reader's object loose from a window that is going away (defined after SettingsAccessible)
static void dropAccessible(SettingsAccessible*& accessible);

#ifndef WM_DWMCOLORIZATIONCOLORCHANGED
#define WM_DWMCOLORIZATIONCOLORCHANGED 0x0320
#endif

#define SETTINGS_CLASS _T("EasyKeySettingsWindow")
//no minimize box: with one, Windows also draws a greyed maximize button the fixed width can never use
#define WINDOW_STYLE (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME)
#define WINDOW_WIDTH 440 //client width in DIPs
#define MIN_WINDOW_HEIGHT 210
#define MAX_FIT_HEIGHT 640 //opening Nâng cao grows the window up to this, then it scrolls
#define SIDE 16 //space left and right of the cards
#define SPELLING_GUIDE_URL _T("https://github.com/iamcino/EasyKey-Legacy#ki%E1%BB%83m-tra-ch%C3%ADnh-t%E1%BA%A3-ti%E1%BA%BFng-vi%E1%BB%87t")

enum ItemKind {
	K_LANG, K_HOTKEY, K_SECTION, K_SEGMENT, K_SEGBUTTON, K_EXPANDER,
	K_GROUP, K_SUBTOGGLE, K_SUBCOMBO, K_SUBBUTTON, K_SUBSEG, K_UILANG, K_THEME, K_SURFACE, K_SUBLABEL, K_SWATCH, K_HEXFIELD, K_NOTE,
	K_LINK, K_VERSION
};

enum Option {
	OPT_NONE, OPT_LANGUAGE, OPT_CODE_TABLE,
	OPT_TWO_MODES, OPT_FIX_LAST,
	OPT_SPELLING, OPT_MODERN, OPT_MACRO, OPT_RUN_WITH_WINDOWS,
	OPT_ESCAPE, OPT_PASSWORD_BYPASS, OPT_INPUT_HOTKEY, OPT_ZWJF,
	OPT_QUICK_TELEX, OPT_QUICK_START, OPT_QUICK_END, OPT_CAPS_FIRST, OPT_MACRO_ENGLISH, OPT_MACRO_AUTO_CAPS,
	OPT_SMART_SWITCH, OPT_REMEMBER_CODE,
	OPT_CLIPBOARD, OPT_FLYOUT, OPT_BEEP,
	OPT_WARN_CONFLICT, OPT_RUN_AS_ADMIN, OPT_DESKTOP_SHORTCUT, OPT_CHECK_UPDATE,
	OPT_AUTO_DARK, OPT_FREEMARK
};

enum Action {
	ACT_EXPAND = 100, ACT_CAPTURE, ACT_ABOUT, ACT_DEFAULT_CONFIG,
	ACT_SPELLING_GUIDE, ACT_UNINSTALL, ACT_MACRO_TABLE, ACT_CAPTURE_INPUT, ACT_UPDATE, ACT_GAME_APPS, ACT_CONVERT
};

#define CUSTOM_ACCENT (ThemeHelper::ACCENT_PRESETS + 1)

struct RowInfo {
	int kind;
	int id;
	LPCTSTR vi, en;
	LPCTSTR hintVi, hintEn;
};

//K_SUBLABEL 0 marks where the appearance rows (language, accent swatches, custom color) go,
//K_SUBLABEL 1 is a small caption that sets the reset and remove buttons apart
static const RowInfo advancedRows[] = {
	{ K_GROUP, 1, _T("Gõ"), _T("Typing") },
	{ K_SUBTOGGLE, OPT_TWO_MODES, _T("Chỉ dùng 2 chế độ Anh và Việt"), _T("Only 2 modes (English and Vietnamese)"), _T("Ẩn chế độ gõ Anh-Việt (hỗn hợp)"), _T("Hide the Mixed mode") },
	{ K_SUBTOGGLE, OPT_FIX_LAST, _T("Sửa lại từ trước theo từ sau"), _T("Fix the last word from the next one"), _T("Chế độ Anh-Việt: gõ \"this the\" thì \"thí\" đổi lại thành \"this\""), _T("Mixed mode: typing \"this the\" turns \"thí\" back into \"this\"") },
	{ K_SUBTOGGLE, OPT_SPELLING, _T("Gõ thông minh"), _T("Smart typing"), _T("Chỉ bỏ dấu khi đúng chính tả, gõ sai thì trả lại phím"), _T("Marks only real words, puts the keys back otherwise") },
	{ K_SUBTOGGLE, OPT_MODERN, _T("Dấu kiểu mới: hoà, thuý"), _T("Modern marks: hoà, thuý") },
	{ K_SUBTOGGLE, OPT_FREEMARK, _T("Đặt dấu tự do"), _T("Free tone placement") },
	{ K_SUBTOGGLE, OPT_ESCAPE, _T("Esc trả lại phím vừa gõ: việt → vieejt"), _T("Esc puts back the keys typed: việt → vieejt") },
	{ K_SUBTOGGLE, OPT_PASSWORD_BYPASS, _T("Tự động gõ thô trong ô mật khẩu"), _T("Auto-raw in password fields"), _T("Không đánh dấu hay bung gõ tắt trong ô mật khẩu"), _T("No Vietnamese marks or shortcut expansions in password fields") },
	{ K_SUBTOGGLE, OPT_CLIPBOARD, _T("Gửi chữ qua Clipboard"), _T("Send text through the clipboard") },
	{ K_SUBTOGGLE, OPT_INPUT_HOTKEY, _T("Đổi kiểu gõ bằng phím tắt"), _T("Switch input method with keys"), _T("Telex → VNI → Simple Telex"), _T("Telex → VNI → Simple Telex") },
	{ K_GROUP, 2, _T("Giao diện"), _T("Appearance") },
	{ K_SUBLABEL, 0, NULL, NULL },
	{ K_SUBTOGGLE, OPT_FLYOUT, _T("Hiện thông báo khi chuyển Việt/Anh"), _T("Show a notice when switching") },
	{ K_SUBTOGGLE, OPT_BEEP, _T("Kêu bíp khi chuyển Việt/Anh"), _T("Beep when switching") },
	{ K_GROUP, 3, _T("Bảng mã"), _T("Character encoding") },
	{ K_SUBCOMBO, OPT_CODE_TABLE, _T("Bảng mã khi gõ"), _T("Typing encoding"), _T("Bảng mã cũ chỉ dùng cho font cũ"), _T("Legacy ones are for old fonts") },
	{ K_SUBTOGGLE, OPT_REMEMBER_CODE, _T("Nhớ bảng mã theo từng ứng dụng"), _T("Remember the encoding per app") },
	{ K_GROUP, 4, _T("Chính tả"), _T("Spelling") },
	{ K_SUBTOGGLE, OPT_ZWJF, _T("Cho phép z, w, j, f làm phụ âm đầu"), _T("Allow z, w, j, f as first consonants") },
	{ K_SUBBUTTON, ACT_SPELLING_GUIDE, _T("Windows gạch đỏ chữ Việt?"), _T("Red underlines under Vietnamese?") },
	{ K_GROUP, 5, _T("Gõ nhanh và gõ tắt"), _T("Quick typing and shortcuts") },
	{ K_SUBTOGGLE, OPT_QUICK_TELEX, _T("Gõ nhanh: cc → ch, gg → gi, nn → ng…"), _T("Quick typing: cc → ch, gg → gi, nn → ng…") },
	{ K_SUBTOGGLE, OPT_QUICK_START, _T("Phụ âm đầu: f → ph, j → gi, w → qu"), _T("First consonants: f → ph, j → gi, w → qu") },
	{ K_SUBTOGGLE, OPT_QUICK_END, _T("Phụ âm cuối: g → ng, h → nh, k → ch"), _T("Last consonants: g → ng, h → nh, k → ch") },
	{ K_SUBTOGGLE, OPT_CAPS_FIRST, _T("Viết hoa chữ cái đầu câu"), _T("Capitalize the first letter of sentences") },
	{ K_SUBTOGGLE, OPT_MACRO, _T("Gõ tắt: ko → không"), _T("Shortcuts: ko → không") },
	{ K_SUBTOGGLE, OPT_MACRO_ENGLISH, _T("Gõ tắt cả khi đang gõ tiếng Anh"), _T("Also use shortcuts in English mode") },
	{ K_SUBTOGGLE, OPT_MACRO_AUTO_CAPS, _T("Tự viết hoa theo từ gõ tắt"), _T("Match the capitalization of shortcuts") },
	{ K_SUBBUTTON, ACT_MACRO_TABLE, _T("Bảng gõ tắt"), _T("Shortcut list") },
	{ K_GROUP, 6, _T("Ứng dụng"), _T("Apps") },
	{ K_SUBTOGGLE, OPT_SMART_SWITCH, _T("Nhớ chế độ Việt/Anh theo từng ứng dụng"), _T("Remember Vietnamese/English per app") },
	{ K_SUBBUTTON, ACT_GAME_APPS, _T("Chế độ game"), _T("Game mode"), _T("Trong game Enter gõ tiếng Việt; phím giả lập bị bỏ thì chat bằng tiếng Anh"), _T("Enter types Vietnamese in game; chat in English if simulated keys are dropped") },
	{ K_GROUP, 7, _T("Hệ thống"), _T("System") },
	{ K_SUBTOGGLE, OPT_RUN_WITH_WINDOWS, _T("Chạy cùng Windows"), _T("Start with Windows") },
	{ K_SUBTOGGLE, OPT_WARN_CONFLICT, _T("Cảnh báo khi bộ gõ khác đang chạy"), _T("Warn about other Vietnamese keyboards") },
	{ K_SUBTOGGLE, OPT_RUN_AS_ADMIN, _T("Chạy với quyền Admin"), _T("Run as administrator"), _T("Để gõ được trong ứng dụng chạy quyền Admin"), _T("To type in apps that run as administrator") },
	{ K_SUBTOGGLE, OPT_DESKTOP_SHORTCUT, _T("Lối tắt trên màn hình nền"), _T("Desktop shortcut") },
	{ K_SUBTOGGLE, OPT_CHECK_UPDATE, _T("Tự kiểm tra bản mới"), _T("Check for updates automatically") },
	{ K_SUBLABEL, 1, _T("Đặt lại và gỡ"), _T("Reset and remove") },
	{ K_SUBBUTTON, ACT_DEFAULT_CONFIG, _T("Đưa mọi cài đặt về mặc định"), _T("Reset all settings") },
	{ K_SUBBUTTON, ACT_UNINSTALL, _T("Gỡ EasyKey Legacy khỏi Windows"), _T("Remove EasyKey Legacy from Windows"), _T("Xoá cài đặt, bảng gõ tắt và lối tắt"), _T("Deletes settings, shortcut list and desktop shortcut") },
};

//code tables in the order they are offered, CP 1258 only for people who already use it
static const struct { int code; LPCTSTR vi, en; } codeTables[] = {
	{ 0, _T("Unicode"), _T("Unicode") },
	{ 3, _T("Unicode tổ hợp"), _T("Unicode combining") },
	{ 1, _T("TCVN3 (ABC)"), _T("TCVN3 (ABC)") },
	{ 2, _T("VNI Windows"), _T("VNI Windows") },
	{ 4, _T("CP 1258"), _T("CP 1258") },
};
#define CP1258_CODE 4

typedef BOOL(WINAPI *AdjustWindowRectExForDpiFunc)(LPRECT, DWORD, BOOL, DWORD, UINT);

static LPCTSTR T(LPCTSTR vi, LPCTSTR en) {
	return EasyKeyHelper::isEnglishUi() && en ? en : vi;
}

/*-------------------------------- helpers --------------------------------*/

static wstring hexString(const COLORREF& c) {
	TCHAR text[8];
	wsprintf(text, _T("%02X%02X%02X"), GetRValue(c), GetGValue(c), GetBValue(c));
	return text;
}

static COLORREF customDark() {
	return vAccentAutoDark ? ThemeHelper::deriveDarkAccent((COLORREF)vAccentLight) : (COLORREF)vAccentDark;
}

//white text on the light shade and black text on the dark one must stay readable
static wstring contrastNote(bool& good) {
	double light = ThemeHelper::getContrast((COLORREF)vAccentLight, RGB(255, 255, 255));
	double dark = ThemeHelper::getContrast(customDark(), RGB(0, 0, 0));
	good = light >= 4.5 && dark >= 4.5;
	TCHAR text[160];
	swprintf_s(text, good ? T(_T("Tương phản: sáng %.1f:1, tối %.1f:1, dễ đọc"), _T("Contrast: light %.1f:1, dark %.1f:1, easy to read"))
		: T(_T("Tương phản: sáng %.1f:1, tối %.1f:1, khó đọc"), _T("Contrast: light %.1f:1, dark %.1f:1, hard to read")),
		light, dark);
	return text;
}

static LPCTSTR codeTableName(const int& code) {
	for (auto& table : codeTables) {
		if (table.code == code)
			return T(table.vi, table.en);
	}
	return codeTables[0].vi;
}

/*-------------------------------- window --------------------------------*/

SettingsWindow::SettingsWindow(const HINSTANCE& hInstance) {
	this->hInstance = hInstance;
	SetRectEmpty(&heroArea);
	SetRectEmpty(&expandArea);
	SetRectEmpty(&inputArea);
	SetRectEmpty(&footerArea);
	ThemeHelper::startGdiplus();
}

SettingsWindow::~SettingsWindow() {
	destroy();
	freeFonts();
}

void SettingsWindow::show() {
	static ATOM windowClass = 0;
	if (!windowClass) {
		WNDCLASSEX wc = { sizeof(wc) };
		wc.lpfnWndProc = windowProc;
		wc.hInstance = hInstance;
		wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
		wc.hIconSm = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON,
			GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = SETTINGS_CLASS;
		windowClass = RegisterClassEx(&wc);
	}

	//open on the monitor with the mouse, usually the one whose tray was clicked
	POINT cursor;
	GetCursorPos(&cursor);
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY), &mi);
	CreateWindowEx(0, SETTINGS_CLASS, _T("EasyKey Legacy"), WINDOW_STYLE,
		mi.rcWork.left, mi.rcWork.top, 200, 200, NULL, NULL, hInstance, this);
	if (!hWnd)
		return;

	dpi = ThemeHelper::getDpi(hWnd);
	readTextScale();
	applyTheme();
	createFonts();
	fitWindow(true);
	ShowWindow(hWnd, SW_SHOWNORMAL);
	SetForegroundWindow(hWnd);
}

void SettingsWindow::bringOnTop() {
	if (!hWnd)
		return;
	if (IsIconic(hWnd))
		ShowWindow(hWnd, SW_RESTORE);
	SetForegroundWindow(hWnd);
}

void SettingsWindow::fillData() {
	if (!hWnd)
		return;
	applyTheme();
	int before = contentHeight;
	layout();
	if (contentHeight != before)
		fitWindow(false); //Solid and Glass lay Kiểu gõ and the footer out at different heights
	InvalidateRect(hWnd, NULL, FALSE);
}

HWND SettingsWindow::getHwnd() {
	return hWnd;
}

void SettingsWindow::destroy() {
	if (capturing) {
		capturing = false;
		vSwitchKeyStatus = savedSwitchKey;
		vInputTypeHotKey = savedInputKey;
	}
	dropAccessible(accessible);
	if (hWnd) {
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		DestroyWindow(hWnd);
		hWnd = NULL;
	}
}

int SettingsWindow::s(const int& value) const {
	return MulDiv(value, dpi * textScale, USER_DEFAULT_SCREEN_DPI * 100);
}

//Settings › Accessibility › Text size; true when it changed since the last read
bool SettingsWindow::readTextScale() {
	DWORD value = 100, size = sizeof(value);
	if (RegGetValue(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Accessibility"), _T("TextScaleFactor"),
		RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS)
		value = 100;
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &mi);
	int scale = uiTextScaleFit((int)value, (int)dpi, WINDOW_WIDTH + 16, mi.rcWork.right - mi.rcWork.left);
	if (scale == textScale)
		return false;
	textScale = scale;
	return true;
}

void SettingsWindow::onTextScaleChanged() {
	endHexEdit();
	createFonts();
	fitWindow(false);
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::applyTheme() {
	//Windows 11 Fluent colors over Mica, see the 2026 design mockup
	darkTheme = ThemeHelper::isAppDarkMode();
	COLORREF solid = windowBackground(darkTheme);
	translucent = ThemeHelper::applyBackdrop(hWnd, solid);
	fillPalette(pal, darkTheme, translucent, solid);
}

void SettingsWindow::createFonts() {
	freeFonts();
	fontBody = createFluentFont(false, (float)s(14));
	fontCaption = createFluentFont(false, (float)s(12));
	fontSmall = createFluentFont(false, (float)s(12));
	fontStrong = createFluentFont(true, (float)s(14));
	fontTitle = createFluentFont(true, (float)s(14));
	fontBadge = createFluentFont(false, (float)s(14), true);
	fontBadgeEV = createFluentFontFit(false, (float)s(12), (float)s(10), L"EV", s(17), true);
}

void SettingsWindow::freeFonts() {
	FluentFont** fonts[] = { &fontBody, &fontCaption, &fontSmall, &fontStrong, &fontTitle, &fontBadge, &fontBadgeEV };
	for (FluentFont** font : fonts)
		freeFluentFont(*font);
}

int SettingsWindow::textWidth(FluentFont* font, LPCTSTR text) const {
	return fluentTextWidth(font, text ? text : L"");
}

/*-------------------------------- layout --------------------------------*/

void SettingsWindow::layout() {
	int width = s(WINDOW_WIDTH);
	int left = s(SIDE), right = width - s(SIDE);
	int y = s(4);
	items.clear();
	SetRectEmpty(&expandArea);
	SetRectEmpty(&inputArea);
	SetRectEmpty(&footerArea);

	auto push = [&](const int& kind, const int& id, LPCTSTR label, LPCTSTR hint, const RECT& rc) {
		Item item = {};
		item.kind = kind;
		item.id = id;
		item.label = label;
		item.hint = hint;
		item.rc = rc;
		item.textRight = rc.right - s(16);
		items.push_back(item);
		return (int)items.size() - 1;
	};
	auto add = [&](const int& kind, const int& id, LPCTSTR label, LPCTSTR hint, const int& height) {
		int i = push(kind, id, label, hint, makeRect(left, y, right - left, height));
		y += height;
		return i;
	};
	auto placeSwitch = [&](Item& item) {
		item.ctl = makeRect(item.rc.right - s(16) - s(44), centerY(item.rc) - s(13), s(44), s(26));
		item.textRight = item.ctl.left - s(16);
	};
	auto placeField = [&](Item& item, const int& fieldWidth) {
		item.ctl = makeRect(item.rc.right - s(16) - fieldWidth, centerY(item.rc) - s(16), fieldWidth, s(32));
		item.textRight = item.ctl.left - s(12);
	};

	//Vietnamese, mixed or English (TYPING_MODE 1, 2, 0), three big buttons and the hotkey below them
	int pad = s(4), gap = s(4), btnH = s(44), hotH = s(28);
	int inner = right - left - pad * 2;
	heroArea = makeRect(left, y, right - left, pad + btnH + gap + hotH + pad);
	if (vTwoModesOnly) {
		int half = (inner - gap) / 2;
		push(K_LANG, 1, T(_T("Tiếng Việt"), _T("Vietnamese")), NULL, makeRect(left + pad, y + pad, half, btnH));
		push(K_LANG, 0, T(_T("Tiếng Anh"), _T("English")), NULL, makeRect(left + pad + half + gap, y + pad, inner - half - gap, btnH));
	} else {
		int third = (inner - gap * 2) / 3;
		push(K_LANG, 1, T(_T("Tiếng Việt"), _T("Vietnamese")), NULL, makeRect(left + pad, y + pad, third, btnH));
		push(K_LANG, 2, T(_T("Anh-Việt"), _T("Mixed")), NULL, makeRect(left + pad + third + gap, y + pad, third, btnH));
		push(K_LANG, 0, T(_T("Tiếng Anh"), _T("English")), NULL, makeRect(left + pad + (third + gap) * 2, y + pad, inner - (third + gap) * 2, btnH));
	}
	int i = push(K_HOTKEY, 0, T(_T("Phím chuyển"), _T("Shortcut")), NULL, makeRect(left + pad, y + pad + btnH + gap, inner, hotH));
	items[i].linkAction = ACT_CAPTURE;
	LPCTSTR linkText = capturing && captureTarget == 0 ? T(_T("Huỷ"), _T("Cancel")) : T(_T("Đổi"), _T("Edit"));
	int linkWidth = textWidth(fontSmall, linkText) + s(12);
	items[i].link = makeRect(items[i].rc.right - linkWidth, centerY(items[i].rc) - s(12), linkWidth, s(24));
	y = heroArea.bottom + s(10);

	//input type as a flat tab bar. With Glass the heading and the bar sit on a card like the blocks
	//around them, so their text never rests on the bare wallpaper
	bool glass = pal.glass;
	int sectionLeft = glass ? left + s(8) : left, sectionRight = glass ? right - s(8) : right;
	int inputTop = y;
	if (glass)
		y += s(10);
	//with Glass the heading lines up with the Nâng cao label below it
	int headingLeft = glass ? left + s(12) : left;
	push(K_SECTION, 0, T(_T("Kiểu gõ"), _T("Input method")), NULL, makeRect(headingLeft, y, sectionRight - headingLeft, s(16)));
	y += s(16) + s(4);
	vector<LPCTSTR>& inputTypes = EasyKeyManager::getInputType();
	int segment = push(K_SEGMENT, 0, NULL, NULL, makeRect(sectionLeft, y, sectionRight - sectionLeft, s(32)));
	y += s(32);
	int count = (int)inputTypes.size();
	int segmentWidth = (sectionRight - sectionLeft - s(4) - s(2) * (count - 1)) / max(1, count);
	for (int t = 0; t < count; t++) {
		int x = sectionLeft + s(2) + t * (segmentWidth + s(2));
		int w = t == count - 1 ? sectionRight - s(2) - x : segmentWidth;
		push(K_SEGBUTTON, t, inputTypes[t], NULL, makeRect(x, items[segment].rc.top + s(2), w, s(28)));
	}
	if (glass) {
		y += s(8);
		inputArea = makeRect(left, inputTop, right - left, y - inputTop);
	}
	y += s(10);

	//everything else is folded into one expander (compact single-line header)
	int expander = add(K_EXPANDER, ACT_EXPAND, T(_T("Nâng cao"), _T("Advanced")), NULL, s(38));
	items[expander].ctl = makeRect(items[expander].rc.right - s(16) - s(16), centerY(items[expander].rc) - s(8), s(16), s(16));
	items[expander].textRight = items[expander].ctl.left - s(12);
	if (expanded) {
		bool afterLabel = false;
		int buttonWidth = s(64);
		LPCTSTR buttonTexts[] = { T(_T("Mở"), _T("Open")),
			T(_T("Khôi phục"), _T("Reset")), T(_T("Xem cách sửa"), _T("How to fix")), T(_T("Gỡ"), _T("Remove")), T(_T("Chọn game"), _T("Games")) };
		for (LPCTSTR text : buttonTexts)
			buttonWidth = max(buttonWidth, textWidth(fontSmall, text) + s(28));
		int comboWidth = s(140);
		for (auto& table : codeTables)
			comboWidth = max(comboWidth, textWidth(fontSmall, T(table.vi, table.en)) + s(10 + 32));
		bool groupOpen = true;
		for (const RowInfo& row : advancedRows) {
			if (row.kind == K_GROUP) {
				//each group folds; its header is a row with a chevron
				groupOpen = (openGroups & (1 << row.id)) != 0;
				i = add(row.kind, row.id, T(row.vi, row.en), NULL, s(38));
				items[i].ctl = makeRect(items[i].rc.right - s(16) - s(16), centerY(items[i].rc) - s(8), s(16), s(16));
				items[i].textRight = items[i].ctl.left - s(12);
				afterLabel = groupOpen;
				continue;
			}
			if (!groupOpen)
				continue;
			if (row.kind == K_SUBLABEL && row.id == 1) {
				//caption above the reset and remove buttons, no line between it and them
				add(K_SUBLABEL, 1, T(row.vi, row.en), NULL, s(34));
				afterLabel = true;
				continue;
			}
			if (row.kind == K_SUBLABEL) {
				//display language, color mode and window style: a few choices each in a small segmented control
				auto addChoices = [&](const int& id, const int& kind, LPCTSTR label, LPCTSTR* names, const int& count, LPCTSTR hint) {
					i = add(K_SUBSEG, id, label, hint, s(hint ? 58 : 38));
					items[i].afterLabel = afterLabel;
					afterLabel = false;
					int widths[3], total = s(4);
					for (int n = 0; n < count; n++) {
						widths[n] = textWidth(fontCaption, names[n]) + s(kind == K_UILANG ? 10 : 12);
						total += widths[n] + s(2);
					}
					items[i].ctl = makeRect(items[i].rc.right - s(16) - total, centerY(items[i].rc) - s(16), total, s(32));
					items[i].textRight = items[i].ctl.left - s(10);
					int x = items[i].ctl.left + s(2);
					for (int n = 0; n < count; n++) {
						push(kind, n, names[n], NULL, makeRect(x, items[i].ctl.top + s(2), widths[n], s(28)));
						x += widths[n] + s(2);
					}
				};
				LPCTSTR languages[] = { T(_T("Tự động"), _T("Auto")), _T("Tiếng Việt"), _T("English") };
				addChoices(0, K_UILANG, T(_T("Ngôn ngữ giao diện"), _T("Display language")), languages, 3, NULL);
				LPCTSTR modes[] = { T(_T("Tự động"), _T("Auto")), T(_T("Sáng"), _T("Light")), T(_T("Tối"), _T("Dark")) };
				addChoices(1, K_THEME, T(_T("Chế độ màu"), _T("Color mode")), modes, 3, NULL);
				//Solid or Glass; Glass needs the Acrylic backdrop, which the window only gets when Mica works too
				LPCTSTR styles[] = { ThemeHelper::getSurfaceName(ThemeHelper::SURFACE_SOLID), ThemeHelper::getSurfaceName(ThemeHelper::SURFACE_GLASS) };
				addChoices(2, K_SURFACE, T(_T("Kiểu giao diện"), _T("Window style")), styles, 2,
					translucent ? T(_T("Glass cho thấy hình nền phía sau"), _T("Glass lets the desktop show through"))
						: T(_T("Glass cần hiệu ứng trong suốt của Windows 11"), _T("Glass needs Windows 11 transparency effects")));

				//accent: label row, then the swatches, five to a row
				add(K_SUBLABEL, 0, T(_T("Màu nhấn"), _T("Accent color")), T(_T("Tự đổi sắc độ theo chế độ sáng, tối"), _T("Shade follows light or dark mode")), s(36));
				int cell = (right - left - s(20)) / 5;
				for (int n = 0; n <= CUSTOM_ACCENT; n++) {
					LPCTSTR name = n == CUSTOM_ACCENT ? T(_T("Tuỳ chỉnh"), _T("Custom")) : ThemeHelper::getPresetName(n);
					push(K_SWATCH, n, name, NULL, makeRect(left + s(10) + (n % 5) * cell, y + (n / 5) * s(54), cell, s(52)));
				}
				y += s(54) * 2 + s(4);

				if (vAccentColor == CUSTOM_ACCENT) {
					//two hex fields, each with its label above
					int fieldWidth = (right - left - s(32) - s(10)) / 2;
					push(K_HEXFIELD, 0, T(_T("Chế độ sáng"), _T("Light mode")), NULL, makeRect(left + s(16), y, fieldWidth, s(52)));
					push(K_HEXFIELD, 1, T(_T("Chế độ tối"), _T("Dark mode")), NULL, makeRect(left + s(16) + fieldWidth + s(10), y, fieldWidth, s(52)));
					for (int n = 0; n < 2; n++) {
						Item& field = items[items.size() - 2 + n];
						field.ctl = makeRect(field.rc.left, field.rc.top + s(20), field.rc.right - field.rc.left, s(32));
					}
					y += s(56);
					i = add(K_SUBTOGGLE, OPT_AUTO_DARK, T(_T("Tự tạo màu cho chế độ tối"), _T("Make the dark mode shade for me")), NULL, s(40));
					items[i].afterLabel = true;
					placeSwitch(items[i]);
					add(K_NOTE, 0, NULL, NULL, s(26));
				}
				afterLabel = false;
				continue;
			}
			i = add(row.kind, row.id, T(row.vi, row.en), T(row.hintVi, row.hintEn), s(row.hintVi ? 58 : 36));
			items[i].afterLabel = afterLabel;
			afterLabel = false;
			if (row.kind == K_SUBTOGGLE)
				placeSwitch(items[i]);
			else
				placeField(items[i], row.kind == K_SUBCOMBO ? comboWidth : buttonWidth);
			if (row.id == OPT_INPUT_HOTKEY && vSwitchInputType) {
				//the keys, with a link to change them, under the switch
				i = add(K_HOTKEY, 1, T(_T("Phím tắt"), _T("Keys")), NULL, s(36));
				items[i].linkAction = ACT_CAPTURE_INPUT;
				LPCTSTR text = capturing && captureTarget == 1 ? T(_T("Huỷ"), _T("Cancel")) : T(_T("Đổi"), _T("Edit"));
				int rowLinkWidth = textWidth(fontSmall, text) + s(12);
				items[i].link = makeRect(items[i].rc.right - s(8) - rowLinkWidth, centerY(items[i].rc) - s(12), rowLinkWidth, s(24));
			}
		}
		y += s(4);
		expandArea = makeRect(left, items[expander].rc.top, right - left, y - items[expander].rc.top);
	}
	y += s(8);

	//footer: About and the converter, which otherwise only opens from the tray menu.
	//With Glass it sits on a low card, so the links and the version read on any wallpaper
	int footerTop = y;
	if (glass)
		y += s(4);
	int footerLeft = glass ? left + s(12) : left + s(2), footerRight = glass ? right - s(12) : right - s(2);
	LPCTSTR about = T(_T("Giới thiệu"), _T("About"));
	int aboutWidth = textWidth(fontSmall, about);
	push(K_LINK, ACT_ABOUT, about, NULL, makeRect(footerLeft, y, aboutWidth, s(24)));
	LPCTSTR convert = T(_T("Chuyển mã"), _T("Convert text"));
	push(K_LINK, ACT_CONVERT, convert, NULL, makeRect(footerLeft + aboutWidth + s(18), y, textWidth(fontSmall, convert), s(24)));
	if (!Updater::availableVersion().empty()) {
		//a background check found a newer version: offer it where the version number sits
		static wstring update;
		update = T(_T("↑ Cập nhật lên "), _T("↑ Update to ")) + utf8ToWideString(Updater::availableVersion());
		int w = textWidth(fontSmall, update.c_str());
		push(K_LINK, ACT_UPDATE, update.c_str(), NULL, makeRect(footerRight - w, y, w, s(24)));
	} else {
		//the version is drawn right-aligned, s(2) in from the right of its row
		push(K_VERSION, 0, NULL, NULL, makeRect(left, y, footerRight + s(2) - left, s(24)));
	}
	y += s(24);
	if (glass) {
		y += s(4);
		footerArea = makeRect(left, footerTop, right - left, y - footerTop);
	}
	y += s(8);
	contentHeight = y;

	if (focusItem >= (int)items.size() || (focusItem >= 0 && !isInteractive(focusItem, focusPart)))
		focusItem = -1;
	if (hotItem >= (int)items.size())
		hotItem = -1;
	if (pressedItem >= (int)items.size())
		pressedItem = -1;
	scrollTo(scrollY);

	//rows came or went (a group opened, a switch showed its keys): screen readers read the list again
	size_t signature = items.size();
	for (const Item& item : items)
		signature = signature * 31 + (size_t)(item.kind * 1000 + item.id);
	if (signature != accLayout && hWnd) {
		accLayout = signature;
		NotifyWinEvent(EVENT_OBJECT_REORDER, hWnd, OBJID_CLIENT, CHILDID_SELF);
	}
}

static void adjustWindowRect(RECT& rc, const UINT& dpi) {
	static AdjustWindowRectExForDpiFunc adjustForDpi =
		(AdjustWindowRectExForDpiFunc)GetProcAddress(GetModuleHandle(_T("user32.dll")), "AdjustWindowRectExForDpi");
	if (adjustForDpi)
		adjustForDpi(&rc, WINDOW_STYLE, FALSE, 0, dpi);
	else
		AdjustWindowRectEx(&rc, WINDOW_STYLE, FALSE, 0);
}

void SettingsWindow::fitWindow(const bool& center) {
	layout();
	RECT frame = { 0, 0, s(WINDOW_WIDTH), contentHeight };
	adjustWindowRect(frame, dpi);
	int width = frame.right - frame.left, height = frame.bottom - frame.top;

	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &mi);
	int workWidth = mi.rcWork.right - mi.rcWork.left, workHeight = mi.rcWork.bottom - mi.rcWork.top;
	height = min(height, min(workHeight - s(48), s(MAX_FIT_HEIGHT)));

	RECT current;
	GetWindowRect(hWnd, &current);
	int x = current.left, y = current.top;
	if (center) {
		x = mi.rcWork.left + (workWidth - width) / 2;
		y = mi.rcWork.top + (workHeight - height) / 2;
	} else {
		if (y + height > mi.rcWork.bottom)
			y = max(mi.rcWork.top, mi.rcWork.bottom - height);
		if (x + width > mi.rcWork.right) //wider after a Text size change
			x = max(mi.rcWork.left, mi.rcWork.right - width);
	}
	SetWindowPos(hWnd, NULL, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
	layout();
}

int SettingsWindow::viewHeight() const {
	RECT client;
	GetClientRect(hWnd, &client);
	return client.bottom;
}

int SettingsWindow::maxScroll() const {
	return max(0, contentHeight - viewHeight());
}

void SettingsWindow::scrollTo(int y) {
	y = max(0, min(y, maxScroll()));
	if (y == scrollY)
		return;
	scrollY = y;
	if (!draggingThumb && pressedItem < 0) {
		//the content moved under the mouse
		POINT pt;
		GetCursorPos(&pt);
		ScreenToClient(hWnd, &pt);
		int item = -1, part = 0;
		hitTest(pt, item, part);
		hotItem = item;
		hotPart = part;
	}
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::ensureVisible(const int& item) {
	if (item < 0 || item >= (int)items.size())
		return;
	const RECT& rc = items[item].rc;
	if (rc.top - s(8) < scrollY)
		scrollTo(rc.top - s(8));
	else if (rc.bottom + s(8) > scrollY + viewHeight())
		scrollTo(rc.bottom + s(8) - viewHeight());
}

void SettingsWindow::revealGroup(const int& group) {
	int header = -1;
	for (int i = 0; i < (int)items.size(); i++) {
		if (items[i].kind == K_GROUP && items[i].id == group) {
			header = i;
			break;
		}
	}
	if (header < 0)
		return;
	int bottom = expandArea.bottom;
	for (int i = header + 1; i < (int)items.size(); i++) {
		if (items[i].kind == K_GROUP) {
			bottom = items[i].rc.top;
			break;
		}
	}
	//scroll down until the group's last row shows, keeping its header in view
	int top = items[header].rc.top - s(8);
	if (bottom + s(8) > scrollY + viewHeight())
		scrollTo(min(top, bottom + s(8) - viewHeight()));
	else if (top < scrollY)
		scrollTo(top);
}

bool SettingsWindow::getThumb(RECT& track, RECT& thumb) const {
	int view = viewHeight();
	if (contentHeight <= view || view <= 0)
		return false;
	RECT client;
	GetClientRect(hWnd, &client);
	track = makeRect(client.right - s(12), s(4), s(10), view - s(8));
	int trackHeight = track.bottom - track.top;
	int thumbHeight = max(s(32), trackHeight * view / contentHeight);
	int thumbTop = track.top + (trackHeight - thumbHeight) * scrollY / max(1, maxScroll());
	int thumbWidth = (hotScrollBar || draggingThumb) ? s(6) : s(3);
	thumb = makeRect(track.right - s(2) - thumbWidth, thumbTop, thumbWidth, thumbHeight);
	return true;
}

/*-------------------------------- painting --------------------------------*/

//GDI+ clip of the moment, so the text stays inside a scrolled list like the shapes do
static RECT clipOf(Gdiplus::Graphics& g) {
	Gdiplus::RectF bounds;
	g.GetClipBounds(&bounds);
	RECT clip = { (LONG)floor(max(bounds.X, -100000.0f)), (LONG)floor(max(bounds.Y, -100000.0f)),
		(LONG)ceil(min(bounds.GetRight(), 100000.0f)), (LONG)ceil(min(bounds.GetBottom(), 100000.0f)) };
	return clip;
}

RECT SettingsWindow::toView(const RECT& rc) const {
	RECT r = rc;
	OffsetRect(&r, 0, -scrollY);
	return r;
}

void SettingsWindow::drawText(Gdiplus::Graphics& g, LPCTSTR text, const RECT& rc, FluentFont* font, const DWORD& color,
							  const int& hAlign, const int& vAlign, const bool& wrap) {
	if (!text || !*text || rc.right <= rc.left)
		return;
	textBatch.add(text, rc, font, color, hAlign, vAlign, wrap, clipOf(g));
}

//16 x 16 outline icons for the groups of Nâng cao, drawn at x, y with unit pixels per point
static void drawGroupIcon(Gdiplus::Graphics& g, const int& group, const float& x, const float& y, const float& unit, const DWORD& color) {
	Gdiplus::Pen pen((Gdiplus::ARGB)color, unit * 1.25f);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	Gdiplus::SolidBrush brush((Gdiplus::ARGB)color);
	auto P = [&](const float& px, const float& py) { return Gdiplus::PointF(x + px * unit, y + py * unit); };
	auto line = [&](const float& x1, const float& y1, const float& x2, const float& y2) { g.DrawLine(&pen, P(x1, y1), P(x2, y2)); };
	auto roundBox = [&](const float& left, const float& top, const float& w, const float& h, const float& r) {
		Gdiplus::GraphicsPath path;
		float d = r * 2 * unit, l = x + left * unit, t = y + top * unit, wi = w * unit, he = h * unit;
		path.AddArc(l, t, d, d, 180, 90);
		path.AddArc(l + wi - d, t, d, d, 270, 90);
		path.AddArc(l + wi - d, t + he - d, d, d, 0, 90);
		path.AddArc(l, t + he - d, d, d, 90, 90);
		path.CloseFigure();
		g.DrawPath(&pen, &path);
	};
	switch (group) {
	case SETTINGS_GROUP_TYPING: //a keyboard
		roundBox(1.5f, 3.5f, 13, 9, 2);
		for (int k = 0; k < 4; k++)
			g.FillEllipse(&brush, x + (4.3f + k * 2.5f) * unit - unit * 0.6f, y + 6.4f * unit - unit * 0.6f, unit * 1.2f, unit * 1.2f);
		line(5.5f, 9.6f, 10.5f, 9.6f);
		break;
	case SETTINGS_GROUP_APPEARANCE: { //light and dark: a circle, half filled
		float r = 6.25f * unit;
		g.DrawEllipse(&pen, x + 8 * unit - r, y + 8 * unit - r, r * 2, r * 2);
		g.FillPie(&brush, x + 8 * unit - r, y + 8 * unit - r, r * 2, r * 2, -90.0f, 180.0f);
		break;
	}
	case SETTINGS_GROUP_ENCODING: { //code brackets
		Gdiplus::PointF left[3] = { P(5, 4.5f), P(1.75f, 8), P(5, 11.5f) };
		Gdiplus::PointF right[3] = { P(11, 4.5f), P(14.25f, 8), P(11, 11.5f) };
		g.DrawLines(&pen, left, 3);
		g.DrawLines(&pen, right, 3);
		line(9.25f, 3.5f, 6.75f, 12.5f);
		break;
	}
	case SETTINGS_GROUP_SPELLING: { //lines of text with a check mark
		line(2, 4, 14, 4);
		line(2, 8, 9, 8);
		line(2, 12, 5, 12);
		Gdiplus::PointF check[3] = { P(8, 11.5f), P(10.25f, 13.75f), P(14.25f, 9) };
		g.DrawLines(&pen, check, 3);
		break;
	}
	case SETTINGS_GROUP_QUICK_TYPING: { //a lightning bolt
		Gdiplus::PointF bolt[6] = { P(9.5f, 1.5f), P(3.5f, 9), P(7.75f, 9), P(6.5f, 14.5f), P(12.5f, 7), P(8.25f, 7) };
		g.DrawPolygon(&pen, bolt, 6);
		break;
	}
	case SETTINGS_GROUP_APPS: //four tiles
		roundBox(2, 2, 5, 5, 1.25f);
		roundBox(9, 2, 5, 5, 1.25f);
		roundBox(2, 9, 5, 5, 1.25f);
		roundBox(9, 9, 5, 5, 1.25f);
		break;
	case SETTINGS_GROUP_SYSTEM: { //a gear
		float ring = 4.5f * unit, hub = 1.75f * unit, c = 8 * unit;
		g.DrawEllipse(&pen, x + c - ring, y + c - ring, ring * 2, ring * 2);
		g.DrawEllipse(&pen, x + c - hub, y + c - hub, hub * 2, hub * 2);
		Gdiplus::Pen tooth((Gdiplus::ARGB)color, unit * 2.5f); //flat ends, so the teeth read as a gear and not a sun
		for (int t = 0; t < 8; t++) {
			float a = t * 3.14159265f / 4;
			g.DrawLine(&tooth, P(8 + cosf(a) * 4.4f, 8 + sinf(a) * 4.4f), P(8 + cosf(a) * 6.5f, 8 + sinf(a) * 6.5f));
		}
		break;
	}
	}
}

//the value a closed group shows beside its name
wstring SettingsWindow::groupSummary(const int& group) const {
	if (group == SETTINGS_GROUP_APPEARANCE) {
		LPCTSTR modes[] = { T(_T("Tự động"), _T("Auto")), T(_T("Sáng"), _T("Light")), T(_T("Tối"), _T("Dark")) };
		wstring text = modes[vThemeMode >= 0 && vThemeMode <= 2 ? vThemeMode : 0];
		if (vAccentColor == CUSTOM_ACCENT)
			text += T(_T(", màu tuỳ chỉnh"), _T(", custom accent"));
		else if (vAccentColor < 1 || vAccentColor > ThemeHelper::ACCENT_PRESETS)
			text += T(_T(", màu tự động"), _T(", auto accent"));
		else if (EasyKeyHelper::isEnglishUi())
			text += wstring(_T(", ")) + ThemeHelper::getPresetName(vAccentColor) + _T(" accent");
		else
			text += wstring(_T(", màu ")) + ThemeHelper::getPresetName(vAccentColor);
		if (vSurfaceStyle == ThemeHelper::SURFACE_GLASS)
			text += wstring(_T(", ")) + ThemeHelper::getSurfaceName(ThemeHelper::SURFACE_GLASS);
		return text;
	}
	if (group == SETTINGS_GROUP_ENCODING)
		return codeTableName(vCodeTable);
	//the other groups count their switches that are on
	int on = 0, count = 0;
	bool inGroup = false;
	for (const RowInfo& row : advancedRows) {
		if (row.kind == K_GROUP)
			inGroup = row.id == group;
		else if (inGroup && row.kind == K_SUBTOGGLE) {
			count++;
			if (getOption(row.id))
				on++;
		}
	}
	if (count == 0)
		return wstring();
	if (count == 1)
		return on ? T(_T("Bật"), _T("On")) : T(_T("Tắt"), _T("Off"));
	TCHAR text[40];
	swprintf_s(text, T(_T("Bật %d/%d"), _T("%d of %d on")), on, count);
	return text;
}

void SettingsWindow::paintSwitch(Gdiplus::Graphics& g, const RECT& rc, const bool& on, const bool& hot, const bool& enabled) {
	paintToggle(g, pal, rc, on, hot, enabled);
}

void SettingsWindow::paintItem(Gdiplus::Graphics& g, const Item& item, const int& index) {
	RECT rc = toView(item.rc);
	RECT ctl = toView(item.ctl);
	int cy = centerY(rc);
	bool hot = index == hotItem && hotPart == 0;
	bool pressed = hot && index == pressedItem && pressedPart == 0;
	bool enabled = item.kind != K_SUBTOGGLE || isOptionEnabled(item.id);
	DWORD textColor = enabled ? pal.text : pal.disabled;

	//label with an optional hint below it
	auto drawLabel = [&](FluentFont* font, const int& left, const DWORD& color, const DWORD& hintColor) {
		RECT label = { left, rc.top, item.textRight, rc.bottom };
		if (item.hint) {
			RECT top = label, bottom = label;
			top.bottom = cy + s(1);
			bottom.top = cy + s(1);
			drawText(g, item.label, top, font, color, 0, 2);
			drawText(g, item.hint, bottom, fontCaption, hintColor, 0, 0, true);
		} else {
			drawText(g, item.label, label, font, color, 0, 1);
		}
	};
	auto rowHover = [&]() {
		if (hot) {
			RECT hover = { rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom };
			fillRect(g, pressed ? pal.cardPressed : pal.cardHover, hover);
		}
	};
	//hairlines between rows start where the text starts, as on a Mac
	auto divider = [&](const int& inset = 14) {
		if (!item.afterLabel)
			drawLine(g, pal.divider, rc.left + s(inset), rc.right - s(16), rc.top);
	};
	//keycaps with a thicker bottom edge, like the keys they stand for
	auto drawKeys = [&](const wstring& hotKey, int x) {
		vector<wstring> keys = splitHotKey(hotKey);
		for (size_t k = 0; k < keys.size(); k++) {
			if (k > 0) {
				int plus = textWidth(fontCaption, _T("+"));
				drawText(g, _T("+"), makeRect(x, rc.top, plus, rc.bottom - rc.top), fontCaption, pal.sub, 0, 1);
				x += plus + s(5);
			}
			int w = textWidth(fontCaption, keys[k].c_str()) + s(14);
			RECT cap = makeRect(x, cy - s(10), w, s(20));
			RECT edge = cap;
			OffsetRect(&edge, 0, 1);
			fillRound(g, edge, (float)s(5), pal.stroke);
			fillRound(g, cap, (float)s(5), pal.field, pal.stroke);
			drawText(g, keys[k].c_str(), cap, fontCaption, pal.text, 1, 1);
			x = cap.right + s(5);
		}
		return x;
	};

	switch (item.kind) {
	case K_LANG: {
		bool on = TYPING_MODE == item.id;
		if (on)
			fillAccent(g, pal, rc, (float)s(8), pal.accent);
		else if (hot)
			fillRound(g, rc, (float)s(8), pressed ? pal.cardPressed : pal.cardHover);
		int groupW = s(26) + s(7) + textWidth(fontTitle, item.label);
		int x = rc.left + max(s(7), (rc.right - rc.left - groupW) / 2);
		RECT badge = makeRect(x, cy - s(13), s(26), s(26));
		if (on)
			fillRound(g, badge, (float)s(7), pal.onAccent == 0xFFFFFFFF ? fade(0xFFFFFFFF, 22) : 0x24000000);
		else
			fillRound(g, badge, (float)s(7), pal.field, pal.stroke);
		DWORD color = on ? pal.onAccent : pal.text;
		//the ink of the letters sits in the exact middle, EV too: the same room on both sides
		drawText(g, item.id == 2 ? _T("EV") : item.id ? _T("V") : _T("E"), badge, item.id == 2 ? fontBadgeEV : fontBadge, color, 1, 3);
		RECT title = { badge.right + s(7), rc.top, rc.right - s(4), rc.bottom };
		//only the chosen one is bold. The place comes from the bold width, so nothing shifts
		drawText(g, item.label, title, on ? fontTitle : fontBody, color, 0, 1);
		break;
	}
	case K_HOTKEY: {
		//0 the switch key under the language buttons, 1 the input method key in Nâng cao
		bool mine = capturing && captureTarget == item.id;
		if (item.id == 1)
			divider();
		int x = rc.left + s(item.id == 1 ? 14 : 8);
		int labelWidth = textWidth(fontCaption, item.label);
		drawText(g, item.label, makeRect(x, rc.top, labelWidth, rc.bottom - rc.top), fontCaption, pal.sub, 0, 1);
		x += labelWidth + s(8);
		RECT link = toView(item.link);
		if (mine) {
			if (captureModifiers) {
				x = drawKeys(EasyKeyHelper::getHotKeyString(captureModifiers | 0xFE), x);
				drawText(g, _T("+ …"), makeRect(x, rc.top, link.left - x, rc.bottom - rc.top), fontCaption, pal.sub, 0, 1);
			} else {
				drawText(g, T(_T("Nhấn tổ hợp phím mới…"), _T("Press the new keys…")), makeRect(x, rc.top, link.left - x, rc.bottom - rc.top), fontCaption, pal.text, 0, 1);
			}
		} else {
			wstring hotKey = EasyKeyHelper::getHotKeyString(item.id == 1 ? vInputTypeHotKey : vSwitchKeyStatus);
			if (hotKey.empty())
				drawText(g, T(_T("Chưa đặt phím"), _T("No key set")), makeRect(x, rc.top, link.left - x, rc.bottom - rc.top), fontCaption, pal.text, 0, 1);
			else
				drawKeys(hotKey, x);
		}
		bool linkHot = index == hotItem && hotPart == 1;
		if (linkHot)
			fillRound(g, link, (float)s(8), pal.cardHover);
		drawText(g, mine ? T(_T("Huỷ"), _T("Cancel")) : T(_T("Đổi"), _T("Edit")), link, fontSmall, linkHot ? pal.linkHover : pal.link, 1, 1);
		break;
	}
	case K_SECTION:
		drawText(g, item.label, makeRect(rc.left + s(2), rc.top, rc.right - rc.left, rc.bottom - rc.top), fontStrong, pal.text, 0, 2);
		break;
	case K_SEGMENT:
		//same track and raised pill as the choices in Giao diện, so every segmented control reads alike
		fillRound(g, rc, (float)s(10), pal.track, pal.stroke);
		break;
	case K_SEGBUTTON: {
		bool on = item.id == vInputType;
		if (on)
			fillRaised(g, pal, rc, (float)s(8));
		else if (hot)
			fillRound(g, rc, (float)s(8), pressed ? pal.cardPressed : pal.cardHover);
		//one font for both states so the labels do not shift when the choice changes
		drawText(g, item.label, rc, fontSmall, on || hot ? pal.text : pal.sub, 1, 1);
		break;
	}
	case K_GROUP: {
		//a regular label under the bold Nâng cao, with a small icon so the groups are quick to tell apart
		bool open = (openGroups & (1 << item.id)) != 0;
		divider(42);
		rowHover();
		drawGroupIcon(g, item.id, (float)(rc.left + s(16)), cy - s(16) / 2.0f, s(16) / 16.0f, pal.text);
		int labelLeft = rc.left + s(42);
		drawText(g, item.label, makeRect(labelLeft, rc.top, item.textRight - labelLeft, rc.bottom - rc.top),
			fontBody, pal.text, 0, 1);
		if (!open) {
			//what the closed group is set to, so it need not be opened just to check
			wstring summary = groupSummary(item.id);
			int left = labelLeft + textWidth(fontBody, item.label) + s(12);
			if (!summary.empty() && textWidth(fontCaption, summary.c_str()) <= item.textRight - left)
				drawText(g, summary.c_str(), makeRect(left, rc.top, item.textRight - left, rc.bottom - rc.top), fontCaption, pal.sub, 2, 1);
		}
		drawChevron(g, pal.sub, (ctl.left + ctl.right) / 2.0f, (float)centerY(ctl), (float)s(10), open);
		break;
	}
	case K_SUBTOGGLE:
		divider();
		if (enabled)
			rowHover();
		drawLabel(fontBody, rc.left + s(16), textColor, enabled ? pal.sub : pal.disabled);
		paintSwitch(g, ctl, getOption(item.id), hot, enabled);
		break;
	case K_SUBCOMBO: {
		divider();
		rowHover();
		drawLabel(fontBody, rc.left + s(16), pal.text, pal.sub);
		fillRound(g, ctl, (float)s(8), hot ? pal.fieldHover : pal.field, pal.stroke);
		RECT field = { ctl.left + s(10), ctl.top, ctl.right - s(30), ctl.bottom };
		drawText(g, codeTableName(vCodeTable), field, fontSmall, pal.text, 0, 1);
		drawChevron(g, pal.sub, (float)(ctl.right - s(16)), (float)centerY(ctl), (float)s(10), false);
		break;
	}
	case K_SUBBUTTON: {
		divider();
		bool active = isInteractive(index, 0);
		drawLabel(fontBody, rc.left + s(16), pal.text, pal.sub);
		fillRound(g, ctl, (float)s(8), (hot && active) ? (pressed ? pal.field : pal.fieldHover) : pal.field, pal.stroke);
		LPCTSTR text = T(_T("Khôi phục"), _T("Reset"));
		if (item.id == ACT_SPELLING_GUIDE)
			text = T(_T("Xem cách sửa"), _T("How to fix"));
		else if (item.id == ACT_UNINSTALL)
			text = T(_T("Gỡ"), _T("Remove"));
		else if (item.id == ACT_MACRO_TABLE)
			text = T(_T("Mở"), _T("Open"));
		else if (item.id == ACT_GAME_APPS)
			text = T(_T("Chọn game"), _T("Games"));
		//removing EasyKey is the one step that cannot be taken back, so its button text warns
		DWORD buttonColor = !active ? pal.disabled : item.id == ACT_UNINSTALL ? pal.warning : pal.text;
		drawText(g, text, ctl, fontSmall, buttonColor, 1, 1);
		break;
	}
	case K_SUBSEG:
		divider();
		drawLabel(fontBody, rc.left + s(16), pal.text, pal.sub);
		fillRound(g, ctl, (float)s(10), pal.track, pal.stroke);
		break;
	case K_UILANG:
	case K_THEME:
	case K_SURFACE: {
		bool on = item.id == (item.kind == K_UILANG ? vUiLanguage : item.kind == K_THEME ? vThemeMode : vSurfaceStyle);
		if (on)
			fillRaised(g, pal, rc, (float)s(8));
		else if (hot)
			fillRound(g, rc, (float)s(8), pal.cardHover);
		drawText(g, item.label, rc, fontCaption, on || hot ? pal.text : pal.sub, 1, 1);
		break;
	}
	case K_SUBLABEL: {
		drawLine(g, pal.divider, rc.left + s(16), rc.right - s(14), rc.top);
		RECT label = { rc.left + s(16), rc.top, rc.right - s(14), rc.bottom };
		if (item.id == 1) {
			//a quiet caption sitting low, close to the buttons it names
			label.top += s(10);
			drawText(g, item.label, label, fontCaption, pal.sub, 0, 1);
			break;
		}
		drawText(g, item.label, label, fontBody, pal.text, 0, 1);
		drawText(g, item.hint, label, fontCaption, pal.sub, 2, 1);
		break;
	}
	case K_SWATCH: {
		bool on = item.id == vAccentColor;
		//one color per swatch: the shade this theme uses; the other shade follows by itself
		COLORREF color;
		if (item.id == CUSTOM_ACCENT)
			color = darkTheme ? customDark() : (COLORREF)vAccentLight;
		else
			color = ThemeHelper::getPresetAccent(item.id, darkTheme);
		float size = (float)s(28), cx = (rc.left + rc.right) / 2.0f, top = (float)(rc.top + s(5));
		Gdiplus::SolidBrush brush((Gdiplus::ARGB)argb(255, color));
		g.FillEllipse(&brush, cx - size / 2, top, size, size);
		if (on || hot) {
			Gdiplus::Pen ring((Gdiplus::ARGB)(on ? pal.text : pal.sub), (float)s(2));
			float r = size / 2 + s(4);
			g.DrawEllipse(&ring, cx - r, top + size / 2 - r, r * 2, r * 2);
		}
		RECT name = { rc.left, rc.top + s(38), rc.right, rc.bottom };
		drawText(g, item.label, name, fontCaption, on ? pal.text : pal.sub, 1, 1);
		break;
	}
	case K_HEXFIELD: {
		bool editing = hexEditing == item.id;
		bool active = isInteractive(index, 0);
		drawText(g, item.label, makeRect(rc.left, rc.top, rc.right - rc.left, s(18)), fontCaption, pal.sub, 0, 1);
		//a text field like the ones in the other EasyKey windows, with the accent halo while typing
		paintTextField(g, pal, ctl, (float)s(8), editing, hot && active);
		COLORREF color = item.id == 0 ? (COLORREF)vAccentLight : customDark();
		RECT chip = makeRect(ctl.left + s(8), centerY(ctl) - s(7), s(14), s(14));
		fillRound(g, chip, (float)s(3), argb(255, color));
		wstring text = _T("#") + (editing ? hexBuffer : hexString(color));
		RECT value = { chip.right + s(8), ctl.top, ctl.right - s(8), ctl.bottom };
		drawText(g, text.c_str(), value, fontSmall, active || editing ? pal.text : pal.disabled, 0, 1);
		if (editing) {
			//caret after the text
			int caret = value.left + textWidth(fontSmall, text.c_str()) + s(1);
			RECT bar = { caret, centerY(ctl) - s(8), caret + max(1, s(1)), centerY(ctl) + s(8) };
			fillRect(g, pal.text, bar);
		}
		break;
	}
	case K_NOTE: {
		bool good = false;
		wstring text = contrastNote(good);
		drawText(g, text.c_str(), makeRect(rc.left + s(16), rc.top, rc.right - rc.left - s(28), rc.bottom - rc.top), fontCaption, good ? pal.good : pal.warning, 0, 1);
		break;
	}
	case K_LINK:
		if (item.id == ACT_UPDATE)
			drawText(g, item.label, rc, fontSmall, pal.good, 0, 1); //green like the arrow on the tray icon
		else
			drawText(g, item.label, rc, fontSmall, hot ? pal.linkHover : pal.link, 0, 1);
		break;
	case K_EXPANDER:
		if (expanded) {
			//the header and its rows share one card, see paint()
			if (hot)
				fillRect(g, pressed ? pal.cardPressed : pal.cardHover, rc);
			drawLine(g, pal.divider, rc.left + 1, rc.right - 1, rc.bottom - 1);
		} else if (pal.glass) {
			//Glass: hover and press are drawn over the see-through card, not in its place
			fillCard(g, pal, rc, (float)s(12), pal.card);
			if (hot)
				fillRound(g, rc, (float)s(12), pressed ? pal.cardPressed : pal.cardHover);
		} else {
			fillRound(g, rc, (float)s(12), pressed ? pal.cardPressed : hot ? pal.cardHover : pal.card, pal.stroke);
		}
		//bold like the Kiểu gõ heading: it is the parent of the group rows below it
		drawLabel(fontStrong, rc.left + s(16), pal.text, pal.sub);
		drawChevron(g, pal.text, (ctl.left + ctl.right) / 2.0f, (float)centerY(ctl), (float)s(10), expanded);
		break;
	case K_VERSION: {
		static wstring version = _T("EasyKey Legacy ") + EasyKeyHelper::getVersionString();
		RECT text = { rc.left, rc.top, rc.right - s(2), rc.bottom };
		drawText(g, version.c_str(), text, fontCaption, pal.sub, 2, 1);
		break;
	}
	}

	//keyboard focus ring
	if (focusVisible && index == focusItem && GetFocus() == hWnd) {
		RECT ring = focusPart == 1 ? toView(item.link) : ((item.kind == K_SUBBUTTON || item.kind == K_HEXFIELD) ? ctl : rc);
		InflateRect(&ring, s(2), s(2));
		Gdiplus::GraphicsPath path;
		RECT inner = ring;
		InflateRect(&inner, -1, -1); //centre the 2px pen on the ring
		bool large = item.kind == K_LANG || item.kind == K_EXPANDER;
		addRoundRect(path, inner, (float)s(large ? 12 : 8));
		Gdiplus::Pen pen((Gdiplus::ARGB)pal.accent, 2); //an accent halo, as on a Mac
		g.DrawPath(&pen, &path);
	}
}

void SettingsWindow::paint(HDC hdc) {
	RECT client;
	GetClientRect(hWnd, &client);
	if (client.right <= 0 || client.bottom <= 0)
		return;

	//double buffered in a premultiplied 32 bit bitmap, its transparent pixels show the Mica backdrop
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
	bmi.bmiHeader.biWidth = client.right;
	bmi.bmiHeader.biHeight = -client.bottom;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	void* bits = NULL;
	HBITMAP bitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (!bitmap)
		return;
	HDC mem = CreateCompatibleDC(hdc);
	HGDIOBJ oldBitmap = SelectObject(mem, bitmap);

	RECT view = { 0, scrollY, client.right, scrollY + client.bottom };
	RECT visible;
	{
		Gdiplus::Bitmap canvas(client.right, client.bottom, client.right * 4, PixelFormat32bppPARGB, (BYTE*)bits);
		Gdiplus::Graphics g(&canvas);
		g.Clear(Gdiplus::Color((Gdiplus::ARGB)pal.bg));
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

		if (IntersectRect(&visible, &heroArea, &view))
			fillCard(g, pal, toView(heroArea), (float)s(12), pal.card);
		//Glass only: the cards under Kiểu gõ and under the footer
		if (IntersectRect(&visible, &inputArea, &view))
			fillCard(g, pal, toView(inputArea), (float)s(12), pal.card);
		if (IntersectRect(&visible, &footerArea, &view))
			fillCard(g, pal, toView(footerArea), (float)s(12), pal.card);
		Gdiplus::GraphicsPath expandPath;
		if (expanded) {
			addRoundRect(expandPath, toView(expandArea), (float)s(12));
			if (IntersectRect(&visible, &expandArea, &view))
				fillCard(g, pal, toView(expandArea), (float)s(12), pal.card);
		}
		for (int i = 0; i < (int)items.size(); i++) {
			if (!IntersectRect(&visible, &items[i].rc, &view))
				continue;
			//rows of the open expander stay inside its rounded card
			bool clip = expanded && items[i].kind >= K_EXPANDER && items[i].kind <= K_NOTE;
			if (clip)
				g.SetClip(&expandPath);
			paintItem(g, items[i], i);
			if (clip)
				g.ResetClip();
		}
		RECT track, thumb;
		if (getThumb(track, thumb))
			fillRound(g, thumb, (thumb.right - thumb.left) / 2.0f, fade(pal.sub, hotScrollBar || draggingThumb ? 80 : 50));
	}
	textBatch.draw(mem, client.right, client.bottom);

	BitBlt(hdc, 0, 0, client.right, client.bottom, mem, 0, 0, SRCCOPY);
	SelectObject(mem, oldBitmap);
	DeleteObject(bitmap);
	DeleteDC(mem);
}

/*-------------------------------- input --------------------------------*/

bool SettingsWindow::isInteractive(const int& item, const int& part) const {
	if (item < 0 || item >= (int)items.size())
		return false;
	const Item& it = items[item];
	switch (it.kind) {
	case K_LANG:
		return part == 0 && TYPING_MODE != it.id;
	case K_HOTKEY:
		return part == 1;
	case K_SEGBUTTON:
		return part == 0 && it.id != vInputType;
	case K_UILANG:
		return part == 0 && it.id != vUiLanguage;
	case K_THEME:
		return part == 0 && it.id != vThemeMode;
	case K_SURFACE:
		return part == 0 && it.id != vSurfaceStyle;
	case K_SWATCH:
		return part == 0 && it.id != vAccentColor;
	case K_HEXFIELD:
		return part == 0 && (it.id == 0 || !vAccentAutoDark);
	case K_GROUP:
	case K_SUBCOMBO:
	case K_LINK:
		return part == 0;
	case K_EXPANDER:
		return part == 0;
	case K_SUBTOGGLE:
		return part == 0 && isOptionEnabled(it.id);
	case K_SUBBUTTON:
		return part == 0;
	}
	return false;
}

bool SettingsWindow::hitTest(const POINT& pt, int& item, int& part) const {
	item = -1;
	part = 0;
	RECT client;
	GetClientRect(hWnd, &client);
	if (!PtInRect(&client, pt))
		return false;
	POINT content = { pt.x, pt.y + scrollY };
	for (int i = 0; i < (int)items.size(); i++) {
		const Item& it = items[i];
		if (it.linkAction && PtInRect(&it.link, content)) {
			item = i;
			part = 1;
			return true;
		}
		const RECT& area = (it.kind == K_SUBBUTTON || it.kind == K_HEXFIELD) ? it.ctl : it.rc;
		//group headers take the full client width: the row is painted on
		//the full-width canvas and reads as a full-width row, but its
		//layout rect stops at the card inset, so a click beside the card
		//(the strip a user aiming at the chevron lands in) hit nothing
		//and the group never toggled. The scrollbar track is tested
		//before items on button-down, so the band cannot shadow it.
		bool inside = it.kind == K_GROUP
			? settingsGroupHeaderHit(content.x, content.y, it.rc.top, it.rc.bottom, client.right)
			: PtInRect(&area, content);
		if (inside && isInteractive(i, 0)) {
			item = i;
			return true;
		}
	}
	return false;
}

void SettingsWindow::setHot(const int& item, const int& part) {
	if (item == hotItem && part == hotPart)
		return;
	hotItem = item;
	hotPart = part;
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::moveFocus(const int& direction) {
	vector<pair<int, int>> stops;
	for (int i = 0; i < (int)items.size(); i++) {
		for (int part = 0; part < 2; part++) {
			if (isInteractive(i, part))
				stops.push_back(make_pair(i, part));
		}
	}
	if (stops.empty())
		return;
	int current = -1;
	for (int i = 0; i < (int)stops.size(); i++) {
		if (stops[i].first == focusItem && stops[i].second == focusPart)
			current = i;
	}
	int count = (int)stops.size();
	int next = current < 0 ? (direction > 0 ? 0 : count - 1) : (current + direction + count) % count;
	focusItem = stops[next].first;
	focusPart = stops[next].second;
	focusVisible = true;
	ensureVisible(focusItem);
	accNotify(EVENT_OBJECT_FOCUS, focusItem);
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::activate(const int& index, const int& part) {
	if (!isInteractive(index, part))
		return;
	//copy, the actions below can rebuild the item list
	Item item = items[index];
	switch (item.kind) {
	case K_LANG:
		AppDelegate::getInstance()->setTypingMode(item.id);
		break;
	case K_HOTKEY:
		doAction(item.linkAction);
		break;
	case K_SEGBUTTON:
		APP_SET_DATA(vInputType, item.id);
		SystemTrayHelper::updateData();
		AppDelegate::getInstance()->showInputTypeFlyout();
		layout();
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case K_UILANG:
		APP_SET_DATA(vUiLanguage, item.id);
		AppDelegate::getInstance()->onAppearanceChanged();
		break;
	case K_THEME:
		APP_SET_DATA(vThemeMode, item.id);
		ThemeHelper::applyMenuTheme();
		AppDelegate::getInstance()->onAppearanceChanged();
		break;
	case K_SURFACE:
		APP_SET_DATA(vSurfaceStyle, item.id);
		AppDelegate::getInstance()->onAppearanceChanged();
		break;
	case K_SWATCH:
		APP_SET_DATA(vAccentColor, item.id);
		AppDelegate::getInstance()->onAppearanceChanged();
		break;
	case K_HEXFIELD:
		startHexEdit(item.id);
		break;
	case K_SUBTOGGLE:
		setOption(item.id, !getOption(item.id));
		break;
	case K_SUBCOMBO:
		showDropDown(item);
		break;
	case K_EXPANDER:
	case K_SUBBUTTON:
	case K_LINK:
		doAction(item.id);
		break;
	case K_GROUP: {
		//one group open at a time; opening one shows all of it
		int group = item.id;
		bool opening = (openGroups & (1 << group)) == 0;
		openGroups = settingsGroupToggleAccordion(openGroups, group);
		endHexEdit();
		fitWindow(false);
		if (opening)
			revealGroup(group);
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	}
	//tell screen readers the row's state or value changed; a dialog may have closed the window
	if (hWnd) {
		accNotifyItem(EVENT_OBJECT_STATECHANGE, item.kind, item.id);
		accNotifyItem(EVENT_OBJECT_VALUECHANGE, item.kind, item.id);
	}
}

void SettingsWindow::doAction(const int& action) {
	switch (action) {
	case ACT_EXPAND: {
		auto next = settingsExpanderToggle(openGroups, expanded);
		openGroups = next.mask;
		expanded = next.expanded;
		endHexEdit();
		fitWindow(false);
		if (expanded) {
			//bring the new rows into view
			for (const Item& item : items) {
				if (item.kind == K_EXPANDER)
					scrollTo(item.rc.top - s(8));
			}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case ACT_CAPTURE:
	case ACT_CAPTURE_INPUT: {
		int target = action == ACT_CAPTURE ? 0 : 1;
		bool same = capturing && captureTarget == target;
		endCapture(false, 0);
		if (!same)
			startCapture(target);
		break;
	}
	case ACT_ABOUT:
		AppDelegate::getInstance()->onEasyKeyAbout();
		break;
	case ACT_CONVERT:
		AppDelegate::getInstance()->onConvertTool();
		break;
	case ACT_UPDATE:
		Updater::checkAndOffer(hWnd, false);
		break;
	case ACT_GAME_APPS:
		for (const Item& item : items) {
			if (item.id == ACT_GAME_APPS && item.kind == K_SUBBUTTON) {
				const Item row = item; //the menu and its notice can rebuild the list
				showGameApps(row);
				break;
			}
		}
		break;
	case ACT_SPELLING_GUIDE:
		ShellExecute(NULL, _T("open"), SPELLING_GUIDE_URL, NULL, NULL, SW_SHOWNORMAL);
		break;
	case ACT_MACRO_TABLE:
		AppDelegate::getInstance()->onMacroTable();
		break;
	case ACT_DEFAULT_CONFIG:
		if (MessageWindow::ask(hWnd, T(_T("Đưa mọi cài đặt về mặc định?"), _T("Reset every setting to its default?")),
			T(_T("Bảng gõ tắt vẫn được giữ nguyên."), _T("Your shortcut list is kept.")),
			T(_T("Đặt lại"), _T("Reset")), T(_T("Huỷ"), _T("Cancel")))) {
			AppDelegate::getInstance()->onDefaultConfig();
		}
		break;
	case ACT_UNINSTALL:
		if (MessageWindow::ask(hWnd, T(_T("Gỡ EasyKey Legacy khỏi Windows?"), _T("Remove EasyKey Legacy from Windows?")),
			T(_T("EasyKey Legacy sẽ thoát và không chạy cùng Windows nữa. Cài đặt, bảng gõ tắt và lối tắt trên màn hình nền sẽ bị xoá."),
				_T("EasyKey Legacy quits and stops starting with Windows. Its settings, shortcut list and desktop shortcut are deleted.")),
			T(_T("Gỡ EasyKey Legacy"), _T("Remove")), T(_T("Huỷ"), _T("Cancel")))) {
			AppDelegate::getInstance()->onUninstall();
		}
		break;
	}
}

/*-------------------------------- options --------------------------------*/

bool SettingsWindow::getOption(const int& id) const {
	int switchKey = capturing ? savedSwitchKey : vSwitchKeyStatus;
	switch (id) {
	case OPT_LANGUAGE: return vLanguage != 0;
	case OPT_TWO_MODES: return vTwoModesOnly != 0;
	case OPT_FIX_LAST: return vMixedFixLast != 0;
	case OPT_SPELLING: return vCheckSpelling != 0;
	case OPT_MODERN: return vUseModernOrthography != 0;
	case OPT_MACRO: return vUseMacro != 0;
	case OPT_RUN_WITH_WINDOWS: return vRunWithWindows != 0;
	case OPT_ESCAPE: return vRestoreOnEscape != 0;
	case OPT_PASSWORD_BYPASS: return vPasswordFieldBypass != 0;
	case OPT_WARN_CONFLICT: return vWarnOtherKeyboards != 0;
	case OPT_ZWJF: return vAllowConsonantZFWJ != 0;
	case OPT_QUICK_TELEX: return vQuickTelex != 0;
	case OPT_QUICK_START: return vQuickStartConsonant != 0;
	case OPT_QUICK_END: return vQuickEndConsonant != 0;
	case OPT_CAPS_FIRST: return vUpperCaseFirstChar != 0;
	case OPT_FREEMARK: return vFreeMark != 0;
	case OPT_MACRO_ENGLISH: return vUseMacroInEnglishMode != 0;
	case OPT_MACRO_AUTO_CAPS: return vAutoCapsMacro != 0;
	case OPT_SMART_SWITCH: return vUseSmartSwitchKey != 0;
	case OPT_REMEMBER_CODE: return vRememberCode != 0;
	case OPT_CLIPBOARD: return vSendKeyStepByStep == 0;
	case OPT_FLYOUT: return vShowSwitchFlyout != 0;
	case OPT_INPUT_HOTKEY: return vSwitchInputType != 0;
	case OPT_BEEP: return HAS_BEEP(switchKey) != 0;
	case OPT_RUN_AS_ADMIN: return vRunAsAdmin != 0;
	case OPT_DESKTOP_SHORTCUT: return EasyKeyManager::hasDesktopShortcut();
	case OPT_CHECK_UPDATE: return vCheckNewVersion != 0;
	case OPT_AUTO_DARK: return vAccentAutoDark != 0;
	}
	return false;
}

bool SettingsWindow::isOptionEnabled(const int& id) const {
	switch (id) {
	case OPT_ZWJF:
		return vCheckSpelling != 0;
	case OPT_FIX_LAST:
		return vTwoModesOnly == 0; //only the Mixed mode uses it
	case OPT_MACRO_ENGLISH:
	case OPT_MACRO_AUTO_CAPS:
		return vUseMacro != 0;
	}
	return true;
}

void SettingsWindow::setOption(const int& id, const bool& on) {
	int val = on ? 1 : 0;
	switch (id) {
	case OPT_LANGUAGE:
		APP_SET_DATA(vLanguage, val);
		AppDelegate::getInstance()->showSwitchFlyout();
		if (vUseSmartSwitchKey) {
			saveProfileForApp();
		}
		break;
	case OPT_TWO_MODES:
		APP_SET_DATA(vTwoModesOnly, val);
		if (val) {
			if (TYPING_MODE == 2)
				AppDelegate::getInstance()->setTypingMode(1);
			else
				APP_SET_DATA(vMixedEnglish, 0);
		}
		layout();
		InvalidateRect(hWnd, NULL, FALSE);
		SystemTrayHelper::rebuildMenu();
		break;
	case OPT_FIX_LAST: APP_SET_DATA(vMixedFixLast, val); break;
	case OPT_SPELLING:
		//smart typing: spell check and putting the keys back go together
		APP_SET_DATA(vCheckSpelling, val);
		APP_SET_DATA(vRestoreIfWrongSpelling, val);
		break;
	case OPT_MODERN: APP_SET_DATA(vUseModernOrthography, val); break;
	case OPT_MACRO: APP_SET_DATA(vUseMacro, val); break;
	case OPT_RUN_WITH_WINDOWS:
		APP_SET_DATA(vRunWithWindows, val);
		EasyKeyHelper::registerRunOnStartup(vRunWithWindows);
		break;
	case OPT_ESCAPE: APP_SET_DATA(vRestoreOnEscape, val); break;
	case OPT_PASSWORD_BYPASS:
		APP_SET_DATA(vPasswordFieldBypass, val);
		setPasswordFieldBypass(val != 0);
		break;
	case OPT_WARN_CONFLICT: APP_SET_DATA(vWarnOtherKeyboards, val); break;
	case OPT_ZWJF: APP_SET_DATA(vAllowConsonantZFWJ, val); break;
	case OPT_QUICK_TELEX: APP_SET_DATA(vQuickTelex, val); break;
	case OPT_QUICK_START: APP_SET_DATA(vQuickStartConsonant, val); break;
	case OPT_QUICK_END: APP_SET_DATA(vQuickEndConsonant, val); break;
	case OPT_CAPS_FIRST: APP_SET_DATA(vUpperCaseFirstChar, val); break;
	case OPT_FREEMARK: APP_SET_DATA(vFreeMark, val); break;
	case OPT_MACRO_ENGLISH: APP_SET_DATA(vUseMacroInEnglishMode, val); break;
	case OPT_MACRO_AUTO_CAPS: APP_SET_DATA(vAutoCapsMacro, val); break;
	case OPT_SMART_SWITCH: APP_SET_DATA(vUseSmartSwitchKey, val); break;
	case OPT_REMEMBER_CODE: APP_SET_DATA(vRememberCode, val); break;
	case OPT_CLIPBOARD: APP_SET_DATA(vSendKeyStepByStep, on ? 0 : 1); break;
	case OPT_FLYOUT: APP_SET_DATA(vShowSwitchFlyout, val); break;
	case OPT_INPUT_HOTKEY:
		if (!on && capturing && captureTarget == 1)
			endCapture(false, 0);
		APP_SET_DATA(vSwitchInputType, val);
		if (on && vInputTypeHotKey == 0xFE0000FE)
			startCapture(1); //no keys yet, ask for them now
		break;
	case OPT_BEEP:
		vSwitchKeyStatus = on ? (vSwitchKeyStatus | 0x8000) : (vSwitchKeyStatus & ~0x8000);
		APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
		break;
	case OPT_RUN_AS_ADMIN:
		APP_SET_DATA(vRunAsAdmin, val);
		requestRestartAsAdmin();
		break;
	case OPT_DESKTOP_SHORTCUT:
		//the switch shows whether the shortcut is there, so off removes it
		if (on)
			EasyKeyManager::createDesktopShortcut();
		else
			EasyKeyManager::removeDesktopShortcut();
		break;
	case OPT_CHECK_UPDATE: APP_SET_DATA(vCheckNewVersion, val); break;
	case OPT_AUTO_DARK:
		if (!on)
			APP_SET_DATA(vAccentDark, (int)customDark()); //start from the shade in use
		APP_SET_DATA(vAccentAutoDark, val);
		applyTheme();
		break;
	}
	SystemTrayHelper::updateData();
	if (hWnd) {
		layout();
		InvalidateRect(hWnd, NULL, FALSE);
	}
}

void SettingsWindow::showDropDown(const Item& item) {
	HMENU menu = CreatePopupMenu();
	for (auto& table : codeTables) {
		if (table.code == CP1258_CODE && vCodeTable != CP1258_CODE)
			continue;
		AppendMenu(menu, MF_STRING | (table.code == vCodeTable ? MF_CHECKED : MF_UNCHECKED), table.code + 1, T(table.vi, table.en));
	}

	RECT field = toView(item.ctl);
	MapWindowPoints(hWnd, NULL, (LPPOINT)&field, 2);
	TPMPARAMS params = { sizeof(params) };
	params.rcExclude = field;
	int command = (int)TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_VERTICAL,
		field.left, field.bottom, hWnd, &params);
	DestroyMenu(menu);
	if (command <= 0 || command - 1 == vCodeTable)
		return;

	APP_SET_DATA(vCodeTable, command - 1);
	codeTableChanged();
	invalidatePasswordFieldCache();
	updatePasswordFieldState(GetForegroundWindow());
	if (vRememberCode) {
		saveProfileForApp();
	}
	SystemTrayHelper::updateData();
	AppDelegate::getInstance()->showCodeTableFlyout();
	InvalidateRect(hWnd, NULL, FALSE);
}

//running candidates and browse add a game. Built-in match exes stay in the
//list, checked while on. A saved name that duplicates a built-in is not a
//second row. Picking a saved name takes it out.
void SettingsWindow::showGameApps(const Item& item) {
	vector<string> userOnly;
	for (const string& name : getGameApps()) {
		if (!isDefaultGameExe(name))
			userOnly.push_back(name);
	}
	auto candidates = GameCandidateFinder::findTopCandidates(3);
	string last = EasyKeyHelper::getLastStableAppExecuteName();
	bool canAdd = EasyKeyHelper::isRealApp(last) && !isGameApp(last);
	HMENU menu = CreatePopupMenu();

	if (!candidates.empty()) {
		for (size_t i = 0; i < candidates.size(); ++i) {
			const auto& cand = candidates[i];
			wstring text;
			if (cand.lockedByPrivilege) {
				text = utf8ToWideString(cand.exeBaseName) + T(_T(" [Quyền Admin]"), _T(" [Admin required]"));
			} else {
				text = T(_T("Bật cho "), _T("Turn on for ")) + utf8ToWideString(cand.exeBaseName);
			}
			if (!cand.title.empty()) {
				wstring titleShort = cand.title.length() > 25 ? cand.title.substr(0, 22) + L"..." : cand.title;
				text += L" (" + titleShort + L")";
			}
			UINT flags = MF_STRING | (isGameApp(cand.exeBaseName) ? MF_CHECKED : MF_UNCHECKED);
			AppendMenu(menu, flags, 10 + (UINT)i, text.c_str());
		}
		AppendMenu(menu, MF_SEPARATOR, 0, 0);
	} else if (canAdd) {
		wstring add = T(_T("Bật cho "), _T("Turn on for ")) + utf8ToWideString(last);
		AppendMenu(menu, MF_STRING, 1, add.c_str());
		AppendMenu(menu, MF_SEPARATOR, 0, 0);
	}

	AppendMenu(menu, MF_STRING, 50, T(_T("Duyệt file .exe…"), _T("Browse .exe file…")));
	AppendMenu(menu, MF_SEPARATOR, 0, 0);

	for (int i = 0; i < defaultGameExeCount(); ++i) {
		const char* exe = defaultGameExe(i);
		wstring text = utf8ToWideString(exe) + T(_T(" [có sẵn]"), _T(" [built-in]"));
		UINT flags = MF_STRING | (isGameApp(exe) ? MF_CHECKED : MF_UNCHECKED);
		AppendMenu(menu, flags, 1000 + (UINT)i, text.c_str());
	}
	for (size_t n = 0; n < userOnly.size(); n++)
		AppendMenu(menu, MF_STRING | MF_CHECKED, 100 + (UINT)n, utf8ToWideString(userOnly[n]).c_str());

	RECT field = toView(item.ctl);
	MapWindowPoints(hWnd, NULL, (LPPOINT)&field, 2);
	TPMPARAMS params = { sizeof(params) };
	params.rcExclude = field;
	int command = (int)TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_RIGHTALIGN | TPM_TOPALIGN | TPM_VERTICAL,
		field.right, field.bottom, hWnd, &params);
	DestroyMenu(menu);

	if (command == 1 && canAdd) {
		setGameApp(last, true);
		AppDelegate::getInstance()->showNotice(T(_T("Đã bật chế độ game"), _T("Game mode on")),
			utf8ToWideString(last) + T(_T(": bấm Enter để chat tiếng Việt"), _T(": press Enter to chat in Vietnamese")));
	} else if (command >= 10 && command < 10 + (int)candidates.size()) {
		const auto& cand = candidates[command - 10];
		if (cand.lockedByPrivilege) {
			MessageWindow::notice(hWnd,
				T(_T("Cần quyền Admin"), _T("Admin required")),
				T(_T("Game đang chạy quyền Admin. Cần chạy EasyKey Legacy quyền Admin để hỗ trợ."),
				  _T("The game is running as Admin. EasyKey Legacy must run as Admin to support it.")));
		} else {
			bool on = !isGameApp(cand.exeBaseName);
			setGameApp(cand.exeBaseName, on, cand.hwnd);
			if (on)
				AppDelegate::getInstance()->showNotice(T(_T("Đã bật chế độ game"), _T("Game mode on")),
					utf8ToWideString(cand.exeBaseName) + T(_T(": bấm Enter để chat tiếng Việt"), _T(": press Enter to chat in Vietnamese")));
			else
				AppDelegate::getInstance()->showNotice(T(_T("Đã tắt chế độ game"), _T("Game mode off")), utf8ToWideString(cand.exeBaseName));
		}
	} else if (command == 50) {
		static const wchar_t kExeFilterVi[] = L"Tệp thực thi (*.exe)\0*.exe\0Mọi tệp (*.*)\0*.*\0\0";
		static const wchar_t kExeFilterEn[] = L"Executable files (*.exe)\0*.exe\0All files (*.*)\0*.*\0\0";
		OPENFILENAME ofn = { sizeof(ofn) };
		TCHAR file[MAX_PATH] = { 0 };
		ofn.hwndOwner = hWnd;
		ofn.lpstrFile = file;
		ofn.nMaxFile = MAX_PATH;
		ofn.lpstrFilter = EasyKeyHelper::isEnglishUi() ? kExeFilterEn : kExeFilterVi;
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
		if (GetOpenFileName(&ofn)) {
			LPCTSTR slash = _tcsrchr(file, '\\');
			if (!slash)
				slash = _tcsrchr(file, '/');
			wstring baseNameW = slash ? slash + 1 : file;
			if (baseNameW.empty() || baseNameW.length() > MAX_PATH)
				return;
			bool hasControlChar = false;
			for (wchar_t ch : baseNameW) {
				if (ch < 32 || ch == 127) {
					hasControlChar = true;
					break;
				}
			}
			if (hasControlChar)
				return;
			if (baseNameW.length() > 4 &&
				baseNameW.find(L'\\') == wstring::npos &&
				baseNameW.find(L'/') == wstring::npos) {
				wstring ext = baseNameW.substr(baseNameW.length() - 4);
				if (_wcsicmp(ext.c_str(), L".exe") == 0) {
					string exeName = wideStringToUtf8(baseNameW);
					setGameApp(exeName, true);
					AppDelegate::getInstance()->showNotice(
						T(_T("Đã thêm game"), _T("Game added")),
						baseNameW + T(_T(": Lưu ý chọn file thực thi của trận đấu, không chọn launcher"),
									  _T(": Note: Select match binary, not launcher")));
				}
			}
		}
	} else if (command >= 1000 && command < 1000 + defaultGameExeCount()) {
		const char* exe = defaultGameExe(command - 1000);
		bool on = !isGameApp(exe);
		setGameApp(exe, on);
		wstring app = utf8ToWideString(exe);
		if (on)
			AppDelegate::getInstance()->showNotice(T(_T("Đã bật chế độ game"), _T("Game mode on")),
				app + T(_T(": bấm Enter để chat tiếng Việt"), _T(": press Enter to chat in Vietnamese")));
		else
			AppDelegate::getInstance()->showNotice(T(_T("Đã tắt chế độ game"), _T("Game mode off")), app);
	} else if (command >= 100 && command - 100 < (int)userOnly.size()) {
		setGameApp(userOnly[command - 100], false);
		AppDelegate::getInstance()->showNotice(T(_T("Đã tắt chế độ game"), _T("Game mode off")), utf8ToWideString(userOnly[command - 100]));
	}
}

void SettingsWindow::requestRestartAsAdmin() {
	EasyKeyHelper::registerRunOnStartup(false);
	if (vRunAsAdmin && !IsUserAnAdmin()) {
		if (MessageWindow::ask(hWnd, T(_T("Khởi động lại EasyKey Legacy?"), _T("Restart EasyKey Legacy?")),
			T(_T("EasyKey Legacy cần khởi động lại để chạy với quyền Admin."), _T("EasyKey Legacy needs to restart to run as administrator.")),
			T(_T("Khởi động lại"), _T("Restart")), T(_T("Để sau"), _T("Later")))) {
			//elevate only a verified exe; on failure stay running and say so
			if (Updater::launchElevatedVerified())
				PostQuitMessage(0);
			else
				AppDelegate::getInstance()->showNotice(T(_T("Không xác minh được chữ ký EasyKey"), _T("Could not verify the EasyKey signature")),
					T(_T("EasyKey Legacy vẫn chạy không có quyền Admin."), _T("EasyKey Legacy keeps running without administrator rights.")));
		}
	} else {
		EasyKeyHelper::registerRunOnStartup(vRunWithWindows);
	}
}

/*-------------------------------- custom accent --------------------------------*/

void SettingsWindow::startHexEdit(const int& field) {
	hexEditing = field;
	hexBuffer = hexString(field == 0 ? (COLORREF)vAccentLight : customDark());
	SetFocus(hWnd);
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::endHexEdit() {
	if (hexEditing < 0)
		return;
	hexEditing = -1;
	hexBuffer.clear();
	if (hWnd)
		InvalidateRect(hWnd, NULL, FALSE);
}

//save the field once it holds a full color
void SettingsWindow::applyHex() {
	if (hexBuffer.size() != 6)
		return;
	int value = (int)wcstol(hexBuffer.c_str(), NULL, 16);
	COLORREF color = RGB((value >> 16) & 0xFF, (value >> 8) & 0xFF, value & 0xFF);
	if (hexEditing == 0) {
		APP_SET_DATA(vAccentLight, (int)color);
	} else {
		APP_SET_DATA(vAccentDark, (int)color);
	}
	applyTheme();
	SystemTrayHelper::updateData();
}

bool SettingsWindow::onHexKey(const UINT& uMsg, const WPARAM& key) {
	if (uMsg == WM_CHAR) {
		if (key == 0x16) { //Ctrl+V: keep the hex digits of the clipboard
			wstring pasted = EasyKeyHelper::getClipboardText(CF_UNICODETEXT);
			hexBuffer.clear();
			for (wchar_t c : pasted) {
				if (iswxdigit(c) && hexBuffer.size() < 6)
					hexBuffer += (wchar_t)towupper(c);
			}
		} else if (iswxdigit((wint_t)key) && hexBuffer.size() < 6) {
			hexBuffer += (wchar_t)towupper((wint_t)key);
		} else if (key == VK_BACK && !hexBuffer.empty()) {
			hexBuffer.pop_back();
		} else {
			return true;
		}
		applyHex();
		InvalidateRect(hWnd, NULL, FALSE);
		return true;
	}
	if (uMsg == WM_KEYDOWN && (key == VK_RETURN || key == VK_ESCAPE || key == VK_TAB)) {
		endHexEdit();
		return key != VK_TAB;
	}
	return uMsg == WM_KEYDOWN && key != VK_TAB;
}

/*-------------------------------- switch key capture --------------------------------*/

void SettingsWindow::startCapture(const int& target) {
	if (capturing)
		return;
	endHexEdit();
	capturing = true;
	captureTarget = target;
	savedSwitchKey = vSwitchKeyStatus;
	savedInputKey = vInputTypeHotKey;
	captureModifiers = 0;
	//keep the keyboard hook from acting on the old hotkeys while the new one is typed
	vSwitchKeyStatus = (savedSwitchKey & 0x8000) | 0xFE0000FE;
	vInputTypeHotKey = 0xFE0000FE;
	SetFocus(hWnd);
	layout();
	InvalidateRect(hWnd, NULL, FALSE);
}

void SettingsWindow::endCapture(const bool& save, const int& hotKey) {
	if (!capturing)
		return;
	capturing = false;
	vSwitchKeyStatus = savedSwitchKey;
	vInputTypeHotKey = savedInputKey;
	if (save && captureTarget == 0) {
		vSwitchKeyStatus = (savedSwitchKey & 0x8000) | hotKey;
		APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
		SystemTrayHelper::updateData();
	} else if (save) {
		APP_SET_DATA(vInputTypeHotKey, hotKey);
	} else if (captureTarget == 1 && vInputTypeHotKey == 0xFE0000FE) {
		//turned on but no keys given: off again
		APP_SET_DATA(vSwitchInputType, 0);
	}
	if (hWnd) {
		layout();
		InvalidateRect(hWnd, NULL, FALSE);
	}
}

//the other hotkey already uses these keys
bool SettingsWindow::isHotKeyTaken(const int& hotKey) const {
	int other = captureTarget == 0 ? (vSwitchInputType ? savedInputKey : 0xFE0000FE) : (savedSwitchKey & ~0x8000);
	return other != 0xFE0000FE && (other & ~0x8000) == hotKey;
}

bool SettingsWindow::onCaptureKey(const UINT& uMsg, const WPARAM& vk) {
	bool down = uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN;
	int mask = modifierMask(vk);
	if (down) {
		if (mask) {
			captureModifiers |= mask;
			InvalidateRect(hWnd, NULL, FALSE);
			return true;
		}
		int mods = pressedModifiers();
		if (vk == VK_ESCAPE && mods == 0) {
			endCapture(false, 0);
		} else if (mods != 0 && (vk == VK_SPACE || keyCodeToCharacter((Uint32)vk) != 0)) {
			int hotKey = mods | (int)vk | ((int)vk << 24);
			if (isHotKeyTaken(hotKey))
				MessageBeep(MB_OK);
			else
				endCapture(true, hotKey);
		} else {
			MessageBeep(MB_OK); //a hotkey needs at least one modifier and a typing key
		}
		return true;
	}
	//modifiers only, like Ctrl + Shift: saved when the first of them is released
	if (mask && (captureModifiers & mask)) {
		int hotKey = captureModifiers | 0xFE | (0xFE << 24);
		if (countModifiers(captureModifiers) >= 2 && !isHotKeyTaken(hotKey)) {
			endCapture(true, hotKey);
		} else {
			if (isHotKeyTaken(hotKey))
				MessageBeep(MB_OK);
			captureModifiers = 0;
			InvalidateRect(hWnd, NULL, FALSE);
		}
	}
	return true;
}

/*-------------------------------- screen readers --------------------------------*/

//every row is painted, so Windows sees one blank window: this tells Narrator and other screen
//readers (through Microsoft Active Accessibility) what each row is, what it is set to and how to use it
class SettingsAccessible : public IAccessible {
private:
	LONG refs = 1;
	SettingsWindow* owner;

	//the rows a reader sees, in order; child id n is the n-th of them
	vector<int> children() const {
		vector<int> list;
		for (int i = 0; i < (int)owner->items.size(); i++) {
			if (owner->isAccExposed(i))
				list.push_back(i);
		}
		return list;
	}
	//the row a VARIANT names: -1 the window itself, false when it names nothing
	bool resolve(const VARIANT& child, int& item) const {
		if (!owner || child.vt != VT_I4)
			return false;
		if (child.lVal == CHILDID_SELF) {
			item = -1;
			return true;
		}
		vector<int> list = children();
		if (child.lVal < 1 || child.lVal > (long)list.size())
			return false;
		item = list[child.lVal - 1];
		return true;
	}
	static HRESULT text(BSTR* out, const wstring& value) {
		if (!out)
			return E_POINTER;
		*out = value.empty() ? NULL : SysAllocString(value.c_str());
		return value.empty() ? S_FALSE : (*out ? S_OK : E_OUTOFMEMORY);
	}
	static void setChild(VARIANT* out, const long& id) {
		VariantInit(out);
		out->vt = VT_I4;
		out->lVal = id;
	}

	//what a choice belongs to, read after its name
	static LPCTSTR choiceGroup(const int& kind) {
		switch (kind) {
		case K_LANG: return T(_T("Chế độ gõ"), _T("Typing mode"));
		case K_SEGBUTTON: return T(_T("Kiểu gõ"), _T("Input method"));
		case K_UILANG: return T(_T("Ngôn ngữ giao diện"), _T("Display language"));
		case K_THEME: return T(_T("Chế độ màu"), _T("Color mode"));
		case K_SURFACE: return T(_T("Kiểu giao diện"), _T("Window style"));
		case K_SWATCH: return T(_T("Màu nhấn"), _T("Accent color"));
		}
		return NULL;
	}
	bool isChosen(const SettingsWindow::Item& item) const {
		switch (item.kind) {
		case K_LANG: return TYPING_MODE == item.id;
		case K_SEGBUTTON: return item.id == vInputType;
		case K_UILANG: return item.id == vUiLanguage;
		case K_THEME: return item.id == vThemeMode;
		case K_SURFACE: return item.id == vSurfaceStyle;
		case K_SWATCH: return item.id == vAccentColor;
		}
		return false;
	}
	bool isOpen(const SettingsWindow::Item& item) const {
		if (item.kind == K_EXPANDER)
			return owner->expanded;
		return (owner->openGroups & (1 << item.id)) != 0;
	}
	wstring nameOf(const SettingsWindow::Item& item) const {
		if (item.kind == K_NOTE) {
			bool good = false;
			return contrastNote(good);
		}
		if (item.kind == K_VERSION)
			return _T("EasyKey Legacy ") + EasyKeyHelper::getVersionString();
		return item.label ? item.label : _T("");
	}
	wstring valueOf(const SettingsWindow::Item& item) const {
		switch (item.kind) {
		case K_GROUP:
			return isOpen(item) ? wstring() : owner->groupSummary(item.id);
		case K_SUBCOMBO:
			return codeTableName(vCodeTable);
		case K_HOTKEY: {
			wstring keys = EasyKeyHelper::getHotKeyString(item.id == 1 ? vInputTypeHotKey : vSwitchKeyStatus);
			return keys.empty() ? T(_T("Chưa đặt phím"), _T("No key set")) : keys;
		}
		case K_HEXFIELD:
			return _T("#") + (owner->hexEditing == item.id ? owner->hexBuffer : hexString(item.id == 0 ? (COLORREF)vAccentLight : customDark()));
		}
		return wstring();
	}
	long roleOf(const SettingsWindow::Item& item) const {
		switch (item.kind) {
		case K_LANG: case K_SEGBUTTON: case K_UILANG: case K_THEME: case K_SURFACE: case K_SWATCH:
			return ROLE_SYSTEM_RADIOBUTTON;
		case K_SUBTOGGLE:
			return ROLE_SYSTEM_CHECKBUTTON;
		case K_SUBCOMBO:
			return ROLE_SYSTEM_COMBOBOX;
		case K_HEXFIELD:
			return ROLE_SYSTEM_TEXT;
		case K_LINK:
			return ROLE_SYSTEM_LINK;
		case K_EXPANDER: case K_GROUP: case K_SUBBUTTON: case K_HOTKEY:
			return ROLE_SYSTEM_PUSHBUTTON;
		}
		return ROLE_SYSTEM_STATICTEXT;
	}
	bool acts(const SettingsWindow::Item& item) const {
		return roleOf(item) != ROLE_SYSTEM_STATICTEXT;
	}
public:
	SettingsAccessible(SettingsWindow* owner) : owner(owner) {}
	//the window is going away: every later call fails instead of reading freed memory
	void disconnect() {
		owner = NULL;
		CoDisconnectObject((IUnknown*)(IAccessible*)this, 0);
	}

	//IUnknown
	STDMETHODIMP QueryInterface(REFIID riid, void** out) override {
		if (!out)
			return E_POINTER;
		if (riid == IID_IUnknown || riid == IID_IDispatch || riid == IID_IAccessible) {
			*out = (IAccessible*)this;
			AddRef();
			return S_OK;
		}
		*out = NULL;
		return E_NOINTERFACE;
	}
	STDMETHODIMP_(ULONG) AddRef() override {
		return InterlockedIncrement(&refs);
	}
	STDMETHODIMP_(ULONG) Release() override {
		LONG left = InterlockedDecrement(&refs);
		if (left == 0)
			delete this;
		return left;
	}

	//IDispatch, not used by readers
	STDMETHODIMP GetTypeInfoCount(UINT* count) override {
		if (count)
			*count = 0;
		return S_OK;
	}
	STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override { return E_NOTIMPL; }
	STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID, DISPID*) override { return E_NOTIMPL; }
	STDMETHODIMP Invoke(DISPID, REFIID, LCID, WORD, DISPPARAMS*, VARIANT*, EXCEPINFO*, UINT*) override { return E_NOTIMPL; }

	//IAccessible
	STDMETHODIMP get_accParent(IDispatch** parent) override {
		if (!parent)
			return E_POINTER;
		*parent = NULL;
		if (!owner)
			return RPC_E_DISCONNECTED;
		return AccessibleObjectFromWindow(owner->hWnd, (DWORD)OBJID_WINDOW, IID_IDispatch, (void**)parent);
	}
	STDMETHODIMP get_accChildCount(long* count) override {
		if (!count)
			return E_POINTER;
		*count = owner ? (long)children().size() : 0;
		return owner ? S_OK : RPC_E_DISCONNECTED;
	}
	STDMETHODIMP get_accChild(VARIANT child, IDispatch** out) override {
		if (!out)
			return E_POINTER;
		*out = NULL;
		int item;
		if (!resolve(child, item) || item < 0)
			return E_INVALIDARG;
		return S_FALSE; //rows are simple elements of this object
	}
	STDMETHODIMP get_accName(VARIANT child, BSTR* name) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		return text(name, item < 0 ? T(_T("Cài đặt EasyKey Legacy"), _T("EasyKey Legacy settings")) : nameOf(owner->items[item]));
	}
	STDMETHODIMP get_accValue(VARIANT child, BSTR* value) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		return text(value, item < 0 ? wstring() : valueOf(owner->items[item]));
	}
	STDMETHODIMP get_accDescription(VARIANT child, BSTR* description) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		if (item < 0)
			return text(description, wstring());
		const SettingsWindow::Item& it = owner->items[item];
		LPCTSTR group = choiceGroup(it.kind);
		return text(description, group ? group : it.hint ? it.hint : _T(""));
	}
	STDMETHODIMP get_accRole(VARIANT child, VARIANT* role) override {
		int item;
		if (!role)
			return E_POINTER;
		if (!resolve(child, item))
			return E_INVALIDARG;
		setChild(role, item < 0 ? ROLE_SYSTEM_CLIENT : roleOf(owner->items[item]));
		return S_OK;
	}
	STDMETHODIMP get_accState(VARIANT child, VARIANT* state) override {
		int item;
		if (!state)
			return E_POINTER;
		if (!resolve(child, item))
			return E_INVALIDARG;
		bool focused = GetFocus() == owner->hWnd;
		long flags = STATE_SYSTEM_FOCUSABLE;
		if (item < 0) {
			if (focused && owner->focusItem < 0)
				flags |= STATE_SYSTEM_FOCUSED;
			setChild(state, flags);
			return S_OK;
		}
		const SettingsWindow::Item& it = owner->items[item];
		flags = 0;
		if (acts(it))
			flags |= STATE_SYSTEM_FOCUSABLE;
		else
			flags |= STATE_SYSTEM_READONLY;
		if (focused && owner->focusItem == item)
			flags |= STATE_SYSTEM_FOCUSED;
		if (isChosen(it))
			flags |= STATE_SYSTEM_CHECKED;
		if (it.kind == K_SUBTOGGLE) {
			if (owner->getOption(it.id))
				flags |= STATE_SYSTEM_CHECKED;
			if (!owner->isOptionEnabled(it.id))
				flags |= STATE_SYSTEM_UNAVAILABLE;
		}
		if (it.kind == K_HEXFIELD && !owner->isInteractive(item, 0))
			flags |= STATE_SYSTEM_UNAVAILABLE;
		if (it.kind == K_EXPANDER || it.kind == K_GROUP)
			flags |= isOpen(it) ? STATE_SYSTEM_EXPANDED : STATE_SYSTEM_COLLAPSED;
		if (it.kind == K_SUBCOMBO)
			flags |= STATE_SYSTEM_COLLAPSED | STATE_SYSTEM_HASPOPUP;
		if (it.kind == K_LINK)
			flags |= STATE_SYSTEM_LINKED;
		RECT view = owner->toView(it.rc), client, overlap;
		GetClientRect(owner->hWnd, &client);
		if (!IntersectRect(&overlap, &view, &client))
			flags |= STATE_SYSTEM_OFFSCREEN;
		setChild(state, flags);
		return S_OK;
	}
	STDMETHODIMP get_accHelp(VARIANT, BSTR* help) override {
		if (help)
			*help = NULL;
		return S_FALSE;
	}
	STDMETHODIMP get_accHelpTopic(BSTR* file, VARIANT, long* topic) override {
		if (file)
			*file = NULL;
		if (topic)
			*topic = 0;
		return S_FALSE;
	}
	STDMETHODIMP get_accKeyboardShortcut(VARIANT, BSTR* shortcut) override {
		if (shortcut)
			*shortcut = NULL;
		return S_FALSE;
	}
	STDMETHODIMP get_accFocus(VARIANT* focus) override {
		if (!focus)
			return E_POINTER;
		VariantInit(focus);
		if (!owner)
			return RPC_E_DISCONNECTED;
		if (GetFocus() != owner->hWnd)
			return S_FALSE;
		setChild(focus, owner->accChildId(owner->focusItem));
		return S_OK;
	}
	STDMETHODIMP get_accSelection(VARIANT* selection) override {
		if (selection)
			VariantInit(selection);
		return S_FALSE;
	}
	STDMETHODIMP get_accDefaultAction(VARIANT child, BSTR* action) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		if (item < 0 || !acts(owner->items[item]))
			return text(action, wstring());
		const SettingsWindow::Item& it = owner->items[item];
		switch (it.kind) {
		case K_SUBTOGGLE:
			return text(action, owner->getOption(it.id) ? T(_T("Tắt"), _T("Turn off")) : T(_T("Bật"), _T("Turn on")));
		case K_EXPANDER:
		case K_GROUP:
			return text(action, isOpen(it) ? T(_T("Thu gọn"), _T("Collapse")) : T(_T("Mở rộng"), _T("Expand")));
		case K_HOTKEY:
			return text(action, T(_T("Đổi phím"), _T("Change keys")));
		case K_HEXFIELD:
			return text(action, T(_T("Sửa"), _T("Edit")));
		case K_SUBCOMBO:
		case K_LINK:
			return text(action, T(_T("Mở"), _T("Open")));
		}
		if (roleOf(it) == ROLE_SYSTEM_RADIOBUTTON)
			return text(action, T(_T("Chọn"), _T("Select")));
		return text(action, T(_T("Bấm"), _T("Press")));
	}
	STDMETHODIMP accSelect(long flags, VARIANT child) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		if (!(flags & SELFLAG_TAKEFOCUS))
			return E_NOTIMPL;
		SetFocus(owner->hWnd);
		if (item >= 0 && owner->isInteractive(item, owner->items[item].kind == K_HOTKEY ? 1 : 0)) {
			owner->focusItem = item;
			owner->focusPart = owner->items[item].kind == K_HOTKEY ? 1 : 0;
			owner->focusVisible = true;
			owner->ensureVisible(item);
			owner->accNotify(EVENT_OBJECT_FOCUS, item);
			InvalidateRect(owner->hWnd, NULL, FALSE);
		}
		return S_OK;
	}
	STDMETHODIMP accLocation(long* left, long* top, long* width, long* height, VARIANT child) override {
		int item;
		if (!left || !top || !width || !height)
			return E_POINTER;
		if (!resolve(child, item))
			return E_INVALIDARG;
		RECT rc;
		if (item < 0)
			GetClientRect(owner->hWnd, &rc);
		else
			rc = owner->toView(owner->items[item].rc);
		POINT corners[2] = { { rc.left, rc.top }, { rc.right, rc.bottom } };
		MapWindowPoints(owner->hWnd, NULL, corners, 2);
		*left = corners[0].x;
		*top = corners[0].y;
		*width = corners[1].x - corners[0].x;
		*height = corners[1].y - corners[0].y;
		return S_OK;
	}
	STDMETHODIMP accNavigate(long direction, VARIANT start, VARIANT* end) override {
		int item;
		if (!end)
			return E_POINTER;
		VariantInit(end);
		if (!resolve(start, item))
			return E_INVALIDARG;
		long count = (long)children().size();
		long id = item < 0 ? CHILDID_SELF : owner->accChildId(item);
		long next = 0;
		switch (direction) {
		case NAVDIR_FIRSTCHILD:
			next = item < 0 && count > 0 ? 1 : 0;
			break;
		case NAVDIR_LASTCHILD:
			next = item < 0 && count > 0 ? count : 0;
			break;
		case NAVDIR_NEXT:
		case NAVDIR_DOWN:
			next = item >= 0 && id < count ? id + 1 : 0;
			break;
		case NAVDIR_PREVIOUS:
		case NAVDIR_UP:
			next = item >= 0 && id > 1 ? id - 1 : 0;
			break;
		default:
			return E_NOTIMPL;
		}
		if (!next)
			return S_FALSE;
		setChild(end, next);
		return S_OK;
	}
	STDMETHODIMP accHitTest(long x, long y, VARIANT* hit) override {
		if (!hit)
			return E_POINTER;
		VariantInit(hit);
		if (!owner)
			return RPC_E_DISCONNECTED;
		POINT pt = { x, y };
		ScreenToClient(owner->hWnd, &pt);
		RECT client;
		GetClientRect(owner->hWnd, &client);
		if (!PtInRect(&client, pt))
			return S_FALSE;
		vector<int> list = children();
		//the last match wins: a choice sits on top of the row that holds it
		long found = CHILDID_SELF;
		for (int n = 0; n < (int)list.size(); n++) {
			RECT rc = owner->toView(owner->items[list[n]].rc);
			if (PtInRect(&rc, pt))
				found = n + 1;
		}
		setChild(hit, found);
		return S_OK;
	}
	STDMETHODIMP accDoDefaultAction(VARIANT child) override {
		int item;
		if (!resolve(child, item))
			return E_INVALIDARG;
		if (item < 0 || !acts(owner->items[item]))
			return DISP_E_MEMBERNOTFOUND;
		//a dialog may open (Remove, Reset), so the action runs after this call returns
		PostMessage(owner->hWnd, WM_SETTINGS_ACC_ACTION, (WPARAM)owner->items[item].kind, (LPARAM)owner->items[item].id);
		return S_OK;
	}
	STDMETHODIMP put_accName(VARIANT, BSTR) override { return E_NOTIMPL; }
	STDMETHODIMP put_accValue(VARIANT, BSTR) override { return E_NOTIMPL; }
};

static void dropAccessible(SettingsAccessible*& accessible) {
	if (!accessible)
		return;
	accessible->disconnect();
	accessible->Release();
	accessible = NULL;
}

//the segmented tracks only frame the choices on them, which readers see one by one
bool SettingsWindow::isAccExposed(const int& item) const {
	if (item < 0 || item >= (int)items.size())
		return false;
	int kind = items[item].kind;
	return kind != K_SEGMENT && kind != K_SUBSEG;
}

long SettingsWindow::accChildId(const int& item) const {
	if (!isAccExposed(item))
		return CHILDID_SELF;
	long id = 0;
	for (int i = 0; i <= item; i++) {
		if (isAccExposed(i))
			id++;
	}
	return id;
}

void SettingsWindow::accNotify(const DWORD& event, const int& item) {
	if (hWnd)
		NotifyWinEvent(event, hWnd, OBJID_CLIENT, accChildId(item));
}

//after an action the rows may have been laid out again: find the row by what it is
void SettingsWindow::accNotifyItem(const DWORD& event, const int& kind, const int& id) {
	for (int i = 0; i < (int)items.size(); i++) {
		if (items[i].kind == kind && items[i].id == id) {
			accNotify(event, i);
			return;
		}
	}
}

/*-------------------------------- messages --------------------------------*/

LRESULT CALLBACK SettingsWindow::windowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (uMsg == WM_NCCREATE) {
		SettingsWindow* window = (SettingsWindow*)((LPCREATESTRUCT)lParam)->lpCreateParams;
		window->hWnd = hWnd;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)window);
	}
	SettingsWindow* window = (SettingsWindow*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	if (window)
		return window->handleMessage(uMsg, wParam, lParam);
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT SettingsWindow::handleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
	POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
	switch (uMsg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		paint(hdc);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	case WM_SIZE:
		scrollTo(scrollY);
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_GETMINMAXINFO: {
		//fixed width, the height can be changed
		RECT frame = { 0, 0, s(WINDOW_WIDTH), s(MIN_WINDOW_HEIGHT) };
		adjustWindowRect(frame, dpi);
		MINMAXINFO* info = (MINMAXINFO*)lParam;
		info->ptMinTrackSize.x = info->ptMaxTrackSize.x = frame.right - frame.left;
		info->ptMinTrackSize.y = frame.bottom - frame.top;
		return 0;
	}
	case WM_DPICHANGED: {
		dpi = HIWORD(wParam);
		readTextScale();
		createFonts();
		layout();
		RECT* suggested = (RECT*)lParam;
		SetWindowPos(hWnd, NULL, suggested->left, suggested->top,
			suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
		layout();
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_SETTINGCHANGE:
	case WM_THEMECHANGED:
	case WM_SYSCOLORCHANGE:
		if (ThemeHelper::isThemeChangedMessage(uMsg, lParam))
			fillData(); //a contrast theme turns Glass off, which lays the rows out differently
		if (uMsg == WM_SETTINGCHANGE && readTextScale())
			onTextScaleChanged();
		break;
	case WM_ACTIVATE:
		//Windows sends no message of its own when Text size changes, so look again on the way back
		if (LOWORD(wParam) != WA_INACTIVE && readTextScale())
			onTextScaleChanged();
		break;
	case WM_DWMCOLORIZATIONCOLORCHANGED:
		applyTheme(); //the accent color changed
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	case WM_MOUSEMOVE: {
		if (!trackingMouse) {
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
			TrackMouseEvent(&tme);
			trackingMouse = true;
		}
		RECT track, thumb;
		if (draggingThumb) {
			if (getThumb(track, thumb)) {
				int range = (track.bottom - track.top) - (thumb.bottom - thumb.top);
				if (range > 0)
					scrollTo(dragStartScroll + (pt.y - dragStartY) * maxScroll() / range);
			}
			return 0;
		}
		bool onBar = getThumb(track, thumb) && PtInRect(&track, pt);
		if (onBar != hotScrollBar) {
			hotScrollBar = onBar;
			InvalidateRect(hWnd, NULL, FALSE);
		}
		int item = -1, part = 0;
		if (!onBar)
			hitTest(pt, item, part);
		setHot(item, part);
		return 0;
	}
	case WM_MOUSELEAVE:
		trackingMouse = false;
		hotScrollBar = false;
		setHot(-1, 0);
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_SETCURSOR:
		if (LOWORD(lParam) == HTCLIENT) {
			bool onLink = hotItem >= 0 && hotItem < (int)items.size() && (hotPart == 1 || items[hotItem].kind == K_LINK);
			bool onField = hotItem >= 0 && hotItem < (int)items.size() && items[hotItem].kind == K_HEXFIELD;
			SetCursor(LoadCursor(NULL, onLink ? IDC_HAND : onField ? IDC_IBEAM : IDC_ARROW));
			return TRUE;
		}
		break;
	case WM_MOUSEWHEEL:
		scrollTo(scrollY - GET_WHEEL_DELTA_WPARAM(wParam) * s(48) / WHEEL_DELTA);
		return 0;
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK: {
		SetFocus(hWnd);
		focusVisible = false;
		RECT track, thumb;
		if (getThumb(track, thumb) && PtInRect(&track, pt)) {
			if (PtInRect(&thumb, pt)) {
				draggingThumb = true;
				dragStartY = pt.y;
				dragStartScroll = scrollY;
				SetCapture(hWnd);
			} else {
				scrollTo(scrollY + (pt.y < thumb.top ? -1 : 1) * viewHeight() * 9 / 10);
			}
			InvalidateRect(hWnd, NULL, FALSE);
			return 0;
		}
		int item = -1, part = 0;
		hitTest(pt, item, part);
		if (capturing && (item < 0 || items[item].kind != K_HOTKEY))
			endCapture(false, 0);
		if (hexEditing >= 0 && (item < 0 || items[item].kind != K_HEXFIELD || items[item].id != hexEditing))
			endHexEdit();
		if (item >= 0) {
			pressedItem = item;
			pressedPart = part;
			SetCapture(hWnd);
		}
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_LBUTTONUP: {
		if (draggingThumb) {
			draggingThumb = false;
			ReleaseCapture();
			InvalidateRect(hWnd, NULL, FALSE);
			return 0;
		}
		if (pressedItem < 0)
			return 0;
		int pressed = pressedItem, pressedOn = pressedPart;
		pressedItem = -1;
		ReleaseCapture();
		int item = -1, part = 0;
		if (hitTest(pt, item, part) && item == pressed && part == pressedOn) {
			focusItem = item;
			focusPart = part;
			accNotify(EVENT_OBJECT_FOCUS, item);
			activate(item, part);
		}
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_CAPTURECHANGED:
		draggingThumb = false;
		pressedItem = -1;
		return 0;
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (capturing && onCaptureKey(uMsg, wParam))
			return 0;
		if (hexEditing >= 0 && onHexKey(uMsg, wParam))
			return 0;
		if (uMsg != WM_KEYDOWN)
			break;
		switch (wParam) {
		case VK_TAB:
			moveFocus(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
			return 0;
		case VK_DOWN:
		case VK_RIGHT:
			moveFocus(1);
			return 0;
		case VK_UP:
		case VK_LEFT:
			moveFocus(-1);
			return 0;
		case VK_SPACE:
		case VK_RETURN:
			if (!(lParam & 0x40000000) && focusItem >= 0) { //ignore auto-repeat
				focusVisible = true;
				activate(focusItem, focusPart);
			}
			return 0;
		case VK_ESCAPE:
			PostMessage(hWnd, WM_CLOSE, 0, 0);
			return 0;
		case VK_PRIOR:
			scrollTo(scrollY - viewHeight() * 9 / 10);
			return 0;
		case VK_NEXT:
			scrollTo(scrollY + viewHeight() * 9 / 10);
			return 0;
		case VK_HOME:
			scrollTo(0);
			return 0;
		case VK_END:
			scrollTo(maxScroll());
			return 0;
		}
		break;
	case WM_CHAR:
	case WM_SYSCHAR:
		if (capturing)
			return 0;
		if (hexEditing >= 0 && uMsg == WM_CHAR) {
			onHexKey(uMsg, wParam);
			return 0;
		}
		break;
	case WM_SETFOCUS:
		accNotify(EVENT_OBJECT_FOCUS, focusItem);
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_GETOBJECT: {
		if ((DWORD)lParam == (DWORD)OBJID_CLIENT) {
			//the reader's calls arrive through COM; this thread may never have needed it before
			static HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
			(void)com;
			if (!accessible)
				accessible = new SettingsAccessible(this);
			return LresultFromObject(IID_IAccessible, wParam, (IAccessible*)accessible);
		}
		break;
	}
	case WM_SETTINGS_ACC_ACTION:
		//a reader's default action: focus the row and use it like Space would
		for (int i = 0; i < (int)items.size(); i++) {
			if (items[i].kind == (int)wParam && items[i].id == (int)lParam) {
				int part = items[i].kind == K_HOTKEY ? 1 : 0;
				if (!isInteractive(i, part))
					break;
				focusItem = i;
				focusPart = part;
				focusVisible = true;
				ensureVisible(i);
				accNotify(EVENT_OBJECT_FOCUS, i);
				activate(i, part);
				break;
			}
		}
		return 0;
	case WM_KILLFOCUS:
		endCapture(false, 0);
		endHexEdit();
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_CLOSE:
		//the main message loop deletes this window later
		AppDelegate::getInstance()->closeSettingsWindow();
		return 0;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}
