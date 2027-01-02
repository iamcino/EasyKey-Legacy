# Changelog

[Tiếng Việt](CHANGELOG.md) · **English**

## 1.6.11 - 2027-01-02

### Fixed

- A word of more than 32 keys can no longer make the app crash; such a word stays as typed.
- Shortcut names with accents still work after the code table changes, and two names that one table cannot tell apart no longer become one.
- A late answer about one password field can no longer be applied to the next one.
- The clipboard is always closed after use, keeps pictures and files, and is emptied only once the new content is ready.
- Uninstall closes the windows and stops writing settings first; an update that finishes meanwhile does not restart the app.
- The tray icon is tried again on a timer, also after Explorer restarts, and follows theme changes.
- A new exe that does not verify once it is in place is replaced by the old one; closing the app waits while the exe is being swapped, so the program file is not left missing.
- Turning administrator mode on, or going back to Legacy from the new EasyKey's notice, no longer loses the startup entry.
- In Mixed mode, "days", "deer", "lets", "rows" and "seen" stay as typed after a Vietnamese word.

## 1.6.10 - 2026-12-27

### Fixed

- English words such as "surprise", "corporate" and "disaster" no longer lose a letter. This fault came with 1.6.9.
- English words with an apostrophe stay as typed, for example "won't", "didn't" and "there's". They used to give "ươn't", "đin't", and "thể's" after a Vietnamese word.
- Commands after a slash in chat apps, such as "/theme" and "/gif", stay as typed once the word ends, and no longer become "/thêm" and "/gì". "và/hoặc" is typed as before.
- In Vietnamese mode, "USA" in capitals and "asap" stay as typed, also after a Vietnamese word.

## 1.6.9 - 2026-12-26

### Changed

- When an update does not finish, EasyKey Legacy says why and offers **Try again**. The reason also goes to `update.log` in `%LOCALAPPDATA%\EasyKey Legacy`, which stays on your PC.

### Fixed

- An update no longer stops when the old version's file is still locked, or when the old version does not exit.
- A damaged download is fetched again, also from the other server, instead of ending in an error.
- When an antivirus removes the new file during an update, the version you were using goes back in its place.
- A check for updates that fails is repeated after 1, 5 and 30 minutes instead of 6 hours later.
- Typing the tone a word already has, with letters in between, no longer turns the word back into its keys. For example "tieesngs" now gives "tiếng" and "vieejtj" gives "việt"; they gave "tieesng" and "vieejt". English words such as "tests" stay as they are.
- Going back to a finished word and typing its own tone again only takes the tone off: "tiếng" becomes "tiêngs", no longer "tieengs".
- Shortcuts expand between curly and square brackets in Telex, for example "{ko}" gives "{không}". In Mixed mode "_ko_" now gives "_không_".
- Shortcuts with a symbol inside, such as "k/c", also expand after an opening bracket.

## 1.6.8 - 2026-12-25

### Changed

- The tray icon of Mixed mode is now EV on a colored tile. It replaces the V on a hollow tile, which was easy to mistake for Vietnamese.
- Settings shows the mode in use more clearly: its button has some depth, and only its name is bold. The letters EV now sit in the exact middle of their button and of the switch notice.
- EasyKey Legacy also keeps a copy of your settings and shortcuts on your PC, so an upcoming version of the new EasyKey can bring them over. The file is not sent anywhere.
- A d typed at the end of a word now gives đ in "đìu", "đoái", "điếng" and "đuềnh" too.

### Fixed

- The five shortcuts a new install starts with (ko, dc, vs, mn, ntn) no longer give broken text. If yours are broken, this version puts them right when it starts; the ones you changed stay as they are.
- A word typed right after an F key keeps its marks. For example, press F2 to rename a file or edit an Excel cell, then type "vieetj": you now get "việt". Before, that first word stayed as typed.
- The volume and media keys no longer spoil the word you are typing. A word typed right after a key on the number pad gets its marks too.
- Letters you deleted no longer come back when you type on. For example "row", Backspace, then "order" gave "roorder". Deleting the end of "toàn" and typing "anf" again now gives "toàn".
- Mixed mode keeps every letter of "loss", "less" and "mass" after Vietnamese text. They came out as "los", "les" and "mas".

## 1.6.7 - 2026-12-24

### Changed

- The download is now called `EasyKey-Legacy.exe`, and the update inside EasyKey Legacy downloads that file too. Older versions still update as before; the file on your PC keeps its name and your settings stay.

## 1.6.6 - 2026-12-24

### New

- Once you have installed the new EasyKey, EasyKey Legacy asks which one you want to type with. Choose the new EasyKey and Legacy closes and no longer starts with Windows, with its settings kept; choose to stay and Legacy keeps running and does not ask again.

### Changed

- The program file is now called `EasyKey Legacy.exe`, which leaves the name EasyKey to the new typing program. After the update, EasyKey Legacy renames its file in the folder it is in; the startup entry and the desktop shortcut follow, and your settings stay. The file on the download page is still `EasyKey.exe`.
- The tray menu, dialogs and notices now say "EasyKey Legacy" instead of "EasyKey", so they are not mistaken for the new one.
- Moving to a permanent folder on the first run now uses `%LOCALAPPDATA%\Programs\EasyKey Legacy`. A copy that is already in the old folder stays there.

## 1.6.5 - 2026-12-23

### Fixed

- Importing a shortcut list from another typing program no longer gives broken text for a shortcut such as "ko": EasyKey recognizes a file saved in the wrong encoding and reads "không" again. If you already imported broken text, import the same file again and choose Keep and add: the broken shortcuts are repaired and the others stay.
- Importing a list without UniKey's first line no longer drops its first shortcut, and files Notepad saved as Unicode (UTF-16) can be read.

## 1.6.4 - 2026-12-23

### New

- New **Fix the last word from the next one** switch in Settings › Advanced › Typing, for Mixed (EV) mode, off by default. While it is on, an English word typed next has the word just before it read again together with it: "this the", "its the" no longer give "thí the", "ít the". A Vietnamese word such as "sẽ" in "tôi sẽ check" stays. It does nothing with the VNI Windows and Unicode combining code tables.

### Changed

- Settings › Advanced › Appearance: the choice that follows Windows for the language, color mode and accent color is now labeled **Auto**. It works as before.
- The E tray icon now matches the V: a white letter with round strokes, the same height, on a grey tile instead of a white or black one.

### Fixed

