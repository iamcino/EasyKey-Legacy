/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include "MessageWindow.h"

#define WINDOW_WIDTH 340
#define ID_BUTTON 100
#define ID_LINK 1
#define ID_CHECK 2

MessageWindow::MessageWindow() : FluentWindow(GetModuleHandle(NULL)) {
}

int MessageWindow::show(const HWND& owner, Options& options) {
	MessageWindow window;
	window.options = &options;
	HWND top = owner ? GetAncestor(owner, GA_ROOT) : NULL;
	bool disable = top && IsWindowEnabled(top);
	if (disable)
		EnableWindow(top, FALSE);
	window.create(window.title(), WINDOW_WIDTH, top);

	//wait for the answer; the keyboard hook keeps running, it is served by this loop too
	MSG msg;
	msg.wParam = 0; //GetMessage can fail without supplying a quit code.
	bool quit = false;
	while (!window.done && window.getHwnd()) {
		if (GetMessage(&msg, NULL, 0, 0) <= 0) {
			quit = true;
			break;
		}
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (disable)
		EnableWindow(top, TRUE);
	window.destroy();
	if (top)
		SetForegroundWindow(top);
	if (quit)
		PostQuitMessage((int)msg.wParam);
	return window.result;
}

void MessageWindow::notice(const HWND& owner, const wstring& heading, const wstring& text) {
	Options options;
	options.heading = heading;
	options.text = text;
	options.buttons.push_back(TR("OK", "OK"));
	show(owner, options);
}

bool MessageWindow::ask(const HWND& owner, const wstring& heading, const wstring& text, const wstring& yes, const wstring& no) {
	Options options;
	options.heading = heading;
	options.text = text;
	options.buttons.push_back(yes);
	options.buttons.push_back(no);
	return show(owner, options) == 0;
}

wstring MessageWindow::title() const {
	return L"EasyKey Legacy";
}

//an alert like the ones on a Mac: the app icon, the heading and the text centred above
//the answers, which share the width; more than two, or long ones, stack with the main one on top
void MessageWindow::layout() {
	int layoutWidth = clientWidth();
	int pad = s(20);
	int inner = layoutWidth - pad * 2;
	int y = s(20);
	int icon = s(56);
	addBadge(makeRect((layoutWidth - icon) / 2, y, icon, icon));
	y += icon + s(12);
	if (!options->heading.empty()) {
		int h = textHeight(fontTitle, options->heading, inner);
		addText(options->heading, makeRect(pad, y, inner, h), fontTitle, 0, 1, true);
		y += h + s(6);
	}
	if (!options->text.empty()) {
		int h = textHeight(fontSmall, options->text, inner);
		addText(options->text, makeRect(pad, y, inner, h), fontSmall, 0, 1, true);
		y += h + s(6);
	}
	if (!options->link.empty()) {
		int w = linkWidth(options->link);
		addLink(ID_LINK, options->link, (layoutWidth - w) / 2, y, s(24));
		y += s(26);
	}
	if (!options->check.empty()) {
		y += s(4);
		addSwitchRow(ID_CHECK, options->check, L"", makeRect(pad - s(16), y, inner + s(32), s(38)), options->checked, false);
		y += s(38);
	}

	y += s(14);
	int gap = s(8), count = (int)options->buttons.size();
	int buttonH = s(30);
	int widest = 0;
	for (auto& text : options->buttons)
		widest = max(widest, textWidth(fontSmall, text) + s(24));
	bool sideBySide = count <= 2 && widest * count + gap * (count - 1) <= inner;
	int buttonW = sideBySide ? (inner - gap * (count - 1)) / max(1, count) : inner;
	int first = -1;
	for (int i = 0; i < count; i++) {
		RECT rc = sideBySide ? makeRect(pad + i * (buttonW + gap), y, buttonW, buttonH) : makeRect(pad, y, inner, buttonH);
		int index = addButton(ID_BUTTON + i, options->buttons[i], rc, i == 0 && !options->noDefault);
		if (i == 0)
			first = index;
		if (!sideBySide)
			y += buttonH + gap;
	}
	y += sideBySide ? buttonH : -gap;
	contentHeight = y + s(18);
	//Enter answers with the main button; a question with no main answer waits for a pick
	if (focus < 0 && !options->noDefault)
		focus = first;
}

void MessageWindow::onActivate(const int& id) {
	if (id == ID_LINK) {
		ShellExecute(NULL, _T("open"), options->linkUrl.c_str(), NULL, NULL, SW_SHOWNORMAL);
		return;
	}
	result = id - ID_BUTTON;
	done = true;
}

void MessageWindow::onToggle(const int& /*id*/) {
	options->checked = !options->checked;
	relayout();
}

void MessageWindow::onClosed() {
	done = true;
}
