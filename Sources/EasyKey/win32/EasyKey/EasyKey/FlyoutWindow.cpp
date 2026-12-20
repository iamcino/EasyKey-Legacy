/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
//Direct2D needs the full windows.h, include it before stdafx.h trims windows.h down
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <cmath>
#include <shellapi.h>
#include "FlyoutWindow.h"
#include "FluentText.h"
#include "FluentUi.h"
#include "ThemeHelper.h"
#include "../../../app-core/UiTextScale.h"

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

#define FLYOUT_CLASS _T("EasyKeySwitchFlyout")
#define WM_FLYOUT_SHOW (WM_APP + 1)
#define WM_FLYOUT_MESSAGE (WM_APP + 2)
#define MESSAGE_HOLD_TIME 1200
#define TIMER_HOLD 1
#define TIMER_FADE 2
#define HOLD_TIME 1200
#define FADE_STEP 16
#define FADE_FRAMES 12
#define BOTTOM_GAP 36 //above the taskbar, in DIPs
#define SHADOW 16

typedef HRESULT(WINAPI *GetDpiForMonitorFunc)(HMONITOR, int, UINT*, UINT*);

static LPCTSTR codeTableName(const int& code) {
	static LPCTSTR names[] = { _T("Unicode"), _T("TCVN3"), _T("VNI Windows"), NULL, _T("CP 1258") };
	if (code == 3)
		return TR("Unicode tổ hợp", "Unicode combining");
	return code >= 0 && code < 5 ? names[code] : names[0];
}

//a game, video or presentation fills the screen: stay out of the way
static bool isFullScreenBusy() {
	QUERY_USER_NOTIFICATION_STATE state;
	if (FAILED(SHQueryUserNotificationState(&state)))
		return false;
	return state == QUNS_BUSY || state == QUNS_RUNNING_D3D_FULL_SCREEN || state == QUNS_PRESENTATION_MODE;
}

static UINT monitorDpi(const HMONITOR& monitor) {
	static GetDpiForMonitorFunc getDpiForMonitor = NULL;
	static bool loaded = false;
	if (!loaded) {
		loaded = true;
		HMODULE shcore = LoadLibrary(_T("shcore.dll"));
		if (shcore)
			getDpiForMonitor = (GetDpiForMonitorFunc)GetProcAddress(shcore, "GetDpiForMonitor");
	}
	UINT x = USER_DEFAULT_SCREEN_DPI, y = USER_DEFAULT_SCREEN_DPI;
	if (!getDpiForMonitor || FAILED(getDpiForMonitor(monitor, 0, &x, &y))) //MDT_EFFECTIVE_DPI
		x = USER_DEFAULT_SCREEN_DPI;
	return x;
}

static ID2D1Factory* drawFactory() {
	static ID2D1Factory* factory = NULL;
	static bool tried = false;
	if (!tried) {
		tried = true;
		D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory);
	}
	return factory;
}

static IDWriteFactory* writeFactory() {
	static IDWriteFactory* factory = NULL;
	static bool tried = false;
	if (!tried) {
		tried = true;
		DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&factory);
	}
	return factory;
}

static IDWriteTextFormat* textFormat(const DWRITE_FONT_WEIGHT& weight, const float& pixels) {
	IDWriteTextFormat* format = NULL;
	//the same font as the other windows; vi-VN picks the Vietnamese accent shapes of Segoe UI when it stands in
	if (!writeFactory() || FAILED(writeFactory()->CreateTextFormat(fluentFontFamily(), fluentFontCollection(), weight, DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL, pixels, L"vi-VN", &format)))
		return NULL;
	format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
	return format;
}

static IDWriteTextLayout* textLayout(const wstring& text, IDWriteTextFormat* format, const float& height) {
	IDWriteTextLayout* layout = NULL;
	if (!format || FAILED(writeFactory()->CreateTextLayout(text.c_str(), (UINT32)text.length(), format, 10000, height, &layout)))
		return NULL;
	return layout;
}

static float textWidthOf(IDWriteTextLayout* layout) {
	DWRITE_TEXT_METRICS metrics;
	if (!layout || FAILED(layout->GetMetrics(&metrics)))
		return 0;
	return metrics.widthIncludingTrailingWhitespace;
}

