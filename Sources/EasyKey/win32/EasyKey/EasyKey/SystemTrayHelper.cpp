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
#include "SystemTrayHelper.h"
#include "AppDelegate.h"
#include "ThemeHelper.h"
#include "Updater.h"
#include "EasyKeyManager.h"
#include "TrayGlyph.h"
#include "GameCandidateFinder.h"
#include "../../../app-core/TrayMenuModel.h"
#include <commdlg.h>
#include <cmath>

#define WM_TRAYMESSAGE (WM_USER + 1)
#ifndef WM_DWMCOLORIZATIONCOLORCHANGED
#define WM_DWMCOLORIZATIONCOLORCHANGED 0x0320
#endif
#define TRAY_ICONUID 100
#define TIMER_TRAY_CLICK 1

#define POPUP_VIET_ON_OFF 900
#define POPUP_MIXED 901
#define POPUP_ENGLISH 902

#define POPUP_TELEX 910
#define POPUP_VNI 911
#define POPUP_SIMPLE_TELEX 912

#define POPUP_UNICODE 930
#define POPUP_TCVN3 931
#define POPUP_VNI_WINDOWS 932
#define POPUP_UNICODE_COMPOUND 933
#define POPUP_VN_LOCALE_1258 934

#define POPUP_GAME_MODE 960
#define POPUP_GAME_CANDIDATE_1 961
#define POPUP_GAME_CANDIDATE_2 962
#define POPUP_GAME_CANDIDATE_3 963
#define POPUP_GAME_BROWSE 964
#define POPUP_EXCLUDE_APP 966
#define POPUP_GAME_SAVED_BASE 2100
#define POPUP_MACRO_TABLE 970
#define POPUP_CONVERT_TOOL 980
#define POPUP_CHECK_UPDATE 990
#define POPUP_CONTROL_PANEL 1000
#define POPUP_EASYKEY_EXIT 2000

#define MODIFY_MENU(MENU, COMMAND, DATA) ModifyMenu(MENU, COMMAND, \
											MF_BYCOMMAND | (DATA ? MF_CHECKED : MF_UNCHECKED), \
											COMMAND, \
											menuText(COMMAND));

static HMENU popupMenu;
static HMENU menuInputType;
static HMENU menuCodeTable;
static HMENU menuGameMode;
static std::vector<GameWindowCandidate> _trayCandidates;

static NOTIFYICONDATA nid;

static LPCTSTR menuText(const UINT& command) {
	switch (command) {
	case POPUP_VIET_ON_OFF: return TR("Tiếng Việt", "Vietnamese");
	case POPUP_MIXED: return TR("Anh-Việt", "Mixed");
	case POPUP_ENGLISH: return TR("Tiếng Anh", "English");
	case POPUP_TELEX: return _T("Telex");
	case POPUP_VNI: return _T("VNI");
	case POPUP_SIMPLE_TELEX: return _T("Simple Telex");
	case POPUP_UNICODE: return _T("Unicode");
	case POPUP_TCVN3: return _T("TCVN3 (ABC)");
	case POPUP_VNI_WINDOWS: return _T("VNI Windows");
	case POPUP_UNICODE_COMPOUND: return TR("Unicode tổ hợp", "Unicode combining");
	case POPUP_VN_LOCALE_1258: return _T("CP 1258");
	case POPUP_MACRO_TABLE: return TR("Bảng gõ tắt…", "Shortcut list…");
	case POPUP_CONVERT_TOOL: return TR("Công cụ chuyển mã…", "Convert text…");
	case POPUP_CHECK_UPDATE: return TR("Kiểm tra cập nhật…", "Check for updates…");
	case POPUP_CONTROL_PANEL: return TR("Cài đặt…", "Settings…");
	case POPUP_EASYKEY_EXIT: return TR("Thoát EasyKey Legacy", "Quit EasyKey Legacy");
	}
	return _T("");
}

