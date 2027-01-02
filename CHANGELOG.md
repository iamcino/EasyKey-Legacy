# Nhật ký thay đổi

**Tiếng Việt** · [English](CHANGELOG.en.md)

## 1.6.11 - 2027-01-02

### Sửa lỗi

- Từ dài hơn 32 phím không còn làm ứng dụng có thể bị treo; từ như vậy giữ nguyên như đã gõ.
- Tên gõ tắt có dấu vẫn dùng được sau khi đổi bảng mã, và hai tên mà một bảng mã không phân biệt được không còn nhập làm một.
- Câu trả lời muộn về một ô mật khẩu không còn bị áp cho ô tiếp theo.
- Clipboard luôn được đóng sau khi dùng, giữ nguyên hình và file, và chỉ bị xoá khi nội dung mới đã sẵn sàng.
- Gỡ cài đặt đóng các cửa sổ và ngừng ghi cài đặt trước; một bản cập nhật xong đúng lúc đó không khởi động lại ứng dụng.
- Icon ở khay hệ thống được thử lại theo hẹn giờ, kể cả sau khi Explorer khởi động lại, và theo thay đổi giao diện sáng/tối.
- File mới không kiểm chứng được sau khi đặt vào chỗ thì bản cũ được trả lại; đóng ứng dụng chờ lúc file đang được thay để file chương trình không bị mất.
- Bật chế độ quản trị viên, hoặc quay lại Legacy từ thông báo của EasyKey mới, không còn làm mất mục khởi động cùng Windows.
- Trong chế độ Anh-Việt, "days", "deer", "lets", "rows" và "seen" giữ nguyên sau từ tiếng Việt.

## 1.6.10 - 2026-12-27

### Sửa lỗi

- Từ tiếng Anh như "surprise", "corporate", "disaster" không còn bị mất một chữ. Lỗi này có từ bản 1.6.9.
- Từ tiếng Anh có dấu nháy giữ nguyên, ví dụ "won't", "didn't", "there's". Trước đây ra "ươn't", "đin't", và "thể's" khi đứng sau từ tiếng Việt.
- Lệnh sau dấu / trong ứng dụng chat như "/theme", "/gif" giữ nguyên khi từ kết thúc, không còn thành "/thêm", "/gì". "và/hoặc" vẫn gõ như cũ.
- Trong chế độ tiếng Việt, "USA" viết hoa và "asap" giữ nguyên cả khi đứng sau từ tiếng Việt.

## 1.6.9 - 2026-12-26

### Cải tiến

- Cập nhật không thành công thì EasyKey Legacy nói rõ lý do và có nút **Thử lại**. Lý do cũng được ghi vào `update.log` trong `%LOCALAPPDATA%\EasyKey Legacy`, chỉ nằm trên máy bạn.

### Sửa lỗi

- Cập nhật không còn dừng khi file của bản cũ còn bị khoá, hoặc khi bản cũ không chịu thoát.
- File tải về bị hỏng thì EasyKey Legacy tự tải lại, kể cả từ máy chủ còn lại, thay vì báo lỗi ngay.
- Phần mềm diệt virus xoá mất file mới giữa lúc cập nhật thì bản đang dùng được trả lại chỗ cũ.
- Lần kiểm tra bản mới không thành công được thử lại sau 1, 5 và 30 phút, không phải đợi 6 giờ.
- Gõ lại đúng dấu đã có khi còn chữ ở giữa không còn trả từ về phím gõ. Ví dụ "tieesngs" nay ra "tiếng", "vieejtj" ra "việt"; trước đây ra "tieesng" và "vieejt". Từ tiếng Anh như "tests" vẫn giữ nguyên.
- Quay lại từ vừa gõ xong rồi gõ lại chính dấu của nó thì từ chỉ mất dấu, ví dụ "tiếng" thành "tiêngs", không còn thành "tieengs".
- Gõ tắt bung được khi đứng giữa ngoặc nhọn và ngoặc vuông trong kiểu Telex, ví dụ "{ko}" ra "{không}". Trong chế độ Anh-Việt, "_ko_" nay ra "_không_".
- Từ gõ tắt có dấu ở giữa như "k/c" bung được cả khi đứng sau dấu mở ngoặc.

## 1.6.8 - 2026-12-25

### Cải tiến

- Biểu tượng khay của chế độ Anh-Việt nay là chữ EV trên nền màu, thay cho chữ V trên khối rỗng dễ nhầm với tiếng Việt.
- Trong Cài đặt, chế độ đang dùng nổi rõ hơn: ô được chọn có khối, và chỉ tên chế độ đó in đậm. Chữ EV trong ô chế độ và trong thông báo chuyển chế độ nay nằm đúng giữa.
- EasyKey Legacy lưu thêm một bản sao cài đặt và bảng gõ tắt trên máy bạn, để bản EasyKey mới sắp tới có thể mang sang. File này không được gửi đi đâu.
- Gõ d ở cuối từ nay ra đ cho cả "đìu", "đoái", "điếng" và "đuềnh".

### Sửa lỗi

- Năm từ gõ tắt có sẵn trên máy mới cài (ko, dc, vs, mn, ntn) không còn ra chữ hỏng. Máy đang có năm từ bị hỏng thì được sửa lại khi mở bản này; từ bạn đã tự sửa thì giữ nguyên.
- Từ gõ ngay sau một phím F không còn mất dấu. Ví dụ bấm F2 để đổi tên file hoặc sửa ô trong Excel rồi gõ "vieetj" nay ra "việt"; trước đây từ đầu tiên giữ nguyên như lúc gõ phím.
- Phím chỉnh âm lượng và phím phát nhạc không còn làm hỏng từ đang gõ. Từ gõ liền sau phím ở bàn phím số cũng lên dấu bình thường.
- Xoá bớt chữ rồi gõ tiếp không còn làm chữ đã xoá hiện lại. Ví dụ gõ "row", xoá một chữ rồi gõ "order", trước đây ra "roorder". Xoá phần cuối của "toàn" rồi gõ lại "anf" nay vẫn ra "toàn".
- Chế độ Anh-Việt giữ đủ chữ của "loss", "less" và "mass" khi gõ sau tiếng Việt, không còn thành "los", "les", "mas".

## 1.6.7 - 2026-12-24

### Cải tiến

- File tải về nay tên là `EasyKey-Legacy.exe`, và tính năng cập nhật trong EasyKey Legacy cũng tải file này. Bản cũ vẫn cập nhật được như trước; file đang dùng trên máy bạn giữ nguyên tên và cài đặt.

## 1.6.6 - 2026-12-24

### Tính năng mới

- Khi bạn đã cài EasyKey mới, EasyKey Legacy hỏi bạn muốn gõ bằng bộ gõ nào. Chọn EasyKey mới thì Legacy tắt và không chạy cùng Windows nữa, cài đặt vẫn được giữ; chọn ở lại thì Legacy chạy tiếp và không hỏi lại.

### Cải tiến

- File chương trình nay tên là `EasyKey Legacy.exe`, nhường tên EasyKey cho bộ gõ mới. Sau khi cập nhật, EasyKey Legacy tự đổi tên file trong thư mục đang dùng; mục chạy cùng Windows và lối tắt trên màn hình nền tự đổi theo, cài đặt giữ nguyên. File trên trang tải về vẫn là `EasyKey.exe`.
- Menu khay, hộp thoại và thông báo nay ghi "EasyKey Legacy" thay cho "EasyKey", để không nhầm với bộ gõ mới.
- Chuyển vào thư mục cố định ở lần chạy đầu nay dùng `%LOCALAPPDATA%\Programs\EasyKey Legacy`. Bản đã nằm ở thư mục cũ thì ở nguyên đó.

## 1.6.5 - 2026-12-23

### Sửa lỗi

- Nạp bảng gõ tắt từ bộ gõ khác không còn ra chữ hỏng khi nạp từ "ko": EasyKey nhận ra file bị lưu sai bảng mã và đọc lại đúng "không". Đã nạp phải chữ hỏng thì chỉ cần nạp lại file đó, chọn Giữ và thêm vào: từ bị hỏng được sửa, các từ khác giữ nguyên.
- Nạp file gõ tắt không có dòng đầu của UniKey không còn mất từ đầu tiên, và đọc được file lưu dạng Unicode (UTF-16) của Notepad.

## 1.6.4 - 2026-12-23

### Tính năng mới

- Thêm công tắc **Sửa lại từ trước theo từ sau** trong Cài đặt › Nâng cao › Gõ, dùng cho chế độ Anh-Việt, tắt mặc định. Khi bật, gõ tiếp một từ tiếng Anh thì từ ngay trước được đọc lại cùng nó: "this the", "its the" không còn thành "thí the", "ít the". Từ tiếng Việt như "sẽ" trong "tôi sẽ check" vẫn giữ nguyên. Không dùng với bảng mã VNI Windows và Unicode tổ hợp.

### Cải tiến

- Cài đặt › Nâng cao › Giao diện: lựa chọn theo Windows cho ngôn ngữ, chế độ màu và màu nhấn nay ghi là **Tự động**. Cách hoạt động không đổi.
- Biểu tượng khay chữ E nay cùng kiểu với chữ V: chữ trắng nét tròn, cao bằng nhau, trên khối xám thay cho khối trắng hoặc đen.

### Sửa lỗi

- Bấm Esc sau khi đã gõ dấu cách nay trả lại đúng phím vừa gõ ("việt " ra "vieejt "), không còn thừa một chữ ("vvieejt"). Ở chế độ Anh-Việt, gõ Enter hoặc dấu câu ngay sau dấu cách cũng không còn làm thừa chữ ("this " rồi Enter ra "tthis").
- Gõ tắt không còn mất chữ trong Notepad của Windows 11. Trong Notepad, EasyKey dán cả cụm một lần rồi trả lại nội dung Clipboard của bạn sau khoảng một giây. Nếu Notepad vẫn làm mất chữ ở chế độ Anh-Việt, hãy tắt Spell check trong cài đặt của Notepad.
- Bật gõ nhanh phụ âm đầu ("f → ph") hoặc phụ âm cuối không còn làm EasyKey bỏ qua từ đứng ngay trước dấu câu: ở chế độ Anh-Việt, "this is." nay ra "this is." như khi gõ dấu cách, thay vì "thí í.".
- Chế độ Việt trả lại từ tiếng Anh khi phím dấu biến nó thành chữ không có trong tiếng Việt: `keep`, `looks`, `miss` ra "keep", "looks", "miss" thay vì "kêp", "lốk", "mis".
- Chế độ Anh-Việt gõ được "móm" và các từ tiếng Việt ít gặp trùng với từ tiếng Anh (`moms`, `lips`, `cops` ra `móm`, `líp`, `cóp`) khi đứng một mình hoặc sau từ tiếng Việt; sau từ tiếng Anh vẫn giữ tiếng Anh ("the moms are here"). Phím dấu gõ giữa từ không trùng từ tiếng Anh nào cũng ra tiếng Việt như ở chế độ Việt (`mosm`, `casch`, `thijt` ra `móm`, `cách`, `thịt`).

