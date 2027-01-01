/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
//GDI+ needs the full windows.h and objidl.h, include them before stdafx.h trims windows.h down
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commctrl.h>
#include <imm.h>
#include <oleacc.h>
#include <cmath>
#include "FluentWindow.h"
#include "AppDelegate.h"
#include "EasyKeyHelper.h"
#include "ThemeHelper.h"
#include "../../../app-core/OwnWindowInput.h"
#include "../../../app-core/EditEnter.h"
#include "../../../app-core/UiTextScale.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "oleacc.lib")

#ifndef WM_DWMCOLORIZATIONCOLORCHANGED
#define WM_DWMCOLORIZATIONCOLORCHANGED 0x0320
#endif

#define FLUENT_CLASS _T("EasyKeyFluentWindow")
#define WM_FLUENT_ACC_ACTION (WM_APP + 131) //a screen reader's default action, run after its call returns

//cut the screen reader's object loose from a window that is going away (defined after FluentAccessible)
static void dropAccessible(FluentAccessible*& accessible);
//give an edit control the name a screen reader reads for it (defined after FluentAccessible)
static void nameEdit(const HWND& edit, const wstring& name);

typedef BOOL(WINAPI *AdjustWindowRectExForDpiFunc)(LPRECT, DWORD, BOOL, DWORD, UINT);

static void adjustWindowRect(RECT& rc, const DWORD& style, const UINT& dpi) {
	static AdjustWindowRectExForDpiFunc adjustForDpi =
		(AdjustWindowRectExForDpiFunc)GetProcAddress(GetModuleHandle(_T("user32.dll")), "AdjustWindowRectExForDpi");
	if (adjustForDpi)
		adjustForDpi(&rc, style, FALSE, 0, dpi);
	else
		AdjustWindowRectEx(&rc, style, FALSE, 0);
}

/*-------------------------------- window --------------------------------*/

FluentWindow::FluentWindow(const HINSTANCE& hInstance) {
	this->hInstance = hInstance;
	ThemeHelper::startGdiplus();
}

FluentWindow::~FluentWindow() {
	destroy();
	freeFonts();
	if (editBrush)
		DeleteObject(editBrush);
}

HWND FluentWindow::getHwnd() const {
	return hWnd;
}

void FluentWindow::create(const wstring& title, const int& widthDips, const HWND& owner) {
	static ATOM windowClass = 0;
	if (!windowClass) {
		WNDCLASSEX wc = { sizeof(wc) };
		wc.style = CS_DBLCLKS;
		wc.lpfnWndProc = windowProc;
		wc.hInstance = hInstance;
		wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
		wc.hIconSm = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON,
			GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = FLUENT_CLASS;
		windowClass = RegisterClassEx(&wc);
	}
	width = widthDips;
	//the title bar of the settings window: only Close, a frame to resize when the window can grow
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
	if (resizable)
		style |= WS_THICKFRAME;
	CreateWindowEx(0, FLUENT_CLASS, title.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT, 200, 200, owner, NULL, hInstance, this);
	if (!hWnd)
		return;
	dpi = ThemeHelper::getDpi(hWnd);
	readTextScale();
	applyTheme();
	createFonts();
	relayout();
	fit();
	relayout();
	//the first fit sized the window from a layout made at the 200x200 placeholder
	//width, where wrapped text is far taller; fit again now that the layout
	//matches the real width, so fixed-size windows keep their content height
	fit();
	ShowWindow(hWnd, SW_SHOWNORMAL);
	SetForegroundWindow(hWnd);
}

void FluentWindow::bringOnTop() {
	if (!hWnd)
		return;
	if (IsIconic(hWnd))
		ShowWindow(hWnd, SW_RESTORE);
	SetForegroundWindow(hWnd);
}

void FluentWindow::close() {
	if (hWnd)
		PostMessage(hWnd, WM_CLOSE, 0, 0);
}

void FluentWindow::noteTypingFocus(bool active) {
	//a raw-input registration silences this process's keyboard hook while one
	//of its windows is in front. The Shortcut list turns the watch off for
	//that time so Telex and VNI reach its edits, and turns it back on after.
	if (!suspendRawWatchWhileActive())
		return;
	if (active == holdingRawWatch)
		return;
	holdingRawWatch = active;
	setRawKeyboardWatch(rawWatchShouldRun(active));
}

void FluentWindow::destroy() {
	noteTypingFocus(false);
	dropAccessible(accessible);
	if (!hWnd)
		return;
	for (auto& edit : edits)
		RemoveWindowSubclass(edit.second, editProc, edit.first);
	edits.clear();
	SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
	DestroyWindow(hWnd);
	hWnd = NULL;
}

void FluentWindow::onClosed() {
	//the main message loop deletes this window later
	AppDelegate::getInstance()->closeWindow(this);
}

void FluentWindow::fillData() {
	if (!hWnd)
		return;
	SetWindowText(hWnd, title().c_str());
	applyTheme();
	relayout();
	fit();
	relayout();
}

//sizes follow the monitor's scale and Text size, like the settings window
int FluentWindow::s(const int& value) const {
	return MulDiv(value, dpi * textScale, USER_DEFAULT_SCREEN_DPI * 100);
}

//Settings › Accessibility › Text size; true when it changed since the last read
bool FluentWindow::readTextScale() {
	DWORD value = 100, size = sizeof(value);
	if (RegGetValue(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Accessibility"), _T("TextScaleFactor"),
		RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS)
		value = 100;
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &mi);
	int scale = uiTextScaleFit((int)value, (int)dpi, width + 16, mi.rcWork.right - mi.rcWork.left);
	if (scale == textScale)
		return false;
	textScale = scale;
	return true;
}

void FluentWindow::onTextScaleChanged() {
	endCapture();
	createFonts();
	relayout();
	if (!resizable) {
		fit();
		relayout();
	}
	InvalidateRect(hWnd, NULL, FALSE);
}

int FluentWindow::clientWidth() const {
	RECT rc;
	GetClientRect(hWnd, &rc);
	return rc.right > 0 ? rc.right : s(width);
}

int FluentWindow::clientHeight() const {
	RECT rc;
	GetClientRect(hWnd, &rc);
	return rc.bottom;
}

//forward declaration; defined above addEdit()
static void setEditSurface(const HWND& edit, const bool& translucent);

void FluentWindow::applyTheme() {
	dark = ThemeHelper::isAppDarkMode();
	COLORREF solid = windowBackground(dark);
	translucent = ThemeHelper::applyBackdrop(hWnd, solid);
	fillPalette(pal, dark, translucent, solid);
	//edit controls need a solid background, the field around them is painted the same
	editBack = RGB((pal.input >> 16) & 0xFF, (pal.input >> 8) & 0xFF, pal.input & 0xFF);
	editText = RGB((pal.text >> 16) & 0xFF, (pal.text >> 8) & 0xFF, pal.text & 0xFF);
	if (ThemeHelper::isHighContrast()) {
		editBack = GetSysColor(COLOR_WINDOW);
		editText = GetSysColor(COLOR_WINDOWTEXT);
	}
	if (editBrush)
		DeleteObject(editBrush);
	editBrush = CreateSolidBrush(editBack);
	for (auto& edit : edits) {
		setEditSurface(edit.second, translucent); //Mica can switch on/off with EnableTransparency
		InvalidateRect(edit.second, NULL, TRUE);
	}
	InvalidateRect(hWnd, NULL, FALSE);
}

