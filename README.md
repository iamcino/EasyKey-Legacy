<div align="center">

<img src="docs/images/easykey.png" width="96" alt="EasyKey">

# EasyKey Legacy

Bộ gõ tiếng Việt cho Windows 11. Một file chương trình duy nhất, không có trình cài đặt.

Đây là EasyKey 1.x, từ bản 1.6.0 mang tên **EasyKey Legacy**. [EasyKey mới](https://github.com/iamcino/EasyKey/releases/latest) đã phát hành, là một chương trình riêng. Legacy vẫn được bảo trì: sửa lỗi, bảo mật và tương thích Windows, không thêm tính năng mới. EasyKey Legacy hỏi bạn muốn chuyển sang bản mới hay ở lại; không có gì tự chuyển.

**Tiếng Việt** · [English](README.en.md)

[![GitHub](https://img.shields.io/github/v/release/iamcino/EasyKey-Legacy?label=GitHub&logo=github&color=0a7aff)](https://github.com/iamcino/EasyKey-Legacy/releases/latest)
[![GitLab](https://img.shields.io/gitlab/v/release/cino-group/easykey-legacy?label=GitLab&logo=gitlab&color=fc6d26)](https://gitlab.com/cino-group/easykey-legacy/-/releases)
[![MSBuild](https://github.com/iamcino/EasyKey-Legacy/actions/workflows/msbuild.yml/badge.svg?branch=master)](https://github.com/iamcino/EasyKey-Legacy/actions/workflows/msbuild.yml)
![Nền tảng](https://img.shields.io/badge/n%E1%BB%81n%20t%E1%BA%A3ng-Windows%2011%20x64-0a7aff)
[![Giấy phép: GPL v3](https://img.shields.io/badge/gi%E1%BA%A5y%20ph%C3%A9p-GPL%20v3-green)](LICENSE)

### ⬇ Tải EasyKey-Legacy.exe: [từ GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest/download/EasyKey-Legacy.exe) · [từ GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases/permalink/latest/downloads/EasyKey-Legacy.exe)

Trang phát hành: [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest) · [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases) · [Có gì mới](CHANGELOG.md) · [Báo lỗi](https://github.com/iamcino/EasyKey-Legacy/issues)

<img src="docs/screenshots/settings-light-vi.png" width="420" alt="Cửa sổ Cài đặt của EasyKey">

<details>
<summary>Hình ảnh</summary>

| Cài đặt tối | Nâng cao | Giới thiệu |
|---|---|---|
| <img src="docs/screenshots/settings-dark-vi.png" width="280"> | <img src="docs/screenshots/advanced-light-vi.png" width="280"> | <img src="docs/screenshots/about-light-vi.png" width="240"> |

| Chuyển mã | Bảng báo Anh-Việt | Bảng báo Tiếng Anh |
|---|---|---|
| <img src="docs/screenshots/convert-light-vi.png" width="280"> | <img src="docs/screenshots/popup-mixed-vi.png" width="280"> | <img src="docs/screenshots/popup-english-vi.png" width="280"> |

</details>



</div>

---

## Bắt đầu

1. Tải `EasyKey-Legacy.exe` từ [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases/latest/download/EasyKey-Legacy.exe) hoặc [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases/permalink/latest/downloads/EasyKey-Legacy.exe), rồi mở file. Không cần quyền Admin, không cần .NET, không cần Visual C++ Redistributable.
2. Lần đầu mở từ thư mục Tải về hoặc thư mục tạm, EasyKey hỏi **Chuyển EasyKey Legacy vào thư mục cố định?**. Bấm **Chuyển** thì file được chép vào `%LOCALAPPDATA%\Programs\EasyKey Legacy` và chạy từ đó. Bấm **Để nguyên** thì EasyKey ở lại chỗ cũ. Đang dùng OpenKey thì lần chạy đầu EasyKey chép cài đặt và bảng gõ tắt từ `HKCU\Software\TuyenMai\OpenKey`.
3. Mặc định: kiểu gõ Telex, bảng mã Unicode, đang gõ **Tiếng Việt**, **Gõ thông minh** bật, **Gõ tắt: ko → không** bật, và **Chạy cùng Windows** bật.

Biểu tượng nằm ở khay hệ thống. Bấm một lần để chuyển **Tiếng Việt** → **Anh-Việt** → **Tiếng Anh**. Bấm đúp để mở Cài đặt. Bấm phải để mở menu. Phím chuyển mặc định là **Alt + Z**, cùng thứ tự đó. Nếu Windows hiện cảnh báo khi mở file, xem [Cảnh báo của Windows](#cảnh-báo-của-windows).

## Gõ tiếng Việt

Ba kiểu gõ: **Telex**, **VNI**, **Simple Telex**. Đổi ở hàng **Kiểu gõ** trong Cài đặt, ở menu khay › **Kiểu gõ**, hoặc bằng phím tắt nếu bạn bật **Đổi kiểu gõ bằng phím tắt** (Nâng cao › Gõ). Phím tắt đó tắt mặc định. Khi bật, nó đi vòng Telex → VNI → Simple Telex.

**Gõ thông minh** bật mặc định: EasyKey chỉ bỏ dấu khi từ đúng chính tả tiếng Việt. **Esc trả lại phím vừa gõ** cũng bật mặc định. Bấm **Esc** ngay sau từ vừa gõ thì lấy lại đúng phím, ví dụ việt → vieejt.

**Dấu kiểu mới: hoà, thuý** tắt mặc định, nên dấu kiểu cũ (hòa, thúy) là mặc định. Bật trong Nâng cao › Gõ nếu bạn muốn hoà, thuý.

**Gõ tắt: ko → không** bật mặc định. Lần chạy đầu, nếu chưa có bảng gõ tắt, EasyKey thêm năm mục: ko → không, dc → được, vs → với, mn → mọi người, ntn → như thế nào. Độ dài không bị giới hạn. Sửa trong menu khay › **Bảng gõ tắt…** (cửa sổ tên **Bảng gõ tắt**). Hai tuỳ chọn đi kèm đều tắt mặc định, trong Nâng cao › Gõ nhanh và gõ tắt:

- **Tự viết hoa theo từ gõ tắt**: gõ hoa chữ cái đầu của từ tắt thì kết quả cũng viết hoa.
- **Gõ tắt cả khi đang gõ tiếng Anh**.

Trong Notepad của Windows 11, gõ tắt được dán qua Clipboard, vì Notepad làm mất chữ khi nhận từng chữ. Khoảng một giây sau EasyKey trả lại nội dung cũ: chữ kèm định dạng, file hoặc ảnh. Dữ liệu riêng của ứng dụng, như công thức của ô Excel đã sao chép, không giữ được. Nếu Clipboard chứa loại dữ liệu EasyKey không trả lại được thì EasyKey gõ từng chữ như cũ.

Ba mục gõ nhanh cũng tắt mặc định, cùng nhóm đó:

- **Gõ nhanh: cc → ch, gg → gi, nn → ng…**
- **Phụ âm đầu: f → ph, j → gi, w → qu**
- **Phụ âm cuối: g → ng, h → nh, k → ch**

**Viết hoa chữ cái đầu câu** tắt mặc định. Khi bật, EasyKey viết hoa chữ đầu câu, kể cả sau dấu ? và !.

Bảng mã mặc định là **Unicode**. Các bảng còn lại nằm ở Nâng cao › **Bảng mã** › **Bảng mã khi gõ**: **Unicode tổ hợp**, **TCVN3 (ABC)**, **VNI Windows**, **CP 1258**. Dòng giải thích trong Cài đặt: "Bảng mã cũ chỉ dùng cho font cũ". **Nhớ bảng mã theo từng ứng dụng** bật mặc định.

Menu khay › **Công cụ chuyển mã…**, hoặc liên kết **Chuyển mã** ở cuối cửa sổ Cài đặt, mở cửa sổ **Chuyển mã**. EasyKey chuyển chữ đang nằm trong Clipboard. Mặc định là từ **TCVN3 (ABC)** sang **Unicode**, kiểu chữ **Giữ nguyên**. Có thể đặt **Phím tắt** trong cửa sổ đó. Chưa đặt phím thì dòng hiện **Chưa đặt phím**.

## Chế độ Anh-Việt

**Anh-Việt** dành cho câu có cả tiếng Anh và tiếng Việt. Bạn gõ như Telex (hoặc kiểu gõ đang chọn). Hết một từ, EasyKey xét từ đó là tiếng Anh hay tiếng Việt. Nếu là tiếng Anh, chữ vừa bỏ dấu được trả lại đúng phím đã gõ.

Tiếng Việt được ưu tiên: một từ gõ riêng hoặc đầu câu mà cũng là từ tiếng Việt thì ra tiếng Việt, ví dụ "as" ra "á", trừ khi từ tiếng Anh đó phổ biến hơn hẳn. Gõ tiếp một từ tiếng Anh rõ ràng thì từ đầu được đổi lại: "this is" ra "this is", không thành "thí is". "There are" không thành "Thể are". "chạy test" giữ "test", còn "bánh tét" và "thịt tét" vẫn là tiếng Việt. `snake_case`, `camelCase`, chữ lẫn số và email được giữ phím gốc.

EasyKey quyết định từng từ khi từ kết thúc, và không sửa lại từ đã xong, trừ trường hợp từ đầu vừa nói ở trên. Muốn từ tiếng Anh gõ sau sửa được cả những từ khó hơn ("this the", "its the" thay vì "thí the", "ít the") thì bật **Sửa lại từ trước theo từ sau** (Nâng cao › Gõ), tắt mặc định, không dùng với bảng mã VNI Windows và Unicode tổ hợp. Không đủ căn cứ thì giữ tiếng Việt. Đoán sai một từ thì bấm **Esc** ngay sau từ đó.

**Alt + Z** hoặc một lần bấm vào biểu tượng khay đi vòng **Tiếng Việt** → **Anh-Việt** → **Tiếng Anh**. Chỉ muốn hai chế độ thì bật **Chỉ dùng 2 chế độ Anh và Việt** (Nâng cao › Gõ). Mục này tắt mặc định. Khi bật, **Anh-Việt** không còn hiện trong Cài đặt và trong menu khay.

## Chế độ game

Trong game, phím điều khiển đi thẳng vào game, không qua bộ gõ. Chat vẫn gõ được tiếng Việt.

Hai game có sẵn, bật sẵn, hiện trong menu với hậu tố **[có sẵn]**:

- `TFTClient-Win64-Shipping.exe`
- `League of Legends.exe`

`LeagueClientUx.exe` là sảnh chờ của Liên Minh, không nằm trong danh sách có sẵn. `TFTClient.exe` cũng không phải file của trận. Muốn tắt một game có sẵn thì bỏ dấu chọn của dòng **[có sẵn]** đó.

Cách thêm game khác:

1. Mở game.
2. Bấm phải vào biểu tượng khay › **Chế độ game**, hoặc Cài đặt › Nâng cao › **Ứng dụng** › **Chế độ game** › **Chọn game**.
3. Chọn dòng **Bật cho** kèm tên file, hoặc **Duyệt file .exe…**.

Menu chỉ liệt kê tối đa ba cửa sổ đang chạy. EasyKey xếp cửa sổ bạn vừa rời lên trước, rồi đến cửa sổ chiếm gần hết màn hình. Nếu hai cửa sổ ngang điểm ở hai mục đó, game đã biết (có sẵn hoặc đã lưu) đứng trước ứng dụng lạ. Cửa sổ chạy quyền Admin trong khi EasyKey không chạy quyền Admin bị hạ xuống và ghi **[Quyền Admin]**. Explorer, Notepad, Word và các cửa sổ hệ thống hoặc văn phòng không được đưa vào danh sách. Không có gì để chọn thì menu hiện **Chưa có game nào đang chạy**.

Khi bật xong, EasyKey báo **Đã bật chế độ game**. Nếu chọn file bằng **Duyệt file .exe…**, hộp thoại nhắc chọn file của trận, không chọn launcher.

Trong game đã bật:

- Phím đi thẳng vào game. Phím chuyển của EasyKey không có tác dụng.
- **Enter** (không kèm Alt hay Ctrl) mở chat. Trong chat, chữ đi qua bộ gõ theo chế độ đang bật: Tiếng Việt, Anh-Việt hoặc Tiếng Anh. **Enter** lần nữa gửi câu và đóng chat. **Esc** đóng chat.
- Bấm chuột trái, phải hoặc giữa thì thoát chat ngay. Di chuột, lăn chuột và nút phụ không thoát chat.
- Lệnh bắt đầu bằng `/` được giữ phím thô cho đến dấu cách hoặc Enter.
- Alt+Tab ra ứng dụng khác thì ứng dụng đó giữ chế độ riêng. Quay lại cửa sổ game thì chế độ game vẫn gắn với cửa sổ đó.

Game chạy quyền Admin thì EasyKey báo **Cần quyền Admin**. Bật **Chạy với quyền Admin** (Nâng cao › Hệ thống) rồi khởi động lại khi được hỏi. EasyKey không tự nâng quyền. Vài game bỏ phím giả lập. Khi đó hãy chuyển sang **Tiếng Anh** để chat. Dòng giải thích của **Chế độ game** trong Cài đặt cũng ghi điều này.

## Theo từng ứng dụng

**Nhớ chế độ Việt/Anh theo từng ứng dụng** bật mặc định (Nâng cao › Ứng dụng). Đổi cửa sổ là EasyKey lấy lại chế độ đã lưu của file exe đó, kể cả ứng dụng Microsoft Store nằm trong `ApplicationFrameHost.exe`. **Nhớ bảng mã theo từng ứng dụng** cũng bật mặc định. Chế độ game không ghi đè phần nhớ này.

**Tắt bộ gõ trong một ứng dụng**: menu khay › **Tắt bộ gõ trong (tên ứng dụng)**, áp cho ứng dụng bạn vừa dùng. Trong ứng dụng đó mọi phím đi thẳng vào, không bỏ dấu, không gõ tắt, như trong ô mật khẩu. Bấm lần nữa để bật lại. KeePass, KeePassXC, Bitwarden và 1Password được tắt sẵn; bỏ dấu tích ở dòng đó nếu bạn muốn gõ tiếng Việt trong chúng.

**Tự động gõ thô trong ô mật khẩu** bật mặc định (Nâng cao › Gõ). Trong ô mật khẩu, EasyKey không bỏ dấu và không bung gõ tắt. Ô `Edit` của Windows có cờ mật khẩu được nhận ra ngay. Ô web được nhận qua UI Automation hoặc MSAA nếu ô đó báo là ô mật khẩu. EasyKey không đọc chữ trong ô. Trong khoảng chờ rất ngắn của lần hỏi đầu, phím được giữ thô.

Chrome, Edge và Brave: ở thanh địa chỉ và các ô khác của trình duyệt, EasyKey chọn ký tự cuối trước khi xoá, để không bị lặp chữ. Trong trang web, EasyKey chỉ xoá lùi như bình thường.

**Gửi chữ qua Clipboard** tắt mặc định (Nâng cao › Gõ). Khi bật, mỗi lần bỏ dấu EasyKey đặt chữ vào Clipboard rồi gửi Shift+Insert. Clipboard của bạn bị thay. Chỉ bật khi ứng dụng nhận sai chữ có dấu.

Ứng dụng đang chạy quyền Admin thì cửa sổ thường không gửi phím vào được. EasyKey nhắc một lần cho mỗi ứng dụng: bật **Chạy với quyền Admin**. Tuỳ chọn này tắt mặc định. EasyKey không còn dùng tác vụ Task Scheduler: tác vụ `EasyKey` mà bản cũ tạo sẽ bị xoá - Windows chỉ cho tiến trình nâng quyền xoá tác vụ đó, nên việc xoá hoàn tất ở lần chạy nâng quyền đầu tiên, chậm nhất là lần đăng nhập kế tiếp. Khi bật **Chạy với quyền Admin**, EasyKey khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh chữ ký của chính nó, nên Windows hỏi UAC mỗi phiên.

**Cảnh báo khi bộ gõ khác đang chạy** bật mặc định (Nâng cao › Hệ thống). EasyKey nhìn thấy UniKey, EVKey, OpenKey, GoTiengViet, Vietkey, và bàn phím tiếng Việt của Windows. Hai bộ gõ cùng lúc dễ bỏ dấu hai lần, ví dụ "vieejt". Tắt bộ gõ kia là đủ, không cần gỡ.

## Giao diện

Màn hình chính có chế độ gõ (**Tiếng Việt**, **Anh-Việt**, **Tiếng Anh**), hàng **Phím chuyển** và hàng **Kiểu gõ**. Phần còn lại nằm sau **Nâng cao**. Các nhóm: **Gõ**, **Giao diện**, **Bảng mã**, **Chính tả**, **Gõ nhanh và gõ tắt**, **Ứng dụng**, **Hệ thống**.

**Ngôn ngữ giao diện** mặc định là **Tự động** (theo Windows). Hai lựa chọn còn lại là **Tiếng Việt** và **English**. Trên giao diện tiếng Anh, mục đầu hiện **Auto**.

**Chế độ màu** mặc định là **Tự động** (theo Windows). Hai mục kia là **Sáng** và **Tối**. **Màu nhấn** mặc định cũng là **Tự động**, lấy màu của Windows. Có bảy màu đặt sẵn (Chàm, Oải hương, Ngọc, Chanh, San hô, Hồng, Mocha) và **Tuỳ chỉnh**.

**Kiểu giao diện** (Nâng cao › **Giao diện**) có hai lựa chọn: **Solid** là mặc định, cửa sổ dùng nền Mica và thẻ đặc như trước; **Glass** dùng nền Acrylic làm mờ hình nền phía sau, thẻ và nút trong suốt một phần, có viền sáng và ánh sáng nhẹ ở góc trên, biểu tượng khay cũng thành khối kính mờ. Glass áp dụng cho Cài đặt, Giới thiệu, hộp thông báo, **Chuyển mã**, **Bảng gõ tắt** và bảng báo khi chuyển chế độ. Glass cần Windows 11 22H2 trở lên và bật hiệu ứng trong suốt của Windows; trên Windows 10, khi tắt hiệu ứng trong suốt hoặc dùng chủ đề Tương phản cao, cửa sổ vẫn hiện như Solid. Hình chụp trong tài liệu này dùng Glass.


**Hiện thông báo khi chuyển Việt/Anh** bật mặc định. Popup không hiện khi Windows báo đang có game, video hoặc trình chiếu chiếm màn hình. **Kêu bíp khi chuyển Việt/Anh** tắt mặc định.

Biểu tượng khay: chữ **V** trên khối đặc là tiếng Việt, chữ **V** trên khối rỗng chỉ có viền màu nhấn là Anh-Việt, chữ **E** trên khối xám là tiếng Anh. Có bản mới thì thêm mũi tên xanh lá. Chấm đỏ trên biểu tượng nghĩa là nhật ký phím đang ghi (xem [Gõ ra chữ sai](#gõ-ra-chữ-sai)); chấm đỏ hiện thay cho mũi tên khi cả hai cùng có. Rê chuột lên biểu tượng sẽ thấy dòng như "EasyKey: đang gõ tiếng Việt", và khi đang ghi nhật ký thì thêm "đang ghi nhật ký phím".

## Cập nhật

**Tự kiểm tra bản mới** bật mặc định (Nâng cao › Hệ thống). EasyKey kiểm tra lúc mở và mỗi 6 giờ. Nó đọc `version.json` đính kèm bản phát hành mới nhất trên GitHub trước, không được thì đọc trên GitLab. Có bản mới thì biểu tượng khay có mũi tên xanh, và dòng **Kiểm tra cập nhật…** đổi thành **Cập nhật lên** kèm số phiên bản. Cửa sổ Cài đặt hiện **↑ Cập nhật lên** cùng số đó. Chưa bấm thì chưa có gì được cài.

Khi bạn đồng ý, hộp thoại hỏi **Cập nhật** hoặc **Để sau**. EasyKey tải `EasyKey-Legacy.exe` và `EasyKey-Legacy.exe.sha256` từ trang phát hành đã trả lời lần kiểm tra, đối chiếu SHA-256, kiểm tra chữ ký, rồi tự khởi động lại. File trên máy bạn giữ tên đang có. Riêng file tên `EasyKey.exe` của bản cũ được đổi thành `EasyKey Legacy.exe`. Trang phát hành vẫn có `EasyKey.exe`, giống hệt `EasyKey-Legacy.exe`, để các bản từ 1.6.6 trở về trước tự cập nhật được. Mục chạy cùng Windows và lối tắt trên màn hình nền tự đổi theo. Nếu bạn đã ghim EasyKey vào thanh tác vụ mà biểu tượng đó không mở được nữa, hãy ghim lại. Máy có nhiều tài khoản Windows dùng chung một file thì mỗi tài khoản khác cần mở `EasyKey Legacy.exe` một lần để nó chạy cùng Windows trở lại. File không khớp mã kiểm tra, hoặc chữ ký hay dấu thời gian không đúng, thì không được cài.

Muốn kiểm tra ngay: menu khay › **Kiểm tra cập nhật…**. Đang là bản mới nhất thì báo **EasyKey Legacy đã là bản mới nhất**. Không kiểm tra được thì báo **Chưa kiểm tra được bản mới**.

## Mẹo nhanh

| Muốn làm gì | Cách làm |
|---|---|
| Đổi Tiếng Việt → Anh-Việt → Tiếng Anh | **Alt + Z**, hoặc bấm một lần vào biểu tượng khay |
| Mở Cài đặt | Bấm đúp vào biểu tượng khay, hoặc menu › **Cài đặt…** |
| Lấy lại phím khi bị bỏ dấu nhầm | **Esc** ngay sau từ đó |
| Đổi kiểu gõ hoặc bảng mã | Menu khay › **Kiểu gõ** hoặc **Bảng mã** |
| Bật chế độ game | Menu khay › **Chế độ game** |
| Đổi phím chuyển | Cài đặt › **Phím chuyển** › **Đổi** |
| Thêm gõ tắt | Menu khay › **Bảng gõ tắt…** |
| Tắt tự chạy cùng Windows | Nâng cao › Hệ thống › **Chạy cùng Windows** |

## Câu hỏi thường gặp

**Cần Windows nào?**
Windows 11, 64-bit. Đây là bản được hỗ trợ chính thức và nên dùng.

Windows 10 64-bit (bản 22H2) vẫn chạy được EasyKey nhưng không được hỗ trợ chính thức, vì Microsoft đã ngừng hỗ trợ Windows 10. Việc gõ chữ như nhau; khác ở chỗ cửa sổ không có nền Mica và không bo góc như trên Windows 11.

**Có cần gỡ UniKey hay EVKey không?**
Không. Tắt chúng khi dùng EasyKey. Xem mục cảnh báo ở trên.

**EasyKey có gửi phím tôi gõ đi đâu không?**
Không. Phím được xử lý trên máy bạn. EasyKey không ghi phím, trừ khi bạn tự bật nhật ký ở mục [Gõ ra chữ sai](#gõ-ra-chữ-sai). Kết nối EasyKey tự mở là để đọc `version.json` và, khi bạn đồng ý cập nhật, để tải bản mới. Xem [chính sách quyền riêng tư](PRIVACY.md).

**EasyKey khác OpenKey thế nào?**
Phần engine gõ kế thừa OpenKey. Giao diện, chế độ Anh-Việt, chế độ game và trình cập nhật là của EasyKey.

**Vì sao có cả GitHub và GitLab?**
Mỗi bản phát hành được đăng ở cả hai nơi, cùng các file đã ký. Kiểm tra bản mới thử GitHub trước, rồi GitLab. Mã nguồn: [GitHub](https://github.com/iamcino/EasyKey-Legacy) và [GitLab](https://gitlab.com/cino-group/easykey-legacy).

**Có bản cho macOS, Linux, x86 hay ARM không?**
Không. Chỉ có bản Windows x64.

**Đưa cài đặt về mặc định thế nào?**
Nâng cao › Hệ thống › **Đưa mọi cài đặt về mặc định**. Hộp thoại ghi **Bảng gõ tắt vẫn được giữ nguyên.**

**Gỡ EasyKey thế nào?**
Nâng cao › Hệ thống › **Gỡ EasyKey Legacy khỏi Windows**, rồi xác nhận **Gỡ EasyKey Legacy**. EasyKey thoát, xoá mục chạy cùng Windows, lối tắt trên màn hình nền, khoá `HKCU\Software\EasyKey Legacy` và bảng gõ tắt, rồi mở thư mục chứa file chương trình để bạn xoá nếu muốn.

**Cài EasyKey mới rồi thì EasyKey Legacy ra sao?**
EasyKey Legacy hỏi bạn muốn gõ bằng bộ gõ nào. **Dùng EasyKey mới** thì Legacy tắt và không chạy cùng Windows nữa, cài đặt vẫn được giữ. **Ở lại EasyKey Legacy** thì Legacy chạy tiếp và không hỏi lại. Đóng hộp mà chưa chọn thì lần mở sau hỏi lại.

## Xử lý sự cố

### Cảnh báo của Windows

Bản phát hành được ký số bằng chứng chỉ của dự án, chưa phải chứng chỉ thương mại. Lần đầu mở, Windows có thể hiện "Windows protected your PC" hoặc "Unknown publisher". Bấm **More info** rồi **Run anyway**.

Phần mềm diệt virus đôi khi báo nhầm, vì bộ gõ phải đọc phím để bỏ dấu. Muốn chắc file là bản phát hành:

- Chỉ tải từ trang phát hành trên [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) hoặc [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases).
- Trong PowerShell, đứng ở thư mục chứa file, chạy `(Get-AuthenticodeSignature ".\EasyKey Legacy.exe").SignerCertificate.Thumbprint` (file vừa tải, chưa chuyển vào thư mục cố định thì tên là `EasyKey-Legacy.exe`). Kết quả phải là `073FF7FEF09B3E51C8863CA5B2168A79D396976A`.
- Mỗi bản phát hành kèm `virustotal-<phiên bản>.json`, trong đó có đường dẫn tới kết quả quét trên VirusTotal.

SHA-256 và cách đối chiếu chữ ký nằm ở [SECURITY.md](SECURITY.md#kiểm-tra-bản-tải-về). File bạn tự build không có chữ ký này.

### Kiểm tra chính tả tiếng Việt

Gạch đỏ dưới chữ tiếng Việt là do ứng dụng đang soát chính tả tiếng Anh, không phải do EasyKey. Nút **Windows gạch đỏ chữ Việt?** trong Nâng cao › Chính tả mở đúng mục này.

- **Chrome, Edge, Cốc Cốc:** Cài đặt › Ngôn ngữ, thêm Tiếng Việt và bật kiểm tra chính tả cho Tiếng Việt, hoặc tắt kiểm tra chính tả tiếng Anh.
- **Word, Outlook, PowerPoint:** chọn đoạn văn, Review › Language › Set Proofing Language › Vietnamese, hoặc chọn "Do not check spelling or grammar".
- **Notepad:** Cài đặt (bánh răng) › tắt Spell check.

Thêm tiếng Việt trong Cài đặt Windows › Ngôn ngữ cũng hết gạch đỏ, nhưng ô ENG/VIE của Windows hiện lại trên thanh tác vụ.

### Không gõ được tiếng Việt trong một ứng dụng

- Ứng dụng chạy quyền Admin: bật Nâng cao › Hệ thống › **Chạy với quyền Admin**.
- Mất chữ hoặc thừa chữ khi bỏ dấu: thử Nâng cao › Gõ › **Gửi chữ qua Clipboard**.
- Notepad của Windows 11 mất chữ hoặc ra toàn dấu cách khi hết từ ("tôi test" thành "tôi"): trong Notepad, Cài đặt (bánh răng) › tắt **Spell check**.
- Trong game: bật [chế độ game](#chế-độ-game).
- Anh-Việt đoán sai một từ: bấm **Esc** ngay sau từ đó. Muốn EasyKey đoán đúng hơn thì [báo câu bạn đã gõ](https://github.com/iamcino/EasyKey-Legacy/issues).

### Gõ ra chữ sai

Nếu chữ sai lặp lại, ví dụ ra phím thô như "chaats" hoặc chữ hoa lẫn lộn, hãy bật nhật ký rồi gửi kèm báo lỗi.

1. Mở PowerShell và chạy `reg add "HKCU\Software\EasyKey Legacy" /v vDebugKeyLog /t REG_DWORD /d 1 /f`.
2. Menu khay › **Thoát EasyKey Legacy**, rồi mở lại.
3. Gõ cho tới khi lỗi xảy ra. Nhật ký nằm ở `%TEMP%\EasyKeyKeyLog.txt`. Đủ 2000 dòng thì file cũ được chuyển thành `EasyKeyKeyLog.old.txt`.
4. Tắt bằng `reg delete "HKCU\Software\EasyKey Legacy" /v vDebugKeyLog /f`, rồi mở lại EasyKey.

Nhật ký ghi phím bạn bấm. Đừng gõ mật khẩu khi đang bật, và đọc lại file trước khi gửi. Nhật ký tự tắt sau 30 phút: EasyKey ghi `vDebugKeyLog` về 0, nên mở lại EasyKey không ghi tiếp. Muốn ghi tiếp thì đặt lại `vDebugKeyLog` thành 1 như bước 1 rồi mở lại EasyKey. Khi đang ghi, biểu tượng khay có chấm đỏ và chú thích của biểu tượng ghi rõ đang ghi nhật ký phím.

"chaats" thường là do Windows gỡ hook bàn phím khi hook trả lời chậm. EasyKey gắn lại hook khi thấy phím từ bàn phím thật không đi qua hook, và còn kiểm tra bằng hẹn giờ 2 giây. Cửa sổ quyền Admin thì hook không thấy phím. Đó là giới hạn của Windows, không phải hook bị rơi.

## Dành cho lập trình viên

EasyKey viết bằng C++ và Win32. Nó không đăng ký bàn phím với Windows. Nó dùng hook bàn phím cấp thấp. Khi cần thêm dấu, nó xoá chữ vừa gõ và gửi lại chữ có dấu. Vì vậy không có ô ENG/VIE trên thanh tác vụ.

- [Tài liệu thiết kế](docs/DESIGN.md)
- [Tự build](docs/BUILD.md)
- [Đóng góp](CONTRIBUTING.md)

## Giấy phép và ghi công

Copyright (C) 2026 Cino · duongtheson@proton.me

EasyKey là phần mềm tự do theo [GNU GPL phiên bản 3](LICENSE), phát triển từ [OpenKey](https://github.com/tuyenvm/OpenKey) của Mai Vũ Tuyên (Copyright (C) 2019, GPLv3). Một số file viết mới còn được cấp [MIT](LICENSES/MIT.txt), ghi ở dòng SPDX đầu file.

- Font giao diện **Be Vietnam Pro**: [SIL OFL 1.1](LICENSES/OFL-1.1.txt).
- Danh sách từ của chế độ Anh-Việt dựa trên dữ liệu [wordfreq](https://github.com/rspeer/wordfreq), giấy phép CC BY-SA 4.0.

EasyKey được cung cấp nguyên trạng, không kèm bảo đảm, và không liên kết với Microsoft hay tác giả OpenKey. Xem [miễn trừ trách nhiệm](DISCLAIMER.md), [NOTICE](NOTICE) và [chính sách bảo mật](SECURITY.md).