- Esc pressed after the space now puts back exactly the keys typed ("việt " gives "vieejt "), without an extra letter ("vvieejt"). In Mixed (EV) mode, Enter or punctuation right after a space no longer adds a letter either ("this " then Enter gave "tthis").
- Shortcuts no longer lose letters in the Windows 11 Notepad. In Notepad EasyKey pastes the whole text at once and gives your clipboard back about a second later. If Notepad still loses letters in Mixed (EV) mode, turn off Spell check in its settings.
- With the quick first consonants ("f → ph") or last consonants on, EasyKey no longer skips the word right before punctuation: in Mixed (EV) mode "this is." now comes out as "this is.", the same as with a space, instead of "thí í.".
- Vietnamese mode gives an English word back when the tone keys turn it into something that is no Vietnamese word: `keep`, `looks`, `miss` give "keep", "looks", "miss" instead of "kêp", "lốk", "mis".
- Mixed (EV) mode types "móm" and other rarer Vietnamese words that are also English words (`moms`, `lips`, `cops` give `móm`, `líp`, `cóp`) alone or after a Vietnamese word; after an English word they stay English ("the moms are here"). A tone key typed mid-word over a word that is no English word now gives Vietnamese, as in Vietnamese mode (`mosm`, `casch`, `thijt` give `móm`, `cách`, `thịt`).

## 1.6.3 - 2026-12-22

### Fixed

- With free tone placement off (the default), a tone key typed before the final consonant or the last vowel, as in `casch`, `sasnh`, `nafy`, `casi`, now gives `cách`, `sánh`, `này`, `cái` instead of the raw keys. A word that is also English follows the word before it: after Vietnamese it is Vietnamese (`bánh test` gives `bánh tét`, `có there` gives `có thể`), after English it stays English (`the cast`); with no word before, Vietnamese first (`cast` gives `cát`) unless the English word is more common or very common (`test`, `best`, `there`). Keys that are no typing of the Vietnamese word (`cars`, `defend`) or make no Vietnamese word (`basic`) stay as typed.

## 1.6.2 - 2026-12-21

### Changed

- Mixed mode puts Vietnamese first: a word typed on its own or at the start that is also a Vietnamese word comes out Vietnamese, so "as" gives "á" instead of "as", unless the English word is far more common ("is" stays "is"). A clear English word typed next turns the first word back, so "this is a test" still comes out right.

## 1.6.1 - 2026-12-21

### New

- Turn off typing per app: tray menu › **Turn off typing in (app name)**. In that app keys go straight through, as in a password field. KeePass, KeePassXC, Bitwarden and 1Password are off from the start, so a master password typed in them no longer gets marks.

### Fixed

- "đất", "dật" and "phốt" no longer come back as raw keys at the end of the word ("ddaats" instead of "đất") with free tone placement off. The odd-syllable filter that keeps "data" and "photo" as typed read đ as plain d, and also caught the marked words.
- The Glass tray icon no longer has bright specks inside its border at the four corners: the light edge is now the outermost ring of pixels alone, fading along the rounded corners, instead of also lighting the second ring of pixels in each corner.
- The tray icon's E (English mode) now has heavier strokes, as heavy as the V, at 24 px and up (150% scaling and up); at 16 and 20 px it is unchanged, since there is no room for a heavier stroke that still leaves gaps between the bars.

## 1.6.0 - 2026-12-20

### New

- From this version EasyKey is named **EasyKey Legacy**. The new EasyKey is being built separately; Legacy keeps getting fixes. When the new one is ready, EasyKey Legacy asks whether to move to the new EasyKey or stay, at most once per run. Neither answer is preselected, closing the question means it comes back next time, and once you answer it is never asked again. Moving opens the new EasyKey's download page; once it is installed, Legacy steps aside and stops starting with Windows so the two never type over each other, and its settings are kept. The question is off for now, switched on only when the new EasyKey ships, and it adds no connection: it lives in the same update check file as before.

### Fixed

- When EasyKey cannot tell whether the focused field is a password field (the accessibility tree is not ready yet, or both queries fail), it now keeps keys raw until focus moves, instead of treating the field as not a password and composing Vietnamese into it.
- Reading where focus sits inside Chromium now has a small time budget: first focus into a cold browser no longer stalls the checks behind it, and past the budget EasyKey sends ordinary backspaces instead of selecting into a web page.


### Changed

