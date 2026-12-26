# Quyền riêng tư · Privacy

**Tiếng Việt** · [English](#english)

_Cập nhật lần cuối: 26/12/2026_

EasyKey không có tài khoản, không thu thập dữ liệu sử dụng, không phân tích, không báo cáo lỗi tự động và không quảng cáo. Phím được xử lý trên máy bạn. EasyKey không gửi phím cho tác giả.

## Phím bạn gõ

EasyKey đọc phím bấm để bỏ dấu. Nó giữ trong bộ nhớ các phím của từ đang gõ, và từ ngay trước đó khi đang ở **Anh-Việt**, rồi bỏ đi. Phím không được gửi qua mạng.

Phím không được ghi ra file, trừ khi bạn tự bật nhật ký. Nhật ký tắt cho đến khi giá trị `vDebugKeyLog` trong `HKCU\Software\EasyKey Legacy` khác 0. Cách bật và tắt nằm ở mục [Gõ ra chữ sai](README.md#gõ-ra-chữ-sai). File là `%TEMP%\EasyKeyKeyLog.txt`. Nhật ký ghi phím bạn bấm. Đừng gõ mật khẩu khi đang bật. Nhật ký tự tắt sau 30 phút (giá trị `vDebugKeyLog` về 0), và khi đang ghi, biểu tượng khay có chấm đỏ.

**Ô mật khẩu.** **Tự động gõ thô trong ô mật khẩu** bật mặc định. Khi bật, EasyKey hỏi Windows ô đang có con trỏ có phải ô mật khẩu không. Nó chỉ đọc loại ô, không đọc chữ trong ô, và không ghi kết quả xuống đĩa. Việc hỏi này có thể khiến trình duyệt Chromium bật cây trợ năng (accessibility) của nó; EasyKey không đọc nội dung cây đó.

**Chế độ game.** Khi bạn mở menu **Chế độ game**, EasyKey xem các cửa sổ đang mở để gợi ý. Menu hiện tên file (ví dụ `game.exe`) và có thể kèm tiêu đề cửa sổ, rút ngắn. Tiêu đề chỉ nằm trong bộ nhớ. EasyKey chỉ lưu tên file của game bạn bật, trong giá trị `gameApps`.

**Clipboard.** **Gửi chữ qua Clipboard** tắt mặc định. Khi bật, từ vừa gõ được đưa vào Clipboard và nội dung Clipboard cũ không được trả lại. **Công cụ chuyển mã…** cũng đọc và ghi Clipboard, chỉ khi bạn dùng nó.

## Dữ liệu nằm trên máy bạn

| Mục | Vị trí |
|-----|--------|
| Cài đặt | `HKCU\Software\EasyKey Legacy` |
| Bảng gõ tắt | giá trị `macroData` trong khoá đó |
| Chế độ gõ và bảng mã nhớ theo ứng dụng (tên file exe, ví dụ `chrome.exe`) | giá trị `smartSwitchKey` trong khoá đó |
| Danh sách game | giá trị `gameApps` và `disabledDefaultGames` (tên file exe) |
| Bản sao cài đặt để EasyKey mới có thể mang sang: kiểu gõ, bảng gõ tắt, chế độ nhớ theo ứng dụng. EasyKey Legacy cập nhật file này khi bạn đổi cài đặt | `%LOCALAPPDATA%\EasyKey Legacy\settings-export.json` |
| Nhật ký cập nhật: giờ, phiên bản, địa chỉ tải và mã lỗi khi kiểm tra hoặc cài bản mới. Tối đa khoảng 256 KB, không gửi đi đâu | `%LOCALAPPDATA%\EasyKey Legacy\update.log` |
| Chạy cùng Windows, nếu bật | giá trị `EasyKey Legacy` trong `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. EasyKey không còn dùng tác vụ Task Scheduler: tác vụ `EasyKey` mà bản cũ tạo sẽ bị xoá - Windows chỉ cho tiến trình nâng quyền xoá tác vụ đó, nên việc xoá hoàn tất ở lần chạy nâng quyền đầu tiên, chậm nhất là lần đăng nhập kế tiếp. Khi bật **Chạy với quyền Admin**, EasyKey khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh chữ ký của chính nó, nên Windows hỏi UAC mỗi phiên |
| Lối tắt trên màn hình nền, nếu bật | `EasyKey Legacy.lnk` trên Desktop |
| Câu trả lời khi được hỏi chuyển sang EasyKey mới hay ở lại | giá trị `MoveOfferState` trong khoá cài đặt |
| Nhật ký phím, chỉ khi bạn bật `vDebugKeyLog` | `%TEMP%\EasyKeyKeyLog.txt` |

Lần đầu chạy, nếu chưa có `HKCU\Software\EasyKey Legacy` mà máy đã có `HKCU\Software\TuyenMai\OpenKey`, EasyKey chép khoá OpenKey sang khoá của mình. Bản gốc không bị xoá. Dữ liệu này không được gửi đi.

Từ 1.6.6, file chương trình tên `EasyKey.exe` được đổi thành `EasyKey Legacy.exe` ngay trong thư mục của nó, và mục chạy cùng Windows cùng lối tắt trỏ sang tên mới. Từ 1.6.0, mọi tên trên đều chuyển sang `EasyKey Legacy`, để không đụng với bản EasyKey mới. Lần đầu chạy 1.6.0, EasyKey chép khoá `HKCU\Software\EasyKey` cũ sang khoá mới rồi xoá khoá cũ, xoá giá trị Run `EasyKey` cũ nếu nó trỏ đúng vào file đang chạy, và vẫn coi `EasyKey.lnk` cũ là lối tắt của mình. Khi bản EasyKey mới đã được cài, Legacy để yên những tên cũ đó.

**Gỡ EasyKey Legacy khỏi Windows** (Nâng cao › Hệ thống), rồi xác nhận **Gỡ EasyKey Legacy**, xoá khoá `HKCU\Software\EasyKey Legacy`, mục chạy cùng Windows, tác vụ `EasyKey`, lối tắt trên màn hình nền và hai file `settings-export.json`, `update.log`. Nhật ký phím và file chương trình không bị xoá. Khoá OpenKey gốc cũng không bị xoá, nên lần chạy đầu sau khi gỡ có thể chép lại.

## Kết nối

EasyKey chỉ tự mở kết nối trong hai trường hợp sau.

- **Kiểm tra bản mới.** **Tự kiểm tra bản mới** bật mặc định (Nâng cao › Hệ thống). EasyKey kiểm tra lúc mở và mỗi 6 giờ; lần nào không được thì thử lại sau 1, 5 và 30 phút. Lần kiểm tra chỉ đọc `version.json` bằng GET, không kèm nội dung gửi lên: trước là bản đính kèm bản phát hành mới nhất ở `github.com`, không được thì ở `gitlab.com`; khi bản phát hành không có tệp đó, EasyKey đọc bản trên nhánh master của kho mã. Kho mã là `iamcino/EasyKey-Legacy` trên GitHub và `cino-group/easykey-legacy` trên GitLab. Công tắc của lời mời chuyển sang EasyKey mới nằm trong chính tệp này, nên không có kết nối nào thêm.
- **Cập nhật.** Chỉ khi bạn bấm **Cập nhật**. EasyKey tải `EasyKey-Legacy.exe` và `EasyKey-Legacy.exe.sha256` từ trang phát hành của máy chủ đã trả lời lần kiểm tra, GitHub hoặc GitLab; tải không được hoặc file bị hỏng thì tải từ máy chủ còn lại.

Liên kết trong cửa sổ **Giới thiệu EasyKey Legacy**, nút **Chuyển sang EasyKey mới**, nút **Windows gạch đỏ chữ Việt?** và nút **Mở trang tải về** (khi cập nhật không xong) chỉ mở trình duyệt khi bạn bấm.

GitHub hoặc GitLab thấy địa chỉ IP của bạn như mọi lần truy cập. Xem [tuyên bố quyền riêng tư của GitHub](https://docs.github.com/site-policy/privacy-policies/github-general-privacy-statement) và [của GitLab](https://about.gitlab.com/privacy/).

---

## English

_Last updated: 26 December 2026_

EasyKey has no account, telemetry, analytics, crash reporting or advertising. Keys are handled on your computer. EasyKey does not send them to its authors.

### What you type

EasyKey reads key presses so it can add marks. It keeps the keys of the word you are typing in memory, and the word before that while **Mixed** is on, then drops them. Keys are not sent over the network.

Keys are not written to a file unless you turn the log on yourself. The log stays off until the value `vDebugKeyLog` under `HKCU\Software\EasyKey Legacy` is not zero. How to turn it on and off is in [Wrong text](README.en.md#wrong-text). The file is `%TEMP%\EasyKeyKeyLog.txt`. It records the keys you press. Do not type a password while it is on. The log stops by itself after 30 minutes (the `vDebugKeyLog` value goes back to 0), and while it records the tray icon carries a red dot.

**Password fields.** **Auto-raw in password fields** is on by default. While it is on, EasyKey asks Windows whether the control with the cursor is a password field. It reads the kind of control, not the text in it, and it does not save the answer to disk. Asking can make a Chromium browser switch on its accessibility tree; EasyKey does not read that tree's contents.

**Game mode.** When you open the **Game mode** menu, EasyKey looks at open windows for suggestions. The menu shows the file name (such as `game.exe`) and may add a shortened window title. The title stays in memory. EasyKey stores only the file name of a game you turn on, in the value `gameApps`.

**Clipboard.** **Send text through the clipboard** is off by default. While it is on, the word just typed replaces the clipboard, and the previous clipboard contents are not put back. **Convert text…** also reads and writes the clipboard, only when you use it.

### What stays on your computer

| Item | Location |
|------|----------|
| Settings | `HKCU\Software\EasyKey Legacy` |
| Shortcut list | value `macroData` in that key |
| Typing mode and character encoding remembered per app (the exe file name, such as `chrome.exe`) | value `smartSwitchKey` in that key |
| Game list | values `gameApps` and `disabledDefaultGames` (exe file names) |
| A copy of your settings that the new EasyKey can import: input method, shortcut list, modes remembered per app. EasyKey Legacy updates it when you change a setting | `%LOCALAPPDATA%\EasyKey Legacy\settings-export.json` |
| Update log: time, version, download address and error code when EasyKey Legacy checks for or installs an update. About 256 KB at most, never sent anywhere | `%LOCALAPPDATA%\EasyKey Legacy\update.log` |
| Start with Windows, if on | value `EasyKey Legacy` under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. EasyKey no longer uses a Task Scheduler task: a task an older version created is deleted - Windows lets only an elevated process delete it, so the deletion completes on the first elevated run, at the latest the next logon. With **Run as administrator** on, EasyKey starts unelevated and relaunches itself as administrator after verifying its own signature, so Windows asks for UAC approval each session |
| Desktop shortcut, if on | `EasyKey Legacy.lnk` on the desktop |
| Your answer when asked to move to the new EasyKey or stay | value `MoveOfferState` in the settings key |
| Key log, only when you set `vDebugKeyLog` | `%TEMP%\EasyKeyKeyLog.txt` |

On the first run, if `HKCU\Software\EasyKey Legacy` does not exist yet and `HKCU\Software\TuyenMai\OpenKey` does, EasyKey copies the OpenKey key into its own. The original key is left in place. That data is not sent anywhere.

From 1.6.6, a program file named `EasyKey.exe` is renamed to `EasyKey Legacy.exe` in its own folder, and the startup entry and shortcut point to the new name. From 1.6.0 every name above moves to `EasyKey Legacy`, so it never clashes with the new EasyKey. On the first run of 1.6.0, EasyKey copies the old `HKCU\Software\EasyKey` key into the new one and then deletes the old key, deletes the old `EasyKey` Run value if it starts the running file, and still treats an old `EasyKey.lnk` as its own. Once the new EasyKey is installed, Legacy leaves those old names alone.

**Remove EasyKey Legacy from Windows** (Advanced › System), then confirm **Remove**, deletes the `HKCU\Software\EasyKey Legacy` key, the startup entry, the `EasyKey` task, the desktop shortcut and the files `settings-export.json` and `update.log`. The key log and the program file stay. The original OpenKey key stays too, so the first run after removal can copy it again.

### Connections

EasyKey opens a connection on its own in only two cases.

- **Update check.** **Check for updates automatically** is on by default (Advanced › System). EasyKey checks at startup and every 6 hours; a check that fails is repeated after 1, 5 and 30 minutes. The check only reads `version.json` with a GET and no request body: first the copy attached to the latest release on `github.com`, then `gitlab.com` if GitHub does not answer; when a release carries no such file, EasyKey reads the copy on the repository's master branch. The repositories are `iamcino/EasyKey-Legacy` on GitHub and `cino-group/easykey-legacy` on GitLab. The switch of the offer to move to the new EasyKey is in this same file, so it adds no connection.
- **Update.** Only after you choose **Update**. EasyKey downloads `EasyKey-Legacy.exe` and `EasyKey-Legacy.exe.sha256` from the release page of the host that answered the check, GitHub or GitLab; if that fails or the file is damaged, from the other one.

Links in the **About EasyKey Legacy** window, the button **Move to the new EasyKey**, the button **Red underlines under Vietnamese?**, and the button **Open download page** (when an update does not finish) open your browser only when you click them.

GitHub or GitLab sees your IP address, as with any visit. See the [GitHub privacy statement](https://docs.github.com/site-policy/privacy-policies/github-general-privacy-statement) and the [GitLab privacy statement](https://about.gitlab.com/privacy/).
