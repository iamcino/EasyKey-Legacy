# Chính sách bảo mật · Security policy

**Tiếng Việt** · [English](#english)

## Phiên bản được hỗ trợ

Chỉ bản phát hành mới nhất được sửa lỗi bảo mật. EasyKey báo khi có bản mới. Hãy cập nhật trước khi báo lỗi.

## Báo cáo lỗ hổng

Không mở issue công khai cho lỗi bảo mật. Báo riêng qua [báo cáo lỗ hổng riêng tư](https://github.com/iamcino/EasyKey-Legacy/security/advisories/new) của GitHub, hoặc gửi email tới duongtheson@proton.me.

Ghi phiên bản EasyKey (Cài đặt › **Giới thiệu**), bản Windows (`winver`), các bước tái hiện và ảnh hưởng bạn thấy. Bạn nhận phản hồi đầu tiên trong vòng 7 ngày. Khi bản sửa được phát hành, thông báo bảo mật được công bố và ghi công bạn, trừ khi bạn không muốn.

Phạm vi: `EasyKey-Legacy.exe`, quá trình cập nhật, và lỗi có thể làm lộ phím đã gõ, để chương trình khác lạm dụng EasyKey (nhất là khi EasyKey chạy quyền Admin), hoặc khiến EasyKey cài một file không phải bản phát hành chính thức.

## Kiểm tra bản tải về

Mỗi bản phát hành được đăng ở cả [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) và [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases), cùng các file đã ký và các file để tự kiểm.

**Chữ ký số.** `EasyKey-Legacy.exe` được ký Authenticode. Authenticode là chữ ký số của Windows cho file chương trình. Khoá là ECDSA P-256, mã băm là SHA-256, và chữ ký có dấu thời gian RFC 3161 (một bên thứ ba ghi nhận lúc ký). Chứng chỉ là chứng chỉ tự cấp của dự án, chưa phải chứng chỉ thương mại. Chứng chỉ hết hạn `2028-11-02T06:53:24Z`.

- Chứng chỉ công khai: [`docs/signing/EasyKey-codesign.cer`](docs/signing/EasyKey-codesign.cer). Bản phát hành cũng đính kèm file này.
- Thumbprint (SHA-1): `073FF7FEF09B3E51C8863CA5B2168A79D396976A`
- Kiểm tra trong PowerShell, đứng ở thư mục chứa file:

  ```powershell
  (Get-AuthenticodeSignature .\EasyKey-Legacy.exe).SignerCertificate.Thumbprint
  ```

  Kết quả phải trùng thumbprint ở trên. Trạng thái chữ ký có thể báo không tin cậy, vì chứng chỉ không nằm trong danh sách của Microsoft. Điều đó là bình thường với chứng chỉ này. Đừng cài chứng chỉ này vào Trusted Root của Windows.

Trình cập nhật chỉ cài file có chứng chỉ trùng từng byte với chứng chỉ trên, và có dấu thời gian hợp lệ. File bị tráo hoặc bị sửa thì bị từ chối. File đã kiểm được giữ nguyên trạng thái không bị thay thế cho đến khi chạy, và EasyKey chỉ tự nâng quyền sau khi xác minh chữ ký của chính nó theo cùng chứng chỉ này.

**Chạy với quyền Admin.** EasyKey không dùng tác vụ đăng nhập nâng quyền: một tác vụ như vậy sẽ chạy file `EasyKey-Legacy.exe` ở thư mục người dùng ghi được với quyền cao nhất, không có mã tin cậy nào kiểm tra trước. Thay vào đó EasyKey khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh, nên Windows hỏi UAC mỗi phiên. Tác vụ cũ bị xoá ở lần chạy nâng quyền đầu tiên (Windows không cho tiến trình thường xoá nó), chậm nhất là lần đăng nhập kế tiếp khi tác vụ cũ khởi động bản mới một lần cuối. Trong đúng lần đăng nhập đó, tác vụ cũ còn hiệu lực và khởi động bản mới với quyền cao nhất mà không có bước xác minh chữ ký trước khi chạy - đường nâng quyền trong khoảng này chưa qua xác minh. Cửa sổ đóng ở kỳ đăng nhập đó nếu người dùng đồng ý UAC: bản nâng quyền xoá tác vụ ngay khi khởi động. Nếu người dùng từ chối UAC, không có lần chạy nâng quyền nào, tác vụ còn đó và cửa sổ mở tiếp ở lần đăng nhập sau. File tác vụ khởi động là bản mới đã qua kiểm tra của trình cập nhật. Ranh giới at-rest của EasyKey là xác minh chữ ký trước khi nâng quyền, không phải vị trí file: thư mục chứa `EasyKey-Legacy.exe` do người dùng ghi được, nên một chương trình chạy dưới quyền người dùng có thể tráo file trước khi EasyKey khởi động - nhưng file bị tráo chỉ chạy không nâng quyền, vì mọi đường nâng quyền đều qua bước xác minh đó và file tráo sẽ trượt xác minh, EasyKey khi đó chạy không có quyền Admin. CI kiểm tra bất biến này ở mỗi lần build: một callsite nâng quyền ngoài đường đã duyệt làm build đỏ.

**SHA-256.** Mỗi bản phát hành có `EasyKey-Legacy.exe.sha256`, file `.sha256` của gói zip, và `SHA256SUMS.txt` (mã của mọi file). Trình cập nhật đọc dòng trong `EasyKey-Legacy.exe.sha256`. `EasyKey.exe` trên trang phát hành là cùng một file, giữ lại cho các bản cũ tự cập nhật. Đối chiếu tay:

```powershell
Get-FileHash .\EasyKey-Legacy.exe -Algorithm SHA256
```

**signature.json.** File này được ghi sau khi ký. Trong đó có tên file, mã SHA-256, tên người ký, thumbprint và nơi cấp dấu thời gian. Mở file và so thumbprint với giá trị ở trên.

**Chứng thực nguồn gốc.** Bản build trên GitHub Actions được GitHub ghi nhận: `EasyKey-Legacy.exe` và file zip được build từ repo này. Tên zip là `EasyKey` cộng số phiên bản cộng `-Windows.zip`, ví dụ `EasyKey1.2.0-Windows.zip`. Kiểm tra file tải từ trang phát hành GitHub bằng [GitHub CLI](https://cli.github.com):

```
gh attestation verify EasyKey-Legacy.exe --repo iamcino/EasyKey-Legacy
```

```
gh attestation verify EasyKey1.2.0-Windows.zip --repo iamcino/EasyKey-Legacy
```

Đổi `1.2.0` thành số phiên bản của file bạn tải. Bản GitLab chép nguyên các file từ GitHub thì lệnh vẫn đúng, vì lệnh so từng byte. Bản GitLab tự build không có chứng thực này. Khi đó dùng thumbprint và SHA-256.

**Quét virus.** Sau khi quét, bản phát hành được gắn `virustotal-<phiên bản>.json`, ví dụ `virustotal-1.2.0.json`. Trong file có đường dẫn tới kết quả quét `EasyKey-Legacy.exe` trên VirusTotal. Mọi bản phát hành mới bị chặn công bố nếu thiếu khóa quét hoặc kết quả quét không sạch (có mã độc); bản cũ có thể không có file này. Chữ ký và SHA-256 vẫn kiểm được.

Vì chứng chỉ chưa phải chứng chỉ thương mại, Windows SmartScreen vẫn có thể báo "Unknown publisher". Xem [Cảnh báo của Windows](README.md#cảnh-báo-của-windows).

---

## English

### Supported versions

Only the latest release gets security fixes. EasyKey tells you when a new version is out. Update before you report a problem.

### Reporting a vulnerability

Do not open a public issue for a security problem. Report it privately through GitHub's [private vulnerability reporting](https://github.com/iamcino/EasyKey-Legacy/security/advisories/new), or by email to duongtheson@proton.me.

Include the EasyKey version (Settings › **About**), your Windows version (`winver`), the steps to reproduce and the impact you saw. You should get a first reply within 7 days. When a fix is released, the advisory is published and you are credited, unless you prefer not to be.

In scope: `EasyKey-Legacy.exe`, the update process, and a flaw that could leak typed keys, let another program abuse EasyKey (especially while EasyKey runs as administrator), or make EasyKey install a file that is not an official release.

### Verifying a download

Every release is published on both [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) and [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases), with the same signed files and the files you can check yourself.

**Digital signature.** `EasyKey-Legacy.exe` is Authenticode-signed. Authenticode is Windows' digital signature for a program file. The key is ECDSA P-256, the hash is SHA-256, and the signature carries an RFC 3161 timestamp (a third party records the time of signing). The certificate is the project's own, not a commercial one. It expires at `2028-11-02T06:53:24Z`.

- Public certificate: [`docs/signing/EasyKey-codesign.cer`](docs/signing/EasyKey-codesign.cer). The release attaches this file as well.
- Thumbprint (SHA-1): `073FF7FEF09B3E51C8863CA5B2168A79D396976A`
- Check it in PowerShell, in the folder that contains the file:

  ```powershell
  (Get-AuthenticodeSignature .\EasyKey-Legacy.exe).SignerCertificate.Thumbprint
  ```

  The output must match the thumbprint above. The signature status may say it is not trusted, because the certificate is not on Microsoft's list. That is expected for this certificate. Do not install this certificate into the Windows Trusted Root store.

The updater installs a file only when its certificate matches this one byte for byte and the timestamp checks. A swapped or modified file is rejected. The verified file is held so it cannot be swapped before it runs, and EasyKey elevates itself only after verifying its own signature against the same certificate.

**Running as administrator.** EasyKey does not use an elevated logon task: such a task would run `EasyKey-Legacy.exe` from a user-writable folder with highest privileges, with no trusted code checking it first. Instead EasyKey starts unelevated and relaunches itself as administrator after verifying, so Windows asks for UAC approval each session. The old task is deleted on the first elevated run (Windows does not let an unelevated process delete it), at the latest the next logon, when the old task starts the new version one last time. At that one logon the old task is still in effect and starts the new version with highest privileges with no signature check before it runs - the elevation path in that window is unverified. The window closes at that logon if the user approves the UAC prompt: the elevated instance deletes the task at startup. If the user declines, no elevated run happens, the task stays, and the window remains open at the next logon. The file the task starts is the new version the updater already verified. EasyKey's at-rest boundary is signature verification before elevation, not file location: the folder holding `EasyKey-Legacy.exe` is user-writable, so a program running as the user could swap the file before EasyKey starts - but a swapped file only ever runs unelevated, because every elevation path passes that verification and a swapped file fails it, leaving EasyKey without administrator rights. CI checks this invariant on every build: an elevation callsite outside the approved path fails the build.

**SHA-256.** Each release includes `EasyKey-Legacy.exe.sha256`, a `.sha256` file for the zip, and `SHA256SUMS.txt` (the hash of every file). The updater reads the line in `EasyKey-Legacy.exe.sha256`. `EasyKey.exe` on the release page is the same file, kept so older versions can update themselves. To compare by hand:

```powershell
Get-FileHash .\EasyKey-Legacy.exe -Algorithm SHA256
```

**signature.json.** This file is written after signing. It records the file name, the SHA-256, the signer, the thumbprint and the timestamp authority. Open it and compare the thumbprint with the value above.

**Build provenance.** A GitHub Actions build is recorded by GitHub: `EasyKey-Legacy.exe` and the zip were built from this repository. The zip name is `EasyKey`, then the version, then `-Windows.zip`, for example `EasyKey1.2.0-Windows.zip`. Check a file from the GitHub release page with the [GitHub CLI](https://cli.github.com):

```
gh attestation verify EasyKey-Legacy.exe --repo iamcino/EasyKey-Legacy
```

```
gh attestation verify EasyKey1.2.0-Windows.zip --repo iamcino/EasyKey-Legacy
```

Replace `1.2.0` with the version of the file you downloaded. A GitLab release that copies those GitHub files still matches, because the command compares the bytes. A release GitLab built itself has no such record. Use the thumbprint and the SHA-256 for that file.

**Virus scan.** After the scan, the release gets `virustotal-<version>.json`, for example `virustotal-1.2.0.json`. The file contains a link to the VirusTotal report for `EasyKey-Legacy.exe`. Every new release is refused if the scan key is missing or the report is not clean (malicious detections); older releases may not have the file. The signature and the SHA-256 can still be checked.

Because the certificate is not a commercial one, Windows SmartScreen may still say "Unknown publisher". See [Windows warnings](README.en.md#windows-warnings).