## 1.6.3 - 2026-12-22

### Sửa lỗi

- Tắt Đặt dấu tự do (mặc định), gõ phím dấu trước phụ âm cuối hay trước nguyên âm cuối như `casch`, `sasnh`, `nafy`, `casi` nay ra `cách`, `sánh`, `này`, `cái` thay vì bị trả về phím thô. Từ trùng với từ tiếng Anh thì theo từ đứng trước: sau từ tiếng Việt ra tiếng Việt (`bánh test` thành `bánh tét`, `có there` thành `có thể`), sau từ tiếng Anh giữ tiếng Anh (`the cast`); đứng đầu thì ưu tiên tiếng Việt (`cast` ra `cát`) trừ từ tiếng Anh phổ biến hơn hoặc rất phổ biến (`test`, `best`, `there`). Phím gõ không phải cách gõ từ tiếng Việt (`cars`, `defend`) hoặc không thành được từ tiếng Việt nào (`basic`) thì giữ nguyên.

## 1.6.2 - 2026-12-21

### Cải tiến

- Chế độ Anh-Việt ưu tiên tiếng Việt: từ gõ riêng hoặc ở đầu mà cũng là từ tiếng Việt thì ra tiếng Việt, ví dụ "as" ra "á" thay vì "as", trừ khi từ tiếng Anh phổ biến hơn hẳn ("is" vẫn là "is"). Gõ tiếp một từ tiếng Anh rõ ràng thì từ đầu tự đổi lại, nên "this is a test" vẫn ra đúng.

## 1.6.1 - 2026-12-21

### Tính năng mới

- Tắt bộ gõ trong từng ứng dụng: menu khay › **Tắt bộ gõ trong (tên ứng dụng)**. Trong ứng dụng đó phím đi thẳng vào như trong ô mật khẩu. KeePass, KeePassXC, Bitwarden và 1Password được tắt sẵn, nên mật khẩu chính gõ trong chúng không còn bị bỏ dấu.

### Sửa lỗi

- Các từ "đất", "dật" và "phốt" không còn bị trả về phím thô khi gõ xong (ra "ddaats" thay vì "đất") lúc tắt Đặt dấu tự do. Bộ lọc âm tiết lạ (giữ "data", "photo" ở dạng gõ) nhận nhầm chữ đ là chữ d, và chặn cả các từ có dấu thanh.
- Biểu tượng khay kiểu Glass không còn đốm sáng ở bốn góc bên trong viền: viền sáng nay chỉ là một đường điểm ảnh ngoài cùng, mờ dần theo góc bo, thay vì sáng cả lớp điểm ảnh thứ hai ở mỗi góc.
- Chữ E trên biểu tượng khay (chế độ tiếng Anh) nét dày hơn, ngang với chữ V, ở cỡ 24 px trở lên (màn hình 150% trở lên); ở 16 và 20 px giữ nguyên vì không còn chỗ cho nét dày hơn mà vẫn hở giữa các gạch.

## 1.6.0 - 2026-12-20

### Tính năng mới

- Từ bản này EasyKey mang tên **EasyKey Legacy**. Bản EasyKey mới đang được phát triển riêng; Legacy vẫn được sửa lỗi. Khi bản mới sẵn sàng, EasyKey Legacy sẽ hỏi bạn chuyển sang EasyKey mới hay ở lại, mỗi lần chạy hỏi nhiều nhất một lần. Không có lựa chọn nào được chọn sẵn, đóng hộp hỏi thì lần sau hỏi lại, đã chọn thì không hỏi nữa. Chọn chuyển thì trang tải bản mới mở ra; khi bản mới đã cài xong, Legacy tự tắt và không chạy cùng Windows nữa để hai bộ gõ không gõ chồng lên nhau, cài đặt của Legacy giữ nguyên. Lời hỏi đang tắt, chỉ bật khi bản mới ra, và không tạo thêm kết nối nào: nó nằm trong cùng file kiểm tra cập nhật như trước.

### Sửa lỗi

- Khi EasyKey không xác định được ô đang gõ có phải ô mật khẩu hay không (cây trợ năng chưa sẵn sàng hoặc cả hai truy vấn đều lỗi), nay nó giữ nguyên phím thô cho tới khi chuyển ô khác, thay vì tự coi là không phải mật khẩu và gõ tiếng Việt vào đó.
- Việc đọc vị trí tiêu điểm trong Chromium nay có giới hạn thời gian nhỏ: lần đầu chạm vào trình duyệt lạnh không còn làm chậm các lần kiểm tra sau, và khi quá hạn EasyKey xóa lùi bình thường thay vì chọn ký tự vào trang web.


### Cải tiến

