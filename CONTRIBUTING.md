# Đóng góp · Contributing

**Tiếng Việt** · [English](#english)

Báo lỗi, góp ý và pull request đều được nhận.

## Báo lỗi

Mở [issue](https://github.com/iamcino/EasyKey-Legacy/issues) và ghi:

- phiên bản EasyKey (Cài đặt › **Giới thiệu**, dòng **Phiên bản**) và bản Windows (`winver`)
- chế độ (**Tiếng Việt**, **Anh-Việt** hoặc **Tiếng Anh**), có bật **Chế độ game** không, **Kiểu gõ**, **Bảng mã**, và ứng dụng hoặc game đang gõ
- phím đã gõ, kết quả mong đợi và kết quả thực tế
- với lỗi gõ ra chữ sai, nhật ký phím theo mục [Gõ ra chữ sai](README.md#gõ-ra-chữ-sai)

Lỗi bảo mật báo theo [SECURITY.md](SECURITY.md). Không mở issue công khai.

## Xử lý issue

- Issue không có hoạt động (bình luận hoặc nhãn) trong 14 ngày sẽ được đánh dấu **Stale** và tự đóng lại sau 7 ngày nữa nếu vẫn không có hoạt động. Bất kỳ bình luận hoặc nhãn nào cũng đặt lại đồng hồ 14 ngày. Issue gắn nhãn `pinned` hoặc `security` không bao giờ bị đóng tự động.
- Khi bản sửa của một issue phát hành trong phiên bản mới, người xử lý bình luận vào issue đó để người báo lỗi kiểm tra lại trên bản mới, và dẫn link bản phát hành. Bình luận này cũng đặt lại đồng hồ stale.

## Phát triển

1. Cài Visual Studio với workload **Desktop development with C++** và toolset **v145**. Visual Studio 2022 không build được cây mã này. Các bước nằm ở [docs/BUILD.md](docs/BUILD.md).
2. Mở `Sources/EasyKey/win32/EasyKey/EasyKey.sln`, build `Release|x64` rồi chạy. Thoát bản EasyKey đang chạy trước.
3. Đọc [tài liệu thiết kế](docs/DESIGN.md) để theo một phím đi qua chương trình.
4. Trước khi mở pull request:
   - chạy test engine. Lệnh này chạy được trên Windows và trên Linux:

     ```
     cmake -S Sources/EasyKey/tests -B build
     cmake --build build --config Release
     ctest --test-dir build -C Release
     ```

   - thử trên Windows 11 ở vài ứng dụng: Notepad, một trình duyệt Chromium, một ứng dụng Electron (Discord, VS Code)
   - ghi rõ đã thử gì và trên bản Windows nào

Nguyên tắc:

- **Một file.** Không thêm DLL, runtime hay trình cài đặt. Font, biểu tượng và dữ liệu nằm trong `EasyKey.exe`.
- **Hook phải nhanh.** Đừng thêm lệnh gọi mạng, đọc file hay chờ lâu trong hook bàn phím. Việc chậm chạy ở luồng khác.
- **Engine không gọi Windows API.** `Sources/EasyKey/engine` nhận một phím và trả về chữ cần gửi. Sửa engine thì thêm ca cho lỗi vừa sửa trong `Sources/EasyKey/tests/EngineTests.cpp`.
- **Giao diện song ngữ.** Chữ mới trên giao diện cần cả tiếng Việt và tiếng Anh (`TR("…", "…")`). Bản tiếng Anh viết "character encoding", không viết "code table".
- **Không cần quyền Admin để dùng.** Cài đặt chỉ ghi vào `HKCU\Software\EasyKey`. Không ghi `HKLM`. **Chạy cùng Windows** dùng giá trị `EasyKey` trong `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. EasyKey không dùng tác vụ Task Scheduler: bản cũ có tạo tác vụ `EasyKey` thì lần chạy đầu tiên sẽ xoá. **Chạy với quyền Admin** khởi động lại EasyKey với quyền Admin sau khi xác minh chữ ký của chính nó.
- **Nhật ký thay đổi.** Thay đổi người dùng thấy được ghi vào cả [CHANGELOG.md](CHANGELOG.md) và [CHANGELOG.en.md](CHANGELOG.en.md), viết cho người dùng.
- **Tài liệu.** Tài liệu trong repo mô tả EasyKey hiện tại. Kế hoạch, ghi chú review và nháp nội bộ không đưa vào repo. Sửa README thì sửa cả bản tiếng Việt và bản tiếng Anh. Giữ nguyên tiêu đề "Kiểm tra chính tả tiếng Việt" và "Vietnamese spell check": ứng dụng mở đúng mục tiếng Việt đó.
- **Ghi công.** Giữ dòng bản quyền OpenKey ở đầu các file có sẵn.

Khi đóng góp, bạn đồng ý phần đóng góp được cấp phép theo [GNU GPL phiên bản 3](LICENSE). File có dòng `GPL-3.0-only OR MIT` còn được dùng theo [MIT](LICENSES/MIT.txt).

---

## English

Bug reports, suggestions and pull requests are welcome.

### Reporting bugs

Open an [issue](https://github.com/iamcino/EasyKey-Legacy/issues) and include:

- the EasyKey version (Settings › **About**, the **Version** line) and the Windows version (`winver`)
- the mode (**Vietnamese**, **Mixed** or **English**), whether **Game mode** is on, the **Input method**, the **Character encoding**, and the app or game you typed in
- the keys you typed, what you expected and what you got
- for wrong text, a key log as described in [Wrong text](README.en.md#wrong-text)

Security problems go through [SECURITY.md](SECURITY.md). Do not open a public issue.

### Issue triage

- An issue with no activity (comment or label) for 14 days is marked **Stale** and closes automatically 7 days later if there is still no activity. Any comment or label restarts the 14-day clock. Issues labelled `pinned` or `security` never close automatically.
- When an issue's fix ships in a new release, the maintainer comments on the issue asking the reporter to verify it on the new release, with a link to the release. That comment also restarts the stale clock.

### Development

1. Install Visual Studio with the **Desktop development with C++** workload and the **v145** toolset. Visual Studio 2022 cannot build this tree. The steps are in [docs/BUILD.en.md](docs/BUILD.en.md).
2. Open `Sources/EasyKey/win32/EasyKey/EasyKey.sln`, build `Release|x64` and run it. Quit the EasyKey that is already running first.
3. Read the [design document](docs/DESIGN.en.md) to follow one key through the program.
4. Before opening a pull request:
   - run the engine tests. These commands work on Windows and on Linux:

     ```
     cmake -S Sources/EasyKey/tests -B build
     cmake --build build --config Release
     ctest --test-dir build -C Release
     ```

   - try it on Windows 11 in a few apps: Notepad, a Chromium browser, an Electron app (Discord, VS Code)
   - say what you tried and which Windows build you used

Guidelines:

- **One file.** Do not add a DLL, a runtime or an installer. Fonts, icons and data stay inside `EasyKey.exe`.
- **Keep the hook fast.** Do not add network calls, file reads or long waits inside the keyboard hook. Slow work runs on another thread.
- **The engine does not call Windows APIs.** `Sources/EasyKey/engine` takes a key and returns the text to send. When you fix the engine, add a case for that bug in `Sources/EasyKey/tests/EngineTests.cpp`.
- **Bilingual interface.** New interface text needs both Vietnamese and English (`TR("…", "…")`). English text says "character encoding", not "code table".
- **No administrator rights for ordinary use.** Settings go only in `HKCU\Software\EasyKey`. Do not write `HKLM`. **Start with Windows** uses the value `EasyKey` under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. EasyKey does not use a Task Scheduler task: one an older version created is deleted on the first run. **Run as administrator** relaunches EasyKey elevated after it verifies its own signature.
- **Changelog.** Put user-visible changes in both [CHANGELOG.md](CHANGELOG.md) and [CHANGELOG.en.md](CHANGELOG.en.md), written for users.
- **Documentation.** Docs in the repository describe EasyKey as it is. Plans, review notes and internal drafts stay out. When you change the README, change both the Vietnamese and the English file. Keep the headings "Kiểm tra chính tả tiếng Việt" and "Vietnamese spell check": the app opens that Vietnamese section.
- **Credits.** Keep the OpenKey copyright line at the top of existing files.

By contributing, you agree that your contribution is licensed under the [GNU GPL version 3](LICENSE). A file marked `GPL-3.0-only OR MIT` may also be used under the [MIT license](LICENSES/MIT.txt).

## Leak guard · Chặn rò rỉ nội bộ

CI runs `tools/junk-guard.py` and `tools/leak-guard.py` on every push and
pull request: scratch/agent notes, agent-tool directories (`.agents/`,
`.claude/`), secrets, private addresses, real user-account paths and
internal machine names must not be tracked. New root files or top-level
directories need a deliberate allowlist entry in `tools/leak-guard.py` in
the same change. To catch leaks before push, install the hook once per
clone (git never auto-installs hooks): `python3 tools/install-pre-push-hook.py`.