static void updateGameItem(const string& exe);
static void updateExcludeItem(const string& exe);

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	static UINT taskbarCreated;

	switch (message) {
	case WM_CREATE:
		taskbarCreated = RegisterWindowMessage(_T("TaskbarCreated"));
		break;
	case WM_SETTINGCHANGE:
		//taskbar switched between light and dark
		if (ThemeHelper::isThemeChangedMessage(message, lParam)) {
			ThemeHelper::applyMenuTheme();
			SystemTrayHelper::updateData();
		}
		return DefWindowProc(hWnd, message, wParam, lParam);
	case WM_APP + 7:
		DestroyIcon((HICON)lParam); //an icon the tray no longer shows
		break;
	case WM_DPICHANGED:
	case WM_DISPLAYCHANGE:
		//the screen scale changed: draw the icon again at the new size
		SystemTrayHelper::updateData();
		return DefWindowProc(hWnd, message, wParam, lParam);
	case WM_DWMCOLORIZATIONCOLORCHANGED:
		//the Windows accent changed
		SystemTrayHelper::updateData();
		break;
	case WM_USER+2019:
		AppDelegate::getInstance()->onControlPanel();
		break;
	case WM_TIMER:
		//a single click: no second one came, go to the next typing mode
		if (wParam == TIMER_TRAY_CLICK) {
			KillTimer(hWnd, TIMER_TRAY_CLICK);
			AppDelegate::getInstance()->onNextTypingMode();
			SystemTrayHelper::updateData();
		}
		break;
	case WM_TRAYMESSAGE: {
		//a double click opens Settings without switching twice on the way
		static bool doubleClicked = false;
		if (lParam == WM_LBUTTONDBLCLK) {
			KillTimer(hWnd, TIMER_TRAY_CLICK);
			doubleClicked = true;
			AppDelegate::getInstance()->onControlPanel();
		}
		if (lParam == WM_LBUTTONUP) {
			if (doubleClicked)
				doubleClicked = false;
			else
				SetTimer(hWnd, TIMER_TRAY_CLICK, GetDoubleClickTime(), NULL);
		} else if (lParam == WM_RBUTTONDOWN) {
			POINT curPoint;
			GetCursorPos(&curPoint);
			string gameApp = EasyKeyHelper::getLastStableAppExecuteName(); //the app the user came from
			updateGameItem(gameApp);
			updateExcludeItem(gameApp);
			SetForegroundWindow(hWnd);
			UINT commandId = TrackPopupMenu(
				popupMenu,
				TPM_RETURNCMD | TPM_NONOTIFY,
				curPoint.x,
				curPoint.y,
				0,
				hWnd,
				NULL
			);
			switch (commandId) {
			case POPUP_VIET_ON_OFF:
				AppDelegate::getInstance()->setTypingMode(1);
				break;
			case POPUP_MIXED:
				AppDelegate::getInstance()->setTypingMode(2);
				break;
			case POPUP_ENGLISH:
				AppDelegate::getInstance()->setTypingMode(0);
				break;
			case POPUP_GAME_MODE: {
				bool on = !isGameApp(gameApp);
				setGameApp(gameApp, on);
				wstring app = utf8ToWideString(gameApp);
				if (on)
					AppDelegate::getInstance()->showNotice(TR("Đã bật chế độ game", "Game mode on"),
						app + TR(": bấm Enter để chat tiếng Việt", ": press Enter to chat in Vietnamese"));
				else
					AppDelegate::getInstance()->showNotice(TR("Đã tắt chế độ game", "Game mode off"), app);
				break;
			}
			case POPUP_EXCLUDE_APP: {
				bool on = !isExcludedApp(gameApp);
				setExcludedApp(gameApp, on);
				wstring app = utf8ToWideString(gameApp);
				if (on)
					AppDelegate::getInstance()->showNotice(TR("Đã tắt bộ gõ trong ứng dụng", "Typing turned off in the app"),
						app + TR(": phím đi thẳng vào ứng dụng, không bỏ dấu", ": keys go straight to the app, no accents"));
				else
					AppDelegate::getInstance()->showNotice(TR("Đã bật lại bộ gõ trong ứng dụng", "Typing back on in the app"), app);
				break;
			}
			case POPUP_GAME_CANDIDATE_1:
			case POPUP_GAME_CANDIDATE_2:
			case POPUP_GAME_CANDIDATE_3: {
				size_t idx = commandId - POPUP_GAME_CANDIDATE_1;
				if (idx < _trayCandidates.size()) {
					const auto& cand = _trayCandidates[idx];
					if (cand.lockedByPrivilege) {
						AppDelegate::getInstance()->showNotice(
							TR("Cần quyền Admin", "Admin required"),
							TR("Game đang chạy quyền Admin. Cần chạy EasyKey Legacy quyền Admin để hỗ trợ.",
							   "The game is running as Admin. EasyKey Legacy must run as Admin to support it."));
					} else {
						bool on = !isGameApp(cand.exeBaseName);
						setGameApp(cand.exeBaseName, on, cand.hwnd);
						wstring app = utf8ToWideString(cand.exeBaseName);
						if (on)
							AppDelegate::getInstance()->showNotice(TR("Đã bật chế độ game", "Game mode on"),
								app + TR(": bấm Enter để chat tiếng Việt", ": press Enter to chat in Vietnamese"));
						else
							AppDelegate::getInstance()->showNotice(TR("Đã tắt chế độ game", "Game mode off"), app);
					}
				}
				break;
			}
			case POPUP_GAME_BROWSE: {
				static const wchar_t kExeFilterVi[] = L"Tệp thực thi (*.exe)\0*.exe\0Mọi tệp (*.*)\0*.*\0\0";
				static const wchar_t kExeFilterEn[] = L"Executable files (*.exe)\0*.exe\0All files (*.*)\0*.*\0\0";
				OPENFILENAME ofn = { sizeof(ofn) };
				TCHAR file[MAX_PATH] = { 0 };
				ofn.hwndOwner = hWnd;
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrFilter = (vLanguage == 0) ? kExeFilterVi : kExeFilterEn;
				ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
				if (GetOpenFileName(&ofn)) {
					LPCTSTR slash = _tcsrchr(file, '\\');
					if (!slash)
						slash = _tcsrchr(file, '/');
					wstring baseNameW = slash ? slash + 1 : file;
					if (baseNameW.empty() || baseNameW.length() > MAX_PATH)
						break;
					bool hasControlChar = false;
					for (wchar_t ch : baseNameW) {
						if (ch < 32 || ch == 127) {
							hasControlChar = true;
							break;
						}
					}
					if (hasControlChar)
						break;
					if (baseNameW.length() > 4 &&
						baseNameW.find(L'\\') == wstring::npos &&
						baseNameW.find(L'/') == wstring::npos) {
						wstring ext = baseNameW.substr(baseNameW.length() - 4);
						if (_wcsicmp(ext.c_str(), L".exe") == 0) {
							string exeName = wideStringToUtf8(baseNameW);
							setGameApp(exeName, true);
							AppDelegate::getInstance()->showNotice(
								TR("Đã thêm game", "Game added"),
								baseNameW + TR(": Lưu ý chọn file thực thi của trận đấu, không chọn launcher",
											   ": Note: Select match binary, not launcher"));
						}
					}
				}
				break;
			}
			case POPUP_MACRO_TABLE:
				AppDelegate::getInstance()->onMacroTable();
				break;
			case POPUP_CONVERT_TOOL:
				AppDelegate::getInstance()->onConvertTool();
				break;
			case POPUP_TELEX:
				AppDelegate::getInstance()->onInputType(0);
				break;
			case POPUP_VNI:
				AppDelegate::getInstance()->onInputType(1);
				break;
			case POPUP_SIMPLE_TELEX:
				AppDelegate::getInstance()->onInputType(2);
				break;
			case POPUP_UNICODE:
				AppDelegate::getInstance()->onTableCode(0);
				break;
			case POPUP_TCVN3:
				AppDelegate::getInstance()->onTableCode(1);
				break;
			case POPUP_VNI_WINDOWS:
				AppDelegate::getInstance()->onTableCode(2);
				break;
			case POPUP_UNICODE_COMPOUND:
				AppDelegate::getInstance()->onTableCode(3);
				break;
			case POPUP_VN_LOCALE_1258:
				AppDelegate::getInstance()->onTableCode(4);
				break;
			case POPUP_CHECK_UPDATE:
				AppDelegate::getInstance()->onTrayCheckForUpdates();
				break;
			case POPUP_CONTROL_PANEL:
				AppDelegate::getInstance()->onControlPanel();
				break;
			case POPUP_EASYKEY_EXIT:
				AppDelegate::getInstance()->onEasyKeyExit();
				break;
			default:
				if (commandId >= POPUP_GAME_SAVED_BASE && commandId < POPUP_GAME_SAVED_BASE + 100) {
					size_t idx = commandId - POPUP_GAME_SAVED_BASE;
					vector<string> apps = getGameApps();
					if (idx < apps.size()) {
						setGameApp(apps[idx], false);
						AppDelegate::getInstance()->showNotice(TR("Đã tắt chế độ game", "Game mode off"), utf8ToWideString(apps[idx]));
					}
				}
				break;
			}
			SystemTrayHelper::updateData();
		}
	}
	break;
	default:
		// if the taskbar is restarted, add the system tray icon again
		if (message == taskbarCreated) {
			Shell_NotifyIcon(NIM_ADD, &nid);
		}
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

HWND SystemTrayHelper::createFakeWindow(const HINSTANCE & hIns) {
	//create fake window
	WNDCLASSEXW wcex;
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = 0;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hIns;
	wcex.hIcon = LoadIcon(hIns, MAKEINTRESOURCE(IDI_APP_ICON));
	wcex.hCursor = NULL;
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = NULL;
	wcex.lpszClassName = APP_CLASS;
	wcex.hIconSm = NULL;
	RegisterClassExW(&wcex);
	HWND hWnd = CreateWindowW(APP_CLASS, _T(""), WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hIns, nullptr);
	if (!hWnd) {
		return NULL;
	}
	ShowWindow(hWnd, 0);
	UpdateWindow(hWnd);
	return hWnd;
}

void SystemTrayHelper::createPopupMenu() {
	if (popupMenu)
		DestroyMenu(popupMenu); //submenus go with it
	popupMenu = CreatePopupMenu();
	for (const TrayModeRow& row : trayModeRows(vLanguage, vMixedEnglish, vTwoModesOnly, true)) {
		const UINT command = row.mode == 1 ? POPUP_VIET_ON_OFF : row.mode == 2 ? POPUP_MIXED : POPUP_ENGLISH;
		AppendMenu(popupMenu, MF_STRING, command, menuText(command));
	}
	AppendMenu(popupMenu, MF_SEPARATOR, 0, 0);

	menuInputType = CreatePopupMenu();
	AppendMenu(menuInputType, MF_UNCHECKED, POPUP_TELEX, menuText(POPUP_TELEX));
	AppendMenu(menuInputType, MF_UNCHECKED, POPUP_VNI, menuText(POPUP_VNI));
	AppendMenu(menuInputType, MF_UNCHECKED, POPUP_SIMPLE_TELEX, menuText(POPUP_SIMPLE_TELEX));
	AppendMenu(popupMenu, MF_POPUP, (UINT_PTR)menuInputType, TR("Kiểu gõ", "Input method"));

	menuCodeTable = CreatePopupMenu();
	//same order as the settings window, CP 1258 is added by updateData only while it is in use
	AppendMenu(menuCodeTable, MF_UNCHECKED, POPUP_UNICODE, menuText(POPUP_UNICODE));
	AppendMenu(menuCodeTable, MF_UNCHECKED, POPUP_UNICODE_COMPOUND, menuText(POPUP_UNICODE_COMPOUND));
	AppendMenu(menuCodeTable, MF_UNCHECKED, POPUP_TCVN3, menuText(POPUP_TCVN3));
	AppendMenu(menuCodeTable, MF_UNCHECKED, POPUP_VNI_WINDOWS, menuText(POPUP_VNI_WINDOWS));
	AppendMenu(popupMenu, MF_POPUP, (UINT_PTR)menuCodeTable, TR("Bảng mã", "Character encoding"));
	menuGameMode = CreatePopupMenu();
	AppendMenu(popupMenu, MF_POPUP, (UINT_PTR)menuGameMode, TR("Chế độ game", "Game mode"));
	//text and check are set by updateExcludeItem when the menu opens
	AppendMenu(popupMenu, MF_STRING | MF_GRAYED, POPUP_EXCLUDE_APP, TR("Tắt bộ gõ trong ứng dụng này", "Turn off typing in this app"));
	AppendMenu(popupMenu, MF_SEPARATOR, 0, 0);

	//text only, checkmarks show what is in use
	AppendMenu(popupMenu, MF_STRING, POPUP_MACRO_TABLE, menuText(POPUP_MACRO_TABLE));
	AppendMenu(popupMenu, MF_STRING, POPUP_CONVERT_TOOL, menuText(POPUP_CONVERT_TOOL));
	AppendMenu(popupMenu, MF_STRING, POPUP_CONTROL_PANEL, menuText(POPUP_CONTROL_PANEL));
	AppendMenu(popupMenu, MF_SEPARATOR, 0, 0);
	AppendMenu(popupMenu, MF_STRING, POPUP_CHECK_UPDATE, menuText(POPUP_CHECK_UPDATE));
	AppendMenu(popupMenu, MF_STRING, POPUP_EASYKEY_EXIT, menuText(POPUP_EASYKEY_EXIT));

	SetMenuDefaultItem(popupMenu, POPUP_CONTROL_PANEL, false);
}

typedef UINT(WINAPI *GetDpiForWindowFunc)(HWND);
typedef int(WINAPI *GetSystemMetricsForDpiFunc)(int, UINT);

//the size the taskbar shows tray icons at, for the DPI of the screen it is on now
static int trayIconSize() {
	//both only exist on Windows 10 1607 and later
	static GetDpiForWindowFunc getDpiForWindow =
		(GetDpiForWindowFunc)GetProcAddress(GetModuleHandle(_T("user32.dll")), "GetDpiForWindow");
	static GetSystemMetricsForDpiFunc getSystemMetricsForDpi =
		(GetSystemMetricsForDpiFunc)GetProcAddress(GetModuleHandle(_T("user32.dll")), "GetSystemMetricsForDpi");
	HWND taskbar = FindWindow(_T("Shell_TrayWnd"), NULL);
	UINT dpi = getDpiForWindow && taskbar ? getDpiForWindow(taskbar) : 0;
	if (dpi > 0 && getSystemMetricsForDpi)
		return getSystemMetricsForDpi(SM_CXSMICON, dpi);
	return GetSystemMetrics(SM_CXSMICON);
}

//the tray glyph drawn for this exact size, a tile shading from tileTopColor at its top to tileColor at its
//bottom, with the letter in its own color; in mixed mode the tile is a ring in the tile colors, its hollow
//takes englishColor and the V on it englishLetterColor. With glass (the windows set to Glass) the tile is
//drawn as frosted glass instead, see shadeTrayGlass. The caller destroys it
static HICON createTrayIcon(const int& size, const int& letters, const COLORREF& tileTopColor, const COLORREF& tileColor,
							const COLORREF& letterColor, const COLORREF& englishColor, const COLORREF& englishLetterColor,
							const bool& glass, const bool& darkTaskbar) {
	vector<BYTE> tile, letter, english, englishLetter;
	int tileTop, tileBottom;
	drawTrayGlyph(size, letters, tile, letter, english, englishLetter, tileTop, tileBottom);
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
	bmi.bmiHeader.biWidth = size;
	bmi.bmiHeader.biHeight = -size;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	vector<DWORD> pixels((size_t)size * size);
	if (glass) {
		auto rgb = [](const COLORREF& c) { return ((uint32_t)GetRValue(c) << 16) | ((uint32_t)GetGValue(c) << 8) | GetBValue(c); };
		vector<uint32_t> shaded;
		shadeTrayGlass(size, letters, { rgb(tileColor), rgb(letterColor), rgb(englishColor), rgb(englishLetterColor) }, darkTaskbar, shaded);
		for (int i = 0; i < size * size; i++)
			pixels[i] = shaded[i]; //straight alpha, as icons take it
	}
	for (int i = 0; !glass && i < size * size; i++) {
		//icons take straight, not premultiplied, alpha: each part colors its share of what the tile covers
		int t = tile[i];
		if (t == 0) {
			pixels[i] = 0;
			continue;
		}
		int g = tileBottom > tileTop + 1 ? (i / size - tileTop) * 255 / (tileBottom - tileTop - 1) : 255;
		g = g < 0 ? 0 : g > 255 ? 255 : g;
		int l = letter[i], en = english[i], el = englishLetter[i];
		int plain = t - l - en - el;
		if (plain < 0)
			plain = 0;
		int total = plain + l + en + el;
		auto channel = [&](const int& top, const int& bottom, const int& onLetter, const int& onEnglish, const int& onEnglishLetter) {
			int shade = (top * (255 - g) + bottom * g + 127) / 255;
			return (DWORD)((shade * plain + onLetter * l + onEnglish * en + onEnglishLetter * el + total / 2) / total);
		};
		pixels[i] = ((DWORD)t << 24) |
			(channel(GetRValue(tileTopColor), GetRValue(tileColor), GetRValue(letterColor), GetRValue(englishColor), GetRValue(englishLetterColor)) << 16) |
			(channel(GetGValue(tileTopColor), GetGValue(tileColor), GetGValue(letterColor), GetGValue(englishColor), GetGValue(englishLetterColor)) << 8) |
			channel(GetBValue(tileTopColor), GetBValue(tileColor), GetBValue(letterColor), GetBValue(englishColor), GetBValue(englishLetterColor));
	}
	HDC dc = GetDC(NULL);
	ICONINFO info = {};
	info.fIcon = TRUE;
	info.hbmColor = CreateDIBitmap(dc, &bmi.bmiHeader, CBM_INIT, pixels.data(), &bmi, DIB_RGB_COLORS);
	info.hbmMask = CreateBitmap(size, size, 1, 1, NULL);
	HICON icon = info.hbmColor && info.hbmMask ? CreateIconIndirect(&info) : NULL;
	if (info.hbmColor) DeleteObject(info.hbmColor);
	if (info.hbmMask) DeleteObject(info.hbmMask);
	ReleaseDC(NULL, dc);
	return icon;
}

//the green "update available" arrow, in a unit square: a head on top of a stem
static bool insideUpArrow(const float& x, const float& y) {
	if (y >= 0.08f && y <= 0.56f) //head, widest at its base
		return fabsf(x - 0.5f) <= (y - 0.08f) / 0.48f * 0.46f;
	return y > 0.56f && y <= 0.96f && x >= 0.32f && x <= 0.68f; //stem
}

//how much of a pixel the arrow covers, 0..1, sampled 4x4
static float upArrowCoverage(const int& px, const int& py, const int& size) {
	int hits = 0;
	for (int sy = 0; sy < 4; sy++)
		for (int sx = 0; sx < 4; sx++)
			hits += insideUpArrow((px + (sx + 0.5f) / 4) / size, (py + (sy + 0.5f) / 4) / size) ? 1 : 0;
	return hits / 16.0f;
}

//lays the glowing green arrow over width x height premultiplied pixels (b, g, r, a as 0..1),
//the arrow in the arrowSize square at (left, top): a soft green light around it, then the arrow
//shading from a light green at the tip to a deeper one at the foot
static void drawGlowingArrow(vector<float>& pixels, const int& width, const int& height, const int& left, const int& top,
							 const int& arrowSize, const COLORREF& tipColor, const COLORREF& footColor,
							 const COLORREF& glowColor, const float& glowStrength) {
	vector<float> arrow((size_t)width * height, 0);
	for (int y = 0; y < arrowSize; y++)
		for (int x = 0; x < arrowSize; x++)
			if (left + x >= 0 && left + x < width && top + y >= 0 && top + y < height)
				arrow[(top + y) * width + left + x] = upArrowCoverage(x, y, arrowSize);

	//the glow: the arrow blurred with a gaussian, stronger so it hugs the edge before it fades
	float sigma = arrowSize * 0.12f;
	if (sigma < 0.7f)
		sigma = 0.7f;
	int reach = (int)ceilf(sigma * 2.5f);
	vector<float> kernel(2 * reach + 1);
	float sum = 0;
	for (int i = -reach; i <= reach; i++)
		sum += kernel[i + reach] = expf(-(i * i) / (2 * sigma * sigma));
	for (float& k : kernel)
		k /= sum;
	vector<float> across((size_t)width * height, 0), glow((size_t)width * height, 0);
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			for (int i = -reach; i <= reach; i++)
				if (x + i >= 0 && x + i < width)
					across[y * width + x] += arrow[y * width + x + i] * kernel[i + reach];
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			for (int i = -reach; i <= reach; i++)
				if (y + i >= 0 && y + i < height)
					glow[y * width + x] += across[(y + i) * width + x] * kernel[i + reach];

	auto over = [&](float* pixel, const COLORREF& color, const float& alpha) {
		pixel[0] = GetBValue(color) / 255.0f * alpha + pixel[0] * (1 - alpha);
		pixel[1] = GetGValue(color) / 255.0f * alpha + pixel[1] * (1 - alpha);
		pixel[2] = GetRValue(color) / 255.0f * alpha + pixel[2] * (1 - alpha);
		pixel[3] = alpha + pixel[3] * (1 - alpha);
	};
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int i = y * width + x;
			float light = glow[i] * 1.6f > 1 ? 1 : glow[i] * 1.6f;
			if (light > 0)
				over(&pixels[i * 4], glowColor, light * glowStrength);
			if (arrow[i] > 0) {
				float t = (y - top) / (float)(arrowSize > 1 ? arrowSize - 1 : 1);
				t = t < 0 ? 0 : t > 1 ? 1 : t;
				auto shade = [&](const int& a, const int& b) { return (int)(a * (1 - t) + b * t + 0.5f); };
				over(&pixels[i * 4], RGB(shade(GetRValue(tipColor), GetRValue(footColor)), shade(GetGValue(tipColor), GetGValue(footColor)),
					shade(GetBValue(tipColor), GetBValue(footColor))), arrow[i]);
			}
		}
	}
}