static D2D1_COLOR_F colorOf(const DWORD& argb) {
	return D2D1::ColorF(((argb >> 16) & 0xFF) / 255.0f, ((argb >> 8) & 0xFF) / 255.0f, (argb & 0xFF) / 255.0f, (argb >> 24) / 255.0f);
}

static void fillRounded(ID2D1RenderTarget* target, const D2D1_RECT_F& rect, const float& radius, const DWORD& argb) {
	ID2D1SolidColorBrush* brush = NULL;
	if (!(argb >> 24) || FAILED(target->CreateSolidColorBrush(colorOf(argb), &brush)))
		return;
	target->FillRoundedRectangle(D2D1::RoundedRect(rect, radius, radius), brush);
	brush->Release();
}

static void strokeRounded(ID2D1RenderTarget* target, const D2D1_RECT_F& rect, const float& radius, const DWORD& argb, const float& width) {
	ID2D1SolidColorBrush* brush = NULL;
	if (!(argb >> 24) || FAILED(target->CreateSolidColorBrush(colorOf(argb), &brush)))
		return;
	target->DrawRoundedRectangle(D2D1::RoundedRect(rect, radius, radius), brush, width);
	brush->Release();
}

//Glass: a 1px edge that fades from the top left corner to the bottom right one, as CSS linear-gradient(135deg)
static void strokeRoundedRim(ID2D1RenderTarget* target, const D2D1_RECT_F& rect, const float& radius,
							 const DWORD& start, const DWORD& mid, const DWORD& end) {
	D2D1_GRADIENT_STOP stops[4] = { { 0.0f, colorOf(start) }, { 0.42f, colorOf(mid) }, { 0.62f, colorOf(mid) }, { 1.0f, colorOf(end) } };
	ID2D1GradientStopCollection* collection = NULL;
	if (FAILED(target->CreateGradientStopCollection(stops, 4, &collection)))
		return;
	//the gradient line runs at 45 degrees and is long enough for both corners to sit on its ends
	float w = rect.right - rect.left, h = rect.bottom - rect.top;
	float half = (w + h) * 0.70710678f / 2 * 0.70710678f;
	float cx = (rect.left + rect.right) / 2, cy = (rect.top + rect.bottom) / 2;
	ID2D1LinearGradientBrush* brush = NULL;
	if (SUCCEEDED(target->CreateLinearGradientBrush(
		D2D1::LinearGradientBrushProperties(D2D1::Point2F(cx - half, cy - half), D2D1::Point2F(cx + half, cy + half)), collection, &brush))) {
		target->DrawRoundedRectangle(D2D1::RoundedRect(rect, radius, radius), brush, 1.0f);
		brush->Release();
	}
	collection->Release();
}

//Settings › Accessibility › Text size, percent
static int textScale() {
	DWORD value = 100, size = sizeof(value);
	if (RegGetValue(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Accessibility"), _T("TextScaleFactor"),
		RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS)
		value = 100;
	return uiTextScaleSanitize((int)value);
}

static void drawLayout(ID2D1RenderTarget* target, IDWriteTextLayout* layout, const float& x, const float& y, const DWORD& argb) {
	ID2D1SolidColorBrush* brush = NULL;
	if (!layout || FAILED(target->CreateSolidColorBrush(colorOf(argb), &brush)))
		return;
	target->DrawTextLayout(D2D1::Point2F(x, y), layout, brush);
	brush->Release();
}

FlyoutWindow::FlyoutWindow(const HINSTANCE& hInstance) {
	this->hInstance = hInstance;
	WNDCLASSEX wc = { sizeof(wc) };
	wc.lpfnWndProc = windowProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = FLYOUT_CLASS;
	RegisterClassEx(&wc);
	CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		FLYOUT_CLASS, _T(""), WS_POPUP, 0, 0, 0, 0, NULL, NULL, hInstance, this);
}

FlyoutWindow::~FlyoutWindow() {
	if (hWnd) {
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		DestroyWindow(hWnd);
		hWnd = NULL;
	}
	freeBitmap();
}

