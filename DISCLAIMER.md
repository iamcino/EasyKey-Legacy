# Tuyên bố miễn trừ trách nhiệm · Disclaimer

**Tiếng Việt** · [English](#english)

EasyKey là phần mềm mã nguồn mở miễn phí, được cung cấp **"nguyên trạng", không kèm bất kỳ bảo đảm nào**, theo [Giấy phép GNU GPL phiên bản 3](LICENSE).

1. **Mục đích.** EasyKey giúp gõ tiếng Việt trên Windows. Để làm việc đó, EasyKey đọc phím bấm qua hook bàn phím của Windows và gửi chữ có dấu vào ứng dụng đang gõ. Phím được xử lý trên máy bạn (xem [PRIVACY.md](PRIVACY.md)).
2. **Trách nhiệm của người dùng.** Bạn tự chịu trách nhiệm dùng EasyKey đúng pháp luật và quy định áp dụng cho bạn, kể cả quy định nơi làm việc, trường học và phần mềm bạn dùng (ví dụ quy định của game về chương trình chạy kèm).
3. **Thay đổi trên máy.** EasyKey ghi cài đặt vào `HKCU\Software\EasyKey`. Lần đầu chạy, nếu máy đã có `HKCU\Software\TuyenMai\OpenKey`, EasyKey chép khoá đó sang khoá của mình. Khi bật **Chạy cùng Windows**, EasyKey ghi giá trị `EasyKey` trong khoá Run của người dùng. EasyKey không dùng tác vụ Task Scheduler; tác vụ `EasyKey` mà bản cũ tạo bị xoá ở lần chạy đầu tiên. Khi bật **Lối tắt trên màn hình nền**, EasyKey tạo `EasyKey.lnk` trên Desktop. Nhật ký phím chỉ được ghi khi bạn tự bật `vDebugKeyLog`. Tác giả không chịu trách nhiệm về mất dữ liệu, chữ gõ sai hay thiệt hại khác do việc dùng EasyKey.
4. **Chỉ tải từ nguồn chính thức.** `EasyKey-Legacy.exe` được ký bằng chứng chỉ tự cấp của dự án, chưa phải chứng chỉ thương mại, nên Windows hoặc phần mềm diệt virus vẫn có thể cảnh báo. Chỉ tải EasyKey từ trang phát hành trên [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) hoặc [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases). Bản tải từ nơi khác có thể đã bị sửa. Cách kiểm tra chữ ký nằm ở [SECURITY.md](SECURITY.md#kiểm-tra-bản-tải-về).
5. **Không liên kết.** EasyKey là dự án độc lập, không liên kết với Microsoft, UniKey, EVKey hay bộ gõ khác. OpenKey là dự án gốc của Mai Vũ Tuyên. EasyKey phát triển tiếp theo giấy phép GPL và không do tác giả OpenKey phát hành.

Nếu không đồng ý với các điều khoản này, đừng dùng EasyKey.

---

## English

EasyKey is free, open-source software provided **"as is", without warranty of any kind**, as set out in the [GNU GPL version 3](LICENSE).

1. **Purpose.** EasyKey lets you type Vietnamese on Windows. To do that it reads key presses through a Windows keyboard hook and sends the marked letters to the app you are typing in. Keys are handled on your computer (see [PRIVACY.md](PRIVACY.md#english)).
2. **Your responsibility.** You are responsible for using EasyKey in line with the laws and rules that apply to you, including the rules of your workplace, your school and the software you use (for example a game's rules about other programs running with it).
3. **Changes on your computer.** EasyKey writes its settings to `HKCU\Software\EasyKey`. On the first run, if `HKCU\Software\TuyenMai\OpenKey` is already there, EasyKey copies that key into its own. When **Start with Windows** is on, EasyKey writes the value `EasyKey` in your Run key. EasyKey does not use a Task Scheduler task; a task an older version created is deleted on the first run. When **Desktop shortcut** is on, EasyKey creates `EasyKey.lnk` on the desktop. The key log is written only if you set `vDebugKeyLog` yourself. The authors are not liable for lost data, wrong text or other damage from using EasyKey.
4. **Download only from the official source.** `EasyKey-Legacy.exe` is signed with the project's own certificate, not a commercial one, so Windows or antivirus software may still warn you. Download EasyKey only from the release pages on [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) or [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases). A copy from anywhere else may have been modified. How to check the signature is in [SECURITY.md](SECURITY.md#verifying-a-download).
5. **No affiliation.** EasyKey is an independent project. It is not affiliated with Microsoft, UniKey, EVKey or any other input method. OpenKey is the original project by Mai Vu Tuyen. EasyKey continues that project under the GPL and is not published by the OpenKey author.

If you do not agree with these terms, do not use EasyKey.