//how much of a pixel the recording dot covers, 0..1, sampled 4x4: a filled
//circle in the unit square, the "recording" signal while the key log is open
static float recordingDotCoverage(const int& px, const int& py, const int& size) {
	int hits = 0;
	for (int sy = 0; sy < 4; sy++)
		for (int sx = 0; sx < 4; sx++) {
			float x = (px + (sx + 0.5f) / 4) / size - 0.5f;
			float y = (py + (sy + 0.5f) / 4) / size - 0.5f;
			hits += x * x + y * y <= 0.42f * 0.42f ? 1 : 0;
		}
	return hits / 16.0f;
}

//lays the red recording dot over premultiplied pixels, in the dotSize square
//at (left, top): a white ring so it reads on any tile color, red inside
static void drawRecordingDot(vector<float>& pixels, const int& width, const int& height, const int& left, const int& top,
							 const int& dotSize) {
	for (int y = 0; y < dotSize; y++)
		for (int x = 0; x < dotSize; x++) {
			if (left + x < 0 || left + x >= width || top + y < 0 || top + y >= height)
				continue;
			float coverage = recordingDotCoverage(x, y, dotSize);
			if (coverage <= 0)
				continue;
			float dx = (x + 0.5f) / dotSize - 0.5f, dy = (y + 0.5f) / dotSize - 0.5f;
			bool ring = dx * dx + dy * dy > 0.30f * 0.30f;
			float* p = &pixels[((top + y) * width + left + x) * 4];
			float r = ring ? 1.0f : 0xE8 / 255.0f, g = ring ? 1.0f : 0x11 / 255.0f, b = ring ? 1.0f : 0x23 / 255.0f;
			p[0] = b * coverage + p[0] * (1 - coverage);
			p[1] = g * coverage + p[1] * (1 - coverage);
			p[2] = r * coverage + p[2] * (1 - coverage);
			p[3] = coverage + p[3] * (1 - coverage);
		}
}

