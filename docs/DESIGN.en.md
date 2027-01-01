# EasyKey design

[Tiếng Việt](DESIGN.md) · **English**

> `version.json`: versionName 1.6.10, versionCode 72. Windows 11 x64. C++ / Win32, Direct2D, DirectWrite.

This document says how EasyKey runs and where the code lives. How to use it is in the [README](../README.en.md). How to build it is in [BUILD](BUILD.en.md). How to contribute is in [CONTRIBUTING](../CONTRIBUTING.md#english).

## Contents
1. [Goals](#1-goals)
2. [Overview](#2-overview)
3. [Handling a key](#3-handling-a-key)
4. [Modifier key state](#4-modifier-key-state)
5. [Keeping the hook alive](#5-keeping-the-hook-alive)
6. [Special cases](#6-special-cases)
7. [Engine](#7-engine)
8. [User interface](#8-user-interface)
9. [Settings storage](#9-settings-storage)
10. [Updates](#10-updates)
11. [Build and release](#11-build-and-release)
12. [Source map](#12-source-map)
13. [Known limits](#13-known-limits)

## 1. Goals
| Goal | How |
|---|---|
| One file, no installer | An x64 `EasyKey.exe`. Release links the CRT statically (`RuntimeLibrary` is `MultiThreaded`). The font and icons are resources in the file. No extra DLL is shipped. |
| No ENG/VIE indicator on the taskbar | EasyKey does not register a keyboard or a TSF service. It reads keys with a low-level hook. |
| No administrator rights required to run | Settings live in `HKCU` and in the user profile. Administrator rights are used only when **Run as administrator** is on. |
| A Windows 11 interface | Owner-drawn windows: Mica, light and dark following Windows, an accent color, DirectWrite, per-monitor DPI. |
| A checked update | HTTPS only, from the GitHub or GitLab release, SHA-256 compared, the pinned signature checked, and the user asked first. |

## 2. Overview
EasyKey is a Win32 program written in C++. The text logic is separate from the Windows shell:

- **Engine** (`Sources/EasyKey/engine`): plain C++, no Windows API. It takes one key and returns how many characters to delete and which characters to send. It comes from OpenKey. The tests run on Windows and on Linux.
- **Win32-free core** (`Sources/EasyKey/app-core`): game-mode state, the built-in games, candidate scores, password-field state, version info.
- **Windows application** (`Sources/EasyKey/win32/EasyKey/EasyKey`): the hooks, key injection, the interface, settings, and updates.

```mermaid
flowchart LR
    K[Keyboard] --> H["Low-level keyboard hook<br/>keyboardHookProcess"]
    H -->|plain keys, hotkeys| A[App being typed in]
    H -->|vKeyHandleEvent| E[Engine]
    E -->|"delete count + new characters"| H
    H -->|"SendInput: Backspace + Unicode<br/>or Shift+Insert via the clipboard"| A
    M[Mouse hook] -->|click: start a new word| E
    F[Foreground change] -->|restore mode and encoding per app| H
```

The message loop runs on the main thread. The low-level hook is called on that thread, so work inside the hook has to stay short (section 5). The update download runs on its own thread.

## 3. Handling a key
EasyKey does not compose text through TSF. The key reaches the app as usual. When a mark is needed, EasyKey deletes the old letters and sends the new ones. Telex `g i u p s`:

| Key | Engine returns | EasyKey does | Screen |
|---|---|---|---|
| g, i, u, p | Nothing | Lets the key through | `giup` |
| s | Delete 2, send `úp` | Blocks `s`, sends 2 Backspaces, then `ú`, `p` | `giúp` |

`keyboardHookProcess` in `EasyKey.cpp`:

1. Ignore a key EasyKey itself sent (`dwExtraInfo = EASYKEY_EXTRA_INFO`, value `0x4F4B4559`).
2. Ignore the key while the app has an IME open (Japanese, Chinese).
3. Update modifier state (section 4) and test the mode switch, the input-method hotkey, and the convert hotkey.
4. Outside game-mode chat, and in English mode, the key goes straight through. English mode still expands shortcuts when **Also use shortcuts in English mode** is on.
5. Call `vKeyHandleEvent`. The result is in `vKeyHookState`: `code`, `backspaceCount`, `newCharCount`, `charData`.
6. When the text must change: send Backspace, then the new characters with `SendInput` and `KEYEVENTF_UNICODE`. If **Send text through the clipboard** is on (`vSendKeyStepByStep == 0`), put the text on the clipboard and send Shift+Insert. The original key is swallowed (`return -1`).

**VNI Windows** and **Unicode combining** use characters that take two code units. EasyKey records the length it sent (`_syncKey`) so the Backspace count matches.

## 4. Modifier key state
The engine needs to know whether a letter is upper or lower case. The hook needs to know whether Ctrl, Alt, or Win is held. That state is `_flag`.

- `SetModifierMask` and `UnsetModifierMask` update `_flag` when Shift, Ctrl, Alt, or Win goes down or up. A hotkey made only of modifiers, such as Ctrl + Shift, depends on those events.
- Before each letter, `syncModifierMask` reads `GetAsyncKeyState` (Shift, Ctrl, Alt, Win) and `GetKeyState(VK_CAPITAL) & 1` (Caps Lock). The same read runs at startup and when the hooks are put back.

The hook does not see a key-up that happened while it was not installed: Windows had removed it, or an elevated window or the lock screen was in front. A stuck Shift then makes every character EasyKey resends come out as a capital. The hook runs before the current key changes the async state, so for a letter the state it reads is the state of that press.

## 5. Keeping the hook alive
Windows removes a low-level hook that answers slower than `LowLevelHooksTimeout`. Keys then reach the app untouched. The user sees raw keys, for example "chaats" instead of "chất". EasyKey puts the hook back two ways:

- **Raw input** (`onRawKeyboard`): `RegisterRawInputDevices` with `RIDEV_INPUTSINK` receives keys from a real keyboard. Windows calls the hook before it produces raw input. If the raw-input count leads the hook count by 2 or more, the hook is gone.
- **A 2-second timer** (`checkHooks`, armed in `AppDelegate`). The timer does nothing if the last input is older than 3 seconds, or if the hook has run within 1 second of that input. Otherwise it reinstalls the hooks.

Both paths skip an elevated foreground window, because the hook is not allowed to see those keys. Calls that might wait, such as the IME-status query, use `SendMessageTimeout` at 50 ms.

## 6. Special cases
| Case | What happens | Where |
|---|---|---|
| A field that autocompletes (the address bar) | Chrome, Edge, and Brave (`chrome.exe`, `msedge.exe`, `brave.exe`): Shift+Left selects the last character so Backspace also deletes the suggestion; with focus in a web page (read from the UIA focused element: a Document ancestor, even inside a page toolbar; the omnibox class, or a toolbar ancestor with no Document below it, is browser chrome; unknown focus also sends plain backspaces) only Backspace is sent, because some pages (the TikTok LIVE chat) delete the selection and one more letter. Other apps: send an empty character (U+202F), then one more delete. | `keyboardHookProcess`, `_chromiumBrowser`, `browserSuggestionFix`, `classifyChromiumFocus` |
| An app running as administrator | Windows does not let a normal app send keys into it. EasyKey warns once per app. **Run as administrator** starts unelevated and relaunches as administrator after verifying its own signature, so Windows shows a UAC prompt each session. | `onElevatedWindow`, `registerRunOnStartup`, `launchElevatedVerified` |
| A hotkey that includes Alt or Win | The hook eats the letter, so the app thinks Alt or Win was pressed alone and opens a menu or Start. EasyKey also sends an empty key, `0xE8`. | `maskMenuKey` |
| Game mode | For a listed game, keys go straight through. Enter opens chat. Esc or a main mouse button closes it. A `/` command stays raw. See [Game mode](#game-mode). | `GameModeState`, `exitGameChat` |
| An excluded app | Raw keys for every window of that exe: the tray row **Turn off typing in (app)**, with password managers on from the start. Entering one drops the word in progress. | `ExcludedApps.h`, `_foregroundExcluded`, `setExcludedApp` |
| A password field | Raw keys, and the field contents are not read. See [Password fields](#password-fields). | `_passwordStateWord`, `passwordProbeWorkerProc` |
| Per-app memory | On `EVENT_SYSTEM_FOREGROUND`, restore the saved mode (Vietnamese, Mixed, English) and encoding for that exe, then update the tray checks. The exe name comes from `PROCESS_QUERY_LIMITED_INFORMATION`. A Store app inside `ApplicationFrameHost.exe` is remembered by the process that owns the inner `CoreWindow`. If the name cannot be read, the current choice stays. | `winEventProcCallback`, `SmartSwitchKey.cpp` |
| A click | Starts a new word, because the caret may have moved. | `mouseHookProcess` |

## 7. Engine
| File | What it holds |
|---|---|
| `Engine.cpp`, `Engine.h` | `vKeyHandleEvent`, the word buffer, Telex, VNI, Simple Telex, spelling, restoring keys, quick typing. Options are the `v...` variables the app sets. |
| `Vietnamese.cpp`, `Vietnamese.h` | Vowels, consonants, mark positions, and the character tables. |
| `Macro.cpp`, `Macro.h` | Shortcuts: store, find, read and write the binary form. |
| `SmartSwitchKey.cpp`, `SmartSwitchKey.h` | Mode and encoding remembered per exe name. |
| `MixedModeDecider.cpp`, `MixedModeDecider.h` | The order of Mixed-mode decisions. |
| `MixedWords.cpp`, `MixedWords.h`, `MixedWordsData.h` | Word lists and phrase rules. `MixedWordsData.h` is generated by `tools/make_mixed_words.py`. |
| `ConvertTool.cpp`, `ConvertTool.h` | Encoding conversion, case, removing marks. |
| `DataType.h` | `vKeyHookState` and the shared constants. |

Tests are in `Sources/EasyKey/tests`. When you fix the engine, add a case for that bug.

### Mixed mode

EasyKey restores English keys only when it has a reason, and it decides when the word ends. `vMixedFixLast` (Settings › Advanced › Typing › **Fix the last word from the next one**) is off by default. While it is off, a finished word is not rewritten, except a `vietnameseFirst` word (step 5). While it is on, an English word can turn the Vietnamese word just before it back to English: when its own result is clear, or when the two scores together pass `MIXED_PAIR_CLEAR` (10), the later word counting for `MIXED_CLEAR` at most. It never turns English into Vietnamese, and it does nothing under **VNI Windows** and **Unicode combining** (two code units per character).

`MixedModeDecider::decide` uses this order. The first step that can decide stops the rest:

1. **A code-like token** (`isCodeLikeToken`): an underscore, an `@`, camelCase, or letters mixed with digits. VNI is the exception for letters mixed with digits, because VNI uses digits as marks. The keys stay as typed.
2. **A curated English word** (`isCuratedSafeEnglish`) or an **all-caps acronym** of 2 to 4 letters in the acronym list (`isAllCapsEnglishAcronym`). The keys stay as typed.
3. **A two-word phrase** (`checkMixedPhrase`). A few of the rules in the source: `bánh` or `thịt` before `test` is Vietnamese (`bánh tét`, `thịt tét`). `xe`, `tuyến`, `trạm`, `chuyến`, `đón`, `bắt`, or `đi` before `bus` keeps `bus`. `mập ú` is Vietnamese. `with us` and `for us` are English. `một tô` is Vietnamese. `me too` is English. `days`, `lets`, `seen`, `sons` are Vietnamese only right after the word they belong with (`dơ dáy`, `cù lét`, `ốc sên`, `đái són`); after any other word they are English, and so are `deer`, `lois`, `rows` and `thats`.
4. **A protected short Vietnamese word** when the context is not already strongly English. The raw keys are `bus`, `doo`, `er`, `too`, and `us`. Alone, `bus` becomes bú, `us` becomes ú, `too` becomes tô, and `er` becomes ẻ.
5. **Frequency scores** in `MixedWordsData.h`. English has to lead Vietnamese by at least `MIXED_VIETNAMESE_LEAN` (5), then the context bias is added (`MIXED_CONTEXT_WEIGHT` is 20). With no context yet (context 0: alone or at the start) and a changed word, English must lead by another `MIXED_CLEAR` (20) (`englishWins`). A word that is Vietnamese only because of that rule is marked `vietnameseFirst`: a clear English word right after it turns it back, even with `vMixedFixLast` off. A word that spells no Vietnamese word (the spelling check gives its keys back, such as `address`) still counts as English context when it has 5 letters or more (a short one such as `oke` does not).
6. A word that changed into marked text, spells a real Vietnamese word, and is not in the list: keep Vietnamese.

The word list is built offline from wordfreq by `tools/make_mixed_words.py`. URLs, domain names, and kebab-case are judged one segment at a time. Esc restores the keys of the current word.

Two more places keep an English word as typed, in Vietnamese mode too (`englishByPunctuation`): a word before an apostrophe (`won't`), unless it sits inside single quotes after a Vietnamese word, and a command right after a `/` at the start of a line or after a space (`/theme`). A repeated tone key that is not shown is remembered in `_keptToneKeys`, so a word that comes back has all its letters (`disaster`).

### Game mode

In a game, control keys go straight to the game. Chat still goes through the engine.

**Which exe is a game.** `isGameApp` in `DefaultGames.h`: a saved name (`gameApps`) is a game. Two built-in names are games too, unless they are listed in `disabledDefaultGames`: `TFTClient-Win64-Shipping.exe` and `League of Legends.exe`. An empty disabled list means both are on. `LeagueClientUx.exe` is the lobby and is not built in. `TFTClient.exe` is not the match file. The compare ignores case.

When a game window comes to the front, `GameModeState` binds that window and its PID. The binding lasts until the window closes, the PID changes, the game is removed from the list, or EasyKey binds a different game window. Alt+Tab back is picked up on the first key, without a heavy API call.

**In the match.** Keys go straight through. EasyKey hotkeys do not run. Modifier state is still tracked and is cleared on entering or leaving the game, so Alt+Enter and Ctrl+Enter do not open chat.

**Chat.** Enter without Alt or Ctrl opens chat. From then on, keys go through the engine in the current mode. The next Enter is passed through the engine before chat closes, so the last word gets its marks. Esc closes chat and clears the buffer. A left, right, or middle click closes chat. Mouse moves, the wheel, and the side buttons do not. A `/` at the start of a token stays raw until Space or Enter. If the game ignores `SendInput`, the user switches to English for chat. Game mode does not write `smartSwitchKey`.

**Suggestions when the menu opens.** `GameCandidateFinder::findTopCandidates(3)` runs only when the user opens the tray menu or **Games**, never inside the hook. Each window is scored in `CandidateScore.h`:

| Fact | Score |
|---|---|
| It is the last real foreground window | +100 |
| It covers at least 90% of its monitor, or sits within 4 pixels of the monitor edges | +30 |
| It is a known game: built-in or saved | +5 |
| It runs as administrator while EasyKey does not | -50 |

When the other weights tie, a known game ranks ahead of an unknown app. System and office windows are dropped (`explorer.exe`, `notepad.exe`, `winword.exe`, and the lists in `isSystemProcess` / `isOfficeApp`), along with tool windows, cloaked windows, minimized windows, and windows smaller than 150×150. The same exe name keeps the higher score. Titles are read only for the final three candidates, with `SendMessageTimeout` at 50 ms and `SMTO_ABORTIFHUNG`. Titles stay in memory. An elevated game is labeled **[Admin required]**. EasyKey does not elevate itself. **Browse .exe file…** is the fallback, and the notice asks for the match executable rather than the launcher.

Limits: games that share an exe name share one entry. Some Microsoft Store games hosted in `ApplicationFrameHost.exe` may not be suggested, and the `WindowsApps` folder may not be browsable. A game with kernel anti-cheat, exclusive fullscreen, or its own input path can behave differently. The automated tests check state, not a particular game.

### Password fields

When the caret is in a password field, EasyKey sends raw keys: no marks, no Mixed mode, no shortcuts, no quick typing, no sentence capitals. Esc and Enter go straight to the app. Nothing on this path blocks the hook while it waits.

1. **Win32.** An `Edit` control with `ES_PASSWORD` is recognized at once.
2. **Web and Electron.** A background thread (COM MTA) asks UI Automation for `UIA_IsPasswordPropertyId`. If that does not say yes, it asks MSAA for `STATE_SYSTEM_PROTECTED`. The source has no separate Firefox list.
3. **`_passwordStateWord`.** `PW_NORMAL`, `PW_PASSWORD`, or `PW_PENDING`. The wait, once the worker starts the attempt, is 60 ms (`kPasswordPendingTimeoutMs`). During that wait the first keys stay raw. If the wait ends with no answer, the state returns to `PW_NORMAL`. A generation counter drops a late answer after focus has moved.
4. **Show or hide password** on the same field keeps the state.
5. **Fast typing** (under 150 ms between keys, `kPasswordTypingSuppressMs`) does not start a probe, so a search box is not delayed. A mouse-up in a web page probes again, at most once per 100 ms, after a 40 ms pause.

The hooks only read a flag that is already set. EasyKey does not read the field, does not record the keys, and does not store password state per app. Turn it off under Advanced › Typing, with **Auto-raw in password fields** (`vPasswordFieldBypass`). The web half is also turned off by `vPasswordFieldUIA = 0` in the registry. That value has no switch in the interface.

The Windows sign-in screen, the UAC dialog, and the secure desktop are out of reach. A custom-drawn field, a complicated shadow DOM, or a cross-origin iframe that does not expose the password property is not recognized.

### Tests

`Sources/EasyKey/tests` uses data the tests create. They do not call the network, do not read the real registry, and do not write files outside the temp directory. When you fix an engine bug, add a case for that bug.

## 8. User interface
The interface is owner-drawn. The two languages are chosen with `TR("tiếng Việt", "English")`, or with a `_T()` pair in the `SettingsWindow` row table. The label a user sees comes from that table and from `SystemTrayHelper::menuText`, not from `EasyKeyManager::getTableCode`. That function is not called, and its encoding strings differ from the labels on screen.

| File | Role |
|---|---|
| `FluentWindow` | Window base: Mica, caption, DPI, buttons, switches, choices. |
| `FluentText` | DirectWrite, with Be Vietnam Pro embedded in the exe. |
| `FluentUi` | Shared colors, radii, and sizes. No labels. With Glass the accent stays solid, and **Input method** and the Settings footer sit on the 86% card too. |
| `ThemeHelper` | Windows light/dark and the Windows accent. Seven presets, then **Custom**. |
| `SettingsWindow` | The Settings window. The row list is declared at the top of the file. |
| `FlyoutWindow` | The popup shown when the mode changes. `isFullScreenBusy` skips drawing when `SHQueryUserNotificationState` returns `QUNS_BUSY`, `QUNS_RUNNING_D3D_FULL_SCREEN`, or `QUNS_PRESENTATION_MODE`. |
| `MessageWindow` | Question and notice dialogs. |
| `SystemTrayHelper`, `TrayGlyph` | The tray icon (a `V` on a filled tile, an `EV` on the same tile for Mixed, an `E`) and the right-click menu. A newer version adds a green arrow. With Glass (not a contrast theme), `shadeTrayGlass` draws an 86% frosted tile with a light edge; the letters stay solid. |
| `AboutWindow`, `MacroWindow`, `ConvertToolWindow` | About, **Shortcut list**, **Convert text**. |

**CP 1258** is always in **Typing encoding**. The tray menu's **Character encoding** submenu adds **CP 1258** only while that encoding is the one in use.

## 9. Settings storage
- Everything is under `HKCU\Software\EasyKey Legacy`. Each option is a `REG_DWORD` with the variable's name, read with `APP_GET_DATA` and written with `APP_SET_DATA`.
- Binary values: `macroData` (the shortcut list), `smartSwitchKey` (per-app memory). `gameApps` and `disabledDefaultGames` are exe names, one per line.
- On the first run, if `HKCU\Software\TuyenMai\OpenKey` exists, EasyKey copies it.
- **Start with Windows**: the `EasyKey Legacy` value under `HKCU\...\CurrentVersion\Run`. With **Run as administrator** also on, the process starts unelevated and relaunches as administrator after verifying its own signature; an elevated logon task left by an older version is deleted on the first elevated run, at the latest the next logon.
- **Remove EasyKey Legacy from Windows** deletes the `HKCU\Software\EasyKey Legacy` key (the shortcut list included), the startup entry, and the desktop shortcut.
- **A copy for the new EasyKey**: `SettingsExporter` writes `%LOCALAPPDATA%\EasyKey Legacy\settings-export.json` at start and when a setting is saved, at most 30 seconds later, on its own thread. The neutral format is in `app-core/SettingsExport.h`: a setting whose meaning does not fit is left out. Nothing is written when nothing changed; the file goes to a temporary name first and is then renamed. `OwnFolderFile` asks Windows where the open file really is before writing, so a planted junction cannot lead it elsewhere while EasyKey runs as administrator. `update.log` is written the same way. Removing EasyKey Legacy from Windows deletes it too.
- **Reset all settings** does not delete `macroData`.

## 10. Updates
`Updater.cpp` runs on its own thread.

1. Read `version.json`, field `latestWinVersion.versionName`, and compare it with the running build. Try `raw.githubusercontent.com/iamcino/EasyKey-Legacy/master/version.json` first, then `gitlab.com/cino-group/easykey-legacy/-/raw/master/version.json`. A check that fails is repeated after 1, 5 and 30 minutes. The check runs at startup and every 6 hours while **Check for updates automatically** is on (`UPDATE_CHECK_INTERVAL`).
2. **Update** downloads `EasyKey-Legacy.exe.sha256` and `EasyKey-Legacy.exe` from the host that answered the check, and tries the name `EasyKey.exe` when they are not there (`RELEASE_EXE_NAMES`). Every release publishes the same file under both names, because versions up to 1.6.6 only know `EasyKey.exe`: never drop that file. The checksum file is `<64 hex digits>  <file name>`. The download is rejected if the SHA-256 does not match or the file does not start with `MZ`. A failed download, a wrong checksum and a wrong signature all move on to the other host, three rounds at most (`app-core/UpdateAttempts.h`). Each failure writes one line to `%LOCALAPPDATA%\EasyKey Legacy\update.log`.
3. Write `EasyKey.new.<random>.exe` with `CREATE_NEW` and keep the handle, which denies other writers and deleters. `UpdateSignature.cpp` checks the signature on that handle: one SHA-256 signature, a certificate byte-for-byte equal to the embedded `docs/signing/EasyKey-codesign.cer`, a chain built in memory that trusts only that certificate, and a required RFC 3161 timestamp that Windows trusts. A failure deletes the file. The SHA-256 only catches a broken download. The signature is what rejects a swapped exe.
4. Rename the running file to `EasyKey.old.exe`, then give the new file the name the running one had, through the handle that was checked. A backup that is still locked is left alone and the next free name is used, from `EasyKey.old.1.exe` on (`moveRunningExeAside`). On failure, when an antivirus takes the new file away, or when the file in its place does not verify, the old name is put back (`putBackupBack`). Closing EasyKey waits for this step to finish.
5. Remove the hooks, start the new exe with `--updated` from the real path of the checked file (`verifiedImagePath`, so a junction pointed elsewhere changes nothing), and exit. The new process waits until the old one has left; after 30 seconds it closes it when it runs from the same folder. After the engine and the tray are up, a background thread deletes the `EasyKey.old*.exe` files and any `EasyKey.new.<random>.exe` left behind, up to 120 attempts, 500 ms apart. A file that is still locked is tried again on the next start.
6. A program file still named `EasyKey.exe` is renamed to `EasyKey Legacy.exe` in the same folder, before the hooks go in (`EasyKeyHelper::takeLegacyFileName`). A Run value and a desktop shortcut that start the old name are corrected at once. An existing `EasyKey Legacy.exe` is never replaced, nothing is renamed while UAC has elevated the process (it may be another account), and if the rename fails the program runs under the old name and tries again on the next start.
7. When the new EasyKey's uninstall key appears and the user never answered, Legacy asks once per run whether to use the new EasyKey or stay (`AppDelegate::askWhichToUse`, `app-core/MoveOffer.h`). This question does not depend on the `moveOffer` switch in `version.json`.

## 11. Build and release
- `EasyKey.vcxproj` sets `PlatformToolset` to `v145` and `LanguageStandard` to `stdcpp23`. Only `Release|x64` is published. Visual Studio 2022's toolset is v143, so that version cannot build this tree. The commands are in [BUILD](BUILD.en.md).
- GitHub (`.github/workflows/msbuild.yml`): a pull request to `master` runs only what its changed files need (`tools/ci_changes.py`): the engine tests on Windows and on Linux under ASan/UBSan, the x64 build with its `EasyKey` artifact, the release tool tests. A release run compares with the previous release and always builds.
- A GitHub release: someone runs the MSBuild workflow by hand on `master`. Pushing a tag does not publish a release. The manual run creates the tag from `versionName` itself. The workflow builds, signs with an ECDSA P-256 Authenticode certificate (`tools/signing/sign.py`), adds an RFC 3161 timestamp, checks the thumbprint against `docs/signing/EasyKey-codesign.cer`, writes `signature.json`, computes `EasyKey.exe.sha256` after signing, packs the zip, and publishes the attestation and the release.
- GitLab (`.gitlab-ci.yml`): GitLab is a mirror. Its pipeline has one job, `mirror-integrity`, which fails when the GitLab `master` tip differs from the GitHub `master` tip. The GitLab pipeline does not test, build or release.
- A GitLab release: someone runs `python tools\release-gitlab.py` by hand on a Windows machine. `-FromGitHub` downloads the GitHub release files and publishes exactly those on GitLab. The MSBuild workflow only runs this script with `-DryRun`, to check the packaging. The token comes from `GITLAB_TOKEN` or `%LOCALAPPDATA%\EasyKey-signing\gitlab-token.clixml`.
- The running build reads `version.json` on `master`. Change `versionName` only when the matching release is about to exist.

## 12. Source map
```
Sources/EasyKey/
├── engine/                 Vietnamese typing, Mixed mode, conversion
├── app-core/               GameModeState, DefaultGames, CandidateScore,
│                           PasswordState, VersionInfo
├── tests/                  CMake
└── win32/EasyKey/
    ├── EasyKey.sln
    └── EasyKey/
        ├── main.cpp            entry, relaunches as administrator when that option is on
        ├── AppDelegate         lifetime, timers, first run
        ├── EasyKey.cpp         hooks, injected keys, hook watch
        ├── SystemTrayHelper    tray menu
        ├── SettingsWindow      Settings
        ├── Updater             self-update
        ├── UpdateSignature     checks a downloaded signature
        └── fonts/              Be Vietnam Pro, embedded in the exe
docs/                       documents, screenshots, the public certificate
tools/                      signing, release, the Mixed-mode word list
version.json                versionName and versionCode of the newest build
```

The project is GPL-3.0. Interface files written for EasyKey (`Fluent*`, `FlyoutWindow`, `MessageWindow`, `ThemeHelper`, `TrayGlyph`, `Updater`) are also MIT, named in the `SPDX-License-Identifier` line at the top of the file.

## 13. Known limits
- **A hook, not TSF.** Delete-and-resend can show up in a typing tutor and in a game that watches each key. The trade is that there is no ENG/VIE indicator. TSF is not in this build.
- **An app running as administrator** receives keys only when EasyKey is running as administrator too.
- **A self-issued certificate.** The updater pins the certificate in `docs/signing/EasyKey-codesign.cer`. The SHA-1 thumbprint is `073FF7FEF09B3E51C8863CA5B2168A79D396976A`. The certificate expires at `2028-11-02T06:53:24Z`. It is not a commercial certificate, so SmartScreen can still say "Unknown publisher".
- **Windows x64 only.** There is no x86, ARM64, macOS, or Linux build.