void FlyoutWindow::notify(const int& what) {
	if (hWnd && vShowSwitchFlyout)
		PostMessage(hWnd, WM_FLYOUT_SHOW, what, 0);
}

void FlyoutWindow::showMessage(const wstring& title, const wstring& detail, const bool& warning) {
	if (!hWnd)
		return;
	messageTitle = title;
	messageDetail = detail;
	messageWarning = warning;
	PostMessage(hWnd, WM_FLYOUT_MESSAGE, 0, 0);
}

void FlyoutWindow::freeBitmap() {
	if (memDC) {
		DeleteDC(memDC);
		memDC = NULL;
	}
	if (bitmap) {
		DeleteObject(bitmap);
		bitmap = NULL;
	}
}

void FlyoutWindow::showNow(const bool& message) {
	if (isFullScreenBusy())
		return;
	//on the screen being typed on
	HWND foreground = GetForegroundWindow();
	HMONITOR monitor = foreground ? MonitorFromWindow(foreground, MONITOR_DEFAULTTOPRIMARY) : MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(monitor, &mi);
	render(monitorDpi(monitor), mi.rcWork, message);
	alpha = 255;
	present();
	SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	KillTimer(hWnd, TIMER_FADE);
	SetTimer(hWnd, TIMER_HOLD, message ? MESSAGE_HOLD_TIME : HOLD_TIME, NULL);
}