//source with a badge in its top right corner: the glowing green up arrow
//for an update, or the red recording dot while the key log is open. The
//security signal wins over the convenience one, so the caller picks the dot
//whenever the log is open. The caller destroys the result.
static HICON withBadge(const HICON& source, const bool& recordingDot) {
	ICONINFO info;
	if (!GetIconInfo(source, &info))
		return NULL;
	BITMAP bm = {};
	GetObject(info.hbmColor, sizeof(bm), &bm);
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
	bmi.bmiHeader.biWidth = bm.bmWidth;
	bmi.bmiHeader.biHeight = -bm.bmHeight;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	int count = bm.bmWidth * bm.bmHeight;
	vector<DWORD> pixels(count);
	HDC dc = GetDC(NULL);
	HICON result = NULL;
	if (GetDIBits(dc, info.hbmColor, 0, bm.bmHeight, pixels.data(), &bmi, DIB_RGB_COLORS)) {
		//icons take straight, not premultiplied, alpha: premultiply, draw, and back
		vector<float> layer(count * 4);
		for (int i = 0; i < count; i++) {
			float a = (pixels[i] >> 24) / 255.0f;
			layer[i * 4] = (pixels[i] & 0xFF) / 255.0f * a;
			layer[i * 4 + 1] = ((pixels[i] >> 8) & 0xFF) / 255.0f * a;
			layer[i * 4 + 2] = ((pixels[i] >> 16) & 0xFF) / 255.0f * a;
			layer[i * 4 + 3] = a;
		}
		if (recordingDot) {
			int size = bm.bmWidth * 7 / 16 + 1;
			drawRecordingDot(layer, bm.bmWidth, bm.bmHeight, bm.bmWidth - size, 0, size);
		} else {
			//bright on a dark taskbar; a deeper green keeps its edge on a light one, where a glow shows less
			bool dark = ThemeHelper::isTaskbarDarkMode();
			int size = bm.bmWidth * 7 / 16 + 1;
			drawGlowingArrow(layer, bm.bmWidth, bm.bmHeight, bm.bmWidth - size, 0, size,
				dark ? RGB(0x86, 0xEF, 0xAC) : RGB(0x4A, 0xDE, 0x80), dark ? RGB(0x22, 0xC5, 0x5E) : RGB(0x16, 0xA3, 0x4A),
				dark ? RGB(0x4A, 0xDE, 0x80) : RGB(0x22, 0xC5, 0x5E), dark ? 0.85f : 0.7f);
		}
		for (int i = 0; i < count; i++) {
			float a = layer[i * 4 + 3];
			auto channel = [&](const int& c) { return a > 0 ? (DWORD)(layer[i * 4 + c] / a * 255 + 0.5f) : 0; };
			pixels[i] = ((DWORD)(a * 255 + 0.5f) << 24) | (channel(2) << 16) | (channel(1) << 8) | channel(0);
		}
		ICONINFO badged = {};
		badged.fIcon = TRUE;
		badged.hbmColor = CreateDIBitmap(dc, &bmi.bmiHeader, CBM_INIT, pixels.data(), &bmi, DIB_RGB_COLORS);
		badged.hbmMask = CreateBitmap(bm.bmWidth, bm.bmHeight, 1, 1, NULL);
		if (badged.hbmColor && badged.hbmMask)
			result = CreateIconIndirect(&badged);
		if (badged.hbmColor) DeleteObject(badged.hbmColor);
		if (badged.hbmMask) DeleteObject(badged.hbmMask);
	}
	ReleaseDC(NULL, dc);
	DeleteObject(info.hbmColor);
	DeleteObject(info.hbmMask);
	return result;
}

