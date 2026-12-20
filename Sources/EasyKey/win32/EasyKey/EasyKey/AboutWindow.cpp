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
#include "AboutWindow.h"
#include "Updater.h"
#include "ThemeHelper.h"

#define WINDOW_WIDTH 380

enum {
	ID_HOME = 1, ID_GITLAB, ID_RELEASES, ID_RELEASES_GITLAB, ID_OPENKEY, ID_UPDATE, ID_INSTALL, ID_WHATS_NEW
};

AboutWindow::AboutWindow(const HINSTANCE& hInstance) : FluentWindow(hInstance) {
}

void AboutWindow::show() {
	//a check the tray or Settings already ran: offer it straight away
	updateVersion = Updater::availableVersion();
	if (!updateVersion.empty())
		updateState = UPDATE_AVAILABLE;
	create(title(), WINDOW_WIDTH, NULL);
}

wstring AboutWindow::title() const {
	return TR("Giới thiệu EasyKey Legacy", "About EasyKey Legacy");
}

//like About This Mac: the icon, the name and the version centred at the top, the links in one
//card of rows like the settings window's, the update check and the copyright below
void AboutWindow::layout() {
	int layoutWidth = clientWidth();
	int side = s(16);
	int y = s(24);

	int icon = s(72);
	addBadge(makeRect((layoutWidth - icon) / 2, y, icon, icon));
	y += icon + s(12);
	addText(L"EasyKey Legacy", makeRect(side, y, layoutWidth - side * 2, s(26)), fontDisplay, 0, 1);
	y += s(28);
	addText(TR("Bộ gõ tiếng Việt cho Windows 11", "Vietnamese keyboard for Windows 11"), makeRect(side, y, layoutWidth - side * 2, s(18)), fontSmall, pal.sub, 1);
	y += s(18);
	addText(TR("Phiên bản ", "Version ") + EasyKeyHelper::getVersionString(), makeRect(side, y, layoutWidth - side * 2, s(18)), fontCaption, pal.sub, 1);
	y += s(18) + s(20);

	//links, one row each, with a small logo for GitHub and GitLab; the Releases row has one link per site.
	//GitLab's orange gives way to the contrast theme's link color
	const DWORD gitlabOrange = ThemeHelper::isHighContrast() ? 0 : 0xFFFC6D26;
	struct { int id; LPCTSTR label; LPCTSTR link; int mark; } rows[] = {
		//the GitHub and GitLab marks name the site, so the links show the repository alone and fit the row
		{ ID_HOME, TR("Trang chủ", "Home page"), _T("iamcino/EasyKey-Legacy"), MARK_GITHUB },
		{ ID_GITLAB, L"GitLab", _T("cino-group/easykey-legacy"), MARK_GITLAB },
		{ ID_RELEASES, TR("Các phiên bản", "Releases"), L"GitHub", MARK_GITHUB },
		{ ID_OPENKEY, TR("Dựa trên", "Based on"), TR("OpenKey của Mai Vũ Tuyên (GPLv3)", "OpenKey by Mai Vũ Tuyên (GPLv3)"), MARK_NONE },
	};
	const int rowCount = sizeof(rows) / sizeof(rows[0]);
	int rowH = s(38), left = side, right = layoutWidth - side;
	addCard(makeRect(left, y, right - left, rowH * rowCount));
	for (int i = 0; i < rowCount; i++) {
		if (i > 0)
			addDivider(left + s(16), right - s(16), y);
		addText(rows[i].label, makeRect(left + s(16), y, s(110), rowH), fontBody);
		int linkRight = right - s(14);
		int linkTop = y + (rowH - s(22)) / 2;
		if (rows[i].id == ID_RELEASES) {
			int gitlabW = linkWidth(L"GitLab", MARK_GITLAB);
			addLink(ID_RELEASES_GITLAB, L"GitLab", linkRight - gitlabW, linkTop, s(22), MARK_GITLAB, gitlabOrange);
			linkRight -= gitlabW + s(16);
		}
		int linkW = linkWidth(rows[i].link, rows[i].mark);
		addLink(rows[i].id, rows[i].link, linkRight - linkW, linkTop, s(22), rows[i].mark,
			rows[i].mark == MARK_GITLAB ? gitlabOrange : rows[i].mark == MARK_GITHUB ? pal.text : 0);
		y += rowH;
	}
	y += s(18);

	//one button that says what it does next: check, then install the version it found.
	//While a check or a download runs it says so and cannot be pressed again
	wstring version = utf8ToWideString(updateVersion);
	wstring update = TR("Kiểm tra cập nhật", "Check for updates");
	int updateId = ID_UPDATE;
	bool updateEnabled = true;
	if (updateState == UPDATE_CHECKING) {
		update = TR("Đang kiểm tra…", "Checking…");
		updateEnabled = false;
	} else if (updateState == UPDATE_AVAILABLE) {
		update = TR("Cập nhật lên ", "Update to ") + version;
		updateId = ID_INSTALL;
	} else if (updateState == UPDATE_DOWNLOADING) {
		update = TR("Đang tải ", "Downloading ") + version + L"…";
		updateEnabled = false;
	} else if (updateState == UPDATE_INSTALLED) {
		//the new exe is in place and runs at the next start: a check now would offer it again
		update = TR("Đã cài ", "Installed ") + version;
		updateEnabled = false;
	}
	int updateW = buttonWidth(update);
	addButton(updateId, update, makeRect((layoutWidth - updateW) / 2, y, updateW, s(30)), true, updateEnabled);
	y += s(30);
	//the result, kept while About stays open. Its row is always reserved,
	//so a result never pushes the copyright out of the fixed-size window
	if (!updateStatus.empty()) {
		addText(updateStatus, makeRect(side, y + s(6), layoutWidth - side * 2, s(18)), fontCaption, pal.sub, 1);
	} else if (updateState == UPDATE_AVAILABLE) {
		wstring notes = TR("Xem có gì mới trong ", "What's new in ") + version;
		addLink(ID_WHATS_NEW, notes, (layoutWidth - linkWidth(notes)) / 2, y + s(2), s(22));
	}
	y += s(24);
	y += s(14);
	addText(L"© 2026 Cino", makeRect(side, y, layoutWidth - side * 2, s(16)), fontCaption, pal.sub, 1);
	y += s(16) + s(18);
	contentHeight = y;
}