- Tên hiển thị đổi thành EasyKey Legacy: cửa sổ Cài đặt, Giới thiệu, biểu tượng khay, thông báo cập nhật và thông tin của file. File vẫn là `EasyKey.exe`.
- Repo chuyển sang [GitHub iamcino/EasyKey-Legacy](https://github.com/iamcino/EasyKey-Legacy) và [GitLab cino-group/easykey-legacy](https://gitlab.com/cino-group/easykey-legacy). Kiểm tra cập nhật, các liên kết trong Giới thiệu và tài liệu trỏ thẳng tới đó; địa chỉ cũ sẽ thuộc về bản EasyKey mới.
- Cài đặt, mục chạy cùng Windows và lối tắt trên màn hình nền chuyển sang tên EasyKey Legacy, để không đụng với bản EasyKey mới. Lần chạy đầu của bản này tự chép cài đặt và bảng gõ tắt sang chỗ mới; không cần làm gì.
- Giao diện gần phong cách nhà hơn: lề 16, chữ thân 14, thẻ bo 12, nút và ô nhập bo 8, thanh chọn bo 10 cao 32, công tắc 44x26 có viền khi tắt; Glass tối dùng thẻ #121722 và đường kẻ rõ hơn. Không đổi bộ gõ hay thêm cài đặt.
- Tài liệu và hình chụp được cập nhật theo bản 1.5.1 kiểu Glass: Cài đặt sáng và tối, nhóm **Giao diện** với lựa chọn **Solid** và **Glass**, Giới thiệu, Chuyển mã, Bảng gõ tắt, bảng báo chuyển chế độ và biểu tượng khay (Anh-Việt là chữ V trên khối rỗng) ở cả tiếng Việt và tiếng Anh, cùng trang web giới thiệu.

## 1.5.1 - 2026-12-18

### Sửa lỗi

- Nút cập nhật ở cửa sổ **Giới thiệu** nay cài đúng bản nó vừa tìm thấy; dòng kết quả kiểm tra cập nhật được giữ chỗ sẵn nên dòng bản quyền không còn bị cắt.

### Cải tiến

- Glass dễ đọc hơn: thanh chọn **Kiểu gõ** và dòng cuối cửa sổ Cài đặt (**Giới thiệu**, **Chuyển mã**, số phiên bản) nay nằm trên thẻ như các phần khác, không còn nằm thẳng trên hình nền. Chữ phụ và tên các kiểu gõ chưa chọn đậm hơn để đạt độ tương phản 4,5:1 trên mọi hình nền, ở cả chế độ sáng và tối. Màu nhấn không còn trong suốt, nên ô đang chọn (như **Anh-Việt** ở chế độ tối) không bị nhạt theo hình nền. Solid và Tương phản cao giữ nguyên.
- Khi dùng Glass, biểu tượng khay cũng theo phong cách Glass: khối vuông như kính mờ, có viền sáng ở góc trên bên trái và ánh sáng nhẹ ở đỉnh; chữ V và E giữ nguyên hình và màu. Với Solid hoặc Tương phản cao, biểu tượng khay như trước.
- Biểu tượng khay ở chế độ Anh-Việt nay là chữ V trên khối vuông rỗng: chỉ viền khối mang màu nhấn, lòng khối trắng (thanh tác vụ sáng) hoặc gần đen (thanh tác vụ tối), chữ V cùng màu với viền. Biểu tượng chia chéo có chữ E và V được thay hẳn, ở cả Solid lẫn Glass. Viền dày 2 điểm ảnh ở cỡ 16 và 20 nên vẫn phân biệt rõ với biểu tượng Tiếng Việt (khối đặc).



## 1.5.0 - 2026-12-18

### Tính năng mới

- Kiểu giao diện **Glass**, theo phong cách Liquid Glass của Cino-UI: Cài đặt › Nâng cao › **Giao diện** › **Kiểu giao diện** có hai lựa chọn **Solid** (như trước, là mặc định) và **Glass**. Với Glass, cửa sổ dùng nền Acrylic làm mờ hình nền phía sau, thẻ và nút trong suốt một phần, có viền sáng chéo và ánh sáng nhẹ ở góc trên; chữ phụ đậm hơn một chút để vẫn dễ đọc. Áp dụng cho Cài đặt, Giới thiệu, hộp thông báo, **Chuyển mã**, **Bảng gõ tắt** và popup khi chuyển chế độ. Glass cần Windows 11 22H2 trở lên và bật hiệu ứng trong suốt; trên Windows 10, khi tắt hiệu ứng trong suốt hoặc dùng Tương phản cao, cửa sổ vẫn hiện như Solid.

### Sửa lỗi

- Gõ trong trang web trên các trình duyệt Chromium không còn mất chữ ở những ô như ô chat TikTok LIVE, lần này thật: bản sửa ở 1.4.0 kiểm tra lớp cửa sổ tiêu điểm, mà Chromium báo là cửa sổ cấp cao nhất cho cả trang lẫn thanh địa chỉ, nên bản sửa không bao giờ có tác dụng. Nay EasyKey đọc vị trí tiêu điểm từ cây trợ năng; trong trang web chỉ xóa lùi như bình thường, kể cả khi ô soạn nằm trong một thanh công cụ của trang, thanh địa chỉ vẫn chọn ký tự cuối trước khi xóa.

### Đổi mới

- Tài liệu nay ghi rõ EasyKey chạy được trên Windows 10 64-bit (bản 22H2) nhưng không được hỗ trợ chính thức; Windows 11 x64 vẫn là bản nên dùng. Trên Windows 10, cửa sổ không có nền Mica và không bo góc như trên Windows 11.

## 1.4.0 - 2026-12-16

### Cải tiến

- Sắp lại các nhóm trong Cài đặt › Nâng cao cho dễ tìm: **Gửi chữ qua Clipboard** chuyển sang nhóm **Gõ**; **Hiện thông báo khi chuyển Việt/Anh** và **Kêu bíp khi chuyển Việt/Anh** chuyển sang nhóm **Giao diện**. Trong nhóm **Gõ nhanh và gõ tắt**, công tắc **Gõ tắt** đứng trước hai công tắc phụ thuộc vào nó.
- Trong nhóm **Hệ thống**, hai nút **Đưa mọi cài đặt về mặc định** và **Gỡ EasyKey khỏi Windows** nằm riêng dưới dòng **Đặt lại và gỡ**; nút **Gỡ** có màu cảnh báo. Hộp hỏi khi gỡ được viết lại thành hai câu ngắn.
- Thanh chọn **Kiểu gõ** dùng cùng kiểu với các lựa chọn trong **Giao diện**: kiểu gõ đang dùng nổi lên thành một ô sáng, chữ không còn đổi độ đậm khi chọn.
- Ô chọn **Màu nhấn** nay hiện một màu, là màu đang dùng cho chế độ sáng hoặc tối hiện tại, thay vì nửa sáng nửa tối. **Tuỳ chỉnh** vẫn cho đặt riêng màu cho từng chế độ.
- Thanh tiêu đề của cửa sổ Cài đặt chỉ còn nút đóng, không còn nút phóng to bị mờ không bấm được.
- Cuối cửa sổ Cài đặt có thêm liên kết **Chuyển mã**, cạnh **Giới thiệu**, để mở công cụ chuyển mã mà không cần vào menu khay.
- Logo mới: chữ V trắng trên khối vuông bo tròn kiểu macOS, nền xanh chuyển sắc, có viền sáng và bóng nhẹ. Icon trên khay hệ thống cũng là khối vuông bo tròn cùng kiểu, nền theo màu nhấn của Windows.
- Biểu tượng khay ở chế độ gõ trộn Anh-Việt nay là khối vuông chia chéo làm hai nửa bằng nhau: nửa trên mang màu của chế độ Anh với chữ E màu nhấn, nửa dưới mang màu nhấn với chữ V trắng, thay cho hai chữ EV chen chúc. Mỗi cỡ khay được vẽ khớp điểm ảnh nên vẫn sắc nét ở 100% và 125%.
- Cài đặt và các cửa sổ khác của EasyKey có giao diện kiểu macOS ở cả chế độ sáng và tối: thẻ trắng trên nền xám nhạt (tối là thẻ xám than trên nền gần đen), đường kẻ mảnh giữa các dòng thụt vào ngang chữ, công tắc kiểu Mac có núm tròn trắng đổ bóng, ô lựa chọn đang chọn nổi lên, và viền khi dùng bàn phím theo màu nhấn.
- Dòng **Nâng cao** in đậm; mỗi nhóm bên dưới có biểu tượng nhỏ riêng để dễ phân biệt. Nhóm đang đóng hiện luôn giá trị của nó cạnh tên, ví dụ **Bật 3/5**, **Unicode** hay **Theo Windows, màu Chàm**, nên không cần mở ra mới biết.
- Trình đọc màn hình (Narrator, NVDA) đọc được cửa sổ Cài đặt: tên, vai trò (nút, công tắc, lựa chọn), trạng thái bật tắt hay đóng mở, giá trị và gợi ý của từng dòng, và có thể bấm dòng đó bằng lệnh của trình đọc.
- Khi bật chủ đề Tương phản cao của Windows, các cửa sổ EasyKey dùng đúng màu của chủ đề đó, kể cả công tắc và ô nhập mã màu.
- Cửa sổ Cài đặt theo **Cỡ chữ** trong Windows (Cài đặt › Trợ năng › Cỡ chữ): chữ và các dòng to lên theo, cửa sổ rộng ra nhưng không vượt quá màn hình.
- Bảng gõ tắt có thêm ô tìm kiếm: gõ chữ để lọc ngay các từ gõ tắt theo tên hoặc nội dung khớp, xóa chữ để xem lại toàn bộ danh sách.
- Các cửa sổ khác của EasyKey nay cùng kiểu với cửa sổ Cài đặt: cùng cỡ chữ, lề, thẻ bo góc, nút và đường kẻ thụt vào ngang chữ; thanh tiêu đề chỉ còn nút đóng. Ô nhập chữ có viền mảnh và quầng màu nhấn khi đang gõ, như trên Mac.
- **Giới thiệu** được sắp lại kiểu macOS: biểu tượng, tên và phiên bản nằm giữa, các liên kết trong một thẻ, nút **Kiểm tra cập nhật** bên dưới. Hộp thông báo và hộp hỏi có biểu tượng EasyKey ở trên, chữ canh giữa, các nút chia đều bề ngang.
- **Bảng gõ tắt**: ô tìm kiếm nằm riêng phía trên danh sách, số từ hiện dạng `3/12 từ` khi đang lọc, bấm Enter trong ô tìm để chọn kết quả đầu tiên. Dòng đang chọn tô kín màu nhấn.
- Bảng báo khi chuyển Việt/Anh nay là thẻ bo góc cùng màu với cửa sổ Cài đặt, ô chữ cái vuông bo góc như các nút chọn chế độ gõ.
- Các cửa sổ Gõ tắt, Chuyển mã, Giới thiệu, hộp thông báo và bảng báo chuyển Việt/Anh cũng theo **Cỡ chữ** của Windows; trình đọc màn hình đọc được tên, vai trò và trạng thái của các nút, công tắc, ô chọn và ô nhập trong các cửa sổ đó.

### Đổi mới

- Nhãn chế độ gõ hỗn hợp viết đúng chính tả **Anh-Việt** với dấu ở mọi nơi hiện chữ: trang chủ, tài liệu cho người đóng góp và tài liệu công cụ phát hành.

### Sửa lỗi

- Gõ trong trang web trên Chrome, Edge, Brave và các trình duyệt dựng trên Chromium (như Helium) không còn mất chữ ở những ô như ô chat TikTok LIVE (trước đây gõ `Tiếng Việt là` ra `iếngiệt à`): trong trang web, EasyKey chỉ xóa lùi như bình thường; thanh địa chỉ vẫn chọn ký tự cuối trước khi xóa như trước.
- Danh sách gõ tắt: bấm Enter để chốt chữ đang soạn của bộ gõ IME (tiếng Nhật, tiếng Trung, tiếng Hàn hoặc bàn phím tiếng Việt của Windows) chỉ chốt chữ, không còn thêm hay lưu gõ tắt; bấm Esc lúc đó chỉ hủy phần đang soạn, không đóng cửa sổ. Giữ phím Enter chỉ thêm hoặc lưu một lần.
- Ngay sau khi đăng nhập Windows, mở Codex (và các ứng dụng Electron hay Chromium nặng khác) không còn gõ ra chữ không dấu mà phím chuyển Việt/Anh cũng không ăn cho tới khi bấm vào biểu tượng khay. Nguyên nhân là phần dò ô mật khẩu bị kẹt ở trạng thái "đang chờ" khi ứng dụng còn đang khởi động, trong lúc đó EasyKey để mọi phím đi thẳng. Nay trạng thái chờ tự hết sau nửa giây. Khi bật nhật ký phím, nhật ký ghi thêm lúc phím bắt đầu và thôi đi thẳng vì ô mật khẩu (không ghi phím).

## 1.3.9 - 2026-12-15

### Sửa lỗi

- Viết hoa chữ đầu câu không còn tự bật lại sau khi phiên gõ được đặt lại giữa câu (ví dụ khi EasyKey kiểm tra ô mật khẩu hoặc lúc gõ nhanh): sau cú bấm chuột, từ tiếp theo vẫn viết thường, và chữ gõ trong lúc chờ kết quả kiểm tra ô mật khẩu không bị viết hoa.
- **Đặt dấu tự do** giờ cho cùng kết quả dù phím dấu gõ ở vị trí nào trong từ: bật công tắc, gõ `thuwowngf`, `thuwfowng` hay `thufwowng` đều ra `thường`, và các cụm nguyên âm như `ươ`, `uy`, `oa` hay `uơ` cũng nhận đúng dấu khi phím dấu đứng trước hay sau phụ âm cuối.
- VNI không còn mất dấu khi bấm lại cùng phím dấu sau khi đã gõ thêm chữ: gõ `tie61ng1` nay ra `tiếng`, `vie61t1` ra `việt` thay vì để lại số 1 ở cuối; bấm cùng phím dấu hai lần liền nhau vẫn bỏ dấu như trước.

## 1.3.8 - 2026-12-12

### Cải tiến

- Cài đặt có thêm công tắc **Đặt dấu tự do** (Nâng cao › Gõ, tắt mặc định): khi bật, phím dấu gõ ở bất kỳ vị trí nào trong từ cũng bỏ dấu như trước đây; khi tắt, từ tiếng Anh có phím dấu đứng giữa từ như `reset`, `test` được giữ nguyên.


## 1.3.7 - 2026-12-11

### Sửa lỗi

- Viết hoa chữ đầu câu không còn tự viết hoa khi bấm chuột vào giữa câu để chèn chữ: cú bấm chuột luôn tắt trạng thái viết hoa đầu câu vì vị trí con trỏ có thể nằm giữa từ. Viết hoa sau dấu chấm, chấm hỏi, chấm than và phím Enter giữ nguyên; chuyển cửa sổ bằng Alt-Tab vẫn viết hoa chữ đầu.


## 1.3.6 - 2026-12-10

### Sửa lỗi

- Gõ tắt nay hoạt động cạnh dấu ngoặc và dấu nháy: `(đúng ko)` thành `(đúng không)`, `ko'` thành `không'` (trước đây ra `không\`), tương tự với `[ ]`, `{ }`, `"`, `\`, `|` và các dấu câu khác; ký tự vừa gõ được giữ nguyên.
- Gõ tắt không còn tự mở rộng trong từ tiếng Anh có dấu nháy đơn ở giữa như `it's`, `don't`, `o'clock`: phần sau dấu nháy không còn bị coi là một từ gõ tắt riêng. Dấu nháy ở đầu hoặc cuối từ vẫn giữ nguyên hành vi cũ (`ko'` thành `không'`, `'ko'` thành `'không'`).
- Từ tiếng Anh không còn bị biến thành tiếng Việt khi phím dấu đứng giữa từ (tắt "Bỏ dấu tự do"): gõ `reset`, `test`, `message`, `office` giữ nguyên thay vì thành `rết`, `tét`, `mesage`, `ofice`. Gõ tiếng Việt đúng thứ tự dấu ở cuối từ (`tets` thành `tét`, `tieengs` thành `tiếng`) không đổi; bật "Bỏ dấu tự do" giữ nguyên hành vi cũ. Kết quả phím hình không phải âm tiết tiếng Việt thật (`law`, `wrong`, `data`, `photo`) cũng được trả lại nguyên văn.

## 1.3.5 - 2026-12-10

### Cải tiến

- Cài đặt khôi phục hàng "Nâng cao" nguyên bản như bản 1.2.7: một hàng riêng ngay dưới hàng Kiểu gõ với chevron bên phải, bấm để mở 7 nhóm cài đặt dạng accordion (mỗi lúc chỉ mở một nhóm), thu gọn thì mọi nhóm đều đóng lại, và cửa sổ luôn mở ở dạng thu gọn mỗi lần khởi chạy - không còn nút chữ "Nâng cao" trên hàng Kiểu gõ và không còn ghi nhớ trạng thái mở của các nhóm giữa các lần chạy.

## 1.3.4 - 2026-12-10

### Cải tiến

- Nút "Nâng cao" trong Cài đặt chuyển thành nút chữ ngay trên hàng Kiểu gõ, đối diện nhãn Kiểu gõ (đúng vị trí cặp liên kết Mở tất cả nhóm trước đây), cỡ chữ bằng nhãn và màu xanh như nút Đổi: cửa sổ gọn không thêm chiều cao, bấm để mở cả 7 nhóm, bấm lần nữa để thu gọn tất cả.

## 1.3.3 - 2026-12-09

### Cải tiến

- Cài đặt quay lại hàng "Nâng cao" gọn gàng như trước: khi đóng, cả 7 nhóm cài đặt ẩn đi và cửa sổ thu nhỏ; bấm vào hàng Nâng cao sẽ mở ra với cả 7 nhóm đều đang mở, bấm lần nữa sẽ thu gọn tất cả. Từng nhóm vẫn mở/đóng riêng được khi Nâng cao đang mở.
- Các công cụ kiểm tra bản dựng, ký mã và phát hành GitLab nay chạy bằng Python thay vì PowerShell, giữ nguyên cách kiểm tra chữ ký, timestamp và đóng gói.

## 1.3.2 - 2026-12-09

### Fixed

- Khôi phục khả năng mở/thu gọn toàn bộ nhóm cài đặt bằng cặp liên kết Mở tất cả nhóm / Thu gọn tất cả nhóm trên hàng Kiểu gõ.


## 1.3.1 - 2026-12-09

- Sửa lỗi bấm vào mép phải của tiêu đề nhóm trong Cài đặt (cạnh mũi tên thu gọn) không thu gọn hay mở nhóm được: vùng bấm của tiêu đề nhóm nay phủ hết chiều rộng cửa sổ.

## 1.3.0 - 2026-12-09

### Cải tiến

- Menu khay có thêm hàng Tiếng Anh: chọn thẳng chế độ gõ tiếng Anh, không còn phải bấm vào chế độ đang chọn để quay về tiếng Anh.
- Thông báo chuyển chế độ chỉ hiện 1,2 giây thay vì 4 giây. Kiểm tra bản mới từ menu khay hiện kết quả ngay trong cửa sổ Giới thiệu, và kết quả chuyển mã hiện ngay trong cửa sổ Chuyển mã, không qua thông báo nổi.
- Cài đặt bỏ lớp "Nâng cao": các nhóm cài đặt hiện thẳng dưới Kiểu gõ, mở được nhiều nhóm cùng lúc và trạng thái mở được nhớ cho lần mở sau.
- Hàng Gõ tắt và Bảng gõ tắt chuyển vào nhóm "Gõ nhanh và gõ tắt"; tên chế độ hỗn hợp thống nhất là "Anh-Việt"; các dòng chú thích trong Cài đặt ngắn gọn hơn và tự xuống dòng khi dài.

## 1.2.7 - 2026-12-07

### Sửa lỗi

- Nhãn chế độ gõ hỗn hợp nay viết "Anh-Việt" với dấu gạch ngang chuẩn ở khay hệ thống, cửa sổ chọn nhanh và Cài đặt, thay cho dấu gạch dài trước đây.
- Sửa một lỗi hiếm trong xử lý phụ âm nhanh có thể khiến bộ đệm vượt giới hạn; lỗi được tìm thấy bằng fuzzing và đã có kiểm tra hồi quy.
- Sửa lỗi chuyển trạng thái IME có thể không được nhận biết sau khi phát lại phím đang giữ, khiến trạng thái IME lưu đệm không được cập nhật.

### Cải tiến

- Bản dựng được tăng cường bảo mật với STL hardening và Control Flow Guard, giúp ứng dụng chống chịu tốt hơn trước các lỗi bộ nhớ.

## 1.2.6 - 2026-12-06

### Cải tiến

- Kiểm tra bản mới nay đọc `version.json` đính kèm chính bản phát hành, dự phòng bằng bản trên kho mã khi bản phát hành không có tệp đó: số phiên bản không còn đi trước bản phát hành thật.
- Cập nhật từ 1.2.5 trở đi tự khởi động lại ứng dụng sau khi cài, như đã sửa ở 1.2.5. Nếu bạn cập nhật từ 1.2.3 hoặc 1.2.4, hãy mở lại EasyKey một lần sau khi cập nhật.

## 1.2.5 - 2026-12-06

### Sửa lỗi

- Sau khi cập nhật trong ứng dụng, ứng dụng không tự khởi động lại: bản mới được cài đúng nhưng phải mở lại thủ công. Nếu bạn cập nhật từ 1.2.3 hoặc 1.2.4, hãy mở lại EasyKey một lần sau khi cập nhật; từ 1.2.5 trở đi, các lần cập nhật sau sẽ tự khởi động lại bình thường.

## 1.2.4 - 2026-12-06

### Thay đổi

- Bản bảo trì: trang phát hành nay đính kèm `version.json` để bản sau đọc số phiên bản từ chính bản phát hành; cách gõ và mọi tuỳ chọn giữ nguyên.

## 1.2.3 - 2026-12-05

### Changed

- **Chạy với quyền Admin** không còn dùng tác vụ đăng nhập nâng quyền. EasyKey khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh chữ ký của chính nó, nên Windows hỏi UAC mỗi phiên. Tác vụ cũ mà bản trước tạo bị xoá ở lần chạy nâng quyền đầu tiên, chậm nhất là lần đăng nhập kế tiếp.

### Fixed

- Vá các điểm yếu bảo mật quanh cập nhật và nâng quyền: file cập nhật đã xác minh được giữ không bị tráo cho tới khi chạy, và EasyKey chỉ nâng quyền sau khi xác minh chữ ký của chính nó.
- Nhật ký phím chẩn đoán tự tắt sau 30 phút; khi đang ghi, biểu tượng khay có chấm đỏ và dòng gợi ý cho biết đang ghi.
- Kiểm tra cập nhật không còn dừng ở máy chủ đầu tiên báo bản cũ hơn bản đang chạy; bản thấp nhất được chấp nhận nâng lên 1.2.2.
- Danh sách gõ tắt nạp từ file không còn đưa dòng dài bất thường vào bộ nhớ.
- Gõ trong ứng dụng dùng bộ gõ IME (tiếng Nhật, Trung, Hàn) mượt hơn nhờ bớt truy vấn trạng thái IME lặp lại.

## 1.2.2 - 2026-12-05

### Fixed

- Sửa lỗi ô mật khẩu trên trình duyệt Chromium vừa mở không được nhận diện, khiến chữ tiếng Việt vẫn được gõ vào ô mật khẩu.

## 1.2.1 - 2026-12-05

### Fixed

- Sửa lỗi gõ một từ dài từ 32 ký tự rồi nhấn Esc khiến chữ bị nhân đôi thay vì được khôi phục đúng.
- Sửa lỗi gõ "as" thành "aS" khi bật CapsLock và giữ Shift.
- Sửa lỗi mất phím khi gõ nhanh liên tục.
- Sửa lỗi ô mật khẩu bị bỏ qua khi trang web tự chuyển tiêu điểm bằng script.
- Sửa lỗi sập hiếm gặp khi dùng bảng mã ngoài Unicode.
- Bỏ lượt quét cửa sổ thừa chạy mỗi lần đổi cửa sổ tiền cảnh.
- Menu Chế độ game ở khay hệ thống nay ưu tiên game đã biết (game có sẵn hoặc đã lưu) khi xếp hạng ứng viên.

## 1.2.0 - 2026-12-05

### Changed

- **Nền tảng biên dịch C++23**: toàn bộ mã nguồn được nâng từ C++14 lên C++23 và biên dịch bằng MSVC 14.52 (Visual Studio 2026); cách gõ, tính năng và cài đặt giữ nguyên.

## 1.1.15 - 2026-12-04

### Added

- **Game Mode nhận sẵn Teamfight Tactics và League of Legends**: hai game này vào combat ngay mà không cần thêm thủ công vào danh sách (client TFT mới chạy dưới tên tiến trình khác nên trước đây phải tự thêm); game mặc định hiện trong Cài đặt và tắt được như game đã lưu.

### Fixed

- **Game Mode mất trạng thái đã vũ trang trong trường hợp hiếm**: khi cửa sổ game chưa từng được xác nhận, trạng thái vũ trang có thể bị coi là hết hạn ngay; nay trạng thái chỉ hết hạn sau khi đã được gắn với cửa sổ thật.

## 1.1.14 - 2026-12-03

### Fixed

- **Phím tắt trong game bị biến thành chữ tiếng Việt (Game Mode)**: trong TFT, phím roll D thành Đ và game không nhận phím, vì cửa sổ trận bị bộ lọc sảnh chờ từ chối nên chế độ combat không bật. Nay game đã lưu trong danh sách vào combat ngay cả khi cửa sổ bị bộ lọc từ chối; phím tắt trong game đi thẳng vào game.

## 1.1.13 - 2026-12-02

### Fixed

- **Mất chữ đầu khi gõ nhanh trong thanh địa chỉ trình duyệt**: thỉnh thoảng gõ `www` chỉ còn `ww` vì phím đầu bị nuốt trong lúc EasyKey chờ kết quả kiểm tra ô mật khẩu; nay phím được giữ lại cho tới khi có kết quả và gõ đủ.
- **Đọc nhầm trạng thái phím ngay sau khi xả phím giữ**: trong một số trường hợp hiếm, trạng thái phím bổ trợ và phím Escape bị đọc sai ngay sau khi EasyKey xả các phím đang giữ, khiến gõ sai dấu hoặc phím mất tác dụng; nay trạng thái luôn được lấy đúng tại thời điểm phím đến.

## 1.1.12 - 2026-12-01

### Fixed

- **Gõ sai tiếng Việt trong thanh địa chỉ trình duyệt (chế độ EV)**: gõ `www` hai lần ra `ưư`, `address bar` ra `address bả` và không tự sửa; nay gõ đúng trong thanh địa chỉ.

## 1.1.11 - 2026-11-28

### Fixed

- **Không gõ được tiếng Việt trong danh sách Shortcut**: gõ Telex/VNI trong hai ô nhập (Shortcut/Text) chỉ ra chữ thô không dấu; nay gõ được tiếng Việt bình thường.

## 1.1.10 - 2026-11-27

### Fixed

- **Chữ trong hai ô nhập của danh sách Shortcut bị tàng hình ở giao diện sáng**: chữ hiện màu trắng trên nền trắng nên không đọc được; nay chữ hiện màu tối rõ ràng, và ở giao diện tối ô nhập không còn sáng hơn nền xung quanh.

## 1.1.9 - 2026-11-24

### Fixed

- **Không gõ được tiếng Việt trong PowerPoint**: PowerPoint trên Windows 11 báo bộ gõ IME đang bật dù máy chỉ có bàn phím tiếng Anh, nên EasyKey nhường mọi phím và không bỏ dấu được; nay EasyKey chỉ nhường khi bàn phím đang dùng thật sự là IME Nhật, Trung, Hàn hoặc bàn phím Tiếng Việt của Windows.

## 1.1.8 - 2026-11-24

### Fixed

- **Từ farm không còn bị đổi thành fảm**: ở chế độ gõ trộn tiếng Anh, khi bật tuỳ chọn cho phép z, w, j, f làm phụ âm đầu, từ tiếng Anh "farm" bị bộ gõ đổi thành "fảm". Nay "farm" được giữ nguyên, giống "for" và "fast".

## 1.1.7 - 2026-11-20

### Fixed

- **Chế độ trộn trả lại chữ thô cho từ `doo`**: gõ `doo` ở chế độ trộn tiếng Anh từng bị đổi lại thành chữ thô thay vì `dô`; nay `doo` cho ra `dô` như ở chế độ tiếng Việt thuần (trong câu tiếng Anh đã rõ ngữ cảnh, `doo` vẫn giữ nguyên như trước).
- **Phím `w` không đặt được dấu mũ sau `au`/`eu`**: các từ như `cauw`, `bauw`, `euw` từng giữ nguyên chữ thô; nay cho ra `câu`, `bâu`, `êu` như cách gõ đôi `aau`/`eeu`.

### Security

- **Nâng sàn chống cài lại bản cũ lên 1.1.6**: khi cập nhật, EasyKey không còn chấp nhận bất kỳ bản nào cũ hơn 1.1.6 — 1.1.6 là bản đã sửa lỗi Backspace xóa cả từ, nên một máy chủ phân phối bị xâm nhập hoặc cấu hình sai không thể đẩy bản còn lỗi đó xuống người dùng, kể cả khi bản cũ được ký đúng. Hiệu lực của cơ chế này: sàn mới chỉ có trong các bản từ 1.1.7; các bản 1.1.5 và 1.1.6 vẫn giữ sàn cũ 1.1.4 cho tới khi cập nhật lên 1.1.7.

### Changed

- **Tái cấu trúc bên trong**: bộ quyết định của chế độ trộn tiếng Anh được tách thành một thành phần riêng để dễ bảo trì và kiểm thử; hành vi gõ không thay đổi.

## 1.1.6 - 2026-11-14

### Fixed

- **Tên riêng Tây Nguyên gõ không được**: các tên như Krông Bông, Adrơng, Ađrơng, Blơh, Chư Prông, Chư Păh nay đã gõ đúng ở Telex, VNI và chế độ trộn tiếng Anh.
- **Backspace thỉnh thoảng xóa nhiều chữ**: khi một phím ngắt từ được bấm cùng Ctrl, Alt hoặc Windows trong lúc từ đang gõ bị đánh dấu sai chính tả, EasyKey từng tự xóa cả từ và lan sang các từ trước (thấy rõ nhất trên Chromium); nay các tổ hợp phím đó được chuyển nguyên vẹn cho ứng dụng.

## 1.1.5 - 2026-11-14

### Security

- **Chống cài lại bản cũ**: khi cập nhật, EasyKey không còn chấp nhận bất kỳ bản nào cũ hơn 1.1.4 — một bản cũ có lỗi đã biết, dù được ký hợp lệ, cũng không thể bị máy chủ phân phối xâm nhập hoặc đăng nhầm đẩy xuống máy người dùng.

## 1.1.4 - 2026-11-14

### Fixed

- **Tải bản cập nhật**: file tải về bị đứt đoạn giữa chừng không còn được chấp nhận — EasyKey đối chiếu độ dài dữ liệu với máy chủ, không khớp thì lấy từ máy chủ còn lại.
- **Kiểm tra bản mới**: luôn thử GitHub trước rồi đến GitLab, và mỗi bước đều có giới hạn thời gian chờ nên không còn treo lâu khi một máy chủ không trả lời.

## 1.1.3 - 2026-11-14

### Fixed

- **Cửa sổ thông báo**: các cửa sổ như "Có gì mới" không còn mở cao quá nội dung (trên màn hình độ phân giải cao có thể kéo dài hết màn hình).

## 1.1.2 - 2026-11-14

### Fixed
- **Gõ trong ứng dụng Chromium/Electron**: giữ Shift gõ liên tiếp không còn bị mất chữ hoa ở các ký tự sau (ví dụ gõ AAA không còn thành Aaa).
- **Caps Lock**: gõ có dấu với Caps Lock, rồi tắt Caps Lock và xóa, không còn làm hỏng từ đang gõ và từ ngay sau đó.
- **Tên địa danh**: gõ được các tên như Đắk Lắk, Đak Pơ, Ea Rốk, Krông Búk, Đăk Pék — trước đây không đặt được dấu sau chữ k.

## 1.1.1 - 2026-11-09

### Changed
- **Cập nhật**: nếu không kiểm tra được bản mới, thông báo nhắc kiểm tra cả phần mềm diệt virus (Bitdefender có thể chặn EasyKey ra mạng).
- **Giới thiệu**: hiện logo EasyKey thay cho chữ V.

## 1.1.0 - 2026-11-09

### Added
- **Cập nhật**: nếu không vào được GitHub, EasyKey tự kiểm tra và tải bản mới từ GitLab. Bản tải về vẫn phải khớp mã SHA-256 và chữ ký số EasyKey như trước.
- Từ bản này, mỗi bản phát hành có trên cả [GitHub](https://github.com/iamcino/EasyKey-Legacy/releases) và [GitLab](https://gitlab.com/cino-group/easykey-legacy/-/releases).
- **Giới thiệu**: thêm trang chủ GitLab và đường dẫn tới các phiên bản trên GitLab.

### Notes
- Bản 1.0.23 trở về trước chỉ tìm cập nhật trên GitHub. Nếu GitHub không vào được, hãy tải 1.1.0 bằng tay từ GitLab; từ đó trở đi EasyKey tự cập nhật từ nơi còn dùng được.

## 1.0.23 - 2026-11-08

### Fixed
- Alt+Tab không còn làm sai chế độ gõ (Việt/Anh) và bảng mã đã nhớ theo từng ứng dụng. Chế độ Anh–Việt giờ cũng được nhớ theo ứng dụng.
- **Game Mode**: không còn mất tác dụng sau khi Alt+Tab ra ngoài rồi quay lại, kể cả khi game tạo lại cửa sổ. Cửa sổ launcher/sảnh chờ có ô nhập liệu không bị nhận nhầm là game.

### Added
- **Game Mode**: chat trong game gõ được tiếng Việt. Bấm Enter để mở chat, phím đi qua bộ gõ theo chế độ đang bật (Việt, Anh–Việt hoặc Anh). Lệnh bắt đầu bằng `/` vẫn giữ phím thô tới dấu cách, Esc đóng chat. Ngoài lúc chat, phím vẫn đi thẳng vào game như trước.
- **Cập nhật**: EasyKey chỉ cài bản cập nhật có chữ ký số của EasyKey; file cũ `EasyKey.old.exe` được dọn sau khi khởi động.
- **Gõ tắt**: từ chối tên hoặc nội dung quá dài ngay khi thêm, thay vì làm mất mục khi lưu.

### Notes
- Sau khi dùng 1.0.23, nếu quay về 1.0.22 trở xuống thì bảng mã nhớ theo ứng dụng có thể bị sai; hãy chọn lại bảng mã cho ứng dụng đó.

## 1.0.22 - 2026-11-05

### Fixed
- Sửa lỗi đọc vượt bộ nhớ khi dữ liệu gõ tắt hoặc danh sách nhớ theo ứng dụng bị hỏng.
- Sửa lỗi EasyKey có thể bị tắt đột ngột khi bật gõ nhanh phụ âm cuối và gõ một từ rất dài.
- Sửa lỗi mất mục khi lưu gõ tắt hoặc danh sách nhớ theo ứng dụng có tên quá dài.

## 1.0.21 - 2026-11-04

### Fixed
- **Game Mode**: giữ liên kết cửa sổ game đã xác nhận suốt vòng đời window, tránh mất chế độ game khi người chơi chỉ di chuột lâu hoặc Alt+Tab ra ngoài rồi quay lại. Phím điều khiển như `W`, `Q`, `E`, `R`, `Alt+W` đi thẳng vào game.
- **Game Mode**: chặn nhầm hotkey khi nhả phím `Alt` / `SysKey`, reset trạng thái modifier khi vào/ra game; `Alt+Enter` và `Ctrl+Enter` không bật/tắt nhầm chat game.
- **Bộ gõ**: sửa trường hợp `q` + `w` tạo thành `qư`, giữ nguyên các tên riêng/công nghệ như `qwen`, đồng thời bảo toàn các từ tiếng Việt hợp lệ như `quơ`, `quở`, `quờ`, `quốc`, `quân`, `quên`, `quê`.

### Added
- **Mixed mode**: bảo vệ các từ tiếng Việt ngắn/khẩu ngữ trong ngữ cảnh trung tính, ví dụ `bus` → `bú`, `us` → `ú`, `too` → `tô`, `er` → `ẻ`.
- **Mixed mode**: nhận diện cụm từ hai từ để giữ đúng ngữ cảnh tiếng Anh hoặc tiếng Việt, ví dụ `xe bus`, `tuyến bus`, `with us`, `contact us`, `me too`, `mập ú`, `béo ú`, `một tô`, `đi ẻ`.
- **Mixed mode**: tôn trọng từ viết tắt ALL-CAPS như `US`, `AI`, `ER`, `UK`, `AS`, `IS`, `IF`, `OR`, trong khi dạng thường vẫn ưu tiên tiếng Việt phù hợp, ví dụ `us` → `ú`, `ai` → `ai`, `er` → `ẻ`.
- **Mixed mode**: bổ sung danh sách tên riêng AI/dev phổ biến như `qwen`, `deepseek`, `claude`, `gemini`, `chatgpt`, `openai`, `llama`, `mistral`, `ollama`, `vllm`, `cursor`, `perplexity`, `anthropic`, `midjourney`.

## 1.0.20 - 2026-11-03

### Added
- **Game Mode window binding**: Game Mode liên kết trực tiếp theo cửa sổ (`HWND` + PID) của game đang kích hoạt; giữ nguyên phím thô trong game và tự động khôi phục chế độ nhớ theo ứng dụng (SmartSwitchKey) khi Alt+Tab sang ứng dụng khác; fast-path rebind trong 5 giây mà không làm chậm hook bàn phím.
- **Game window picker**: Tự động gợi ý Top 3 cửa sổ game đang chạy trên menu khay hệ thống và Cài đặt, tính điểm ưu tiên cửa sổ foreground gần nhất và toàn màn hình đa màn hình; hỗ trợ duyệt file `.exe` thực thi của trận đấu; đảm bảo ranh giới phân quyền an toàn và bảo mật thông tin (tiêu đề cửa sổ chỉ lưu tạm trong RAM khi mở menu, không ghi đĩa, không gửi mạng).
- **VirusTotal Reference Sidecar**: Tích hợp quy trình kiểm tra mã độc độc lập qua VirusTotal API v3 downstream sau khi phát hành bản dựng, xác thực tính toàn vẹn bằng `SHA256SUMS.txt`, đính kèm báo cáo JSON chi tiết `virustotal-<tag>.json` vào release.

### Notes
- Game Mode nhận diện theo tên file thực thi cơ sở (`exeBaseName`); nếu các game khác nhau dùng chung tên file exe, cấu hình sẽ áp dụng chung.
- Một số tựa game UWP / Microsoft Store hoặc game chạy qua host đặc thù (`ApplicationFrameHost.exe`) có thể cần duyệt file `.exe` thủ công nếu Windows cho phép truy cập.
- EasyKey không đọc nội dung game hay ô nhập liệu, không can thiệp bộ nhớ tiến trình và không gửi dữ liệu ra ngoài thiết bị.

## 1.0.19 - 2026-11-02

### Added
- **Browser password field bypass**: EasyKey có thể nhận diện các ô nhập mật khẩu chuẩn trong Chrome, Edge, Firefox và Electron, sau đó chuyển sang gõ phím thô để tránh dấu tiếng Việt, gõ tắt, Quick Telex và tự động viết hoa.
- **Non-blocking detection**: nhận diện ô mật khẩu hiện đại chạy bất đồng bộ trên luồng nền; luồng hook chỉ đọc trạng thái đã cache, không làm chậm phím.
- **Sticky password**: khi một ô đã được xác nhận là mật khẩu, EasyKey giữ phím thô cho tới khi focus rời khỏi ô đó, kể cả khi người dùng bấm “Hiện mật khẩu”.
- **Kill switch**: có thể tắt phát hiện trình duyệt qua registry `vPasswordFieldUIA = 0`; ô mật khẩu Win32 chuẩn vẫn hoạt động.

### Notes
- Hỗ trợ ở mức best-effort cho các password control chuẩn. Canvas input, virtual keyboard, shadow DOM phức tạp, iframe khác nguồn hoặc control tùy chỉnh có thể không được nhận diện.
- Việc truy vấn accessibility API có thể khiến trình duyệt kích hoạt accessibility tree, làm tăng tài nguyên cục bộ.
- EasyKey không đọc nội dung ô nhập, không ghi nhật ký phím và không gửi dữ liệu ra ngoài.

## 1.0.18 - 2026-11-02

### Added
- **Game Mode**: bảo vệ phím điều khiển trong game; chat game mặc định dùng phím thô để tránh biến `afk`, `gg`, `wp`, `how`, `as` thành dấu tiếng Việt.
- **Game Mode**: Esc và click chuột trái/phải/giữa thoát trạng thái chat ngay, trả phím WASD/QWE về game; di chuột, lăn chuột và nút chuột phụ không làm thoát chat.
- **Game Mode**: lệnh bắt đầu bằng `/` như `/ff`, `/w`, `/give`, `/tp` được giữ nguyên phím thô tới phím cách hoặc Enter.
- **Password field bypass**: khi focus vào ô mật khẩu được xác định rõ, EasyKey chuyển sang gõ raw để tránh dấu tiếng Việt, gõ tắt, Quick Telex và tự động viết hoa.
- **Password field bypass**: phát hiện chỉ chạy lúc đổi focus; hook bàn phím/chuột chỉ đọc cờ cache với chi phí không đổi; không đọc nội dung ô nhập, không ghi log phím, không gửi dữ liệu ra ngoài.
- **Code signing**: bổ sung quy trình ký Authenticode, đóng dấu thời gian, kiểm chứng chữ ký và phát hành chứng chỉ công khai để người dùng kiểm tra tính toàn vẹn binary.

### Notes
- Password field bypass mặc định bật và có thể tắt trong Cài đặt › Nâng cao › Gõ.
- Windows logon, UAC secure prompt, secure desktop và một số điều khiển tùy chỉnh có thể nằm ngoài phạm vi hỗ trợ của password field bypass.
- Game Mode được kiểm chứng logic trạng thái tự động; hành vi thực tế trên từng game thuộc phạm vi kiểm thử thủ công.

## 1.0.17 (Windows 11 x64)
- Cửa sổ Cài đặt gọn hơn: thu gọn khoảng cách và cỡ chữ, ba nút chế độ **Tiếng Việt** · **Anh–Việt** · **Tiếng Anh** nằm trên một dòng và tự căn giữa cụm chữ (cả khi dùng 2 chế độ), thanh kiểu gõ chuyển sang dạng tab phẳng có vạch màu nhấn bên dưới, phần **Nâng cao** mở gọn hơn.
- Chữ **EV** ở nút chế độ, popup khi chuyển chế độ và biểu tượng khay được cân lại kích thước cho vừa khung, không chạm viền ở mọi mức phóng to; ở biểu tượng khay cỡ nhỏ (16px) chữ E vẫn tách rõ ba vạch ngang.
- Nhãn ngắn gọn hơn: **Phím chuyển** › **Đổi** (thay cho "Chuyển nhanh › Đổi phím"), menu chuột phải ở khay dùng **Tiếng Việt** và **Anh–Việt**, thêm vạch ngăn trước mục **Bảng gõ tắt…**.
- Chế độ Anh–Việt: gõ `dư dả`, `già dả` không còn bị đổi nhầm thành "dư dar", "già dar".

## 1.0.16 (Windows 11 x64)
- `EasyKey.exe` nhẹ hơn khoảng 32%, từ 939 KB xuống 636 KB: phần chuyển mã chữ và đọc/ghi file dùng API có sẵn của Windows thay cho các thành phần C++ nặng.
- Sửa lỗi ứng dụng có thể bị tắt ngang khi file gõ tắt có chuỗi UTF-8 hỏng. Giờ ký tự hỏng hiện thành "�" và gõ tắt vẫn được nạp.
- Viết lại phần đọc/ghi file gõ tắt, không giới hạn độ dài mỗi dòng. Dữ liệu gõ tắt cũ vẫn dùng được như trước, không cần chuyển đổi.
- Cách gõ Telex, VNI, Simple Telex và chế độ Anh–Việt không đổi.

## 1.0.15 (Windows 11 x64)
- Thêm tuỳ chọn **Chỉ dùng 2 chế độ Anh và Việt** trong Cài đặt › Nâng cao › Gõ: dành cho người chỉ muốn chuyển đổi qua lại giữa Tiếng Việt và Tiếng Anh thuần tuý. Khi bật, chế độ Anh–Việt được ẩn hoàn toàn khỏi giao diện, phím tắt (Alt + Z), biểu tượng khay và popup chỉ xoay vòng giữa 2 chế độ.
- Sửa lỗi gõ sai rồi dùng phím Backspace / phím cách (Space) làm nuốt mất từ trước đó hoặc làm mất chữ trong chuỗi phím.
- Chế độ Anh–Việt: hỗ trợ từ "fix" và các biến thể khi bật tuỳ chọn "Cho phép gõ z, f, w, j" (không còn bị đổi thành "fĩ").
- Gõ nhanh (Quick Telex):
  - Các phụ âm đầu `pp` (ph), `tt` (th), `gg` (gi), `kk` (kh), `qq` (qu) chỉ chuyển đổi khi đứng ở đầu từ; gõ các từ tiếng Anh có phụ âm lặp như `app`, `apple`, `happy`, `attack`, `egg` không còn bị đổi thành `ph`, `th`, `gi`.
  - Hỗ trợ gõ lặp 3 lần để hoàn tác (ví dụ `ppp` ra `pp`, `ccc` ra `cc`, `ttt` ra `tt`).

## 1.0.14 (Windows 11 x64)
- Chế độ Anh–Việt: gõ `test` ngay sau "bánh" hoặc "thịt" giờ ra "tét" (bánh tét, thịt tét) thay vì giữ chữ tiếng Anh. Các câu khác như "chạy test", "test đầu tiên" vẫn giữ "test". Muốn gõ "tét" ở chỗ khác thì gõ `tets`.

## 1.0.13 (Windows 11 x64)
- Chế độ Anh–Việt giữ nguyên tên biến và email khi gõ code: snake_case (`max_size`, `sort_desc`, trước đây thành "mã_size", "sort_déc"), camelCase (`parseJSON`, `iPhone`), chữ lẫn số và địa chỉ email. Trong chế độ này dấu `_` và `@` không còn ngắt từ. Gõ hoa hai chữ đầu như "DDi", "VIeejt" vẫn ra "Đi", "VIệt".
- Chế độ Anh–Việt không còn tự sửa lại từ đứng trước (ví dụ "Thể are" thành "There are"): việc xoá rồi gõ lại từ cũ hay chạy sai ở các ứng dụng chậm hoặc trình soạn thảo phức tạp, nên giờ tắt mặc định.
- Thêm 39 từ công nghệ và từ chat hay gặp vào danh sách tiếng Anh của chế độ Anh–Việt, như install, update, software, warning, merge, commit, token, btw.

## 1.0.12 (Windows 11 x64)
- Phím chuyển chế độ (mặc định Alt + Z) và bấm vào biểu tượng khay giờ lần lượt qua cả ba chế độ: Tiếng Việt → Anh–Việt → Tiếng Anh → Tiếng Việt.
- Biểu tượng khay hiện **EV** khi gõ Anh–Việt, thay vì chữ V như khi gõ tiếng Việt.
- Phím trên biểu tượng khay lại theo màu nhấn: màu nhấn của Windows, hoặc màu bạn chọn trong Cài đặt. Vẫn giữ hình phím bo góc như biểu tượng ứng dụng.
- Mũi tên báo có bản mới đổi thành mũi tên xanh lá có quầng sáng, đặt ở góc trên bên phải biểu tượng khay; mục cập nhật trong menu khay dùng cùng mũi tên.

## 1.0.11 (Windows 11 x64)
- Chế độ mới **Anh–Việt**, bên cạnh Tiếng Việt và Tiếng Anh: gõ tiếng Việt như thường, từ tiếng Anh tự trả lại phím khi gõ xong từ, kể cả từ trùng với chữ Việt như "this" (thí), "test" (tét). EasyKey xét độ phổ biến của từ trong mỗi thứ tiếng và các từ xung quanh, nên "tôi sẽ đi" vẫn là tiếng Việt còn "There are" không thành "Thể are". Bật bằng nút Anh–Việt trong Cài đặt hoặc "Gõ Anh–Việt" ở menu khay; Alt + Z chuyển giữa tiếng Anh và chế độ Việt dùng lần cuối.
- Sửa lỗi bảng mã theo từng ứng dụng: chuyển sang ứng dụng dùng VNI Windows hay TCVN3 thì menu khay vẫn đánh dấu Unicode, trông như bị trả về Unicode. Ứng dụng không cho đọc tên làm bảng mã chọn ở đó bị ghi nhầm sang ứng dụng trước; ứng dụng Microsoft Store giờ được nhớ theo tên riêng thay vì chung một tên ApplicationFrameHost.exe.
- Biểu tượng khay vẽ theo phím trong biểu tượng EasyKey: phím xanh chữ V khi gõ tiếng Việt, cùng hình phím màu trung tính chữ E khi gõ tiếng Anh. Màu không còn đổi theo màu nhấn của Windows.
- Bộ tài liệu viết lại: README giới thiệu ưu thế và đủ tính năng, thêm chính sách quyền riêng tư (PRIVACY.md), bảo mật (SECURITY.md), hướng dẫn đóng góp (CONTRIBUTING.md) và miễn trừ trách nhiệm (DISCLAIMER.md).

## 1.0.10 (Windows 11 x64)
- Sửa lỗi chữ EasyKey gõ lại bị viết hoa lẫn lộn, ví dụ "giúp tôi hoàn thiện" thành "giÚP tÔi hOÀN thIỆN" (gặp ở Gemini trên Firefox). Nguyên nhân là EasyKey lỡ mất lúc nhả phím Shift, ví dụ khi đang khoá màn hình hay mở cửa sổ quyền Admin, rồi cứ tưởng Shift vẫn đang giữ. Giờ EasyKey đọc lại trạng thái thật của Shift, Ctrl, Alt, Win và Caps Lock trước mỗi phím.
- README viết lại cho rõ ràng hơn (bảng thao tác, cập nhật và gỡ bỏ, xử lý sự cố, cách ghi nhật ký phím để báo lỗi). Thêm tài liệu thiết kế cho người phát triển (docs/DESIGN.md). Nút "Windows gạch đỏ chữ Việt?" trong Cài đặt lại mở đúng mục hướng dẫn.

## 1.0.9 (Windows 11 x64)
- Biểu tượng khay mới: ô vuông màu đặc với chữ V hoặc E, vẽ đúng cỡ pixel mà thanh tác vụ cần ở mọi mức phóng to (100%, 125%, 150%, 200%…) nên nét sắc, không bị mờ do thu nhỏ. Gõ tiếng Việt là ô màu nhấn chữ trắng, gõ tiếng Anh là ô trắng (thanh tác vụ tối) hoặc đen (thanh tác vụ sáng).
- Font giao diện đổi sang Be Vietnam Pro (giấy phép OFL), nhúng sẵn trong EasyKey.exe, không cài vào Windows. Windows 10 bản cũ hơn 1703 vẫn dùng Segoe UI.

## 1.0.8 (Windows 11 x64)
- Lúc cập nhật, chuột và bàn phím không còn bị khựng: EasyKey ghi file mới ở luồng riêng và gỡ hook trước khi khởi động bản mới (lúc này phần mềm diệt virus quét file mới).
- Chữ trong mọi cửa sổ (Cài đặt, Giới thiệu, Bảng gõ tắt, Chuyển mã, hộp thoại) vẽ bằng DirectWrite như popup: nét mịn, không vỡ khi Windows phóng to màn hình trên 100%.

## 1.0.7 (Windows 11 x64)
- Sửa lỗi thỉnh thoảng gõ ra phím thô (ví dụ "chaats" thay vì "chất"), hay gặp ở Discord và các app Electron: khi Windows lặng lẽ gỡ hook bàn phím của EasyKey, EasyKey giờ nhận ra ngay ở phím kế tiếp và gắn lại, kể cả khi đang dùng chuột (trước đây phải chờ vài giây và có khi không nhận ra).
- Bấm Alt + Z (hay phím tắt có Alt, Win) không còn làm ứng dụng mở thanh menu, nên chữ gõ ngay sau đó không bị "rơi" vào menu.
- Công cụ chuyển mã giữ nguyên chữ hoa khi Kiểu chữ là "Giữ nguyên", kể cả khi bỏ dấu ("Tiếng Việt" → "Tieng Viet"). Chuyển mã mặc định từ TCVN3 sang Unicode.
- Gõ email và từ có ký tự như @ ! # không còn bị bỏ dấu (user@gmail.com trước đây thành ủe@gmail.com). Gõ "www." giữ đủ ba chữ w.
- Gõ tắt có sẵn vài từ ở lần chạy đầu: ko → không, dc → được, vs → với, mn → mọi người, ntn → như thế nào. Gõ được tiếng Việt trong cửa sổ Bảng gõ tắt.
- Giao diện tự dùng tiếng Việt khi Windows để vùng hoặc định dạng Việt Nam, kể cả Windows tiếng Anh.
- Lần đầu chạy từ thư mục Tải về hoặc thư mục tạm, EasyKey đề nghị chuyển sang thư mục cố định để không mất khi dọn thư mục.
- "Kiểm tra cập nhật" báo "Đang kiểm tra…", và báo "Chưa kiểm tra được" khi mất mạng thay vì "đã là bản mới nhất".
- Nhấp đúp biểu tượng khay chỉ mở Cài đặt, không đổi Việt/Anh hai lần.
- Chế độ game không còn hiện tên nội bộ "TheEasyKeyProject" khi chưa dùng ứng dụng nào. Đường dẫn chạy cùng Windows có ngoặc kép, đúng cả khi tên người dùng có dấu cách.
- Popup đổi Việt/Anh vẽ bằng Direct2D và DirectWrite: nét chữ sắc, không vỡ khi Windows phóng to màn hình trên 100%, chữ trong ô được căn giữa.

## 1.0.6 (Windows 11 x64)
- Báo có bản mới: EasyKey tự kiểm tra khi khởi động và mỗi 6 giờ (bật sẵn, tắt được trong Cài đặt › Hệ thống). Khi có bản mới, biểu tượng khay có mũi tên xanh, menu khay hiện "Cập nhật lên …" và cuối cửa sổ Cài đặt có dòng cập nhật; EasyKey không tự cài khi chưa hỏi.
- Chế độ game: bật cho từng game trong menu khay ("Chế độ game cho …") hoặc Cài đặt › Ứng dụng › Chế độ game. Trong game, phím đi thẳng vào game nên Q, W, E, R… không bị đổi thành chữ có dấu; bấm Enter mở khung chat thì gõ được tiếng Việt, Enter (gửi) hoặc Esc (đóng) thì trở lại.
- Phím tắt đổi kiểu gõ chạy được cả khi đang gõ tiếng Anh; popup hiện kiểu gõ mới kèm dòng "dùng khi gõ tiếng Việt".
- README có link tải thẳng `EasyKey.exe` bản mới nhất.

## 1.0.5 (Windows 11 x64)
- Popup cũng hiện khi đổi bảng mã từ menu ở khay hệ thống hay trong cửa sổ Cài đặt, với tên bảng mã, ví dụ "TCVN3".
- Đang gõ tiếng Anh mà đổi kiểu gõ hay bảng mã thì popup hiện đúng lựa chọn mới, kèm dòng "dùng khi gõ tiếng Việt" (trước đây popup chỉ hiện "Tiếng Anh").
- Bỏ hai tùy chọn "Tạm tắt chính tả bằng phím Ctrl" và "Tạm tắt EasyKey bằng phím Alt". Bấm Esc ngay sau một từ để lấy lại phím vừa gõ vẫn làm được việc này, còn bấm Alt một mình trên Windows lại nhảy vào thanh menu của ứng dụng.
- Phần tiếng Anh của giao diện, README và nhật ký thay đổi thống nhất dùng "character encoding" thay cho "code table".
- README ngắn gọn hơn, có ảnh chụp giao diện; hướng dẫn tự build chuyển sang [docs/BUILD.md](https://github.com/iamcino/EasyKey-Legacy/blob/master/docs/BUILD.md).

## 1.0.4 (Windows 11 x64)
- Sửa lỗi chọn bảng mã cũ (VNI Windows, TCVN3, Unicode tổ hợp…) hoặc Việt/Anh trong cửa sổ Cài đặt hay menu khay rồi quay lại ứng dụng thì bị trả về lựa chọn cũ, ví dụ về Unicode. EasyKey giờ nhớ lựa chọn cho đúng ứng dụng bạn đang gõ.
- Popup kiểu gõ cũng hiện khi đổi kiểu gõ từ menu ở khay hệ thống hay trong cửa sổ Cài đặt.
- Khi bật "Chạy với quyền admin", EasyKey tự khởi động qua Task Scheduler bằng API của Windows thay cho lệnh schtasks. Tác vụ không còn bị Windows dừng sau 72 giờ, vẫn chạy khi máy dùng pin, và nếu không tạo được tác vụ thì EasyKey vẫn khởi động cùng Windows (không có quyền admin).
- Dọn phần đầu các file mã nguồn: ghi công OpenKey (Mai Vũ Tuyên) được giữ, thêm SPDX GPL-3.0-only; bỏ file mã cho macOS không còn dùng.

## 1.0.3 (Windows 11 x64)
- Kiểm tra cập nhật chạy ngầm, chuột và phím không còn bị khựng trong lúc kiểm tra hay tải bản mới.
- Thêm "Kiểm tra cập nhật…" vào menu ở khay hệ thống.
- Phần Nâng cao: mọi nhóm đều đóng khi mở ra, mỗi lần chỉ mở một nhóm, và mở nhóm nào thì cuộn để thấy trọn nhóm đó.
- Mang lại tùy chọn lối tắt trên màn hình nền (Nâng cao › Hệ thống).
- Icon ở khay hệ thống: chữ V (đang gõ tiếng Việt) theo màu nhấn, chữ E giữ đen trắng.
- Phím tắt đổi kiểu gõ (Nâng cao › Gõ, mặc định tắt): mỗi lần bấm chuyển Telex → VNI → Simple Telex và hiện popup, chỉ có tác dụng khi đang gõ tiếng Việt.
- Popup Việt/Anh cũng hiện khi đổi từ menu ở khay hệ thống hay trong cửa sổ Cài đặt.
- Chọn chế độ màu Theo Windows, Sáng hoặc Tối (Nâng cao › Giao diện).
- Vẽ lại cửa sổ Giới thiệu, Bảng gõ tắt và Công cụ chuyển mã theo kiểu cửa sổ Cài đặt, theo chế độ màu sáng/tối và màu nhấn.
- Các hộp hỏi và thông báo (cập nhật, đặt lại cài đặt, gỡ EasyKey, cảnh báo bộ gõ khác…) cũng theo kiểu EasyKey. Thông báo ngắn như "đã là bản mới nhất" hay "đã chuyển mã" hiện ở popup.

## 1.0.2 (Windows 11 x64)
- Sửa lỗi gõ thừa chữ trên Chrome, Edge ở các trang tự xử lý phím như trang luyện gõ (ví dụ "số" thành "sốôô"), cả Telex và VNI.
- Gõ nhanh (cc → ch, gg → gi, nn → ng…) dùng được với mọi kiểu gõ, kể cả VNI; tên tiếng Anh đổi từ "Quick Telex" thành "Quick typing".

## 1.0.1 (Windows 11 x64)
- Mở bảng gõ tắt ngay trong cửa sổ cài đặt: "Nâng cao" › "Gõ" › "Bảng gõ tắt".
- Esc trả lại phím vừa gõ giờ chạy được trong khung chat web như Facebook (EasyKey giữ luôn lần nhả phím Esc, nên trang web không đóng khung chat).
- Viết hoa đầu câu giờ chạy cả sau dấu "?" và "!", không chỉ sau dấu "." và Enter.
- Viết hoa đầu câu: chữ đầu tiên gõ sau khi chuyển sang cửa sổ khác cũng được viết hoa.
- Phần "Nâng cao" gọn hơn: các nhóm thu lại, bấm vào tên nhóm mới mở ra, nhóm "Gõ" mở sẵn. Tiêu đề nhóm to và đậm hơn.
- Sửa lỗi ô có gợi ý tự động và sửa lỗi trên Chrome, Edge luôn bật, không còn công tắc. Bỏ các mục "Mở cửa sổ này khi EasyKey khởi động", "Tạo lối tắt trên Desktop" và "Kiểm tra bản mới ngay" (đã có trong Giới thiệu). Muốn mở cửa sổ cài đặt, chạy lại EasyKey.exe hoặc chọn Cài đặt ở menu khay.

## 1.0.0 (Windows 11 x64)
Bản đầu tiên của EasyKey.

- Chỉ hỗ trợ Windows 11 64-bit.
- Tự chép cài đặt và bảng gõ tắt từ OpenKey ở lần chạy đầu.
- Sửa lỗi không gõ được tiếng Việt trên máy có phần mềm gắn dữ liệu vào phím, ví dụ Bitdefender.
- Cửa sổ cài đặt mới kiểu Windows 11 năm 2026: nền Mica, màu nhấn theo Windows, hai nút lớn Tiếng Việt/Tiếng Anh, chọn kiểu gõ bằng một hàng nút, các tuỳ chọn khác gom vào mục "Nâng cao". Thay đổi có hiệu lực ngay. Chế độ sáng/tối theo Windows và đổi ngay khi Windows đổi.
- Thông báo nhỏ ở cuối màn hình khi chuyển Việt/Anh bằng phím tắt, có thể tắt trong "Nâng cao".
- Mặc định dùng Unicode. Bảng mã cũ (Unicode tổ hợp, TCVN3, VNI Windows) chuyển vào "Nâng cao" › "Bảng mã cũ". Bỏ CP 1258 khỏi danh sách, chỉ còn hiện cho ai đang dùng.
- Đặt phím chuyển Việt/Anh bằng cách bấm thẳng tổ hợp phím, ví dụ Ctrl + Shift hoặc Alt + Z.
- Menu khay có chế độ tối.
- DPI theo từng màn hình, font Segoe UI Variable, biểu tượng khay đơn sắc tự đổi màu theo thanh tác vụ.
- Phím chuyển mặc định khi cài mới là Alt + Z (trước đây bị đặt nhầm mã phím của macOS).
- Bỏ tuỳ chọn "gõ trong các ngôn ngữ khác" vì không có tác dụng trên Windows.
- "Sửa lỗi trên Chrome, Edge" bật mặc định; sửa lỗi xoá nhầm ký tự trước con trỏ khi viết hoa đầu câu.
- Bỏ tuỳ chọn "Hỗ trợ ứng dụng Metro" và "Biểu tượng hiện đại".
- Tooltip ngắn gọn hơn.
- Test engine gõ Telex/VNI chạy trên CI.
- Cửa sổ cài đặt gọn hơn (rộng 440 px). Màn hình chính chỉ còn chuyển Việt/Anh, phím chuyển và kiểu gõ; mọi tuỳ chọn khác nằm trong "Nâng cao".
- "Gõ thông minh" gộp kiểm tra chính tả và tự khôi phục phím khi gõ sai thành một công tắc.
- Bấm Esc ngay sau một từ để lấy lại phím vừa gõ, ví dụ "việt" thành "vieejt".
- Lần chạy đầu không hỏi gì, chỉ hiện thông báo nhỏ cách chuyển Việt/Anh; cửa sổ cài đặt không tự mở khi khởi động.
- Cảnh báo khi UniKey, EVKey, OpenKey, GoTiengViet hoặc bàn phím tiếng Việt của Windows đang chạy cùng (có "Không nhắc lại"). EasyKey không tự tắt ứng dụng khác.
- Trang "Có gì mới" hiện một lần sau mỗi lần cập nhật.
- Menu khay chỉ có chữ: Gõ tiếng Việt, Kiểu gõ, Bảng mã, Bảng gõ tắt, Công cụ chuyển mã, Cài đặt, Thoát.
- Giao diện tiếng Anh: chọn Theo Windows, Tiếng Việt hoặc English trong "Nâng cao" › "Giao diện". Áp dụng cho cài đặt, menu khay, thông báo và các hộp thoại.
- Chọn màu nhấn: theo Windows, 7 màu có sẵn (mỗi màu có sắc riêng cho chế độ sáng và tối) hoặc nhập mã hex riêng, tự tạo sắc cho chế độ tối và báo độ tương phản.
- Tự nối lại phím khi Windows ngắt hook của EasyKey (ví dụ sau khi máy chậm hoặc thức dậy từ chế độ ngủ).
- Không hiện thông báo chuyển Việt/Anh khi đang chơi game hay trình chiếu toàn màn hình.
- Báo một lần khi gõ vào cửa sổ chạy quyền Admin, vì Windows không cho EasyKey gõ vào đó.
- Nút "Gỡ EasyKey khỏi Windows": bỏ chạy cùng Windows, xoá lối tắt và cài đặt, rồi mở thư mục để xoá file.
- Cập nhật ngay trong EasyKey.exe: tải bản mới qua HTTPS, kiểm tra SHA-256, luôn hỏi trước khi cài và tự khởi động lại. Bỏ EasyKeyUpdate.exe.
- Bản phát hành có thêm `EasyKey.exe` và `EasyKey.exe.sha256` bên cạnh file zip.
- README có hướng dẫn hết gạch đỏ chính tả tiếng Việt theo từng ứng dụng và hướng dẫn tự build.