//the glowing green arrow for the update item of the tray menu, premultiplied as menus want
static HBITMAP updateArrowBitmap() {
	int size = GetSystemMetrics(SM_CXMENUCHECK);
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
	bmi.bmiHeader.biWidth = size;
	bmi.bmiHeader.biHeight = -size;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	void* bits = NULL;
	HBITMAP bitmap = CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (!bitmap)
		return NULL;
	//the menu follows the app theme, not the taskbar: the middle greens read on both
	vector<float> layer((size_t)size * size * 4, 0);
	int inset = size / 6, arrowSize = size - 2 * inset;
	drawGlowingArrow(layer, size, size, inset, inset, arrowSize,
		RGB(0x4A, 0xDE, 0x80), RGB(0x16, 0xA3, 0x4A), RGB(0x22, 0xC5, 0x5E), 0.75f);
	DWORD* pixels = (DWORD*)bits;
	for (int i = 0; i < size * size; i++) {
		auto channel = [&](const int& c) { return (DWORD)(layer[i * 4 + c] * 255 + 0.5f); };
		pixels[i] = (channel(3) << 24) | (channel(2) << 16) | (channel(1) << 8) | channel(0);
	}
	return bitmap;
}

static void loadTrayIcon() {
	static HICON glyph = NULL, badged = NULL;
	//a solid tile drawn for the size the taskbar wants, so no scaling blurs it:
	//V (when mixed, on a hollow tile with only its ring filled) on the key cap of the app icon in the accent color in Vietnamese mode, a white E on the same tile in grey in English mode
	bool darkTaskbar = ThemeHelper::isTaskbarDarkMode();
	COLORREF tileTopColor, tileColor, letterColor;
	if (vLanguage) {
		//the accent of light mode is the deep one, white text on it reads on either taskbar;
		//the top is a little lighter, like the gradient of the app icon
		tileColor = ThemeHelper::getAccentColor(false, false);
		auto lighter = [](const int& c) { return c + (255 - c) * 18 / 100; };
		tileTopColor = RGB(lighter(GetRValue(tileColor)), lighter(GetGValue(tileColor)), lighter(GetBValue(tileColor)));
		letterColor = RGB(0xFF, 0xFF, 0xFF);
		lstrcpyn(nid.szTip, (!vTwoModesOnly && vMixedEnglish) ? TR("EasyKey Legacy: đang gõ Anh-Việt", "EasyKey Legacy: typing Mixed") :
			TR("EasyKey Legacy: đang gõ tiếng Việt", "EasyKey Legacy: typing Vietnamese"), 128);
	}
	else {
		//white on grey, built like the V tile. A dark E on a white tile had the color of a dark taskbar and
		//looked like a hole beside the raised white V. White reads at 4.8:1 or more on these greys
		tileTopColor = RGB(0x6B, 0x72, 0x80);
		tileColor = RGB(0x56, 0x5D, 0x6B);
		letterColor = RGB(0xFF, 0xFF, 0xFF);
		lstrcpyn(nid.szTip, TR("EasyKey Legacy: đang gõ tiếng Anh", "EasyKey Legacy: typing English"), 128);
	}
	//mixed mode: a hollow tile, the V of Vietnamese on it with only its ring filled. Ring and V take the accent
	//that reads on the taskbar (the deep one on a light taskbar, the light one on a dark taskbar), the hollow
	//is white on a light taskbar and near black on a dark one
	COLORREF englishColor = RGB(0xFF, 0xFF, 0xFF), englishLetterColor = 0;
	if (TYPING_MODE == 2) {
		tileTopColor = tileColor = englishLetterColor = ThemeHelper::getAccentColor(darkTaskbar, false);
		englishColor = darkTaskbar ? RGB(0x1C, 0x1C, 0x1C) : RGB(0xFF, 0xFF, 0xFF);
	}
	HICON previous = glyph, previousBadged = badged;
	//Glass for the windows frosts the tray tile too; a contrast theme keeps it solid
	bool glass = vSurfaceStyle == ThemeHelper::SURFACE_GLASS && !ThemeHelper::isHighContrast();
	glyph = createTrayIcon(trayIconSize(), TYPING_MODE == 2 ? TRAY_GLYPH_EV : vLanguage ? TRAY_GLYPH_V : TRAY_GLYPH_E, tileTopColor, tileColor, letterColor,
		englishColor, englishLetterColor, glass, darkTaskbar);
	nid.hIcon = glyph;
	//the key log is open: a red recording dot, which outranks the update
	//arrow. The dot mirrors the real file state, so it goes out with the
	//sentinel when the TTL stops the log.
	const string& update = Updater::availableVersion();
	bool logging = isDebugKeyLogOpen();
	badged = logging ? withBadge(nid.hIcon, true) : update.empty() ? NULL : withBadge(nid.hIcon, false);
	if (badged)
		nid.hIcon = badged;
	if (logging || !update.empty()) {
		wstring tip = nid.szTip;
		if (logging)
			tip += TR(" · đang ghi nhật ký phím", " · key log on");
		if (!update.empty())
			tip += TR(" · có bản ", " · version ") + utf8ToWideString(update) + TR("", " is out");
		lstrcpyn(nid.szTip, tip.c_str(), 128);
	}
	//the tray copies the icon, so the old one can go once the new one is set
	if (previous)
		PostMessage(nid.hWnd, WM_APP + 7, 0, (LPARAM)previous);
	if (previousBadged)
		PostMessage(nid.hWnd, WM_APP + 7, 0, (LPARAM)previousBadged);
}