void FlyoutWindow::render(const UINT& dpi, const RECT& workArea, const bool& message) {
	//sizes follow the monitor's scale and Text size, like the windows
	float scale = (float)dpi * textScale() / (USER_DEFAULT_SCREEN_DPI * 100.0f);
	auto s = [&](const float& value) { return value * scale; };
	bool dark = ThemeHelper::isAppDarkMode();
	bool contrast = ThemeHelper::isHighContrast();
	bool vietnamese = vLanguage != 0;
	//the colors of the settings window's cards: a card that floats, a hint see-through outside a contrast theme
	FluentPalette pal;
	fillPalette(pal, dark, false, windowBackground(dark));
	DWORD text = pal.text, sub = pal.sub;
	DWORD fill = contrast ? pal.card : (pal.card & 0xFFFFFF) | (dark ? 0xF5000000 : 0xF7000000);
	DWORD frame = pal.stroke;
	//Glass: the light edge of the cards, a little more see-through than Solid. The flyout is a layered window,
	//so no Acrylic can blur what is behind it; 92% keeps its text readable over anything
	bool glass = vSurfaceStyle == ThemeHelper::SURFACE_GLASS && !contrast;
	if (glass)
		fill = (pal.card & 0xFFFFFF) | 0xEB000000;

	wstring title = !vietnamese ? TR("Tiếng Anh", "English") : (!vTwoModesOnly && vMixedEnglish) ? TR("Anh-Việt", "Mixed") : TR("Tiếng Việt", "Vietnamese");
	wstring detail;
	vector<LPCTSTR>& inputTypes = EasyKeyManager::getInputType();
	wstring inputType = vInputType >= 0 && vInputType < (int)inputTypes.size() ? inputTypes[vInputType] : _T("");
	if (message) {
		title = messageTitle;
		detail = messageDetail;
	} else if (shown == FLYOUT_CODE_TABLE) {
		title = codeTableName(vCodeTable);
		detail = TR("Bảng mã · ", "Character encoding · ") +
			(vietnamese ? inputType : wstring(TR("dùng khi gõ tiếng Việt", "used when typing Vietnamese")));
	} else if (shown == FLYOUT_INPUT_TYPE) {
		title = inputType;
		detail = TR("Kiểu gõ · ", "Input method · ") +
			(vietnamese ? wstring(codeTableName(vCodeTable)) : wstring(TR("dùng khi gõ tiếng Việt", "used when typing Vietnamese")));
	} else if (vietnamese) {
		detail = inputType + wstring(_T(" · ")) + codeTableName(vCodeTable);
	} else {
		detail = TR("Bấm ", "Press ") + EasyKeyHelper::getHotKeyString(vSwitchKeyStatus) + TR(" để gõ tiếng Việt", " to type Vietnamese");
	}

	//the text goes through DirectWrite: GDI+ snaps glyphs to the pixel grid,
	//which breaks them up when the screen is scaled above 100%
	float margin = s(SHADOW);
	float pillHeight = s(64);
	float radius = s(12); //a card, like the ones in the settings window
	float titleHeight = pillHeight / 2 + s(1);
	IDWriteTextFormat* titleFormat = textFormat(DWRITE_FONT_WEIGHT_SEMI_BOLD, s(15));
	IDWriteTextFormat* detailFormat = textFormat(DWRITE_FONT_WEIGHT_NORMAL, s(12));
	bool twoLetters = !vTwoModesOnly && vietnamese && vMixedEnglish && !(message && messageWarning);
	wstring badgeText = message && messageWarning ? _T("!") : !vietnamese ? _T("E") : twoLetters ? _T("EV") : _T("V");
	float badgeFontPx = s(twoLetters ? 14.5f : 17.0f);
	float badgeFloorPx = s(11.0f);
	IDWriteTextFormat* badgeFormat = textFormat(DWRITE_FONT_WEIGHT_BOLD, badgeFontPx);
	IDWriteTextLayout* titleLayout = textLayout(title, titleFormat, titleHeight);
	IDWriteTextLayout* detailLayout = textLayout(detail, detailFormat, pillHeight / 2);
	IDWriteTextLayout* badgeLayout = textLayout(badgeText, badgeFormat, s(40.0f));
	while (twoLetters && badgeFontPx > badgeFloorPx && textWidthOf(badgeLayout) > s(26.0f)) {
		if (badgeLayout) badgeLayout->Release();
		if (badgeFormat) badgeFormat->Release();
		badgeFontPx = max(badgeFloorPx, badgeFontPx - 0.5f);
		badgeFormat = textFormat(DWRITE_FONT_WEIGHT_BOLD, badgeFontPx);
		badgeLayout = textLayout(badgeText, badgeFormat, s(40.0f));
	}
	if (titleLayout)
		titleLayout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);
	if (badgeLayout) {
		badgeLayout->SetMaxWidth(s(40));
		badgeLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		badgeLayout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	}

	//measure the text, then size the pill around it
	float textWidth = max(textWidthOf(titleLayout), textWidthOf(detailLayout));
	float pillWidth = s(12) + s(40) + s(14) + ceil(textWidth) + s(22);
	size.cx = (LONG)ceil(pillWidth + margin * 2);
	size.cy = (LONG)ceil(pillHeight + margin * 2);
	position.x = (workArea.left + workArea.right - size.cx) / 2;
	position.y = workArea.bottom - (LONG)s(BOTTOM_GAP) - (LONG)(pillHeight + margin);

	freeBitmap();
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
	bmi.bmiHeader.biWidth = size.cx;
	bmi.bmiHeader.biHeight = -size.cy;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	void* bits = NULL;
	HDC screen = GetDC(NULL);
	bitmap = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	memDC = CreateCompatibleDC(screen);
	ReleaseDC(NULL, screen);
	float badgeX = margin + s(12), badgeY = margin + (pillHeight - s(40)) / 2;
	bool filled = vietnamese || message;
	if (bitmap) {
		SelectObject(memDC, bitmap);
		ID2D1DCRenderTarget* target = NULL;
		D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
			D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), USER_DEFAULT_SCREEN_DPI, USER_DEFAULT_SCREEN_DPI);
		RECT whole = { 0, 0, size.cx, size.cy };
		if (drawFactory() && SUCCEEDED(drawFactory()->CreateDCRenderTarget(&properties, &target)) && SUCCEEDED(target->BindDC(memDC, &whole))) {
			target->BeginDraw();
			target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
			target->Clear(D2D1::ColorF(0, 0));
			//soft shadow from a few widening cards, a little lower than the card; none in a contrast theme
			int steps = contrast ? 0 : 8;
			for (int i = steps; i >= 1; i--) {
				float grow = margin * i / steps;
				fillRounded(target, D2D1::RectF(margin - grow, margin - grow + s(4), margin + pillWidth + grow, margin + s(4) + pillHeight + grow),
					radius + grow, (dark ? 14 : 8) << 24);
			}
			D2D1_RECT_F pill = D2D1::RectF(margin + 0.5f, margin + 0.5f, margin + pillWidth - 0.5f, margin + pillHeight - 0.5f);
			fillRounded(target, pill, radius, fill);
			if (glass)
				strokeRoundedRim(target, pill, radius - 0.5f, dark ? 0x70FFFFFF : 0xF5FFFFFF, dark ? 0x26FFFFFF : 0x66FFFFFF, dark ? 0x4DFFFFFF : 0xB3FFFFFF);
			else
				strokeRounded(target, pill, radius - 0.5f, frame, contrast ? 2.0f : 1.0f);
			//the badge of the language buttons in Settings: the accent when Vietnamese is on, a key cap otherwise
			D2D1_RECT_F badge = D2D1::RectF(badgeX, badgeY, badgeX + s(40), badgeY + s(40));
			if (filled) {
				fillRounded(target, badge, s(11), pal.accent);
			} else {
				fillRounded(target, badge, s(11), pal.field);
				D2D1_RECT_F edge = D2D1::RectF(badge.left + 0.5f, badge.top + 0.5f, badge.right - 0.5f, badge.bottom - 0.5f);
				strokeRounded(target, edge, s(11) - 0.5f, pal.stroke, 1.0f);
			}

			//the window is see-through, ClearType needs an opaque background
			target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
			if (badgeLayout) {
				//center the letter's ink, not its line box: the line box has more room
				//above the caps than below, which put the letter low
				DWRITE_OVERHANG_METRICS ink;
				float dx = 0, dy = 0;
				if (SUCCEEDED(badgeLayout->GetOverhangMetrics(&ink))) {
					dx = (ink.left - ink.right) / 2;
					dy = (ink.top - ink.bottom) / 2;
				}
				//EV: the upright E reads heavier than the slanted V, so the pair looks centered a bit to the right
				if (twoLetters)
					dx += s(1);
				drawLayout(target, badgeLayout, badgeX + dx, badgeY + dy, filled ? pal.onAccent : text);
			}
			float textX = badgeX + s(40) + s(14);
			float middle = margin + pillHeight / 2;
			drawLayout(target, titleLayout, textX, margin, text);
			drawLayout(target, detailLayout, textX, middle + s(2), sub);
			target->EndDraw();
		}
		if (target)
			target->Release();
	}

	IUnknown* objects[] = { titleFormat, detailFormat, badgeFormat, titleLayout, detailLayout, badgeLayout };
	for (IUnknown* object : objects)
		if (object)
			object->Release();
}