void AboutWindow::setUpdateState(const int& state, const wstring& status) {
	updateState = state;
	updateStatus = status;
	refit();
}

void AboutWindow::beginUpdateCheck() {
	if (updateState == UPDATE_DOWNLOADING || updateState == UPDATE_INSTALLED)
		return;
	if (!Updater::checkInline(hWnd)) {
		//another updater job is running and will not report here:
		//fall back to the last known state instead of a hanging text
		updateVersion = Updater::availableVersion();
		if (updateVersion.empty())
			setUpdateState(UPDATE_IDLE, TR("Đang có lượt kiểm tra khác, thử lại sau", "Another check is running, try again soon"));
		else
			setUpdateState(UPDATE_AVAILABLE, L"");
		return;
	}
	setUpdateState(UPDATE_CHECKING, L"");
}

//relayout and resize to the content, like a Text size change: the window does not resize itself
void AboutWindow::refit() {
	relayout();
	fit();
	relayout();
}

void AboutWindow::showCheckResult(const int& result, const string& version) {
	switch (result) {
	case INLINE_UPDATE_AVAILABLE:
		updateVersion = version;
		setUpdateState(UPDATE_AVAILABLE, L"");
		break;
	case INLINE_FAILED:
		setUpdateState(UPDATE_IDLE, TR("Chưa kiểm tra được, hãy xem lại kết nối mạng", "Could not check, check your connection"));
		break;
	default:
		setUpdateState(UPDATE_IDLE, TR("✓ Đã là bản mới nhất", "✓ Up to date"));
		break;
	}
}

void AboutWindow::showUpdateFound() {
	//a running check or download reports on its own
	if (updateState != UPDATE_IDLE || Updater::availableVersion().empty())
		return;
	updateVersion = Updater::availableVersion();
	setUpdateState(UPDATE_AVAILABLE, L"");
}

void AboutWindow::showUpdateStage(const int& stage, const string& version) {
	if (!version.empty())
		updateVersion = version;
	switch (stage) {
	case UPDATE_STAGE_DOWNLOADING:
		setUpdateState(UPDATE_DOWNLOADING, TR("EasyKey sẽ tự khởi động lại khi cài xong", "EasyKey restarts by itself when done"));
		break;
	case UPDATE_STAGE_FAILED:
		//the dialog that follows says why and offers the download page
		setUpdateState(UPDATE_AVAILABLE, TR("Chưa cập nhật được, bấm nút để thử lại", "The update did not finish, press to retry"));
		break;
	case UPDATE_STAGE_RESTART_NEEDED:
		setUpdateState(UPDATE_INSTALLED, TR("Hãy khởi động lại EasyKey để dùng bản mới", "Restart EasyKey to use the new version"));
		break;
	default: //Later
		setUpdateState(UPDATE_AVAILABLE, L"");
		break;
	}
}

//the same dialog as the tray menu and Settings: Update downloads, replaces and restarts
void AboutWindow::installUpdate() {
	if (Updater::offerAvailable(hWnd))
		return;
	if (Updater::availableVersion().empty())
		beginUpdateCheck();
	else
		setUpdateState(UPDATE_AVAILABLE, TR("Đang có lượt cập nhật khác, thử lại sau", "Another update is running, try again soon"));
}

void AboutWindow::onActivate(const int& id) {
	switch (id) {
	case ID_HOME:
		ShellExecute(NULL, _T("open"), _T("https://github.com/iamcino/EasyKey-Legacy"), NULL, NULL, SW_SHOWNORMAL);
		break;
	case ID_GITLAB:
		ShellExecute(NULL, _T("open"), _T("https://gitlab.com/cino-group/easykey-legacy"), NULL, NULL, SW_SHOWNORMAL);
		break;
	case ID_RELEASES:
		ShellExecute(NULL, _T("open"), _T("https://github.com/iamcino/EasyKey-Legacy/releases"), NULL, NULL, SW_SHOWNORMAL);
		break;
	case ID_RELEASES_GITLAB:
		ShellExecute(NULL, _T("open"), _T("https://gitlab.com/cino-group/easykey-legacy/-/releases"), NULL, NULL, SW_SHOWNORMAL);
		break;
	case ID_OPENKEY:
		ShellExecute(NULL, _T("open"), _T("https://github.com/tuyenvm/OpenKey"), NULL, NULL, SW_SHOWNORMAL);
		break;
	case ID_UPDATE:
		beginUpdateCheck();
		break;
	case ID_INSTALL:
		installUpdate();
		break;
	case ID_WHATS_NEW:
		ShellExecute(NULL, _T("open"), Updater::releaseNotesUrl(utf8ToWideString(updateVersion)).c_str(), NULL, NULL, SW_SHOWNORMAL);
		break;
	}
}