// The "turn off typing in <app>" row, for the app the user came from. Password
// managers are on it from the start (app-core/ExcludedApps), so it shows checked there
static void updateExcludeItem(const string& exe) {
	if (!popupMenu)
		return;
	bool known = EasyKeyHelper::isRealApp(exe);
	wstring text = known ? TR("Tắt bộ gõ trong ", "Turn off typing in ") + utf8ToWideString(exe)
		: wstring(TR("Tắt bộ gõ trong ứng dụng này", "Turn off typing in this app"));
	ModifyMenu(popupMenu, POPUP_EXCLUDE_APP, MF_BYCOMMAND | MF_STRING
		| (known ? MF_ENABLED : MF_GRAYED) | (known && isExcludedApp(exe) ? MF_CHECKED : MF_UNCHECKED),
		POPUP_EXCLUDE_APP, text.c_str());
}

// Populates the Game mode submenu with:
// 1. Current frontmost app (if real app)
// 2. Top 3 running window candidates (with privilege detection)
// 3. Browse .exe option
// 4. Saved game apps
static void updateGameItem(const string& exe) {
	if (!menuGameMode)
		return;
	while (GetMenuItemCount(menuGameMode) > 0) {
		RemoveMenu(menuGameMode, 0, MF_BYPOSITION);
	}

	bool known = EasyKeyHelper::isRealApp(exe);
	if (known) {
		wstring text = TR("Bật cho ", "Turn on for ") + utf8ToWideString(exe);
		AppendMenu(menuGameMode, MF_STRING | (isGameApp(exe) ? MF_CHECKED : MF_UNCHECKED),
			POPUP_GAME_MODE, text.c_str());
		AppendMenu(menuGameMode, MF_SEPARATOR, 0, NULL);
	}

	_trayCandidates = GameCandidateFinder::findTopCandidates(3);
	if (!_trayCandidates.empty()) {
		for (size_t k = 0; k < _trayCandidates.size(); ++k) {
			const auto& cand = _trayCandidates[k];
			wstring text;
			if (cand.lockedByPrivilege) {
				text = utf8ToWideString(cand.exeBaseName) + TR(" [Quyền Admin]", " [Admin required]");
			} else {
				text = TR("Bật cho ", "Turn on for ") + utf8ToWideString(cand.exeBaseName);
			}
			if (!cand.title.empty()) {
				wstring shortTitle = cand.title.length() > 22 ? cand.title.substr(0, 19) + L"..." : cand.title;
				text += L" (" + shortTitle + L")";
			}
			UINT flags = MF_STRING | (isGameApp(cand.exeBaseName) ? MF_CHECKED : MF_UNCHECKED);
			AppendMenu(menuGameMode, flags, POPUP_GAME_CANDIDATE_1 + (UINT)k, text.c_str());
		}
		AppendMenu(menuGameMode, MF_SEPARATOR, 0, NULL);
	}

	AppendMenu(menuGameMode, MF_STRING, POPUP_GAME_BROWSE, TR("Duyệt file .exe…", "Browse .exe file…"));

	vector<string> apps = getGameApps();
	if (!apps.empty()) {
		AppendMenu(menuGameMode, MF_SEPARATOR, 0, NULL);
		for (size_t n = 0; n < apps.size() && n < 20; ++n) {
			AppendMenu(menuGameMode, MF_STRING | MF_CHECKED, POPUP_GAME_SAVED_BASE + (UINT)n, utf8ToWideString(apps[n]).c_str());
		}
	} else if (!known && _trayCandidates.empty()) {
		AppendMenu(menuGameMode, MF_STRING | MF_GRAYED, 0,
			TR("Chưa có game nào đang chạy", "No running games found"));
	}
}