void FlyoutWindow::present() {
	if (!bitmap)
		return;
	POINT source = { 0, 0 };
	BLENDFUNCTION blend = { AC_SRC_OVER, 0, (BYTE)alpha, AC_SRC_ALPHA };
	UpdateLayeredWindow(hWnd, NULL, &position, &size, memDC, &source, 0, &blend, ULW_ALPHA);
}

LRESULT CALLBACK FlyoutWindow::windowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (uMsg == WM_NCCREATE) {
		FlyoutWindow* window = (FlyoutWindow*)((LPCREATESTRUCT)lParam)->lpCreateParams;
		window->hWnd = hWnd;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)window);
	}
	FlyoutWindow* window = (FlyoutWindow*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	if (window)
		return window->handleMessage(uMsg, wParam, lParam);
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT FlyoutWindow::handleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_FLYOUT_SHOW:
		shown = (int)wParam;
		showNow(false);
		return 0;
	case WM_FLYOUT_MESSAGE:
		showNow(true);
		return 0;
	case WM_TIMER:
		if (wParam == TIMER_HOLD) {
			KillTimer(hWnd, TIMER_HOLD);
			SetTimer(hWnd, TIMER_FADE, FADE_STEP, NULL);
		} else if (wParam == TIMER_FADE) {
			alpha -= 255 / FADE_FRAMES;
			if (alpha <= 0) {
				KillTimer(hWnd, TIMER_FADE);
				ShowWindow(hWnd, SW_HIDE);
				freeBitmap();
			} else {
				present();
			}
		}
		return 0;
	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;
	case WM_NCHITTEST:
		return HTTRANSPARENT;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}