- The name shown is now EasyKey Legacy: in Settings, About, the tray icon, update notices and the file details. The file is still `EasyKey.exe`.
- The repositories moved to [GitHub iamcino/EasyKey-Legacy](https://github.com/iamcino/EasyKey-Legacy) and [GitLab cino-group/easykey-legacy](https://gitlab.com/cino-group/easykey-legacy). The update check, the About links and the docs point there directly; the old addresses go to the new EasyKey.
- Settings, the start-with-Windows entry and the desktop shortcut move to the EasyKey Legacy name, so they never clash with the new EasyKey. The first run of this version copies your settings and shortcut list over by itself; nothing to do.
- The interface sits closer to the house style: 16 px margins, 14 px body text, 12 px card radius, 8 px button and input radius, a 10 px segmented track 32 px high, and 44x26 switches with an off-state border; dark Glass uses a #121722 card and clearer dividers. No typing-engine change and no new settings.
- The documentation and screenshots now match 1.5.1 with the Glass window style: Settings in light and dark mode, the **Appearance** group with the **Solid** and **Glass** choices, About, Convert text, Shortcut list, the switch notice and the tray icons (Mixed is a V on a hollow tile), in Vietnamese and English, and on the website.

## 1.5.1 - 2026-12-18

### Fixed

- The update button in the **About** window now installs the version it found; the update-check result row is reserved in advance so the copyright line never clips.

### Changed

- Glass is easier to read: the **Input method** bar and the footer of Settings (**About**, **Convert text**, the version) now sit on a card like the other sections, no longer straight on the wallpaper. Hint text and the names of the unselected input methods are darker so they reach 4.5:1 contrast on any wallpaper, in light and dark mode. The accent color is no longer see-through, so a selected item (such as **Mixed** in dark mode) no longer fades into the wallpaper. Solid and contrast themes are unchanged.
- With Glass the tray icon follows the Glass look too: a frosted tile with a light edge at the top left and a soft shine at the top; the V and E letters keep their shapes and colors. With Solid or a contrast theme the tray icon is as before.
- In Mixed mode the tray icon is now a V on a hollow rounded square: only the edge of the square takes the accent, its inside is white on a light taskbar and near black on a dark one, and the V matches the edge. It replaces the diagonal icon with E and V, in Solid and in Glass. The edge is 2 pixels wide at 16 and 20 px, so it still reads apart from the filled Vietnamese icon.



## 1.5.0 - 2026-12-18

### New

- **Glass** window style, after Cino-UI's Liquid Glass: Settings › Advanced › **Appearance** › **Window style** offers **Solid** (as before, the default) and **Glass**. With Glass the windows use the Acrylic backdrop, which blurs the desktop behind them, and their cards and buttons are partly see-through, with a light diagonal edge and a soft shine at the top; hint text is a little darker so it stays easy to read. It covers Settings, About, the alerts, **Convert text**, **Shortcut list** and the switch notice. Glass needs Windows 11 22H2 or later with transparency effects on; on Windows 10, with transparency effects off or with a contrast theme, the windows look like Solid.

### Fixed

- Typing in web pages in Chromium browsers no longer loses letters in fields like the TikTok LIVE chat, for real this time: the 1.4.0 fix checked the focus window class, which Chromium reports as the top-level window for the page and the address bar alike, so it never took effect. EasyKey now reads where focus sits from the accessibility tree; inside web pages it sends ordinary backspaces, also when the editor sits in a toolbar of the page, and the address bar still selects the last character before deleting.

### Changed

- The docs now say EasyKey runs on Windows 10 64-bit (version 22H2) but Windows 10 is not officially supported; Windows 11 x64 remains the recommended version. On Windows 10 the windows have no Mica background and no Windows 11 rounded corners.

## 1.4.0 - 2026-12-16

### Improvements

- Settings › Advanced is regrouped so options are easier to find: **Send text through the clipboard** moves to **Typing**; **Show a notice when switching** and **Beep when switching** move to **Appearance**. In **Quick typing and shortcuts**, the **Shortcuts** switch now comes before the two switches that depend on it.
- In **System**, **Reset all settings** and **Remove EasyKey from Windows** now sit apart under a **Reset and remove** caption, and the **Remove** button uses the warning color. The removal dialog is rewritten as two short sentences.
- The **Input method** bar now looks like the choices in **Appearance**: the current method is a raised pill, and the labels no longer change weight when you pick one.
- **Accent color** swatches now show one color, the shade used by the current light or dark mode, instead of half light and half dark. **Custom** still lets you set each mode's color.
- The Settings title bar shows only the close button, without the greyed-out maximize button that could not be used.
- The bottom of Settings gains a **Convert text** link next to **About**, so the converter opens without going through the tray menu.
- New logo: a white V on a macOS-style rounded square tile, with a blue gradient, a light rim and a soft shadow. The tray icon uses the same rounded square and still follows the Windows accent color.
- In mixed English-Vietnamese mode the tray icon is now a rounded square cut on its diagonal into two equal halves: the upper half in English-mode colors with an accent E, the lower half in the accent with a white V, instead of two cramped letters EV. Each tray size is drawn to the pixel grid, so it stays crisp at 100% and 125%.
- Settings and EasyKey's other windows take a macOS look in both light and dark mode: white cards on a light grey window (graphite cards on a near-black window in dark mode), thin row lines that start where the text starts, Mac-style switches with a white knob on a soft shadow, a raised pill for the chosen option, and an accent-colored keyboard focus ring.
- The **Advanced** row is bold, and each group under it has its own small icon so they are quick to tell apart. A closed group shows its value next to its name, such as **3 of 5 on**, **Unicode** or **Windows mode, Indigo accent**, so you need not open it to check.
- Screen readers (Narrator, NVDA) can read the Settings window: each row's name, role (button, switch, choice), on/off or open/closed state, value and hint, and they can press a row with the reader's own command.
- With a Windows contrast theme on, EasyKey's windows use that theme's own colors, switches and color code fields included.
- Settings follows Windows **Text size** (Settings › Accessibility › Text size): text and rows grow with it, and the window widens without going past the screen.
- The shortcut list gains a search box: type to filter the list at once by shortcut or text, and clear it to see the full list again.
- EasyKey's other windows now match Settings: the same type sizes, margins, rounded cards, buttons and row lines that start where the text starts, and a title bar with only the close button. Text fields have a hairline edge and an accent halo while you type, as on a Mac.
- **About** is laid out the macOS way: the icon, name and version centred, the links in one card, and **Check for updates** below. Notices and questions show the EasyKey icon on top, centred text and buttons that share the width.
- **Shortcut list**: the search field sits on its own above the list, the count reads `3 of 12 shortcuts` while filtering, and Enter in the search field picks the first match. The chosen row is filled with the accent color.
- The notice shown when switching between Vietnamese and English is now a rounded card in the colors of Settings, with a rounded square letter badge like the typing mode buttons.
- The Shortcut list, Convert text, About, notices and the switch notice also follow Windows **Text size**, and screen readers can read the name, role and state of the buttons, switches, drop-downs and text fields in those windows.

### Changed

- The mixed typing mode label is spelled **Anh-Việt** with its diacritic everywhere it appears: the home page, the contributor docs and the release tool docs.

### Fixed

- Typing in web pages in Chrome, Edge, Brave and other Chromium-based browsers (such as Helium) no longer loses letters in fields like the TikTok LIVE chat (`Tiếng Việt là` used to come out as `iếngiệt à`): inside web pages EasyKey now sends ordinary backspaces; the address bar still selects the last character before deleting, as before.
- Shortcut list: pressing Enter to confirm an IME composition (Japanese, Chinese, Korean or the Windows Vietnamese keyboard) now only commits the text and no longer adds or saves the shortcut; Esc at that point cancels the composition instead of closing the window. Holding Enter adds or saves once.
- Right after Windows sign-in, Codex (and other heavy Electron or Chromium apps) no longer types plain letters with the Vietnamese/English switch key doing nothing until the tray icon is clicked. The password-field check got stuck "waiting" while the app was still starting, and EasyKey passed every key straight through meanwhile. A wait now ends on its own after half a second. With the key log on, the log also notes when keys start and stop passing through for a password field (no keys are written).

## 1.3.9 - 2026-12-15

### Fixed

- Sentence capitalization no longer comes back on when EasyKey resets the typing session mid-sentence (for example after a password-field check or while typing fast): after a mouse click the next word stays lowercase, and a letter typed while the password-field check is still running is not capitalized.
- **Free tone placement** now gives the same result wherever the tone key is typed: with the switch on, `thuwowngf`, `thuwfowng` and `thufwowng` all type `thường`, and vowel clusters such as `ươ`, `uy`, `oa` and `uơ` take the right mark whether the tone key comes before or after the final consonant.
- VNI no longer drops the tone when the same tone key is pressed again after more letters: `tie61ng1` now types `tiếng` and `vie61t1` types `việt` instead of leaving a digit at the end; pressing the same tone key twice in a row still undoes the mark as before.

## 1.3.8 - 2026-12-12

### Improvements

- Settings gains a **Free tone placement** switch (Advanced › Typing, off by default): when on, a tone key typed anywhere in the word marks it as before; when off, English words with a mid-word tone key such as `reset` and `test` stay as typed.


## 1.3.7 - 2026-12-11

### Fixed

- Sentence capitalization no longer capitalizes the first letter when you click into the middle of a sentence to insert text: a mouse click always disarms sentence capitalization because the caret may land mid-word. Capitalization after a period, question mark, exclamation mark and Enter is unchanged; switching windows with Alt-Tab still capitalizes.


## 1.3.6 - 2026-12-10

### Fixed

- Macros now expand next to brackets and quotes: `(đúng ko)` becomes `(đúng không)`, `ko'` becomes `không'` (it used to come out as `không\`), and the same holds for `[ ]`, `{ }`, `"`, `\`, `|` and other punctuation; the character you typed comes out exactly as typed.
- Macros no longer expand inside English contractions with a mid-word apostrophe such as `it's`, `don't` or `o'clock`: the part after the apostrophe is no longer treated as a macro name of its own. An apostrophe at the start or end of a word keeps the previous behavior (`ko'` becomes `không'`, `'ko'` becomes `'không'`).
- English words no longer turn into Vietnamese when a tone key falls mid-word (with "Free tone mark" off): typing `reset`, `test`, `message`, `office` stays as typed instead of becoming `rết`, `tét`, `mesage`, `ofice`. Vietnamese typed with the tone key last (`tets` for `tét`, `tieengs` for `tiếng`) is unchanged, and turning "Free tone mark" on keeps the old behavior. Shape-key results that are not real Vietnamese syllables (`law`, `wrong`, `data`, `photo`) also come back as typed.

## 1.3.5 - 2026-12-10

### Improvements

- Settings restores the original 1.2.7 "Advanced" expander row: a full-width row of its own below the Input method segment with a chevron at the right, opening the 7 settings groups as an accordion (one group at a time), collapsing resets every group to closed, and the window opens compact on every launch - the "Advanced" text button on the Input method label row is gone and group arrangement is no longer remembered between launches.

## 1.3.4 - 2026-12-10

### Improvements

- The Settings "Advanced" toggle is now a text button on the Input method label row, opposite the Input method label (the spot the Expand all groups link pair held), in the label's font size and the same blue as the Change link: the compact window gains no height, one click expands all 7 groups, another collapses them all.

## 1.3.3 - 2026-12-09

### Improvements

- Settings brings back the compact "Advanced" expander row: closed, all 7 settings groups are hidden and the window stays small; one click opens it with every group expanded, another click collapses them all. Individual groups still toggle on their own while Advanced is open.
- Build validation, code-signing and GitLab release tooling now runs on Python instead of PowerShell, preserving the same signature, timestamp and packaging checks.

## 1.3.2 - 2026-12-09

### Fixed

- Restored expanding/collapsing all settings groups via Expand all groups / Collapse all groups links on the Input method row.


## 1.3.1 - 2026-12-09

- Fixed Settings group headers not toggling when clicked at the right edge of the header row (next to the collapse chevron): the header's clickable area now spans the full window width.

## 1.3.0 - 2026-12-09

### Improvements

- The tray menu gains an English row: switch straight to English typing instead of clicking the currently selected mode to fall back to English.
- The mode-switch notice now shows for 1.2 seconds instead of 4. Checking for updates from the tray shows its result inside the About window, and convert results show inside the Convert window, with no flyout notice.
- Settings drops the "Advanced" layer: the setting groups sit directly under Input method, several groups can stay open at once, and the open state is remembered for next time.
- The Shortcuts toggle and Shortcut list move into the "Quick typing and shortcuts" group; the mixed mode is consistently named "Mixed"; Settings hint lines are shorter and wrap instead of clipping.

## 1.2.7 - 2026-12-07

### Fixed

- The mixed typing mode label now reads "Anh-Việt" with a plain hyphen in the system tray, the quick-switch flyout and Settings, replacing the long dash used before.
- Fixed a rare defect in quick-consonant handling that could push an internal buffer past its limit; found by fuzzing and covered by a regression test.
- Fixed IME toggles potentially going unrecognized after held-key replay, leaving the cached IME state out of date.

### Improved

- The shipped binary is hardened with STL hardening and Control Flow Guard, making the app more resistant to memory errors.

## 1.2.6 - 2026-12-06

### Improved

- The update check now reads `version.json` attached to the release itself, falling back to the copy in the repository when a release carries no such file: the version number can no longer run ahead of the actual release.
- Updates from 1.2.5 onward restart the app after installing, as fixed in 1.2.5. If you are updating from 1.2.3 or 1.2.4, reopen EasyKey once after this update.

## 1.2.5 - 2026-12-06

### Fixed

- After an in-app update the app did not restart itself: the new version installed correctly but had to be reopened manually. If you are updating from 1.2.3 or 1.2.4, reopen EasyKey once after this update; from 1.2.5 onward, later updates restart normally.

## 1.2.4 - 2026-12-06

### Changed

- Maintenance release: release pages now carry `version.json` so a later version can read the version number from the release itself; typing behavior and every option are unchanged.

## 1.2.3 - 2026-12-05

### Changed

- **Run as administrator** no longer uses an elevated logon task. EasyKey starts unelevated and relaunches itself as administrator after verifying its own signature, so Windows asks for UAC approval each session. A task an older version created is deleted on the first elevated run, at the latest the next logon.

### Fixed

- Closed security weaknesses around updating and elevation: a verified update file is held so it cannot be swapped before it runs, and EasyKey elevates only after verifying its own signature.
- The diagnostic key log now stops itself after 30 minutes; while it records, the tray icon carries a red dot and the tooltip says so.
- The update check no longer stops at the first host reporting an older version than the one running; the lowest accepted version rises to 1.2.2.
- Shortcut lists loaded from a file no longer pull abnormally long lines into memory.
- Typing in apps that use an IME (Japanese, Chinese, Korean) is smoother, with fewer repeated IME state queries.

## 1.2.2 - 2026-12-05

### Fixed

- Fixed password fields in a freshly opened Chromium browser not being detected, which let Vietnamese composition into password fields.

## 1.2.1 - 2026-12-05

### Fixed

- Fixed a long word of 32 or more characters being duplicated instead of restored when pressing Esc.
- Fixed typing "as" producing "aS" with CapsLock on and Shift held.
- Fixed dropped keystrokes during fast typing bursts.
- Fixed password fields being skipped when a page moves focus by script.
- Fixed a rare crash with non-Unicode code tables.
- Removed a redundant window scan that ran on every foreground change.
- The tray Game Mode menu now ranks known games (built-in or saved) ahead of unknown apps among its candidates.

## 1.2.0 - 2026-12-05

### Changed

- **C++23 build platform**: the codebase moves from C++14 to C++23, built with MSVC 14.52 (Visual Studio 2026); typing behavior, features, and settings are unchanged.

## 1.1.15 - 2026-12-04

### Added

- **Game Mode recognizes Teamfight Tactics and League of Legends out of the box**: both games enter combat without manual setup (the new TFT client runs under a different process name, so it previously had to be added by hand); built-in games appear in Settings and can be switched off like saved games.

### Fixed

- **Game Mode could drop its armed state in a rare case**: when a game window had never been confirmed, the armed state could be treated as expired immediately; it now expires only after being bound to a real window.

## 1.1.14 - 2026-12-03

### Fixed

- **In-game shortcut keys turned into Vietnamese text (Game Mode)**: in TFT, the D roll key became Đ and the game never saw the press, because the lobby filter rejected the match window so combat never engaged. A saved game now enters combat even when the filter rejects its window; in-game shortcut keys go straight to the game.

## 1.1.13 - 2026-12-02

### Fixed

- **Dropped first keystroke when typing fast in the browser address bar**: typing `www` occasionally produced `ww` because the first key was swallowed while EasyKey waited for the password-field check; the key is now held until the check answers and typed in full.
- **Misread key state right after held keys are flushed**: in rare cases the modifier and Escape state was read incorrectly immediately after EasyKey flushed held keys, causing wrong diacritics or a key losing its effect; the state is now always taken from the moment the key arrived.

## 1.1.12 - 2026-12-01

### Fixed

- **Mistyped Vietnamese in the browser address bar (EV mode)**: typing `www` twice produced `ưư`, `address bar` came out as `address bả` and never restored itself; typing in the address bar now works correctly.

## 1.1.11 - 2026-11-28

### Fixed

- **Could not type Vietnamese in the Shortcut list**: typing Telex/VNI in the two input boxes (Shortcut/Text) only produced raw unaccented letters; Vietnamese input now works normally.

## 1.1.10 - 2026-11-27

### Fixed

- **Text in the Shortcut list input boxes was invisible in light mode**: text rendered white on white and could not be read; it now renders dark and readable, and in dark mode the input boxes no longer appear lighter than the surrounding field.

## 1.1.9 - 2026-11-24

### Fixed

- **Vietnamese could not be typed in PowerPoint**: PowerPoint on Windows 11 reports an IME as open even when only an English keyboard is installed, so EasyKey passed every key through and no marks were added; EasyKey now steps aside only when the active keyboard really is a Japanese, Chinese or Korean IME or the Windows Vietnamese keyboard.

## 1.1.8 - 2026-11-24

### Fixed

- **The word farm is no longer changed to fảm**: in mixed typing mode, with the option that allows z, w, j, f as first consonants turned on, the English word "farm" was converted to "fảm". "farm" now stays as typed, like "for" and "fast".

## 1.1.7 - 2026-11-20

### Fixed

- **Mixed mode restored the raw keys for `doo`**: typing `doo` in mixed English mode was reverted to the raw keys instead of `dô`; it now yields `dô` as in pure Vietnamese mode (inside an established English sentence, `doo` is still kept as typed).
- **The `w` key could not place the circumflex after `au`/`eu`**: words such as `cauw`, `bauw`, `euw` stayed raw; they now yield `câu`, `bâu`, `êu`, matching the `aau`/`eeu` doubling input.

### Security

- **Rollback floor raised to 1.1.6**: when updating, EasyKey no longer accepts any version older than 1.1.6 — 1.1.6 is the release that fixed the Backspace whole-word deletion, so a compromised or mistaken distribution host cannot push a build carrying that flaw to users, even if the old build is properly signed. When this protection applies: the new floor ships in 1.1.7 and later; 1.1.5 and 1.1.6 keep the previous 1.1.4 floor until they update to 1.1.7.

### Changed

- **Internal restructuring**: the mixed English-mode decider is now a separate component, easier to maintain and test; typing behavior is unchanged.

## 1.1.6 - 2026-11-14

### Fixed

- **Central Highlands names could not be typed**: names such as Krông Bông, Adrơng, Ađrơng, Blơh, Chư Prông and Chư Păh now type correctly in Telex, VNI and mixed-English mode.
- **Backspace occasionally deleted too much**: when a word-break key was pressed together with Ctrl, Alt or Windows while the word being typed was marked misspelled, EasyKey deleted the whole word and could keep eating earlier words (most visible in Chromium); those key chords are now passed through to the application untouched.

## 1.1.5 - 2026-11-14

### Security

- **Rollback protection**: when updating, EasyKey no longer accepts any version older than 1.1.4 — an old release with known flaws cannot be pushed to users by a compromised or mistaken distribution host, even if it is properly signed.

## 1.1.4 - 2026-11-14

### Fixed

- **Update downloads**: a file cut off mid-transfer is no longer accepted — EasyKey checks the received length against the server's, and fetches from the other host when it does not match.
- **Update checks**: GitHub is always tried first, then GitLab, and every step now has a time limit, so a host that does not answer no longer stalls the check.

## 1.1.3 - 2026-11-14

### Fixed

- **Message windows**: dialogs such as "What's new" no longer open much taller than their content (on high-resolution displays they could stretch to the full screen height).

## 1.1.2 - 2026-11-14

### Fixed
- **Typing in Chromium/Electron apps**: holding Shift no longer drops the capitals after the first character (typing AAA no longer comes out as Aaa).
- **Caps Lock**: typing accents with Caps Lock on, then turning Caps Lock off and deleting, no longer corrupts the word being typed or the one after it.
- **Place names**: Vietnamese place names such as Đắk Lắk, Đak Pơ, Ea Rốk, Krông Búk and Đăk Pék can now be typed — tone marks after a final k were refused before.

## 1.1.1 - 2026-11-09

### Changed
- **Updates**: when the check fails, the notice also suggests allowing EasyKey in your antivirus (Bitdefender can block it from the network).
- **About**: shows the EasyKey logo instead of the V badge.

## 1.1.0 - 2026-11-09

### Added
- **Updates**: when GitHub can't be reached, EasyKey checks for and downloads new versions from GitLab. Downloads must still match their SHA-256 and the EasyKey signature.
- From this version on, every release is on both [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) and [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases).
- **About**: adds the GitLab home page and a link to the releases on GitLab.

### Notes
- 1.0.23 and older look for updates on GitHub only. If GitHub can't be reached, download 1.1.0 by hand from GitLab; from then on EasyKey updates from whichever site works.

## 1.0.23 - 2026-11-08

### Fixed
- Alt+Tab no longer mixes up the input mode (Vietnamese/English) and character encoding remembered for each app. Mixed English–Vietnamese mode is now remembered per app too.
- **Game Mode**: no longer stops working after Alt+Tab away and back, even when the game recreates its window. Launcher/lobby windows with text fields are no longer taken for the game.

### Added
- **Game Mode**: in-game chat can type Vietnamese. Press Enter to open chat; keys go through the input method in the current mode (Vietnamese, mixed or English). Commands starting with `/` stay raw until a space, and Esc closes chat. Outside chat, keys go straight to the game as before.
- **Updates**: EasyKey only installs an update signed with the EasyKey certificate; the old `EasyKey.old.exe` is cleaned up after start.
- **Macros**: over-long names or content are refused when added instead of being lost on save.

### Notes
- After using 1.0.23, going back to 1.0.22 or older may mix up the per-app character encoding; pick the encoding again for that app.

## 1.0.22 - 2026-11-05

### Fixed
- Fixed out-of-bounds reads when macro data or the per-app remembered list is corrupted.
- Fixed EasyKey possibly shutting down unexpectedly when quick end consonant is on and a very long word is typed.
- Fixed entries being lost when saving macros or the per-app remembered list with over-long names.

## 1.0.21 - 2026-11-04

### Fixed
- **Game Mode**: keep confirmed game window bindings alive for the lifetime of the window, preventing game mode from being lost after mouse-only gameplay or Alt+Tab away/return. Control keys such as `W`, `Q`, `E`, `R`, and `Alt+W` pass directly to the game.
- **Game Mode**: prevent accidental hotkey/language switching when releasing `Alt` / SysKey modifiers, and reset modifier state when entering or leaving game mode. `Alt+Enter` and `Ctrl+Enter` no longer toggle game chat accidentally.
- **Typing engine**: fix `q` + `w` producing invalid `qư`, preserving technical/proper names such as `qwen` while keeping valid Vietnamese words such as `quơ`, `quở`, `quờ`, `quốc`, `quân`, `quên`, and `quê` intact.

### Added
- **Mixed mode**: protect short colloquial Vietnamese words in neutral contexts, for example `bus` → `bú`, `us` → `ú`, `too` → `tô`, and `er` → `ẻ`.
- **Mixed mode**: recognize two-word phrases to preserve the correct English or Vietnamese context, such as `xe bus`, `tuyến bus`, `with us`, `contact us`, `me too`, `mập ú`, `béo ú`, `một tô`, and `đi ẻ`.
- **Mixed mode**: respect ALL-CAPS acronyms such as `US`, `AI`, `ER`, `UK`, `AS`, `IS`, `IF`, and `OR`, while lowercase forms still follow Vietnamese-friendly behavior, for example `us` → `ú`, `ai` → `ai`, and `er` → `ẻ`.
- **Mixed mode**: add curated common AI/developer proper nouns such as `qwen`, `deepseek`, `claude`, `gemini`, `chatgpt`, `openai`, `llama`, `mistral`, `ollama`, `vllm`, `cursor`, `perplexity`, `anthropic`, and `midjourney`.

## 1.0.20 - 2026-11-03

### Added
- **Game Mode window binding**: Game Mode binds directly to the active game window (`HWND` + PID); preserves raw input in game and restores per-application remembering (SmartSwitchKey) when switching out; fast-path rebind within 5 seconds without hook latency.
- **Game window picker**: Automatically suggests the top 3 candidate game windows in the tray menu and Settings, ranking by recent foreground MRU and multi-monitor fullscreen bounds; provides match binary `.exe` browse fallback; enforces clear privilege boundaries and strict privacy (window titles remain transient in RAM only, never logged, never persisted, never transmitted).
- **VirusTotal Reference Sidecar**: Integrates an independent, decoupled VirusTotal API v3 sidecar workflow downstream after release publication, verifies SHA-256 integrity via `SHA256SUMS.txt`, and attaches structured report `virustotal-<tag>.json` to the release.

### Notes
- Game Mode targets applications by executable base name (`exeBaseName`); if different applications share the same exe name, the configuration applies to both.
- Certain UWP / Microsoft Store games or titles hosted by specialized shells (`ApplicationFrameHost.exe`) may require manual executable browsing if permitted by Windows.
- EasyKey does not inspect game memory or input contents, does not log keystrokes, and does not send data off-device.

## 1.0.19 - 2026-11-02

### Added
- **Browser password field bypass**: EasyKey can detect standard password inputs in Chrome, Edge, Firefox and Electron, then switch to raw typing to avoid Vietnamese marks, macros, Quick Telex, and auto-capitalization.
- **Non-blocking detection**: modern password-field detection runs asynchronously on a background worker; keyboard and mouse hooks only read cached state.
- **Sticky password**: once a field is identified as a password field, EasyKey keeps raw input until focus leaves that field, even when the user toggles “Show password”.
- **Kill switch**: browser detection can be disabled with registry `vPasswordFieldUIA = 0`; classic Win32 password fields continue to work.

### Notes
- Support is best-effort for standard password controls. Canvas inputs, virtual keyboards, complex shadow DOM, cross-origin iframes, or custom controls may not be detected.
- Querying accessibility APIs may cause browsers to activate their accessibility tree, increasing local resource usage.
- EasyKey does not read field contents, does not log keystrokes, and does not send data off-device.

## 1.0.18 - 2026-11-02

### Added
- **Game Mode**: protect control keys while playing; game chat defaults to raw input to avoid turning fast chat words such as `afk`, `gg`, `wp`, `how`, or `as` into Vietnamese marks.
- **Game Mode**: Esc and left/right/middle mouse click exit chat state immediately, returning WASD/QWE control to the game; mouse movement, wheel, and extra mouse buttons do not exit chat.
- **Game Mode**: commands starting with `/`, such as `/ff`, `/w`, `/give`, and `/tp`, are preserved as raw input until space or Enter.
- **Password field bypass**: when focus enters a clearly identified password field, EasyKey switches to raw typing to avoid Vietnamese marks, macros, Quick Telex, and auto-capitalization.
- **Password field bypass**: detection runs only on focus change; keyboard and mouse hooks read a cached flag with constant cost; field contents are not read, keystrokes are not logged, and no data is sent off-device.
- **Code signing**: add Authenticode signing, timestamping, signature verification, and a public certificate for binary integrity checks.

### Notes
- Password field bypass is enabled by default and can be turned off in Settings › Advanced › Typing.
- Windows logon, UAC secure prompts, secure desktop, and some custom controls may be outside the supported scope of password field bypass.
- Game Mode state-machine logic is covered by automated tests; real-world behavior in individual games is covered by manual testing.

## 1.0.17 (Windows 11 x64)
- More compact Settings window: tighter spacing and type sizes, single-line **Vietnamese** · **Mixed** · **English** mode buttons with centered badge and label (both in 3-mode and 2-mode layouts), a flat input method tab bar with an accent underline, and a slimmer **Advanced** header.
- The **EV** badge in Settings, the switch flyout and the tray icon is sized to fit with clear margins at every scale; at 16 px the three bars of E stay separate.
- Shorter labels: **Shortcut** › **Edit** (was "Switch with › Change"), tray menu items **Vietnamese** and **Mixed**, plus a separator above **Shortcut list…**.
- Mixed mode: typing `dư dả` or `già dả` no longer turns "dả" into "dar".

## 1.0.16 (Windows 11 x64)
- `EasyKey.exe` is about 32% smaller, from 939 KB to 636 KB: text conversion and file reading/writing now use built-in Windows APIs instead of heavier C++ components.
- Fixed a crash that could happen when a shortcut file contains invalid UTF-8. Malformed bytes now show as "�" and the shortcuts still load.
- Rewrote shortcut file reading and writing, with no limit on line length. Existing shortcut data keeps working as before, no conversion needed.
- Telex, VNI, Simple Telex and Mixed mode typing are unchanged.

## 1.0.15 (Windows 11 x64)
- New **Only 2 modes (English and Vietnamese)** option in Settings › Advanced › Typing: for users who only want to toggle between Vietnamese and English. When enabled, Mixed mode is completely hidden from the UI, hotkey (Alt + Z), tray icon clicks, and the flyout popup only cycle between the 2 modes.
- Fixed an issue where using Backspace and Space after mistyping swallowed the previous word or dropped characters in the typing sequence.
- Mixed mode: typing "fix" and its forms now works as expected when "Allow typing z, f, w, j" is enabled (no longer turns into "fĩ").
- Quick Telex:
  - Initial consonants `pp` (ph), `tt` (th), `gg` (gi), `kk` (kh), `qq` (qu) now only convert at the beginning of a word; English words with double letters such as `app`, `apple`, `happy`, `attack`, `egg` are no longer altered.
  - Added triple-tap undo (e.g. `ppp` becomes `pp`, `ccc` becomes `cc`, `ttt` becomes `tt`).

## 1.0.14 (Windows 11 x64)
- Mixed mode: typing `test` right after "bánh" or "thịt" now gives "tét" (bánh tét, thịt tét) instead of keeping the English word. Other sentences such as "chạy test" or "test đầu tiên" keep "test". To get "tét" anywhere else, type `tets`.

## 1.0.13 (Windows 11 x64)
- Mixed mode keeps code names and emails as typed: snake_case (`max_size`, `sort_desc`, which used to become "mã_size", "sort_déc"), camelCase (`parseJSON`, `iPhone`), letters mixed with digits, and email addresses. In this mode `_` and `@` no longer end a word. Capitals on the first two keys such as "DDi" or "VIeejt" still give "Đi" and "VIệt".
- Mixed mode no longer corrects the word before (for example "Thể are" into "There are"): erasing and retyping the earlier word often went wrong in slow apps and rich editors, so it is now off by default.
- 39 common tech and chat words join the English list of Mixed mode, such as install, update, software, warning, merge, commit, token, btw.

## 1.0.12 (Windows 11 x64)
- The mode switch key (Alt + Z by default) and a click on the tray icon now go through all three modes in turn: Vietnamese → Mixed → English → Vietnamese.
- The tray icon shows **EV** while typing Mixed, instead of the V used for Vietnamese.
- The key on the tray icon follows the accent color again: the Windows accent, or the color picked in Settings. It keeps the rounded key shape of the app icon.
- The update-available arrow is now a glowing green arrow in the top right corner of the tray icon; the update item of the tray menu uses the same arrow.

## 1.0.11 (Windows 11 x64)
- New **Mixed** mode next to Vietnamese and English: type Vietnamese as usual, and English words get their keys back when the word ends, even words that are also Vietnamese such as "this" (thí) or "test" (tét). EasyKey weighs how common the word is in each language and the words around it, so "tôi sẽ đi" stays Vietnamese and "There are" does not turn into "Thể are". Turn it on with the Mixed button in Settings or "Type English and Vietnamese" in the tray menu; Alt + Z switches between English and the Vietnamese mode used last.
- Fixed the per-app encoding: switching to an app on VNI Windows or TCVN3 left the tray menu ticked on Unicode, so it looked reset to Unicode. Apps whose name could not be read had the encoding picked there saved for the previous app; Microsoft Store apps are now remembered under their own name instead of sharing ApplicationFrameHost.exe.
- The tray icon is drawn like the key in the EasyKey icon: a blue key with V for Vietnamese, the same key shape in a neutral color with E for English. It no longer follows the Windows accent color.
- Rewritten documentation: a README that lays out EasyKey's strengths and all its features, plus a privacy policy (PRIVACY.md), security policy (SECURITY.md), contributing guide (CONTRIBUTING.md) and disclaimer (DISCLAIMER.md).

## 1.0.10 (Windows 11 x64)
- Fixed letters EasyKey rewrites coming out in capitals, for example "giúp tôi hoàn thiện" turning into "giÚP tÔi hOÀN thIỆN" (seen in Gemini on Firefox). EasyKey had missed a Shift key release, for example while the screen was locked or an administrator window was in front, and kept treating Shift as held. EasyKey now reads the real state of Shift, Ctrl, Alt, Win and Caps Lock before every key.
- The README is rewritten to be clearer (a table of everyday actions, updating and removing, troubleshooting, how to record a key log for a bug report). New design document for developers (docs/DESIGN.en.md). The "Red underlines under Vietnamese?" button in Settings opens the right guide again.

## 1.0.9 (Windows 11 x64)
- New tray icon: a solid tile with V or E, drawn at the exact pixel size the taskbar uses at every scale (100%, 125%, 150%, 200%…), so it stays sharp instead of blurring from a scaled-down image. Vietnamese is a tile in the accent color with a white letter; English is a white tile on a dark taskbar and a black one on a light taskbar.
- The interface font is now Be Vietnam Pro (OFL license), carried inside EasyKey.exe and not installed into Windows. Windows 10 before 1703 keeps Segoe UI.

## 1.0.8 (Windows 11 x64)
- The mouse and keyboard no longer stall while updating: EasyKey writes the new file on a separate thread and removes its hooks before it starts the new version (that is when antivirus scans the new file).
- Text in every window (Settings, About, shortcut list, convert tool, dialogs) is drawn with DirectWrite like the popup: smooth, and unbroken when Windows scales the screen above 100%.

## 1.0.7 (Windows 11 x64)
- Fix occasional raw keys in the text (for example "chaats" instead of "chất"), seen most in Discord and other Electron apps: when Windows quietly removes EasyKey's keyboard hook, EasyKey now notices on the next key and puts it back, even while the mouse is in use (it used to take a few seconds, or not notice at all).
- Alt + Z (or any hotkey with Alt or Win) no longer makes the app open its menu bar, so what you type right after it is not lost to the menu.
- The convert tool keeps capitals when the case option is "Keep", also when removing marks ("Tiếng Việt" → "Tieng Viet"). It now converts from TCVN3 to Unicode by default.
- Email addresses and words followed by @ ! # are no longer marked (user@gmail.com used to become ủe@gmail.com). "www." keeps all three w's.
- A few shortcuts come with the first start: ko → không, dc → được, vs → với, mn → mọi người, ntn → như thế nào. Vietnamese can be typed in the shortcut list.
- The interface is in Vietnamese when Windows is set to the Vietnam region or formats, also on English Windows.
- Started from Downloads or a temporary folder, EasyKey offers to move itself to a permanent folder on the first start.
- "Check for updates" shows "Checking…", and says it could not check when offline instead of "up to date".
- Double-clicking the tray icon only opens Settings, without switching Vietnamese/English twice.
- Game mode no longer shows the internal name "TheEasyKeyProject" before any app was used. The startup entry is quoted, so it works with spaces in the user name.
- The switch popup is drawn with Direct2D and DirectWrite: letters stay sharp and unbroken when Windows scales the screen above 100%, and the badge letter is centered.

## 1.0.6 (Windows 11 x64)
- Update notice: EasyKey checks at start and every 6 hours (on by default, can be turned off in Settings › System). When a new version is out, the tray icon gets a green arrow, the tray menu shows "Update to …" and Settings shows an update line at the bottom; nothing is installed without asking.
- Game mode: turn it on per game from the tray menu ("Game mode for …") or Settings › Apps › Game mode. In the game, keys go straight to the game so Q, W, E, R… are never turned into marked letters; press Enter to open the chat and type Vietnamese, Enter (send) or Esc (close) goes back.
- The input method hotkey also works while typing English; the popup names the new input method with "used when typing Vietnamese".
- The README links straight to the latest `EasyKey.exe`.

## 1.0.5 (Windows 11 x64)
- A popup also shows when the character encoding is changed from the tray menu or the Settings window.
- While typing English, changing the input method or character encoding shows the new choice in the popup with "used when typing Vietnamese" (it used to show only "English").
- Removed the "Hold Ctrl to skip spell check" and "Hold Alt to pause EasyKey" options. Pressing Esc right after a word already gives back the keys you typed, and pressing Alt alone on Windows moves to the app's menu bar.
- The English UI, README and changelog now say "character encoding" everywhere instead of "code table".
- A shorter README with screenshots; the build guide moved to [docs/BUILD.en.md](https://github.com/iamcino/EasyKey-Legacy/blob/master/docs/BUILD.en.md).

## 1.0.4 (Windows 11 x64)
- Fixed a legacy character encoding (VNI Windows, TCVN3, Unicode combining…) or the Vietnamese/English choice going back to the previous one, for example Unicode, after picking it in Settings or the tray menu and returning to the app. EasyKey now remembers the choice for the app you are typing in.
- The input method popup also shows when the input method is changed from the tray menu or the Settings window.
- With "Run as admin" on, EasyKey now starts through Task Scheduler using the Windows API instead of the schtasks command. The task is no longer stopped by Windows after 72 hours, also runs on battery, and if the task can't be created EasyKey still starts with Windows (without admin rights).
- Tidied the source file headers: the OpenKey credit (Mai Vu Tuyen) stays, with an SPDX GPL-3.0-only line; removed the unused macOS key code file.

## 1.0.3 (Windows 11 x64)
- Update checks run in the background, so the mouse and keyboard no longer stall while EasyKey checks for or downloads an update.
- Added "Check for updates…" to the tray menu.
- Advanced settings: every group starts closed, only one group is open at a time, and opening a group scrolls so the whole group shows.
- "Code table" is now called "Character encoding" in English.
- Brought back the desktop shortcut option (Advanced › System).
- Tray icon: the V (typing Vietnamese) takes the accent color; the E stays black and white.
- Input method shortcut (Advanced › Typing, off by default): each press moves Telex → VNI → Simple Telex and shows the popup. It works only while typing Vietnamese.
- The Vietnamese/English popup also shows when switching from the tray menu or the Settings window.
- Color mode: follow Windows, Light or Dark (Advanced › Appearance).
- Redrew the About, Shortcut list and Convert tool windows in the style of the Settings window; they follow the light/dark mode and the accent color.
- Questions and notices (updates, resetting settings, removing EasyKey, the other-keyboard warning…) use the EasyKey style too. Short notices such as "up to date" or "converted" show in the popup.

## 1.0.2 (Windows 11 x64)
- Fixed extra letters in Chrome and Edge on pages that handle keys themselves, such as typing tests ("số" came out as "sốôô"), in Telex and VNI.
- "Quick Telex" is now called "Quick typing": cc → ch, gg → gi, nn → ng… work with every input method, VNI included.

## 1.0.1 (Windows 11 x64)
- Open the shortcut list from the settings window: "Advanced" › "Typing" › "Shortcut list".
- Esc to put back the typed keys now works in web chats such as Facebook (EasyKey also holds back the Esc key release, so the page does not close the chat).
- Capitalizing the first letter of a sentence now also works after "?" and "!", not only after "." and Enter.
- Capitalizing the first letter: the first word typed after switching to another window is capitalized too.
- A tidier "Advanced" section: groups are folded, click a group name to open it, "Typing" starts open. Larger, stronger group headers.
- The autocomplete fix and the Chrome and Edge fix are always on, with no switch. Removed "Open this window when EasyKey starts", "Desktop shortcut" and "Check for updates now" (it is in About). To open Settings, run EasyKey.exe again or pick Settings in the tray menu.

## 1.0.0 (Windows 11 x64)
The first release of EasyKey.

- Windows 11 64-bit only.
- Copies the settings and shortcut list from OpenKey on the first run.
- Fixed Vietnamese typing on PCs where software tags keystrokes, such as Bitdefender.
- A new Windows 11 (2026) style settings window: Mica background, Windows accent color, two large Vietnamese/English buttons, the input method as one row of buttons, and everything else under "Advanced". Changes apply immediately. Light and dark mode follow Windows and change as soon as Windows does.
- A small notice at the bottom of the screen when you switch Vietnamese/English with the hotkey. It can be turned off under "Advanced".
- Unicode by default. The legacy character encodings (Unicode combining, TCVN3, VNI Windows) moved to "Advanced" › "Legacy character encoding". CP 1258 is no longer listed, except for people already using it.
- Set the Vietnamese/English switch key by pressing the key combination itself, for example Ctrl + Shift or Alt + Z.
- Dark mode for the tray menu.
- Per-monitor DPI, the Segoe UI Variable font, and a monochrome tray icon that follows the taskbar color.
- The default switch key on a new install is Alt + Z (it used to be set to a macOS key code by mistake).
- Removed the "type in other languages" option, which had no effect on Windows.
- "Fix Chrome and Edge" is on by default; fixed the character before the cursor being deleted when capitalizing the first letter of a sentence.
- Removed the "Support Metro apps" and "Modern icon" options.
- Shorter tooltips.
- Telex/VNI engine tests run on CI.
- A more compact settings window (440 px wide). The main screen only has the Vietnamese/English switch, the switch key and the input method; every other option is under "Advanced".
- "Smart typing" combines spell check and restoring keys on misspelled words into one switch.
- Press Esc right after a word to get back the keys you typed, for example "việt" becomes "vieejt".
- The first run asks nothing and only shows a small notice on how to switch Vietnamese/English; the settings window no longer opens at start.
- A warning when UniKey, EVKey, OpenKey, GoTiengViet or the Windows Vietnamese keyboard runs at the same time (with "Don't remind me again"). EasyKey never closes other apps.
- A "What's new" page shows once after each update.
- Text-only tray menu: Type Vietnamese, Input method, Character encoding, Shortcut list, Convert text, Settings, Quit.
- English UI: choose Windows, Tiếng Việt or English under "Advanced" › "Appearance". It covers the settings window, tray menu, notices and dialogs.
- Accent color: follow Windows, 7 presets (each with its own light and dark shade), or your own hex code, with an automatic dark mode shade and a contrast check.
- Hooks the keyboard again when Windows drops EasyKey's hook (for example after the PC slows down or wakes from sleep).
- No Vietnamese/English notice while a game or presentation runs fullscreen.
- A one-time notice when typing into a window that runs as administrator, since Windows does not let EasyKey type there.
- "Remove EasyKey from Windows" button: stops starting with Windows, deletes the shortcut and settings, then opens the folder so you can delete the file.
- Updates install from inside EasyKey.exe: the new version is downloaded over HTTPS, checked against its SHA-256, always asks before installing, and restarts EasyKey. EasyKeyUpdate.exe is gone.
- Releases include `EasyKey.exe` and `EasyKey.exe.sha256` next to the zip.
- The README explains how to remove red spell check underlines under Vietnamese in each app, and how to build EasyKey yourself.
