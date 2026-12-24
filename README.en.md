<div align="center">

<img src="docs/images/easykey.png" width="96" alt="EasyKey">

# EasyKey Legacy

A Vietnamese input method for Windows 11. A single program file, no installer.

This is EasyKey 1.x, named **EasyKey Legacy** from 1.6.0. The [new EasyKey](https://github.com/iamcino/EasyKey/releases/latest) is out, as a separate program. Legacy is still maintained: bug fixes, security and Windows compatibility, no new features. EasyKey Legacy asks whether you want to move to the new one or stay; nothing moves by itself.

[Tiếng Việt](README.md) · **English**

[![GitHub](https://img.shields.io/github/v/release/iamcino/EasyKey-Legacy?label=GitHub&logo=github&color=0a7aff)](https://github.com/iamcino/EasyKey-Legacy/releases/latest)
[![GitLab](https://img.shields.io/gitlab/v/release/cino-group/easykey-legacy?label=GitLab&logo=gitlab&color=fc6d26)](https://gitlab.com/cino-group/easykey-legacy/-/releases)
[![MSBuild](https://github.com/iamcino/EasyKey-Legacy/actions/workflows/msbuild.yml/badge.svg?branch=master)](https://github.com/iamcino/EasyKey-Legacy/actions/workflows/msbuild.yml)
![Platform](https://img.shields.io/badge/platform-Windows%2011%20x64-0a7aff)
[![License: GPL v3](https://img.shields.io/badge/license-GPL%20v3-green)](LICENSE)

### ⬇ Download EasyKey-Legacy.exe: [from GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest/download/EasyKey-Legacy.exe) · [from GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases/permalink/latest/downloads/EasyKey-Legacy.exe)

Releases: [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest) · [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases) · [What's new](CHANGELOG.en.md) · [Report a bug](https://github.com/iamcino/EasyKey-Legacy/issues)

<img src="docs/screenshots/settings-dark-en.png" width="420" alt="EasyKey Settings window">

<details>
<summary>Screenshots</summary>

| Settings light | Advanced | About |
|---|---|---|
| <img src="docs/screenshots/settings-light-en.png" width="280"> | <img src="docs/screenshots/advanced-dark-en.png" width="280"> | <img src="docs/screenshots/about-dark-en.png" width="240"> |

| Convert text | Mixed pop-up | English pop-up |
|---|---|---|
| <img src="docs/screenshots/convert-dark-en.png" width="280"> | <img src="docs/screenshots/popup-mixed-en.png" width="280"> | <img src="docs/screenshots/popup-english-en.png" width="280"> |

</details>



</div>

---

## Start here

1. Download `EasyKey-Legacy.exe` [from GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest/download/EasyKey-Legacy.exe) or [from GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases/permalink/latest/downloads/EasyKey-Legacy.exe) and open it. You do not need an administrator account, .NET, or the Visual C++ Redistributable.
2. The first time you open it from Downloads or a temporary folder, EasyKey asks **Move EasyKey Legacy to a permanent folder?**. **Move** copies it to `%LOCALAPPDATA%\Programs\EasyKey Legacy` and runs it from there. **Keep it here** leaves the file where it is. If OpenKey is already installed, the first run copies its settings and shortcut list from `HKCU\Software\TuyenMai\OpenKey`.
3. Defaults: Telex, Unicode, **Vietnamese**, **Smart typing** on, **Shortcuts: ko → không** on, and **Start with Windows** on.

The icon sits in the notification area. A single click cycles **Vietnamese** → **Mixed** → **English**. A double-click opens Settings. A right-click opens the menu. The default switch keys are **Alt + Z**, in that same order. If Windows warns you when you open the file, see [Windows warnings](#windows-warnings).

## Vietnamese typing

Three input methods: **Telex**, **VNI**, and **Simple Telex**. Change them on the **Input method** row in Settings, in the tray menu under **Input method**, or with a hotkey if you turn on **Switch input method with keys** (Advanced › Typing). That hotkey is off by default. When it is on, it cycles Telex → VNI → Simple Telex.

**Smart typing** is on by default: EasyKey adds marks only when the word is valid Vietnamese. **Esc puts back the keys typed** is also on by default. Press **Esc** immediately after the word and you get the keys back, for example việt → vieejt.

**Modern marks: hoà, thuý** is off by default, so the classic marks (hòa, thúy) are what you get. Turn it on under Advanced › Typing if you want hoà, thuý.

**Shortcuts: ko → không** is on by default. On a first run with no shortcut list yet, EasyKey adds five entries: ko → không, dc → được, vs → với, mn → mọi người, ntn → như thế nào. There is no length limit. Edit them from the tray menu › **Shortcut list…** (the window title is **Shortcut list**). Two related options are off by default, under Advanced › Quick typing and shortcuts:

- **Match the capitalization of shortcuts**: if you capitalize the shortcut, the expansion is capitalized too.
- **Also use shortcuts in English mode**.

In the Windows 11 Notepad, shortcuts are pasted through the clipboard, because Notepad loses letters it receives one by one. About a second later EasyKey puts the old content back: text with its formatting, files, or a picture. Data private to a program, such as the formulas of copied Excel cells, is not kept. If the clipboard holds something EasyKey cannot put back, it types the letters one by one as before.

Three quick-typing options are also off by default, in that same group:

- **Quick typing: cc → ch, gg → gi, nn → ng…**
- **First consonants: f → ph, j → gi, w → qu**
- **Last consonants: g → ng, h → nh, k → ch**

**Capitalize the first letter of sentences** is off by default. When it is on, EasyKey capitalizes the start of a sentence, including after ? and !.

The default character encoding is **Unicode**. The others are under Advanced › **Character encoding** › **Typing encoding**: **Unicode combining**, **TCVN3 (ABC)**, **VNI Windows**, **CP 1258**. The row says "Legacy ones are for old fonts". **Remember the encoding per app** is on by default.

Tray menu › **Convert text…**, or the **Convert text** link at the bottom of Settings, opens the **Convert text** window. EasyKey converts whatever is on the clipboard. The default direction is **TCVN3 (ABC)** to **Unicode**, with letter case **Keep as is**. You can set **Keys** in that window. Until you do, the row shows **No key set**.

## Mixed English and Vietnamese

**Mixed** is for sentences that use both languages. You type with Telex, or whichever input method is selected. When a word ends, EasyKey decides whether it was English or Vietnamese. An English word is replaced by the exact keys you typed.

Vietnamese comes first: a word typed on its own or at the start that is also a Vietnamese word comes out Vietnamese, for example "as" gives "á", unless the English word is far more common. A clear English word typed next turns the first word back: "this is" gives "this is", not "thí is". "There are" does not become "Thể are". "chạy test" keeps "test", while "bánh tét" and "thịt tét" stay Vietnamese. `snake_case`, `camelCase`, letters mixed with digits, and email addresses keep the keys you typed.

EasyKey decides one word at a time, when the word ends, and does not go back to change an earlier word, except the first word described above. To let the next English word correct harder cases too ("this the", "its the" instead of "thí the", "ít the"), turn on **Fix the last word from the next one** under Advanced › Typing. It is off by default and does nothing with the VNI Windows and Unicode combining code tables. If the evidence is thin, it keeps Vietnamese. Press **Esc** right after a word it got wrong.

**Alt + Z**, or one click on the tray icon, cycles **Vietnamese** → **Mixed** → **English**. For only two modes, turn on **Only 2 modes (English and Vietnamese)** under Advanced › Typing. It is off by default. While it is on, **Mixed** disappears from Settings and from the tray menu.

## Game mode

In a game, control keys go straight to the game and skip the input method. Chat can still be typed in Vietnamese.

Two games are built in and on until you turn them off. The menu marks them **[built-in]**:

- `TFTClient-Win64-Shipping.exe`
- `League of Legends.exe`

`LeagueClientUx.exe` is the League lobby. It is not a built-in game. `TFTClient.exe` is not the match file either. Clear the check on a **[built-in]** row to turn that game off.

To add another game:

1. Start the game.
2. Right-click the tray icon › **Game mode**, or open Settings › Advanced › **Apps** › **Game mode** › **Games**.
3. Choose a **Turn on for** row, or **Browse .exe file…**.

The menu lists at most three running windows. EasyKey ranks the window you just left first, then a window that nearly fills its screen. When those weights are equal, a known game (built-in or already saved) is listed ahead of an unknown program. A window running as administrator, while EasyKey itself is not, is ranked lower and labeled **[Admin required]**. Explorer, Notepad, Word, and other system or office windows are left out. If there is nothing to offer, the menu shows **No running games found**.

When game mode turns on, EasyKey shows **Game mode on**. If you used **Browse .exe file…**, the notice asks you to pick the match executable, not the launcher.

While that game is in front:

- Keys go straight to the game. EasyKey's switch keys do nothing.
- **Enter** without Alt or Ctrl opens chat. In chat, keys go through the input method in the current mode: Vietnamese, Mixed, or English. **Enter** again sends the line and closes chat. **Esc** closes chat.
- A left, right, or middle click leaves chat at once. Moving the mouse, the wheel, and the side buttons do not.
- A command that starts with `/` stays as raw keys until Space or Enter.
- Alt+Tab to another app leaves that app on its own mode. Coming back to the game window keeps game mode on that window.

If the game runs as administrator, EasyKey shows **Admin required**. Turn on **Run as administrator** (Advanced › System) and restart when asked. EasyKey does not elevate itself. A few games ignore simulated keys. Switch to **English** for chat in those. The **Game mode** row in Settings says the same thing.

## Per app

**Remember Vietnamese/English per app** is on by default (Advanced › Apps). When you switch windows, EasyKey restores the mode saved for that exe, including Microsoft Store apps hosted in `ApplicationFrameHost.exe`. **Remember the encoding per app** is on by default too. Game mode does not overwrite this memory.

**Turn off typing in an app**: tray menu › **Turn off typing in (app name)**, for the app you just used. In that app every key goes straight through, with no marks and no shortcuts, as in a password field. Click again to turn it back on. KeePass, KeePassXC, Bitwarden and 1Password are off from the start; clear the check on that row to type Vietnamese in them.

**Auto-raw in password fields** is on by default (Advanced › Typing). In a password field, EasyKey adds no marks and expands no shortcuts. A Windows `Edit` control with the password style is recognized at once. A web field is recognized through UI Automation or MSAA when the field reports that it is a password. EasyKey does not read the field. During the short wait for that first answer, keys stay raw.

In Chrome, Edge, and Brave, EasyKey selects the last character before deleting it in the address bar and the browser's other fields, so letters are not doubled. Inside web pages it only sends ordinary backspaces.

**Send text through the clipboard** is off by default (Advanced › Typing). When it is on, each time a mark is added EasyKey puts the text on the clipboard and sends Shift+Insert. That replaces whatever you had copied. Turn it on only for an app that mangles marked text.

Windows does not let a normal program send keys into an app that is running as administrator. EasyKey tells you once per such app, and points you at **Run as administrator**. That option is off by default. EasyKey no longer uses a Task Scheduler task: a task an older version created is deleted - Windows lets only an elevated process delete it, so the deletion completes on the first elevated run, at the latest the next logon. With **Run as administrator** on, EasyKey starts unelevated and relaunches itself as administrator after verifying its own signature, so Windows asks for UAC approval each session.

**Warn when another Vietnamese keyboard runs** is on by default (Advanced › System). EasyKey looks for UniKey, EVKey, OpenKey, GoTiengViet, Vietkey, and the Windows Vietnamese keyboard. Two input methods at once often add marks twice, for example "vieejt". Turn the other one off. You do not have to uninstall it.

## Interface

The main screen has the mode buttons (**Vietnamese**, **Mixed**, **English**), the **Shortcut** row, and the **Input method** row. Everything else is under **Advanced**. The groups are **Typing**, **Appearance**, **Character encoding**, **Spelling**, **Quick typing and shortcuts**, **Apps**, and **System**.

**Display language** defaults to **Auto** (follows Windows; the Vietnamese interface says **Tự động**). The other two choices are labeled **Tiếng Việt** and **English** in both interfaces.

**Color mode** defaults to **Auto** (follows Windows). The other choices are **Light** and **Dark**. **Accent color** also defaults to **Auto**, the Windows accent. There are seven presets (Indigo, Lavender, Teal, Lime, Coral, Rose, Mocha) and **Custom**.

**Window style** (Advanced › **Appearance**) offers **Solid**, the default, with the Mica backdrop and solid cards as before, and **Glass**, which uses the Acrylic backdrop to blur the desktop behind the window, with partly see-through cards and buttons, a light edge and a soft shine at the top; the tray icon becomes a frosted tile too. Glass covers Settings, About, the alerts, **Convert text**, **Shortcut list** and the switch notice. Glass needs Windows 11 22H2 or later with transparency effects on; on Windows 10, with transparency effects off or with a contrast theme, the windows look like Solid. The screenshots in this document use Glass.


**Show a notice when switching** is on by default. The popup stays hidden while Windows reports a full-screen game, video, or presentation. **Beep when switching** is off by default.

The tray icon shows a **V** on a filled tile for Vietnamese, a **V** on a hollow tile with only an accent-colored edge for Mixed, and an **E** on a grey tile for English. A green arrow means a newer version is available. A red dot on the icon means the key log is recording (see [Wrong text](#wrong-text)); the dot takes the arrow's place when both apply. The tooltip reads like "EasyKey: typing Vietnamese", and adds "recording key log" while the log is on.

## Updates

**Check for updates automatically** is on by default (Advanced › System). EasyKey checks at startup and every 6 hours. It reads the `version.json` attached to the latest release on GitHub first, then on GitLab if GitHub does not answer. When a newer version exists, the tray icon gains a green arrow and the **Check for updates…** item becomes **Update to** plus the version number. Settings shows **↑ Update to** with the same number. Nothing is installed until you agree.

The dialog offers **Update** or **Later**. EasyKey downloads `EasyKey-Legacy.exe` and `EasyKey-Legacy.exe.sha256` from the release host that answered the check, compares the SHA-256, checks the signature, and restarts. The file on your PC keeps its name, except that an `EasyKey.exe` from an older version becomes `EasyKey Legacy.exe`. The release page still has `EasyKey.exe`, identical to `EasyKey-Legacy.exe`, so versions up to 1.6.6 can update themselves. The startup entry and the desktop shortcut follow. If you pinned EasyKey to the taskbar and that icon no longer opens it, pin it again. If several Windows accounts share one file, each of the other accounts has to open `EasyKey Legacy.exe` once for it to start with Windows again. A file that fails the checksum, or whose EasyKey signature or timestamp does not verify, is not installed.

To check now: tray menu › **Check for updates…**. If you already have the latest, the notice is **EasyKey Legacy is up to date**. If the check fails, it is **Could not check for updates**.

## Quick tips

| To… | Do this |
|---|---|
| Cycle Vietnamese → Mixed → English | **Alt + Z**, or single-click the tray icon |
| Open Settings | Double-click the tray icon, or the menu › **Settings…** |
| Undo a wrong mark | **Esc** right after the word |
| Change input method or encoding | Tray menu › **Input method** or **Character encoding** |
| Turn on game mode | Tray menu › **Game mode** |
| Change the switch hotkey | Settings › **Shortcut** › **Edit** |
| Add a shortcut | Tray menu › **Shortcut list…** |
| Stop starting with Windows | Advanced › System › **Start with Windows** |

## FAQ

**Which Windows do I need?**
Windows 11, 64-bit. This is the supported and recommended version.

EasyKey also runs on Windows 10 64-bit (version 22H2), but Windows 10 is not officially supported, because Microsoft has ended support for it. Typing works the same; the windows have no Mica background and no Windows 11 rounded corners.

**Do I have to uninstall UniKey or EVKey?**
No. Turn them off while you use EasyKey. See the warning above.

**Does EasyKey send what I type anywhere?**
No. Keys are handled on your computer. EasyKey does not record them unless you turn on the log under [Wrong text](#wrong-text). The only connections it opens on its own are to read `version.json` and, after you agree, to download an update. See the [privacy policy](PRIVACY.md#english).

**How is EasyKey different from OpenKey?**
The typing engine comes from OpenKey. The interface, Mixed, game mode, and the updater are EasyKey's.

**Why both GitHub and GitLab?**
Every release is published in both places, with the same signed files. The update check tries GitHub first, then GitLab. Source: [GitHub](https://github.com/iamcino/EasyKey-Legacy) and [GitLab](https://gitlab.com/cino-group/easykey-legacy).

**Is there a macOS, Linux, 32-bit, or ARM build?**
No. Windows x64 only.

**How do I reset settings?**
Advanced › System › **Reset all settings**. The dialog says **Your shortcut list is kept.**

**How do I remove EasyKey?**
Advanced › System › **Remove EasyKey Legacy from Windows**, then confirm **Remove**. EasyKey quits, deletes its startup entry, its desktop shortcut, the `HKCU\Software\EasyKey Legacy` key, and the shortcut list, then opens the folder that contains the program file so you can delete it if you want.

**What happens to EasyKey Legacy once I install the new EasyKey?**
EasyKey Legacy asks which one you want to type with. **Use the new EasyKey** closes Legacy and stops it starting with Windows; its settings are kept. **Stay on EasyKey Legacy** keeps it running and it does not ask again. If you close the question without choosing, it comes back the next time Legacy starts.

## Troubleshooting

### Windows warnings

Releases are signed with the project's own certificate, not a commercial one. The first time you open the file, Windows may show "Windows protected your PC" or "Unknown publisher". Click **More info**, then **Run anyway**.

Antivirus software sometimes flags an input method, because it has to read keystrokes to add marks. To check that the file is a release build:

- Download only from the release pages on [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) or [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases).
- In PowerShell, in the file's folder, run `(Get-AuthenticodeSignature ".\EasyKey Legacy.exe").SignerCertificate.Thumbprint` (a file you downloaded and did not move to the permanent folder is `EasyKey-Legacy.exe`). It must print `073FF7FEF09B3E51C8863CA5B2168A79D396976A`.
- Each release includes `virustotal-<version>.json`, which links to that build's VirusTotal report.

SHA-256 hashes and the signature check are in [SECURITY.md](SECURITY.md#verifying-a-download). A build you make yourself does not carry this signature.

### Vietnamese spell check

Red underlines under Vietnamese words come from the app checking spelling in English, not from EasyKey. The button **Red underlines under Vietnamese?** under Advanced › Spelling opens this section.

- **Chrome, Edge, Cốc Cốc:** Settings › Languages, add Vietnamese and turn on spell check for it, or turn off English spell check.
- **Word, Outlook, PowerPoint:** select the text, Review › Language › Set Proofing Language › Vietnamese, or tick "Do not check spelling or grammar".
- **Notepad:** Settings (the gear) › turn off Spell check.

Adding Vietnamese under Windows Settings › Language also removes the underlines, and it brings the Windows ENG/VIE indicator back to the taskbar.

### Vietnamese doesn't work in one app

- The app is running as administrator: turn on Advanced › System › **Run as administrator**.
- Letters disappear or double when marks are added: try Advanced › Typing › **Send text through the clipboard**.
- The Windows 11 Notepad loses letters, or shows only spaces, when a word ends ("tôi test" becomes "tôi"): in Notepad, open Settings (the gear) and turn off **Spell check**.
- In a game: turn on [game mode](#game-mode).
- Mixed mode got one word wrong: press **Esc** right after it. To help the guesser, [report the sentence you typed](https://github.com/iamcino/EasyKey-Legacy/issues).

### Wrong text

If the wrong text keeps coming back, for example raw keys such as "chaats" or capitals in the wrong places, turn on the key log and attach it to a bug report.

1. Open PowerShell and run `reg add "HKCU\Software\EasyKey Legacy" /v vDebugKeyLog /t REG_DWORD /d 1 /f`.
2. Tray menu › **Quit EasyKey Legacy**, then start EasyKey again.
3. Type until the problem shows up. The log is `%TEMP%\EasyKeyKeyLog.txt`. Every 2000 lines the previous file is renamed to `EasyKeyKeyLog.old.txt`.
4. Turn it off with `reg delete "HKCU\Software\EasyKey Legacy" /v vDebugKeyLog /f`, then start EasyKey again.

The log records the keys you press. Do not type passwords while it is on, and read the file before you send it. The log turns itself off after 30 minutes: EasyKey writes `vDebugKeyLog` back to 0, so restarting EasyKey does not resume logging. To record again, set `vDebugKeyLog` to 1 as in step 1 and restart EasyKey. While it is on, the tray icon carries a red dot and its tooltip says the key log is recording.

"chaats" is usually Windows removing the keyboard hook after the hook answered too slowly. EasyKey puts the hook back when keys from a real keyboard stop passing through it, and a 2-second timer checks as well. An elevated window is invisible to the hook. That is a Windows limit, not a dropped hook.

## For developers

EasyKey is C++ and Win32. It does not register a keyboard with Windows. It uses a low-level keyboard hook, and when a mark is needed it deletes the letters just typed and sends the marked ones. That is why there is no ENG/VIE indicator on the taskbar.

- [Design document](docs/DESIGN.en.md)
- [Build it yourself](docs/BUILD.en.md)
- [Contributing](CONTRIBUTING.md#english)

## License and credits

Copyright (C) 2026 Cino · duongtheson@proton.me

EasyKey is free software under the [GNU GPL version 3](LICENSE), built on [OpenKey](https://github.com/tuyenvm/OpenKey) by Mai Vu Tuyen (Copyright (C) 2019, GPLv3). Some files written for EasyKey are also available under the [MIT license](LICENSES/MIT.txt), named in the SPDX line at the top of the file.

- Interface font **Be Vietnam Pro**: [SIL OFL 1.1](LICENSES/OFL-1.1.txt).
- The Mixed mode word lists are based on [wordfreq](https://github.com/rspeer/wordfreq) data, CC BY-SA 4.0.

EasyKey is provided as is, without warranty, and is not affiliated with Microsoft or the OpenKey author. See the [disclaimer](DISCLAIMER.md#english), [NOTICE](NOTICE), and the [security policy](SECURITY.md#english).