void SystemTrayHelper::rebuildMenu() {
	createPopupMenu();
	updateData();
}

void SystemTrayHelper::updateData() {
	loadTrayIcon();
	Shell_NotifyIcon(NIM_MODIFY, &nid);

	//show the switch key next to the Vietnamese mode it goes back to, like a menu accelerator
	wstring hotKey = EasyKeyHelper::getHotKeyString(vSwitchKeyStatus);
	for (const TrayModeRow& row : trayModeRows(vLanguage, vMixedEnglish, vTwoModesOnly, !hotKey.empty())) {
		const UINT command = row.mode == 1 ? POPUP_VIET_ON_OFF : row.mode == 2 ? POPUP_MIXED : POPUP_ENGLISH;
		wstring text = menuText(command);
		if (row.chordHint)
			text += _T("\t") + hotKey;
		ModifyMenu(popupMenu, command, MF_BYCOMMAND | (row.checked ? MF_CHECKED : MF_UNCHECKED),
			command, text.c_str());
	}

	MODIFY_MENU(menuInputType, POPUP_TELEX, vInputType == 0);
	MODIFY_MENU(menuInputType, POPUP_VNI, vInputType == 1);
	MODIFY_MENU(menuInputType, POPUP_SIMPLE_TELEX, vInputType == 2);
	MODIFY_MENU(menuCodeTable, POPUP_UNICODE, vCodeTable == 0);
	MODIFY_MENU(menuCodeTable, POPUP_TCVN3, vCodeTable == 1);
	MODIFY_MENU(menuCodeTable, POPUP_VNI_WINDOWS, vCodeTable == 2);
	MODIFY_MENU(menuCodeTable, POPUP_UNICODE_COMPOUND, vCodeTable == 3);
	//"Update to 1.0.6" with a green arrow once a newer version is out
	static HBITMAP arrow = NULL;
	const string& update = Updater::availableVersion();
	wstring updateText = update.empty() ? wstring(menuText(POPUP_CHECK_UPDATE)) :
		TR("Cập nhật lên ", "Update to ") + utf8ToWideString(update);
	if (!update.empty() && !arrow)
		arrow = updateArrowBitmap();
	MENUITEMINFO updateItem = {};
	updateItem.cbSize = sizeof(updateItem);
	updateItem.fMask = MIIM_STRING | MIIM_BITMAP;
	updateItem.dwTypeData = (LPTSTR)updateText.c_str();
	updateItem.hbmpItem = update.empty() ? NULL : arrow;
	SetMenuItemInfo(popupMenu, POPUP_CHECK_UPDATE, FALSE, &updateItem);
	DeleteMenu(menuCodeTable, POPUP_VN_LOCALE_1258, MF_BYCOMMAND);
	if (vCodeTable == 4)
		AppendMenu(menuCodeTable, MF_CHECKED, POPUP_VN_LOCALE_1258, menuText(POPUP_VN_LOCALE_1258));
}