void FluentWindow::createFonts() {
	freeFonts();
	//the type sizes of the settings window, so a row reads the same wherever it is
	fontBody = createFluentFont(false, (float)s(14));
	fontCaption = createFluentFont(false, (float)s(12));
	fontSmall = createFluentFont(false, (float)s(12));
	fontStrong = createFluentFont(true, (float)s(14));
	fontTitle = createFluentFont(true, (float)s(14));
	fontDisplay = createFluentFont(true, (float)s(20));
	fontBadge = createFluentFont(false, (float)s(22), true);

	editFont = CreateFont(-s(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, ThemeHelper::getFontFace());
	for (auto& edit : edits)
		SendMessage(edit.second, WM_SETFONT, (WPARAM)editFont, TRUE);
}

void FluentWindow::freeFonts() {
	FluentFont** fonts[] = { &fontBody, &fontCaption, &fontSmall, &fontStrong, &fontTitle, &fontDisplay, &fontBadge };
	for (FluentFont** font : fonts)
		freeFluentFont(*font);
	if (editFont) {
		//the edits still hold it until they get the new one
		HFONT old = editFont;
		editFont = NULL;
		DeleteObject(old);
	}
}

void FluentWindow::fit() {
	DWORD style = (DWORD)GetWindowLongPtr(hWnd, GWL_STYLE);
	RECT current;
	GetWindowRect(hWnd, &current);
	if (resizable && placed)
		return;
	RECT frame = { 0, 0, s(width), contentHeight };
	adjustWindowRect(frame, style, dpi);
	int w = frame.right - frame.left, h = frame.bottom - frame.top;

	MONITORINFO mi = { sizeof(mi) };
	HWND owner = GetWindow(hWnd, GW_OWNER);
	if (!placed) {
		//over the window that opened it, otherwise on the monitor with the mouse
		POINT cursor;
		GetCursorPos(&cursor);
		HMONITOR monitor = owner && IsWindowVisible(owner) ? MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST) : MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY);
		GetMonitorInfo(monitor, &mi);
		int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - w) / 2;
		int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - h) / 2;
		if (owner && IsWindowVisible(owner)) {
			RECT ownerRect;
			GetWindowRect(owner, &ownerRect);
			x = (ownerRect.left + ownerRect.right - w) / 2;
			y = (ownerRect.top + ownerRect.bottom - h) / 2;
		}
		x = max((int)mi.rcWork.left, min(x, (int)mi.rcWork.right - w));
		y = max((int)mi.rcWork.top, min(y, (int)mi.rcWork.bottom - h));
		placed = true;
		SetWindowPos(hWnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
		return;
	}
	GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &mi);
	int y = current.top;
	if (y + h > mi.rcWork.bottom)
		y = max((int)mi.rcWork.top, (int)mi.rcWork.bottom - h);
	SetWindowPos(hWnd, NULL, current.left, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

void FluentWindow::relayout() {
	if (!hWnd)
		return;
	controls.clear();
	layout();
	//edits the layout no longer lists are hidden
	for (auto& edit : edits) {
		bool listed = indexOf(F_EDIT, edit.first) >= 0;
		ShowWindow(edit.second, listed ? SW_SHOWNA : SW_HIDE);
	}
	if (hot >= (int)controls.size())
		hot = -1;
	if (pressed >= (int)controls.size())
		pressed = -1;
	if (focus >= (int)controls.size() || (focus >= 0 && !isFocusable(controls[focus])))
		focus = -1; //also a button that was just turned off: Enter must not press it
	if (accessible)
		NotifyWinEvent(EVENT_OBJECT_REORDER, hWnd, OBJID_CLIENT, CHILDID_SELF);
	InvalidateRect(hWnd, NULL, FALSE);
}

/*-------------------------------- building --------------------------------*/

int FluentWindow::add(const Control& c) {
	controls.push_back(c);
	return (int)controls.size() - 1;
}

int FluentWindow::addText(const wstring& text, const RECT& rc, FluentFont* font, const DWORD& color, const int& align, const bool& wrap) {
	Control c;
	c.kind = F_TEXT;
	c.text = text;
	c.rc = rc;
	c.font = font;
	c.color = color;
	c.align = align;
	c.wrap = wrap;
	return add(c);
}

int FluentWindow::addCard(const RECT& rc) {
	Control c;
	c.kind = F_CARD;
	c.rc = rc;
	return add(c);
}

int FluentWindow::addBadge(const RECT& rc) {
	Control c;
	c.kind = F_BADGE;
	c.rc = rc;
	return add(c);
}

int FluentWindow::addDivider(const int& left, const int& right, const int& y) {
	Control c;
	c.kind = F_DIVIDER;
	c.rc = makeRect(left, y, right - left, 1);
	return add(c);
}

int FluentWindow::buttonWidth(const wstring& text) const {
	return max(s(88), textWidth(fontSmall, text) + s(32));
}

int FluentWindow::addButton(const int& id, const wstring& text, const RECT& rc, const bool& accent, const bool& enabled) {
	Control c;
	c.kind = accent ? F_ACCENT : F_BUTTON;
	c.id = id;
	c.text = text;
	c.rc = rc;
	c.enabled = enabled;
	return add(c);
}

int FluentWindow::linkWidth(const wstring& text, const int& mark) const {
	return textWidth(fontSmall, text) + (mark != MARK_NONE ? s(14) + s(6) : 0);
}

int FluentWindow::addLink(const int& id, const wstring& text, const int& x, const int& y, const int& height,
	const int& mark, const DWORD& markColor) {
	Control c;
	c.kind = F_LINK;
	c.id = id;
	c.text = text;
	c.mark = mark;
	c.markColor = markColor;
	c.rc = makeRect(x, y, linkWidth(text, mark), height);
	return add(c);
}

int FluentWindow::addSwitchRow(const int& id, const wstring& label, const wstring& hint, const RECT& rc, const bool& on, const bool& divider) {
	Control c;
	c.kind = F_SWITCH;
	c.id = id;
	c.text = label;
	c.hint = hint;
	c.rc = rc;
	c.on = on;
	c.divider = divider;
	c.ctl = makeRect(rc.right - s(16) - s(44), centerY(rc) - s(13), s(44), s(26));
	return add(c);
}

int FluentWindow::addComboRow(const int& id, const wstring& label, const wstring& value, const RECT& rc, const int& fieldWidth, const bool& divider) {
	Control c;
	c.kind = F_COMBO;
	c.id = id;
	c.text = label;
	c.value = value;
	c.rc = rc;
	c.divider = divider;
	c.ctl = makeRect(rc.right - s(16) - fieldWidth, centerY(rc) - s(16), fieldWidth, s(32));
	return add(c);
}

int FluentWindow::addHotKeyRow(const int& id, const wstring& label, const int& hotKey, const RECT& rc, const bool& divider) {
	Control c;
	c.kind = F_HOTKEY;
	c.id = id;
	c.text = label;
	c.hotKey = hotKey;
	c.rc = rc;
	c.divider = divider;
	wstring link = capturing == id ? TR("Huỷ", "Cancel") : TR("Đổi", "Edit");
	int linkWidth = textWidth(fontSmall, link) + s(16);
	c.ctl = makeRect(rc.right - s(8) - linkWidth, centerY(rc) - s(13), linkWidth, s(26));
	return add(c);
}

//on Mica the client area is one sheet of glass and DWM reads its alpha byte; GDI, which the
//edit control draws with, leaves that byte 0, so DWM adds the backdrop to every pixel and
//dark text bleaches to white. A layered child gets its own surface, composed at a constant
//alpha, so the edit stays opaque. Windows 8+ only; Mica implies Windows 11
static void setEditSurface(const HWND& edit, const bool& translucent) {
	LONG_PTR ex = GetWindowLongPtr(edit, GWL_EXSTYLE);
	bool layered = (ex & WS_EX_LAYERED) != 0;
	if (translucent && !layered) {
		SetWindowLongPtr(edit, GWL_EXSTYLE, ex | WS_EX_LAYERED);
		SetLayeredWindowAttributes(edit, 0, 255, LWA_ALPHA);
		//an extended-style change only takes effect after a frame-changed reposition;
		//the edit is created after its parent is shown, so this applies on both the
		//creation path and the applyTheme path
		SetWindowPos(edit, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	} else if (!translucent && layered) {
		SetWindowLongPtr(edit, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
		SetWindowPos(edit, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	}
}

int FluentWindow::addEdit(const int& id, const RECT& rc, const wstring& placeholder, const wstring& accName) {
	Control c;
	c.kind = F_EDIT;
	c.id = id;
	c.rc = rc;
	c.hint = placeholder;
	c.accName = accName.empty() ? placeholder : accName;
	int index = add(c);

	HWND edit = getEdit(id);
	if (!edit) {
		edit = CreateWindowEx(0, WC_EDIT, _T(""), WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
			0, 0, 10, 10, hWnd, (HMENU)(INT_PTR)id, hInstance, NULL);
		SetWindowSubclass(edit, editProc, id, (DWORD_PTR)this);
		setEditSurface(edit, translucent);
		SendMessage(edit, WM_SETFONT, (WPARAM)editFont, FALSE);
		SendMessage(edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
		edits.push_back(make_pair(id, edit));
		nameEdit(edit, c.accName);
	}
	SendMessage(edit, EM_SETCUEBANNER, TRUE, (LPARAM)placeholder.c_str());
	//one line of text, centred in the field
	HDC hdc = GetDC(edit);
	HGDIOBJ old = SelectObject(hdc, editFont);
	TEXTMETRIC tm;
	GetTextMetrics(hdc, &tm);
	SelectObject(hdc, old);
	ReleaseDC(edit, hdc);
	int lineHeight = tm.tmHeight + s(2);
	MoveWindow(edit, rc.left + s(9), centerY(rc) - lineHeight / 2, rc.right - rc.left - s(18), lineHeight, TRUE);
	return index;
}

HWND FluentWindow::getEdit(const int& id) const {
	for (auto& edit : edits) {
		if (edit.first == id)
			return edit.second;
	}
	return NULL;
}

wstring FluentWindow::getEditText(const int& id) const {
	HWND edit = getEdit(id);
	if (!edit)
		return L"";
	int length = GetWindowTextLength(edit);
	wstring text(length + 1, L'\0');
	GetWindowText(edit, &text[0], length + 1);
	text.resize(length);
	return text;
}

void FluentWindow::setEditText(const int& id, const wstring& text) {
	HWND edit = getEdit(id);
	if (edit)
		SetWindowText(edit, text.c_str());
}

void FluentWindow::focusEdit(const int& id) {
	HWND edit = getEdit(id);
	if (edit) {
		SetFocus(edit);
		SendMessage(edit, EM_SETSEL, 0, -1);
	}
}

void FluentWindow::accNotify(const DWORD& event, const int& kind, const int& id) {
	int index = indexOf(kind, id);
	if (hWnd && accessible && index >= 0 && isAccExposed(index))
		NotifyWinEvent(event, hWnd, OBJID_CLIENT, accChildId(index));
}

int FluentWindow::indexOf(const int& kind, const int& id) const {
	for (int i = 0; i < (int)controls.size(); i++) {
		if (controls[i].kind == kind && controls[i].id == id)
			return i;
	}
	return -1;
}

int FluentWindow::showMenu(const RECT& anchor, const vector<wstring>& items, const int& checked) {
	HMENU menu = CreatePopupMenu();
	for (int i = 0; i < (int)items.size(); i++)
		AppendMenu(menu, MF_STRING | (i == checked ? MF_CHECKED : MF_UNCHECKED), i + 1, items[i].c_str());
	RECT field = anchor;
	MapWindowPoints(hWnd, NULL, (LPPOINT)&field, 2);
	TPMPARAMS params = { sizeof(params) };
	params.rcExclude = field;
	int command = (int)TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_VERTICAL,
		field.left, field.bottom, hWnd, &params);
	DestroyMenu(menu);
	return command - 1;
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

int FluentWindow::textWidth(FluentFont* font, const wstring& text) const {
	return fluentTextWidth(font, text);
}

int FluentWindow::textHeight(FluentFont* font, const wstring& text, const int& wrapWidth) const {
	return fluentTextHeight(font, text, wrapWidth);
}

void FluentWindow::drawText(Gdiplus::Graphics& g, const wstring& text, const RECT& rc, FluentFont* font, const DWORD& color,
							const int& hAlign, const int& vAlign, const bool& wrap) {
	textBatch.add(text, rc, font, color, hAlign, vAlign, wrap, clipOf(g));
}

void FluentWindow::paintSwitch(Gdiplus::Graphics& g, const RECT& rc, const bool& on, const bool& isHot, const bool& enabled) {
	paintToggle(g, pal, rc, on, isHot, enabled);
}

//keycaps with a thicker bottom edge, like the keys they stand for
int FluentWindow::drawKeys(Gdiplus::Graphics& g, const wstring& hotKey, int x, const int& cy) {
	vector<wstring> keys = splitHotKey(hotKey);
	for (size_t k = 0; k < keys.size(); k++) {
		if (k > 0) {
			int plus = textWidth(fontCaption, _T("+"));
			drawText(g, _T("+"), makeRect(x, cy - s(10), plus, s(20)), fontCaption, pal.sub, 0, 1);
			x += plus + s(5);
		}
		int w = textWidth(fontCaption, keys[k]) + s(14);
		RECT cap = makeRect(x, cy - s(10), w, s(20));
		RECT edge = cap;
		OffsetRect(&edge, 0, 1);
		fillRound(g, edge, (float)s(5), pal.stroke);
		fillRound(g, cap, (float)s(5), pal.field, pal.stroke);
		drawText(g, keys[k], cap, fontCaption, pal.text, 1, 1);
		x = cap.right + s(5);
	}
	return x;
}

void FluentWindow::paint(HDC hdc) {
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
	{
		Gdiplus::Bitmap canvas(client.right, client.bottom, client.right * 4, PixelFormat32bppPARGB, (BYTE*)bits);
		Gdiplus::Graphics g(&canvas);
		g.Clear(Gdiplus::Color((Gdiplus::ARGB)pal.bg));
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		for (int i = 0; i < (int)controls.size(); i++)
			paintControl(g, controls[i], i);

		//keyboard focus ring
		if (focusVisible && focus >= 0 && GetFocus() == hWnd) {
			const Control& c = controls[focus];
			RECT ring = c.kind == F_HOTKEY ? c.ctl : c.rc;
			InflateRect(&ring, s(2), s(2));
			RECT inner = ring;
			InflateRect(&inner, -1, -1);
			Gdiplus::GraphicsPath path;
			//rows of a card are square inside it; buttons and fields keep their own corners
			bool row = c.kind == F_SWITCH || c.kind == F_COMBO || c.kind == F_CUSTOM;
			addRoundRect(path, inner, (float)s(row ? 10 : 8));
			Gdiplus::Pen pen((Gdiplus::ARGB)pal.accent, 2); //an accent halo, as on a Mac
			g.DrawPath(&pen, &path);
		}
	}
	textBatch.draw(mem, client.right, client.bottom);
	BitBlt(hdc, 0, 0, client.right, client.bottom, mem, 0, 0, SRCCOPY);
	SelectObject(mem, oldBitmap);
	DeleteObject(bitmap);
	DeleteDC(mem);
}

void FluentWindow::paintControl(Gdiplus::Graphics& g, const Control& c, const int& index) {
	bool isHot = index == hot;
	bool isPressed = isHot && index == pressed;
	const RECT& rc = c.rc;
	int cy = centerY(rc);
	DWORD textColor = c.color ? c.color : pal.text;

	//label of a row, with an optional hint below it
	auto drawLabel = [&](const int& right) {
		RECT label = { rc.left + s(16), rc.top, right, rc.bottom };
		DWORD color = c.enabled ? pal.text : pal.disabled;
		if (!c.hint.empty()) {
			RECT top = label, bottom = label;
			top.bottom = cy + s(1);
			bottom.top = cy + s(1);
			drawText(g, c.text, top, fontBody, color, 0, 2);
			drawText(g, c.hint, bottom, fontCaption, c.enabled ? pal.sub : pal.disabled, 0, 0);
		} else {
			drawText(g, c.text, label, fontBody, color, 0, 1);
		}
	};
	auto rowBackground = [&](const bool& hover) {
		if (c.divider)
			drawLine(g, pal.divider, rc.left + s(16), rc.right - s(16), rc.top);
		if (hover && c.enabled) {
			RECT area = { rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom };
			fillRect(g, isPressed ? pal.cardPressed : pal.cardHover, area);
		}
	};

	switch (c.kind) {
	case F_TEXT:
		drawText(g, c.text, rc, c.font ? c.font : fontBody, textColor, c.align, c.wrap ? 0 : 1, c.wrap);
		break;
	case F_CARD:
		fillCard(g, pal, rc, (float)s(12), pal.card);
		break;
	case F_DIVIDER:
		drawLine(g, pal.divider, rc.left, rc.right, rc.top);
		break;
	case F_BADGE:
		if (!drawAppIcon(g, rc)) {
			float radius = (rc.right - rc.left) * 0.22f;
			fillRound(g, rc, radius, pal.accent);
			drawText(g, _T("V"), rc, fontBadge, pal.onAccent, 1, 1);
		}
		break;
	case F_BUTTON: {
		//with Glass cardPressed is a tint drawn over a card, so a pressed button keeps its own fill
		DWORD fill = !c.enabled ? pal.field : isPressed ? (pal.glass ? pal.field : pal.cardPressed) : isHot ? pal.fieldHover : pal.field;
		fillRound(g, rc, (float)s(8), fill, pal.stroke);
		drawText(g, c.text, rc, fontSmall, c.enabled ? pal.text : pal.disabled, 1, 1);
		break;
	}
	case F_ACCENT: {
		DWORD fill = !c.enabled ? pal.disabled : isHot ? pal.accentHover : pal.accent;
		if (c.enabled && !isPressed)
			fillAccent(g, pal, rc, (float)s(8), fill);
		else
			fillRound(g, rc, (float)s(8), isPressed ? fade(fill, 85) : fill);
		drawText(g, c.text, rc, fontSmall, pal.onAccent, 1, 1);
		break;
	}
	case F_LINK: {
		DWORD color = isHot ? pal.linkHover : pal.link;
		RECT text = rc;
		if (c.mark != MARK_NONE) {
			int size = s(14);
			fillMark(g, c.mark, makeRect(rc.left, centerY(rc) - size / 2, size, size), c.markColor ? c.markColor : color);
			text.left += size + s(6);
		}
		drawText(g, c.text, text, c.font ? c.font : fontSmall, color, 0, 1);
		break;
	}
	case F_SWITCH:
		rowBackground(isHot);
		drawLabel(c.ctl.left - s(12));
		paintSwitch(g, c.ctl, c.on, isHot, c.enabled);
		break;
	case F_COMBO: {
		rowBackground(isHot);
		drawLabel(c.ctl.left - s(12));
		fillRound(g, c.ctl, (float)s(8), isHot ? pal.fieldHover : pal.field, pal.stroke);
		RECT field = { c.ctl.left + s(10), c.ctl.top, c.ctl.right - s(30), c.ctl.bottom };
		drawText(g, c.value, field, fontSmall, pal.text, 0, 1);
		drawChevron(g, pal.sub, (float)(c.ctl.right - s(16)), (float)centerY(c.ctl), (float)s(10), false);
		break;
	}
	case F_HOTKEY: {
		rowBackground(false);
		int labelWidth = textWidth(fontBody, c.text);
		drawText(g, c.text, makeRect(rc.left + s(16), rc.top, labelWidth, rc.bottom - rc.top), fontBody, pal.text, 0, 1);
		int x = rc.left + s(16) + labelWidth + s(12);
		RECT rest = { x, rc.top, c.ctl.left - s(4), rc.bottom };
		if (capturing == c.id) {
			if (captureModifiers) {
				x = drawKeys(g, EasyKeyHelper::getHotKeyString(captureModifiers | 0xFE), x, cy);
				drawText(g, _T("+ …"), makeRect(x, rc.top, rest.right - x, rc.bottom - rc.top), fontCaption, pal.sub, 0, 1);
			} else {
				drawText(g, TR("Nhấn tổ hợp phím mới…", "Press the new keys…"), rest, fontCaption, pal.text, 0, 1);
			}
		} else {
			wstring keys = EasyKeyHelper::getHotKeyString(c.hotKey);
			if (keys.empty())
				drawText(g, TR("Chưa đặt phím", "No key set"), rest, fontCaption, pal.sub, 0, 1);
			else
				drawKeys(g, keys, x, cy);
		}
		bool linkHot = isHot;
		if (linkHot)
			fillRound(g, c.ctl, (float)s(8), pal.cardHover);
		drawText(g, capturing == c.id ? TR("Huỷ", "Cancel") : TR("Đổi", "Edit"), c.ctl, fontSmall,
			linkHot ? pal.linkHover : pal.link, 1, 1);
		break;
	}
	case F_EDIT: {
		HWND edit = getEdit(c.id);
		bool focused = edit && GetFocus() == edit;
		paintTextField(g, pal, rc, (float)s(6), focused, isHot);
		break;
	}
	case F_CUSTOM:
		paintCustom(g, c);
		break;
	}
}

//the app icon at the size of rc, its alpha kept (Bitmap::FromHICON would drop it)
bool FluentWindow::drawAppIcon(Gdiplus::Graphics& g, const RECT& rc) {
	int size = min(rc.right - rc.left, rc.bottom - rc.top);
	HICON icon = NULL;
	if (FAILED(LoadIconWithScaleDown(hInstance, MAKEINTRESOURCE(IDI_APP_ICON), size, size, &icon)) || !icon)
		return false;
	bool drawn = false;
	ICONINFO info = {};
	if (GetIconInfo(icon, &info)) {
		BITMAP bm = {};
		if (info.hbmColor && GetObject(info.hbmColor, sizeof(bm), &bm) && bm.bmBitsPixel == 32) {
			BITMAPINFO bmi = {};
			bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
			bmi.bmiHeader.biWidth = bm.bmWidth;
			bmi.bmiHeader.biHeight = -bm.bmHeight;
			bmi.bmiHeader.biPlanes = 1;
			bmi.bmiHeader.biBitCount = 32;
			bmi.bmiHeader.biCompression = BI_RGB;
			vector<BYTE> pixels((size_t)bm.bmWidth * bm.bmHeight * 4);
			HDC screen = GetDC(NULL);
			if (GetDIBits(screen, info.hbmColor, 0, bm.bmHeight, pixels.data(), &bmi, DIB_RGB_COLORS) == bm.bmHeight) {
				Gdiplus::Bitmap bitmap(bm.bmWidth, bm.bmHeight, bm.bmWidth * 4, PixelFormat32bppARGB, pixels.data());
				g.DrawImage(&bitmap, Gdiplus::Rect(rc.left + (rc.right - rc.left - size) / 2, rc.top + (rc.bottom - rc.top - size) / 2, size, size));
				drawn = true;
			}
			ReleaseDC(NULL, screen);
		}
		if (info.hbmColor) DeleteObject(info.hbmColor);
		if (info.hbmMask) DeleteObject(info.hbmMask);
	}
	DestroyIcon(icon);
	return drawn;
}

/*-------------------------------- input --------------------------------*/

int FluentWindow::hitTest(const POINT& pt) const {
	for (int i = (int)controls.size() - 1; i >= 0; i--) {
		const Control& c = controls[i];
		if (c.kind == F_TEXT || c.kind == F_CARD || c.kind == F_DIVIDER || c.kind == F_BADGE)
			continue;
		if ((c.kind == F_BUTTON || c.kind == F_ACCENT || c.kind == F_SWITCH || c.kind == F_COMBO) && !c.enabled)
			continue;
		const RECT& area = c.kind == F_HOTKEY ? c.ctl : c.rc;
		if (PtInRect(&area, pt))
			return i;
	}
	return -1;
}

bool FluentWindow::isFocusable(const Control& c) const {
	switch (c.kind) {
	case F_TEXT:
	case F_CARD:
	case F_DIVIDER:
	case F_BADGE:
		return false;
	case F_BUTTON:
	case F_ACCENT:
	case F_SWITCH:
	case F_COMBO:
		return c.enabled;
	}
	return true;
}

void FluentWindow::setFocusTo(const int& index) {
	if (index < 0 || index >= (int)controls.size())
		return;
	focus = index;
	focusVisible = true;
	if (controls[index].kind == F_EDIT) {
		focusEdit(controls[index].id); //the edit tells readers itself
	} else {
		SetFocus(hWnd);
		if (accessible && isAccExposed(index))
			NotifyWinEvent(EVENT_OBJECT_FOCUS, hWnd, OBJID_CLIENT, accChildId(index));
	}
	InvalidateRect(hWnd, NULL, FALSE);
}

void FluentWindow::moveFocus(const int& direction) {
	int count = (int)controls.size();
	if (count == 0)
		return;
	int index = focus;
	for (int step = 0; step < count; step++) {
		index = index < 0 ? (direction > 0 ? 0 : count - 1) : (index + direction + count) % count;
		if (isFocusable(controls[index])) {
			setFocusTo(index);
			return;
		}
	}
}

void FluentWindow::activate(const int& index) {
	if (index < 0 || index >= (int)controls.size())
		return;
	//copy, the handlers below can rebuild the controls
	Control c = controls[index];
	if (!c.enabled)
		return;
	switch (c.kind) {
	case F_SWITCH:
		onToggle(c.id);
		break;
	case F_HOTKEY:
		if (capturing == c.id)
			endCapture();
		else
			startCapture(c.id);
		break;
	case F_EDIT:
		focusEdit(c.id);
		break;
	case F_BUTTON:
	case F_ACCENT:
	case F_LINK:
	case F_COMBO:
		onActivate(c.id);
		break;
	}
	if (!hWnd)
		return;
	if (c.kind == F_SWITCH)
		accNotify(EVENT_OBJECT_STATECHANGE, c.kind, c.id);
	else if (c.kind == F_COMBO)
		accNotify(EVENT_OBJECT_VALUECHANGE, c.kind, c.id);
	InvalidateRect(hWnd, NULL, FALSE);
}

void FluentWindow::startCapture(const int& id) {
	endCapture();
	capturing = id;
	captureModifiers = 0;
	onCaptureChange(id, true);
	SetFocus(hWnd);
	relayout();
}

void FluentWindow::endCapture() {
	if (capturing < 0)
		return;
	int id = capturing;
	capturing = -1;
	onCaptureChange(id, false);
	relayout();
	accNotify(EVENT_OBJECT_VALUECHANGE, F_HOTKEY, id);
}

void FluentWindow::onCaptureKey(const UINT& uMsg, const WPARAM& vk) {
	bool down = uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN;
	int mask = modifierMask(vk);
	auto offer = [&](const int& hotKey) {
		if (onHotKey(capturing, hotKey)) {
			endCapture();
		} else {
			MessageBeep(MB_OK);
			captureModifiers = 0;
			InvalidateRect(hWnd, NULL, FALSE);
		}
	};
	if (down) {
		if (mask) {
			captureModifiers |= mask;
			InvalidateRect(hWnd, NULL, FALSE);
			return;
		}
		int mods = pressedModifiers();
		if (vk == VK_ESCAPE && mods == 0) {
			endCapture();
		} else if ((vk == VK_BACK || vk == VK_DELETE) && mods == 0) {
			offer(EMPTY_HOTKEY_DATA);
		} else if (mods != 0 && (vk == VK_SPACE || keyCodeToCharacter((Uint32)vk) != 0)) {
			offer(mods | (int)vk | ((int)vk << 24));
		} else {
			MessageBeep(MB_OK); //a hotkey needs at least one modifier and a typing key
		}
		return;
	}
	//modifiers only, like Ctrl + Shift: taken when the first of them is released
	if (mask && (captureModifiers & mask)) {
		if (countModifiers(captureModifiers) >= 2) {
			offer(captureModifiers | 0xFE | (0xFE << 24));
		} else {
			captureModifiers = 0;
			InvalidateRect(hWnd, NULL, FALSE);
		}
	}
}

/*-------------------------------- screen readers --------------------------------*/

//the controls are painted, so Windows sees one blank window: this tells Narrator and other screen
//readers (through Microsoft Active Accessibility) what each one is, what it is set to and how to use
//it, like SettingsAccessible does for the settings window. Text fields are real edit controls and
//answer for themselves; they are listed here so a reader finds them in order
class FluentAccessible : public IAccessible {
private:
	LONG refs = 1;
	FluentWindow* owner;
	typedef FluentWindow::Control Control;

	//the control a VARIANT names: -1 the window itself, false when it names nothing
	bool resolve(const VARIANT& child, int& index) const {
		if (!owner || child.vt != VT_I4)
			return false;
		if (child.lVal == CHILDID_SELF) {
			index = -1;
			return true;
		}
		int id = 0;
		for (int i = 0; i < (int)owner->controls.size(); i++) {
			if (owner->isAccExposed(i) && ++id == child.lVal) {
				index = i;
				return true;
			}
		}
		return false;
	}
	long count() const {
		long n = 0;
		for (int i = 0; i < (int)owner->controls.size(); i++)
			n += owner->isAccExposed(i) ? 1 : 0;
		return n;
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
	long roleOf(const Control& c) const {
		switch (c.kind) {
		case FluentWindow::F_BUTTON:
		case FluentWindow::F_ACCENT:
		case FluentWindow::F_HOTKEY:
			return ROLE_SYSTEM_PUSHBUTTON;
		case FluentWindow::F_LINK:
			return ROLE_SYSTEM_LINK;
		case FluentWindow::F_SWITCH:
			return ROLE_SYSTEM_CHECKBUTTON;
		case FluentWindow::F_COMBO:
			return ROLE_SYSTEM_COMBOBOX;
		case FluentWindow::F_EDIT:
			return ROLE_SYSTEM_TEXT;
		case FluentWindow::F_CUSTOM: {
			long role = owner->customRole(c);
			return role ? role : ROLE_SYSTEM_STATICTEXT;
		}
		}
		return ROLE_SYSTEM_STATICTEXT;
	}
	wstring nameOf(const Control& c) const {
		return c.accName.empty() ? c.text : c.accName;
	}
	wstring valueOf(const Control& c) const {
		switch (c.kind) {
		case FluentWindow::F_COMBO:
			return c.value;
		case FluentWindow::F_HOTKEY: {
			wstring keys = EasyKeyHelper::getHotKeyString(c.hotKey);
			return keys.empty() ? wstring(TR("Chưa đặt phím", "No key set")) : keys;
		}
		case FluentWindow::F_EDIT:
			return owner->getEditText(c.id);
		case FluentWindow::F_CUSTOM:
			return owner->customValue(c);
		}
		return wstring();
	}
	bool acts(const Control& c) const {
		return c.kind != FluentWindow::F_TEXT && (c.kind != FluentWindow::F_CUSTOM || owner->customRole(c) != 0);
	}
public:
	FluentAccessible(FluentWindow* owner) : owner(owner) {}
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
	STDMETHODIMP GetTypeInfoCount(UINT* n) override {
		if (n)
			*n = 0;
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
	STDMETHODIMP get_accChildCount(long* n) override {
		if (!n)
			return E_POINTER;
		*n = owner ? count() : 0;
		return owner ? S_OK : RPC_E_DISCONNECTED;
	}
	STDMETHODIMP get_accChild(VARIANT child, IDispatch** out) override {
		if (!out)
			return E_POINTER;
		*out = NULL;
		int index;
		if (!resolve(child, index) || index < 0)
			return E_INVALIDARG;
		const Control& c = owner->controls[index];
		HWND edit = c.kind == FluentWindow::F_EDIT ? owner->getEdit(c.id) : NULL;
		if (edit) //a real edit control: the reader talks to it directly
			return AccessibleObjectFromWindow(edit, (DWORD)OBJID_CLIENT, IID_IDispatch, (void**)out);
		return S_FALSE; //the rest are simple elements of this object
	}
	STDMETHODIMP get_accName(VARIANT child, BSTR* name) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		return text(name, index < 0 ? owner->title() : nameOf(owner->controls[index]));
	}
	STDMETHODIMP get_accValue(VARIANT child, BSTR* value) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		return text(value, index < 0 ? wstring() : valueOf(owner->controls[index]));
	}
	STDMETHODIMP get_accDescription(VARIANT child, BSTR* description) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		if (index < 0)
			return text(description, wstring());
		const Control& c = owner->controls[index];
		return text(description, c.kind == FluentWindow::F_EDIT ? wstring() : c.hint);
	}
	STDMETHODIMP get_accRole(VARIANT child, VARIANT* role) override {
		int index;
		if (!role)
			return E_POINTER;
		if (!resolve(child, index))
			return E_INVALIDARG;
		setChild(role, index < 0 ? ROLE_SYSTEM_CLIENT : roleOf(owner->controls[index]));
		return S_OK;
	}
	STDMETHODIMP get_accState(VARIANT child, VARIANT* state) override {
		int index;
		if (!state)
			return E_POINTER;
		if (!resolve(child, index))
			return E_INVALIDARG;
		bool focused = GetFocus() == owner->hWnd;
		if (index < 0) {
			setChild(state, STATE_SYSTEM_FOCUSABLE | (focused && owner->focus < 0 ? STATE_SYSTEM_FOCUSED : 0));
			return S_OK;
		}
		const Control& c = owner->controls[index];
		long flags = acts(c) ? STATE_SYSTEM_FOCUSABLE : STATE_SYSTEM_READONLY;
		if (focused && owner->focus == index)
			flags |= STATE_SYSTEM_FOCUSED;
		if (!c.enabled)
			flags |= STATE_SYSTEM_UNAVAILABLE;
		if (c.kind == FluentWindow::F_SWITCH && c.on)
			flags |= STATE_SYSTEM_CHECKED;
		if (c.kind == FluentWindow::F_COMBO)
			flags |= STATE_SYSTEM_COLLAPSED | STATE_SYSTEM_HASPOPUP;
		if (c.kind == FluentWindow::F_LINK)
			flags |= STATE_SYSTEM_LINKED;
		if (c.kind == FluentWindow::F_HOTKEY && owner->capturing == c.id)
			flags |= STATE_SYSTEM_PRESSED;
		RECT client, overlap;
		GetClientRect(owner->hWnd, &client);
		if (!IntersectRect(&overlap, &c.rc, &client))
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
			return S_FALSE; //nothing here, or an edit control, which answers for itself
		setChild(focus, owner->focus >= 0 ? owner->accChildId(owner->focus) : CHILDID_SELF);
		return S_OK;
	}
	STDMETHODIMP get_accSelection(VARIANT* selection) override {
		if (selection)
			VariantInit(selection);
		return S_FALSE;
	}
	STDMETHODIMP get_accDefaultAction(VARIANT child, BSTR* action) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		if (index < 0 || !acts(owner->controls[index]))
			return text(action, wstring());
		const Control& c = owner->controls[index];
		switch (c.kind) {
		case FluentWindow::F_SWITCH:
			return text(action, c.on ? TR("Tắt", "Turn off") : TR("Bật", "Turn on"));
		case FluentWindow::F_HOTKEY:
			return text(action, TR("Đổi phím", "Change keys"));
		case FluentWindow::F_EDIT:
			return text(action, TR("Sửa", "Edit"));
		case FluentWindow::F_COMBO:
		case FluentWindow::F_LINK:
			return text(action, TR("Mở", "Open"));
		case FluentWindow::F_CUSTOM:
			return text(action, TR("Chọn", "Select"));
		}
		return text(action, TR("Bấm", "Press"));
	}
	STDMETHODIMP accSelect(long flags, VARIANT child) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		if (!(flags & SELFLAG_TAKEFOCUS))
			return E_NOTIMPL;
		if (index >= 0 && owner->isFocusable(owner->controls[index]))
			owner->setFocusTo(index);
		else
			SetFocus(owner->hWnd);
		return S_OK;
	}
	STDMETHODIMP accLocation(long* left, long* top, long* width, long* height, VARIANT child) override {
		int index;
		if (!left || !top || !width || !height)
			return E_POINTER;
		if (!resolve(child, index))
			return E_INVALIDARG;
		RECT rc;
		if (index < 0)
			GetClientRect(owner->hWnd, &rc);
		else
			rc = owner->controls[index].rc;
		POINT corners[2] = { { rc.left, rc.top }, { rc.right, rc.bottom } };
		MapWindowPoints(owner->hWnd, NULL, corners, 2);
		*left = corners[0].x;
		*top = corners[0].y;
		*width = corners[1].x - corners[0].x;
		*height = corners[1].y - corners[0].y;
		return S_OK;
	}
	STDMETHODIMP accNavigate(long direction, VARIANT start, VARIANT* end) override {
		int index;
		if (!end)
			return E_POINTER;
		VariantInit(end);
		if (!resolve(start, index))
			return E_INVALIDARG;
		long n = count();
		long id = index < 0 ? CHILDID_SELF : owner->accChildId(index);
		long next = 0;
		switch (direction) {
		case NAVDIR_FIRSTCHILD:
			next = index < 0 && n > 0 ? 1 : 0;
			break;
		case NAVDIR_LASTCHILD:
			next = index < 0 && n > 0 ? n : 0;
			break;
		case NAVDIR_NEXT:
		case NAVDIR_DOWN:
			next = index >= 0 && id < n ? id + 1 : 0;
			break;
		case NAVDIR_PREVIOUS:
		case NAVDIR_UP:
			next = index >= 0 && id > 1 ? id - 1 : 0;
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
		//the last match wins: a control sits on top of the card that holds it
		long found = CHILDID_SELF, id = 0;
		for (int i = 0; i < (int)owner->controls.size(); i++) {
			if (!owner->isAccExposed(i))
				continue;
			id++;
			if (PtInRect(&owner->controls[i].rc, pt))
				found = id;
		}
		setChild(hit, found);
		return S_OK;
	}
	STDMETHODIMP accDoDefaultAction(VARIANT child) override {
		int index;
		if (!resolve(child, index))
			return E_INVALIDARG;
		if (index < 0 || !acts(owner->controls[index]))
			return DISP_E_MEMBERNOTFOUND;
		//a dialog may open or the window may close, so the action runs after this call returns
		const Control& c = owner->controls[index];
		PostMessage(owner->hWnd, WM_FLUENT_ACC_ACTION, (WPARAM)c.kind, (LPARAM)c.id);
		return S_OK;
	}
	STDMETHODIMP put_accName(VARIANT, BSTR) override { return E_NOTIMPL; }
	STDMETHODIMP put_accValue(VARIANT, BSTR) override { return E_NOTIMPL; }
};

static FluentAccessible* newAccessible(FluentWindow* window) {
	return new FluentAccessible(window);
}

static void dropAccessible(FluentAccessible*& accessible) {
	if (!accessible)
		return;
	accessible->disconnect();
	accessible->Release();
	accessible = NULL;
}

//PROPID_ACC_NAME and the property service, spelled out so no extra GUID library is needed
static const GUID propAccName = { 0x608d3df8, 0x8128, 0x4aa7, { 0xa4, 0x28, 0xf5, 0x5e, 0x49, 0x26, 0x72, 0x91 } };
static const GUID clsidAccPropServices = { 0xb5f8350b, 0x0548, 0x48b1, { 0xa6, 0xee, 0x88, 0xbd, 0x00, 0xb4, 0xa5, 0xe7 } };
static const GUID iidAccPropServices = { 0x6e26e776, 0x04f0, 0x495d, { 0x80, 0xe4, 0x33, 0x30, 0x35, 0x2e, 0x31, 0x69 } };

//an edit control with no label beside it has no name for a reader; give it one
static void nameEdit(const HWND& edit, const wstring& name) {
	if (!edit || name.empty())
		return;
	static HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	(void)com;
	IAccPropServices* services = NULL;
	if (FAILED(CoCreateInstance(clsidAccPropServices, NULL, CLSCTX_INPROC_SERVER, iidAccPropServices, (void**)&services)) || !services)
		return;
	services->SetHwndPropStr(edit, (DWORD)OBJID_CLIENT, CHILDID_SELF, propAccName, name.c_str());
	services->Release();
}

//what a reader sees: everything but the cards, lines and the icon, which only frame the rest
bool FluentWindow::isAccExposed(const int& index) const {
	if (index < 0 || index >= (int)controls.size())
		return false;
	const Control& c = controls[index];
	switch (c.kind) {
	case F_CARD:
	case F_DIVIDER:
	case F_BADGE:
		return false;
	case F_TEXT:
		return !c.text.empty();
	}
	return true;
}

long FluentWindow::accChildId(const int& index) const {
	if (!isAccExposed(index))
		return CHILDID_SELF;
	long id = 0;
	for (int i = 0; i <= index; i++)
		id += isAccExposed(i) ? 1 : 0;
	return id;
}

/*-------------------------------- messages --------------------------------*/

LRESULT CALLBACK FluentWindow::windowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (uMsg == WM_NCCREATE) {
		FluentWindow* window = (FluentWindow*)((LPCREATESTRUCT)lParam)->lpCreateParams;
		window->hWnd = hWnd;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)window);
	}
	FluentWindow* window = (FluentWindow*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	if (window && uMsg == WM_NCDESTROY) {
		//not through destroy(): Windows took this one down with its owner. A notice
		//waiting for its answer sees that there is none to come
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		window->edits.clear();
		window->hWnd = NULL;
	} else if (window)
		return window->handleMessage(uMsg, wParam, lParam);
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

//the edit's IME holds text it has not committed yet (a candidate being chosen)
static bool editIsComposing(HWND hEdit) {
	HIMC himc = ImmGetContext(hEdit);
	if (!himc)
		return false;
	LONG bytes = ImmGetCompositionStringW(himc, GCS_COMPSTR, NULL, 0);
	ImmReleaseContext(hEdit, himc);
	return bytes > 0;
}

LRESULT CALLBACK FluentWindow::editProc(HWND hEdit, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data) {
	FluentWindow* window = (FluentWindow*)data;
	switch (uMsg) {
	case WM_KEYDOWN:
		if (wParam == VK_TAB) {
			window->moveFocus(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
			return 0;
		}
		if (wParam == VK_RETURN) {
			//Enter that confirms an IME composition only commits the text, and a held Enter
			//adds or saves once (issue #196, app-core/EditEnter.h)
			switch (editEnterAction((lParam & (1 << 30)) != 0, editIsComposing(hEdit))) {
			case EditEnterAction::ToIme:
				break;
			case EditEnterAction::Ignore:
				return 0;
			case EditEnterAction::Activate:
				window->onEditEnter((int)id);
				return 0;
			}
			break;
		}
		if (wParam == VK_ESCAPE) {
			if (editIsComposing(hEdit))
				break; //Esc cancels the composition, not the window
			window->close();
			return 0;
		}
		break;
	case WM_CHAR:
		if (wParam == '\t' || wParam == '\r' || wParam == 27)
			return 0; //handled on key down, no beep
		break;
	case WM_SETFOCUS:
		window->focus = window->indexOf(F_EDIT, (int)id);
		window->focusVisible = false;
		InvalidateRect(window->hWnd, NULL, FALSE);
		break;
	case WM_KILLFOCUS:
		InvalidateRect(window->hWnd, NULL, FALSE);
		break;
	}
	return DefSubclassProc(hEdit, uMsg, wParam, lParam);
}

LRESULT FluentWindow::handleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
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
		if (resizable && placed)
			relayout();
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_GETMINMAXINFO:
		if (resizable) {
			RECT frame = { 0, 0, s(minWidth), s(minHeight) };
			adjustWindowRect(frame, (DWORD)GetWindowLongPtr(hWnd, GWL_STYLE), dpi);
			MINMAXINFO* info = (MINMAXINFO*)lParam;
			info->ptMinTrackSize.x = frame.right - frame.left;
			info->ptMinTrackSize.y = frame.bottom - frame.top;
			return 0;
		}
		break;
	case WM_DPICHANGED: {
		dpi = HIWORD(wParam);
		readTextScale();
		createFonts();
		RECT* suggested = (RECT*)lParam;
		SetWindowPos(hWnd, NULL, suggested->left, suggested->top,
			suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
		relayout();
		if (!resizable) {
			fit();
			relayout();
		}
		return 0;
	}
	case WM_SETTINGCHANGE:
	case WM_THEMECHANGED:
	case WM_SYSCOLORCHANGE:
		if (ThemeHelper::isThemeChangedMessage(uMsg, lParam)) {
			applyTheme();
			relayout(); //the texts carry the color they were laid out with
		}
		if (uMsg == WM_SETTINGCHANGE && readTextScale())
			onTextScaleChanged();
		break;
	case WM_DWMCOLORIZATIONCOLORCHANGED:
		applyTheme(); //the accent color changed
		relayout();
		break;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORSTATIC:
		SetTextColor((HDC)wParam, editText);
		SetBkColor((HDC)wParam, editBack);
		return (LRESULT)editBrush;
	case WM_COMMAND:
		if (HIWORD(wParam) == EN_CHANGE)
			onEditChange(LOWORD(wParam));
		return 0;
	case WM_MOUSEMOVE: {
		if (!trackingMouse) {
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
			TrackMouseEvent(&tme);
			trackingMouse = true;
		}
		if (customDrag && focus >= 0 && controls[focus].kind == F_CUSTOM) {
			onCustomMouse(controls[focus], uMsg, pt);
			return 0;
		}
		int index = hitTest(pt);
		if (index >= 0 && controls[index].kind == F_CUSTOM)
			onCustomMouse(controls[index], uMsg, pt);
		if (index != hot) {
			if (hot >= 0 && hot < (int)controls.size() && controls[hot].kind == F_CUSTOM)
				onCustomMouse(controls[hot], WM_MOUSELEAVE, pt);
			hot = index;
			InvalidateRect(hWnd, NULL, FALSE);
		}
		return 0;
	}
	case WM_MOUSELEAVE:
		trackingMouse = false;
		if (hot >= 0 && hot < (int)controls.size() && controls[hot].kind == F_CUSTOM)
			onCustomMouse(controls[hot], WM_MOUSELEAVE, pt);
		hot = -1;
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_SETCURSOR:
		if (LOWORD(lParam) == HTCLIENT) {
			bool onLink = hot >= 0 && hot < (int)controls.size() && (controls[hot].kind == F_LINK || controls[hot].kind == F_HOTKEY);
			bool onField = hot >= 0 && hot < (int)controls.size() && controls[hot].kind == F_EDIT;
			SetCursor(LoadCursor(NULL, onLink ? IDC_HAND : onField ? IDC_IBEAM : IDC_ARROW));
			return TRUE;
		}
		break;
	case WM_MOUSEWHEEL: {
		POINT screen = pt;
		ScreenToClient(hWnd, &screen);
		onWheel(screen, GET_WHEEL_DELTA_WPARAM(wParam));
		return 0;
	}
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK: {
		int index = hitTest(pt);
		if (capturing >= 0 && (index < 0 || controls[index].kind != F_HOTKEY || controls[index].id != capturing))
			endCapture();
		index = hitTest(pt);
		focusVisible = false;
		if (index >= 0 && controls[index].kind == F_EDIT) {
			focusEdit(controls[index].id);
			return 0;
		}
		SetFocus(hWnd);
		if (index >= 0 && controls[index].kind == F_CUSTOM) {
			focus = index;
			customDrag = onCustomMouse(controls[index], uMsg, pt);
			if (customDrag)
				SetCapture(hWnd);
			InvalidateRect(hWnd, NULL, FALSE);
			return 0;
		}
		if (index >= 0) {
			pressed = index;
			SetCapture(hWnd);
		}
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_LBUTTONUP: {
		if (customDrag) {
			customDrag = false;
			ReleaseCapture();
			if (focus >= 0 && controls[focus].kind == F_CUSTOM)
				onCustomMouse(controls[focus], uMsg, pt);
			return 0;
		}
		if (pressed < 0)
			return 0;
		int was = pressed;
		pressed = -1;
		ReleaseCapture();
		if (hitTest(pt) == was) {
			focus = was;
			activate(was);
		}
		if (hWnd)
			InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}
	case WM_CAPTURECHANGED:
		customDrag = false;
		pressed = -1;
		return 0;
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (capturing >= 0) {
			onCaptureKey(uMsg, wParam);
			return 0;
		}
		if (uMsg != WM_KEYDOWN)
			break;
		if (focus >= 0 && focus < (int)controls.size() && controls[focus].kind == F_CUSTOM && onCustomKey(controls[focus], wParam))
			return 0;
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
			if (!(lParam & 0x40000000) && focus >= 0) { //ignore auto-repeat
				focusVisible = true;
				activate(focus);
			}
			return 0;
		case VK_ESCAPE:
			close();
			return 0;
		}
		break;
	case WM_CHAR:
	case WM_SYSCHAR:
		if (capturing >= 0)
			return 0;
		break;
	case WM_ACTIVATE:
		noteTypingFocus(LOWORD(wParam) != WA_INACTIVE);
		//Windows sends no message of its own when Text size changes, so look again on the way back
		if (LOWORD(wParam) != WA_INACTIVE && readTextScale())
			onTextScaleChanged();
		break;
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
		if (uMsg == WM_KILLFOCUS)
			endCapture();
		else if (accessible)
			NotifyWinEvent(EVENT_OBJECT_FOCUS, hWnd, OBJID_CLIENT, focus >= 0 && isAccExposed(focus) ? accChildId(focus) : CHILDID_SELF);
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	case WM_GETOBJECT:
		if ((DWORD)lParam == (DWORD)OBJID_CLIENT) {
			//the reader's calls arrive through COM; this thread may never have needed it before
			static HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
			(void)com;
			if (!accessible)
				accessible = newAccessible(this);
			return LresultFromObject(IID_IAccessible, wParam, (IAccessible*)accessible);
		}
		break;
	case WM_FLUENT_ACC_ACTION: {
		//a reader's default action: focus the control and use it like Space would
		int index = indexOf((int)wParam, (int)lParam);
		if (index >= 0 && isFocusable(controls[index])) {
			bool edit = controls[index].kind == F_EDIT;
			setFocusTo(index);
			if (!edit)
				activate(index);
		}
		return 0;
	}
	case WM_CLOSE:
		endCapture();
		//the window is gone afterwards
		onClosed();
		return 0;
	}
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}