static HINSTANCE ins;
static int recreateCount = 0;

void SystemTrayHelper::_createSystemTrayIcon(const HINSTANCE& hIns) {
	HWND hWnd = createFakeWindow(ins);
	
	if (hWnd == NULL) { //Use timer to create
		if (recreateCount >= 5) {
			PostQuitMessage(0);
			return;
		}
		ins = hIns;
		SetTimer(NULL, 0, 1000 * 3, (TIMERPROC)&WaitToCreateFakeWindow);
		++recreateCount;
		return;
	}
	createPopupMenu();

	//create system tray
	nid.cbSize = sizeof(NOTIFYICONDATA);
	nid.hWnd = hWnd;
	nid.uID = TRAY_ICONUID;
	nid.uVersion = NOTIFYICON_VERSION;
	nid.uCallbackMessage = WM_TRAYMESSAGE;
	loadTrayIcon();
	LoadString(ins, IDS_APP_TITLE, nid.szTip, 128);
	nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;

	// Shell_NotifyIcon may fail if the system tray icon is not fully initialized
	const int maxRetries = 5;
	for (int attempt = 0; attempt < maxRetries; ++attempt) {
		if (Shell_NotifyIcon(NIM_ADD, &nid)) {
			break;
		}
		Sleep(1000);
	}
}


void CALLBACK SystemTrayHelper::WaitToCreateFakeWindow(HWND /*hwnd*/, UINT /*uMsg*/, UINT timerId, DWORD /*dwTime*/) {
	_createSystemTrayIcon(ins);
	KillTimer(0, timerId);
}

void SystemTrayHelper::createSystemTrayIcon(const HINSTANCE& hIns) {
	_createSystemTrayIcon(hIns);
}

void SystemTrayHelper::removeSystemTray() {
	Shell_NotifyIcon(NIM_DELETE, &nid);
}
