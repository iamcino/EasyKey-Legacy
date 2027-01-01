# Tài liệu thiết kế EasyKey

**Tiếng Việt** · [English](DESIGN.en.md)

> `version.json`: versionName 1.6.10, versionCode 72. Windows 11 x64. C++ / Win32, Direct2D, DirectWrite.

Tài liệu này nói EasyKey chạy thế nào và mã nằm ở đâu. Cách dùng ở [README](../README.md), cách build ở [BUILD](BUILD.md), cách đóng góp ở [CONTRIBUTING](../CONTRIBUTING.md).

## Mục lục
1. [Mục tiêu](#1-mục-tiêu)
2. [Tổng quan](#2-tổng-quan)
3. [Xử lý một phím](#3-xử-lý-một-phím)
4. [Trạng thái phím bổ trợ](#4-trạng-thái-phím-bổ-trợ)
5. [Giữ hook luôn hoạt động](#5-giữ-hook-luôn-hoạt-động)
6. [Các trường hợp đặc biệt](#6-các-trường-hợp-đặc-biệt)
7. [Engine](#7-engine)
8. [Giao diện](#8-giao-diện)
9. [Lưu cài đặt](#9-lưu-cài-đặt)
10. [Cập nhật](#10-cập-nhật)
11. [Build và phát hành](#11-build-và-phát-hành)
12. [Bản đồ mã nguồn](#12-bản-đồ-mã-nguồn)
13. [Giới hạn đã biết](#13-giới-hạn-đã-biết)

## 1. Mục tiêu
| Mục tiêu | Cách làm |
|---|---|
| Một file, không trình cài đặt | `EasyKey.exe` x64. Bản Release liên kết CRT tĩnh (`RuntimeLibrary` = `MultiThreaded`). Font và biểu tượng nằm trong file. Không có DLL đi kèm. |
| Không có ô ENG/VIE trên thanh tác vụ | Không đăng ký bàn phím hay dịch vụ TSF. EasyKey bắt phím bằng hook cấp thấp. |
| Không cần quyền Admin để chạy | Cài đặt nằm trong `HKCU` và thư mục người dùng. Quyền Admin chỉ khi người dùng bật **Chạy với quyền Admin**. |
| Giao diện Windows 11 | Cửa sổ tự vẽ: Mica, sáng/tối theo Windows, màu nhấn, DirectWrite, DPI theo từng màn hình. |
| Cập nhật có kiểm tra | Chỉ tải HTTPS từ trang phát hành GitHub hoặc GitLab, đối chiếu SHA-256, kiểm tra chữ ký đã ghim, và luôn hỏi trước. |

## 2. Tổng quan
EasyKey là ứng dụng Win32 viết bằng C++. Phần xử lý chữ tách khỏi phần Windows:

- **Engine** (`Sources/EasyKey/engine`): C++ thuần, không gọi Windows API. Nhận một phím, trả về số ký tự cần xoá và các ký tự mới. Kế thừa từ OpenKey. Test chạy trên Windows và Linux.
- **Lõi không phụ thuộc Win32** (`Sources/EasyKey/app-core`): trạng thái chế độ game, game có sẵn, điểm xếp hạng ứng viên, trạng thái ô mật khẩu, phiên bản.
- **Ứng dụng Windows** (`Sources/EasyKey/win32/EasyKey/EasyKey`): hook, gửi phím, giao diện, cài đặt, cập nhật.

```mermaid
flowchart LR
    K[Bàn phím] --> H["Hook bàn phím cấp thấp<br/>keyboardHookProcess"]
    H -->|phím thường, phím tắt| A[Ứng dụng đang gõ]
    H -->|vKeyHandleEvent| E[Engine]
    E -->|"số phím xoá + ký tự mới"| H
    H -->|"SendInput: Backspace + ký tự Unicode<br/>hoặc Shift+Insert qua Clipboard"| A
    M[Hook chuột] -->|bấm chuột: bắt đầu từ mới| E
    F[Sự kiện đổi cửa sổ] -->|nhớ Việt/Anh, bảng mã theo ứng dụng| H
```

Vòng lặp thông điệp chạy trên luồng chính. Hook cấp thấp được gọi trên luồng đó, nên phần việc trong hook phải ngắn (mục 5). Tải bản cập nhật chạy ở luồng riêng.

## 3. Xử lý một phím
EasyKey không soạn chữ trước bằng TSF. Phím đi vào ứng dụng như thường. Khi cần thêm dấu, EasyKey xoá chữ cũ rồi gửi chữ mới. Ví dụ Telex `g i u p s`:

| Phím | Engine trả về | EasyKey làm | Màn hình |
|---|---|---|---|
| g, i, u, p | Không làm gì | Cho phím đi tiếp | `giup` |
| s | Xoá 2, gửi `úp` | Chặn phím `s`, gửi 2 Backspace rồi `ú`, `p` | `giúp` |

`keyboardHookProcess` trong `EasyKey.cpp` làm các bước sau:

1. Bỏ qua phím do chính EasyKey gửi (`dwExtraInfo = EASYKEY_EXTRA_INFO`, giá trị `0x4F4B4559`).
2. Bỏ qua nếu ứng dụng đang mở bộ gõ IME (tiếng Nhật, tiếng Trung).
3. Cập nhật trạng thái phím bổ trợ (mục 4) và xét phím chuyển, phím đổi kiểu gõ, phím chuyển mã.
4. Ngoài chat của chế độ game, và khi đang gõ tiếng Anh, phím đi thẳng. Tiếng Anh vẫn bung gõ tắt nếu **Gõ tắt cả khi đang gõ tiếng Anh** đang bật.
5. Gọi `vKeyHandleEvent`. Kết quả nằm trong `vKeyHookState`: `code`, `backspaceCount`, `newCharCount`, `charData`.
6. Nếu cần sửa chữ: gửi Backspace, rồi gửi ký tự mới bằng `SendInput` và `KEYEVENTF_UNICODE`. Nếu **Gửi chữ qua Clipboard** đang bật (`vSendKeyStepByStep == 0`), đặt chữ vào Clipboard rồi gửi Shift+Insert. Phím gốc bị chặn (`return -1`).

**VNI Windows** và **Unicode tổ hợp** có ký tự dài hai mã. EasyKey ghi độ dài từng ký tự đã gửi (`_syncKey`) để xoá đúng số Backspace.

## 4. Trạng thái phím bổ trợ
Engine cần biết chữ hoa hay thường. Hook cần biết Ctrl, Alt, Win có đang giữ không. Trạng thái nằm trong `_flag`.

- Khi bấm hoặc nhả Shift, Ctrl, Alt, Win, `SetModifierMask` và `UnsetModifierMask` sửa `_flag`. Phím tắt chỉ gồm phím bổ trợ, ví dụ Ctrl + Shift, dựa vào các sự kiện này.
- Trước mỗi phím chữ, `syncModifierMask` đọc lại bằng `GetAsyncKeyState` (Shift, Ctrl, Alt, Win) và `GetKeyState(VK_CAPITAL) & 1` (Caps Lock). Việc này cũng chạy lúc khởi động và lúc gắn lại hook.

Hook không thấy lần nhả phím xảy ra khi nó không chạy, ví dụ Windows đã gỡ hook, hoặc cửa sổ quyền Admin hay màn hình khoá đang ở trước. Shift bị kẹt theo kiểu đó làm mọi chữ EasyKey gửi lại thành chữ hoa. Hook chạy trước khi phím hiện tại đổi trạng thái chung, nên với một phím chữ, trạng thái đọc được là của lần bấm đó.

## 5. Giữ hook luôn hoạt động
Windows gỡ hook cấp thấp nếu hook trả lời chậm hơn `LowLevelHooksTimeout`. Sau đó phím đi thẳng vào ứng dụng. Người dùng thấy phím thô, ví dụ "chaats" thay vì "chất". EasyKey gắn lại hook bằng hai đường:

- **Raw input** (`onRawKeyboard`): `RegisterRawInputDevices` với `RIDEV_INPUTSINK` nhận phím từ bàn phím thật. Windows gọi hook trước khi tạo raw input. Nếu số lần nhấn đếm ở raw input hơn số lần hook thấy từ 2 trở lên, hook đã mất.
- **Hẹn giờ 2 giây** (`checkHooks`, đặt trong `AppDelegate`). Hẹn giờ bỏ qua nếu lần nhập cuối đã quá 3 giây, hoặc hook đã chạy trong vòng 1 giây tính từ lần nhập đó. Còn lại thì gắn lại hook.

Cả hai đường bỏ qua khi cửa sổ đang ở trước chạy quyền Admin, vì lúc đó hook không được thấy phím. Lời gọi có thể chờ, ví dụ hỏi trạng thái IME, dùng `SendMessageTimeout` 50 ms.

## 6. Các trường hợp đặc biệt
| Trường hợp | Cách xử lý | Ở đâu |
|---|---|---|
| Ô có gợi ý (thanh địa chỉ) | Chrome, Edge, Brave (`chrome.exe`, `msedge.exe`, `brave.exe`): Shift+Left chọn ký tự cuối để Backspace xoá cả phần gợi ý; khi tiêu điểm nằm trong trang web (đọc từ phần tử UIA đang tiêu điểm: có tổ tiên Document, kể cả khi nằm trong thanh công cụ của trang; lớp omnibox, hoặc tổ tiên thanh công cụ không nằm dưới Document, là phần trình duyệt; chưa rõ tiêu điểm cũng chỉ gửi Backspace thường) chỉ gửi Backspace, vì có trang (ô chat TikTok LIVE) xoá cả vùng chọn lẫn thêm một chữ. Ứng dụng khác: gửi một ký tự trống (U+202F) rồi xoá thêm một lần. | `keyboardHookProcess`, `_chromiumBrowser`, `browserSuggestionFix`, `classifyChromiumFocus` |
| Ứng dụng quyền Admin | Windows không cho ứng dụng thường gửi phím vào. EasyKey báo một lần cho mỗi ứng dụng. **Chạy với quyền Admin** khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh chữ ký, nên Windows hỏi UAC mỗi phiên. | `onElevatedWindow`, `registerRunOnStartup`, `launchElevatedVerified` |
| Phím tắt có Alt hoặc Win | Hook nuốt phím chữ, nên ứng dụng tưởng Alt hoặc Win được bấm một mình và mở menu hoặc Start. EasyKey gửi thêm phím trống `0xE8`. | `maskMenuKey` |
| Chế độ game | Với game trong danh sách, phím đi thẳng. Enter mở chat. Esc hoặc nút chuột chính đóng chat. Lệnh `/` giữ phím thô. Xem [Chế độ game](#chế-độ-game). | `GameModeState`, `exitGameChat` |
| Ứng dụng bị loại trừ | Gõ phím thô trong mọi cửa sổ của exe đó: dòng **Tắt bộ gõ trong (ứng dụng)** ở menu khay, trình quản lý mật khẩu có sẵn trong danh sách. Vào ứng dụng đó thì bỏ từ đang gõ dở. | `ExcludedApps.h`, `_foregroundExcluded`, `setExcludedApp` |
| Ô mật khẩu | Gõ phím thô, không đọc nội dung ô. Xem [Ô mật khẩu](#ô-mật-khẩu). | `_passwordStateWord`, `passwordProbeWorkerProc` |
| Nhớ theo ứng dụng | Khi `EVENT_SYSTEM_FOREGROUND`, đọc lại chế độ (Tiếng Việt, Anh-Việt, Tiếng Anh) và bảng mã đã lưu cho tên exe, rồi cập nhật dấu chọn ở menu khay. Tên exe lấy bằng `PROCESS_QUERY_LIMITED_INFORMATION`. Ứng dụng Store trong `ApplicationFrameHost.exe` được nhớ theo tiến trình của `CoreWindow` bên trong khung. Không đọc được tên thì giữ lựa chọn hiện tại. | `winEventProcCallback`, `SmartSwitchKey.cpp` |
| Bấm chuột | Bắt đầu từ mới, vì con trỏ có thể đã chuyển chỗ. | `mouseHookProcess` |

## 7. Engine
| File | Nội dung |
|---|---|
| `Engine.cpp`, `Engine.h` | `vKeyHandleEvent`, bộ đệm từ đang gõ, Telex, VNI, Simple Telex, chính tả, trả lại phím, gõ nhanh. Tuỳ chọn là biến `v...` do ứng dụng đặt. |
| `Vietnamese.cpp`, `Vietnamese.h` | Nguyên âm, phụ âm, vị trí dấu, bảng ký tự của từng bảng mã. |
| `Macro.cpp`, `Macro.h` | Gõ tắt: lưu, tìm, đọc và ghi dạng nhị phân. |
| `SmartSwitchKey.cpp`, `SmartSwitchKey.h` | Nhớ chế độ gõ và bảng mã theo tên ứng dụng. |
| `MixedModeDecider.cpp`, `MixedModeDecider.h` | Thứ tự quyết định của chế độ Anh-Việt. |
| `MixedWords.cpp`, `MixedWords.h`, `MixedWordsData.h` | Danh sách từ và quy tắc cụm. `MixedWordsData.h` do `tools/make_mixed_words.py` sinh. |
| `ConvertTool.cpp`, `ConvertTool.h` | Chuyển bảng mã, đổi hoa thường, bỏ dấu. |
| `DataType.h` | `vKeyHookState` và hằng số dùng chung. |

Test nằm ở `Sources/EasyKey/tests`. Sửa engine thì thêm một ca cho lỗi vừa sửa.

### Chế độ Anh-Việt

EasyKey chỉ trả lại phím tiếng Anh khi có căn cứ, và quyết định lúc từ kết thúc. `vMixedFixLast` (Cài đặt › Nâng cao › Gõ › **Sửa lại từ trước theo từ sau**) tắt mặc định. Khi tắt, từ đã xong không bị viết lại, trừ từ `vietnameseFirst` ở bước 5. Khi bật, từ tiếng Anh theo sau có thể đổi từ tiếng Việt ngay trước nó về tiếng Anh: khi nó kết luận rõ, hoặc khi điểm của hai từ cộng lại vượt `MIXED_PAIR_CLEAR` (10), trong đó từ sau tính nhiều nhất `MIXED_CLEAR` điểm. Không sửa theo chiều từ Anh về Việt, và không sửa với **VNI Windows** và **Unicode tổ hợp** (ký tự hai mã).

`MixedModeDecider::decide` xét theo thứ tự này. Bước nào kết luận được thì dừng:

1. **Chuỗi dạng mã nguồn** (`isCodeLikeToken`): có `_`, có `@`, có camelCase, hoặc vừa có chữ vừa có số. Ngoại lệ: kiểu gõ VNI không coi chữ lẫn số là mã nguồn, vì số là dấu. Giữ phím gốc.
2. **Từ tiếng Anh chọn lọc** (`isCuratedSafeEnglish`) hoặc **chữ viết tắt viết hoa** dài 2 đến 4 ký tự trong danh sách (`isAllCapsEnglishAcronym`). Giữ phím gốc.
3. **Cụm hai từ** (`checkMixedPhrase`). Vài cụm trong mã: `bánh` hoặc `thịt` đứng trước `test` thì là tiếng Việt (`bánh tét`, `thịt tét`). `xe`, `tuyến`, `trạm`, `chuyến`, `đón`, `bắt`, `đi` đứng trước `bus` thì giữ `bus`. `mập ú` là tiếng Việt. `with us`, `for us` là tiếng Anh. `một tô` là tiếng Việt. `me too` là tiếng Anh. `days`, `lets`, `seen`, `sons` chỉ là tiếng Việt ngay sau từ hợp nghĩa (`dơ dáy`, `cù lét`, `ốc sên`, `đái són`); sau từ khác, chúng cùng `deer`, `lois`, `rows`, `thats` là tiếng Anh.
4. **Từ Việt ngắn được bảo vệ** khi ngữ cảnh chưa nghiêng hẳn sang tiếng Anh. Chuỗi phím gốc là `bus`, `doo`, `er`, `too`, `us`. Đứng một mình thì `bus` ra bú, `us` ra ú, `too` ra tô, `er` ra ẻ.
5. **Điểm tần suất** trong `MixedWordsData.h`. Tiếng Anh phải hơn tiếng Việt ít nhất `MIXED_VIETNAMESE_LEAN` (5), rồi cộng thêm ngữ cảnh (`MIXED_CONTEXT_WEIGHT` là 20). Khi chưa có ngữ cảnh (ngữ cảnh bằng 0, đứng một mình hoặc đầu đoạn) và từ đã bị đổi, tiếng Anh phải hơn thêm `MIXED_CLEAR` (20) nữa (`englishWins`). Từ thành tiếng Việt chỉ vì luật này được đánh dấu `vietnameseFirst`: từ kế tiếp là tiếng Anh rõ ràng thì sửa lại nó, kể cả khi `vMixedFixLast` tắt. Một từ không ra chữ Việt nào (kiểm tra chính tả trả phím, ví dụ `address`) vẫn tính là ngữ cảnh tiếng Anh, nếu dài từ 5 chữ trở lên (từ ngắn như `oke` thì không).
6. Từ đã đổi thành chữ có dấu, đúng chính tả, mà không có trong danh sách: giữ tiếng Việt.

Danh sách từ sinh ngoại tuyến từ wordfreq bằng `tools/make_mixed_words.py`. URL, tên miền và kebab-case được xét theo từng đoạn. Esc trả lại phím của từ hiện tại.

Hai chỗ khác giữ phím gốc cho từ tiếng Anh, cả trong chế độ tiếng Việt (`englishByPunctuation`): từ đứng trước dấu nháy đơn (`won't`), trừ khi nằm trong ngoặc nháy đơn sau từ tiếng Việt, và lệnh ngay sau dấu `/` ở đầu dòng hoặc sau dấu cách (`/theme`). Phím dấu gõ lại mà không hiện ra được nhớ trong `_keptToneKeys`, để từ trả về đủ chữ (`disaster`).

### Chế độ game

Trong game, phím điều khiển đi thẳng vào game. Chat vẫn qua engine.

**Game nào được tính.** `isGameApp` trong `DefaultGames.h`: tên exe đã lưu (`gameApps`) là game. Hai tên có sẵn cũng là game, trừ khi nằm trong `disabledDefaultGames`: `TFTClient-Win64-Shipping.exe` và `League of Legends.exe`. Danh sách tắt trống nghĩa là cả hai đang bật. `LeagueClientUx.exe` là sảnh chờ, không có sẵn. `TFTClient.exe` không phải file của trận. So khớp không phân biệt hoa thường.

Khi cửa sổ game lên trước, `GameModeState` gắn vào cặp cửa sổ và PID. Gắn được giữ đến khi cửa sổ đóng, PID đổi, game bị xoá khỏi danh sách, hoặc EasyKey gắn sang cửa sổ game khác. Alt+Tab quay lại thì hook nhận lại ở phím đầu, không gọi API nặng.

**Trong trận.** Phím đi thẳng. Phím tắt của EasyKey không chạy. Trạng thái phím bổ trợ vẫn được theo dõi và được xoá khi vào hoặc rời game, nên Alt+Enter và Ctrl+Enter không mở chat.

**Chat.** Enter không kèm Alt hoặc Ctrl mở chat. Từ đó phím đi qua engine theo chế độ đang bật. Enter lần nữa được đưa qua engine trước khi đóng chat, để từ cuối được bỏ dấu. Esc đóng chat và xoá bộ đệm. Chuột trái, phải hoặc giữa đóng chat. Di chuột, lăn chuột và nút phụ thì không. `/` ở đầu một cụm giữ phím thô đến dấu cách hoặc Enter. Game bỏ `SendInput` thì người dùng chuyển sang tiếng Anh để chat. Chế độ game không ghi vào `smartSwitchKey`.

**Gợi ý khi mở menu.** `GameCandidateFinder::findTopCandidates(3)` chỉ chạy khi người dùng mở menu khay hoặc **Chọn game**, không chạy trong hook. Mỗi cửa sổ được điểm trong `CandidateScore.h`:

| Việc | Điểm |
|---|---|
| Là cửa sổ thật vừa ở trước | +100 |
| Chiếm ít nhất 90% diện tích màn hình, hoặc sát mép màn hình trong 4 pixel | +30 |
| Là game đã biết: có sẵn hoặc đã lưu | +5 |
| Chạy quyền Admin trong khi EasyKey không chạy quyền Admin | -50 |

Cùng các điểm kia thì game đã biết đứng trước ứng dụng lạ. Cửa sổ hệ thống và văn phòng bị loại (`explorer.exe`, `notepad.exe`, `winword.exe`, và danh sách trong `isSystemProcess` / `isOfficeApp`), cùng cửa sổ tool, cửa sổ bị cloak, cửa sổ thu nhỏ, và cửa sổ nhỏ hơn 150×150. Trùng tên exe thì giữ cửa sổ điểm cao hơn. Tiêu đề chỉ được hỏi cho ba ứng viên cuối, bằng `SendMessageTimeout` 50 ms và `SMTO_ABORTIFHUNG`. Tiêu đề chỉ ở bộ nhớ. Game quyền Admin hiện **[Quyền Admin]**. EasyKey không tự nâng quyền. **Duyệt file .exe…** là đường dự phòng, kèm nhắc chọn file của trận chứ không phải launcher.

Giới hạn: các game trùng tên exe dùng chung một mục. Một số game Microsoft Store chạy qua `ApplicationFrameHost.exe` có thể không được gợi ý, và thư mục `WindowsApps` có thể không cho duyệt. Game có anti-cheat mức kernel, fullscreen exclusive, hoặc cách nhận phím riêng có thể khác. Test tự động chỉ kiểm trạng thái.

### Ô mật khẩu

Khi con trỏ ở ô mật khẩu, EasyKey gõ phím thô: không bỏ dấu, không Anh-Việt, không gõ tắt, không gõ nhanh, không tự viết hoa. Esc và Enter đi thẳng tới ứng dụng. Không có bước nào trong đường này chặn hook để chờ.

1. **Win32.** Ô `Edit` có `ES_PASSWORD` được nhận ra ngay.
2. **Web và Electron.** Luồng nền (COM MTA) hỏi UI Automation (`UIA_IsPasswordPropertyId`). Không được thì hỏi MSAA (`STATE_SYSTEM_PROTECTED`). Mã không có danh sách riêng cho Firefox.
3. **`_passwordStateWord`.** `PW_NORMAL`, `PW_PASSWORD`, hoặc `PW_PENDING`. Hạn chờ khi luồng bắt đầu hỏi là 60 ms (`kPasswordPendingTimeoutMs`). Trong lúc chờ, phím đầu được giữ thô. Hết hạn mà chưa có kết quả thì về `PW_NORMAL`. Bộ đếm thế hệ bỏ kết quả cũ khi focus đã đổi.
4. **Hiện hoặc ẩn mật khẩu** trên cùng một ô thì trạng thái được giữ.
5. **Đang gõ dồn** (dưới 150 ms giữa hai phím, `kPasswordTypingSuppressMs`) thì không hỏi, để ô tìm kiếm không bị chậm. Nhả chuột trong vùng web thì hỏi lại, không dày hơn 100 ms, và chờ 40 ms trước khi hỏi.

Hook chỉ đọc cờ đã có. EasyKey không đọc nội dung ô, không ghi phím, không lưu trạng thái mật khẩu theo ứng dụng. Tắt ở Nâng cao › Gõ, công tắc **Tự động gõ thô trong ô mật khẩu** (`vPasswordFieldBypass`). Phần web tắt thêm bằng `vPasswordFieldUIA = 0` trong registry. Giá trị này không có công tắc trên giao diện.

Màn hình đăng nhập Windows, hộp UAC và secure desktop nằm ngoài tầm. Ô tự vẽ, shadow DOM phức tạp, hoặc iframe khác nguồn không báo thuộc tính mật khẩu thì không nhận ra.

### Test

`Sources/EasyKey/tests` dùng dữ liệu tự tạo. Không gọi mạng, không đọc registry thật, không ghi file ngoài thư mục tạm. Sửa lỗi engine thì thêm một ca cho đúng lỗi đó.

## 8. Giao diện
Giao diện tự vẽ. Chữ hai ngôn ngữ chọn bằng `TR("tiếng Việt", "English")`, hoặc bằng cặp `_T()` trong bảng mục của `SettingsWindow`. Nhãn người dùng thấy phải lấy từ bảng đó và từ `SystemTrayHelper::menuText`, không lấy từ `EasyKeyManager::getTableCode` (hàm này không được gọi, và chuỗi bảng mã của nó khác nhãn trên giao diện).

| File | Vai trò |
|---|---|
| `FluentWindow` | Lớp cửa sổ: Mica, thanh tiêu đề, DPI, nút, công tắc, ô chọn. |
| `FluentText` | DirectWrite, font Be Vietnam Pro nhúng trong exe. |
| `FluentUi` | Màu, bo góc, kích thước dùng chung. Không chứa nhãn. Với Glass, `fillPalette` cho thẻ và nút trong suốt một phần, `fillCard` và `drawGlassEdge` vẽ viền sáng, ánh sáng và đường viền ngoài. Màu nhấn của Glass đặc (không trong suốt); **Kiểu gõ** và dòng cuối Cài đặt cũng nằm trên thẻ 86%. |
| `ThemeHelper` | Sáng/tối và màu nhấn của Windows. Bảy màu đặt sẵn, rồi **Tuỳ chỉnh**. Tên hai kiểu giao diện **Solid** và **Glass** chỉ nằm ở `getSurfaceName`, giữ tiếng Anh ở cả hai ngôn ngữ. Glass dùng nền Acrylic (`DWMSBT_TRANSIENTWINDOW`) thay cho Mica. |
| `SettingsWindow` | Cửa sổ Cài đặt. Danh sách mục khai báo ở đầu file. |
| `FlyoutWindow` | Popup khi chuyển chế độ. `isFullScreenBusy` không vẽ khi `SHQueryUserNotificationState` trả về `QUNS_BUSY`, `QUNS_RUNNING_D3D_FULL_SCREEN` hoặc `QUNS_PRESENTATION_MODE`. |
| `MessageWindow` | Hộp thoại hỏi và thông báo. |
| `SystemTrayHelper`, `TrayGlyph` | Biểu tượng khay (chữ `V` trên khối đặc, chữ `EV` trên cùng khối cho Anh-Việt, chữ `E`) và menu chuột phải. Có bản mới thì vẽ mũi tên xanh. Với Glass (không phải Tương phản cao), `shadeTrayGlass` vẽ khối kính mờ 86% có viền sáng; chữ giữ màu đặc. |
| `AboutWindow`, `MacroWindow`, `ConvertToolWindow` | Giới thiệu, **Bảng gõ tắt**, **Chuyển mã**. |

**CP 1258** luôn có trong **Bảng mã khi gõ**. Menu khay › **Bảng mã** chỉ thêm **CP 1258** khi bảng mã đang dùng là mã đó.

## 9. Lưu cài đặt
- Mọi cài đặt ở `HKCU\Software\EasyKey Legacy`. Mỗi tuỳ chọn là `REG_DWORD` cùng tên biến, đọc bằng `APP_GET_DATA`, ghi bằng `APP_SET_DATA`.
- Dữ liệu nhị phân: `macroData` (bảng gõ tắt), `smartSwitchKey` (nhớ theo ứng dụng). `gameApps` và `disabledDefaultGames` là tên exe, mỗi dòng một tên.
- Lần đầu chạy, nếu có `HKCU\Software\TuyenMai\OpenKey`, EasyKey chép sang.
- **Chạy cùng Windows**: giá trị `EasyKey Legacy` trong `HKCU\...\CurrentVersion\Run`. Khi bật thêm **Chạy với quyền Admin**, tiến trình khởi động không nâng quyền rồi tự khởi động lại với quyền Admin sau khi xác minh chữ ký; tác vụ đăng nhập nâng quyền của bản cũ bị xoá ở lần chạy nâng quyền đầu tiên, chậm nhất là lần đăng nhập kế tiếp.
- **Gỡ EasyKey Legacy khỏi Windows** xoá khoá `HKCU\Software\EasyKey Legacy` (gồm bảng gõ tắt), mục chạy cùng Windows và lối tắt trên màn hình nền.
- **Bản sao cho EasyKey mới**: `SettingsExporter` ghi `%LOCALAPPDATA%\EasyKey Legacy\settings-export.json` lúc mở và khi một cài đặt được lưu, trễ nhiều nhất 30 giây, trên một luồng riêng. Định dạng trung lập nằm ở `app-core/SettingsExport.h`: khoá nào không đúng nghĩa thì bỏ ra. Nội dung không đổi thì không ghi; ghi ra file tạm rồi đổi tên. `OwnFolderFile` hỏi Windows file đang mở thật sự nằm ở đâu trước khi ghi, nên khi chạy quyền Admin, một junction đặt sẵn không dẫn file đi nơi khác được. `update.log` cũng ghi theo cách này. Gỡ EasyKey Legacy khỏi Windows cũng xoá file này.
- **Đưa mọi cài đặt về mặc định** không xoá `macroData`.
- `vSurfaceStyle`: 0 **Solid**, 1 **Glass**. Thẻ Glass có một độ đục cố định 86% (không có công tắc); chữ phụ Glass (`#57575C` sáng, `#CCCCD1` tối) đạt 4,5:1 trên thẻ, kể cả trên rãnh của thanh chọn, với mọi hình nền. Về 0 khi đưa về mặc định.

## 10. Cập nhật
`Updater.cpp` chạy ở luồng riêng.

1. Đọc `version.json`, trường `latestWinVersion.versionName`, rồi so với bản đang chạy. Thử `raw.githubusercontent.com/iamcino/EasyKey-Legacy/master/version.json` trước, không được thì `gitlab.com/cino-group/easykey-legacy/-/raw/master/version.json`. Lần kiểm tra lỗi được lặp lại sau 1, 5 và 30 phút. Kiểm tra lúc khởi động và mỗi 6 giờ nếu **Tự kiểm tra bản mới** đang bật (`UPDATE_CHECK_INTERVAL`).
2. Người dùng bấm **Cập nhật** thì tải `EasyKey-Legacy.exe.sha256` và `EasyKey-Legacy.exe` từ host đã trả lời lần kiểm tra, không có thì thử tên `EasyKey.exe` (`RELEASE_EXE_NAMES`). Mỗi bản phát hành đăng cùng một file dưới cả hai tên, vì các bản đến 1.6.6 chỉ biết `EasyKey.exe`: không được bỏ file đó. File mã kiểm tra có dạng `<64 ký tự hex>  <tên file>`. Từ chối nếu SHA-256 không khớp hoặc file không bắt đầu bằng `MZ`. Lỗi tải, sai mã kiểm tra hay sai chữ ký đều chuyển sang host còn lại, tối đa ba lượt (`app-core/UpdateAttempts.h`). Mỗi lỗi ghi một dòng vào `%LOCALAPPDATA%\EasyKey Legacy\update.log`.
3. Ghi `EasyKey.new.<ngẫu nhiên>.exe` bằng `CREATE_NEW` và giữ handle khoá ghi và xoá. `UpdateSignature.cpp` kiểm tra chữ ký trên chính handle đó: một chữ ký SHA-256, chứng chỉ trùng từng byte với `docs/signing/EasyKey-codesign.cer` đã nhúng, chain dựng trong bộ nhớ chỉ tin chứng chỉ đó, và bắt buộc có timestamp RFC 3161 mà Windows tin. Sai thì xoá file. SHA-256 chỉ bắt file tải hỏng. Chữ ký chặn file bị tráo.
4. Đổi tên file đang chạy thành `EasyKey.old.exe`, rồi đặt cho file mới đúng tên file đang chạy, bằng handle đã kiểm tra. File sao lưu cũ còn bị khoá thì dùng tên chưa có ai giữ, `EasyKey.old.1.exe` trở đi (`moveRunningExeAside`). Lỗi, file mới bị phần mềm diệt virus lấy mất, hoặc file nằm ở chỗ đó không qua được bước kiểm tra, thì trả lại tên cũ (`putBackupBack`). Thoát EasyKey thì chờ bước này xong.
5. Gỡ hook, chạy bản mới với `--updated` từ đường dẫn thật của file đã kiểm tra (`verifiedImagePath`, nên đổi hướng một junction không có tác dụng gì), rồi thoát. Bản mới chờ tiến trình cũ thoát, quá 30 giây thì đóng nó nếu nó chạy từ cùng thư mục. Sau khi engine và khay đã chạy, một luồng nền xoá các file `EasyKey.old*.exe` và file `EasyKey.new.<ngẫu nhiên>.exe` bị bỏ lại, thử tối đa 120 lần, mỗi lần cách 500 ms. Còn khoá thì để lần khởi động sau.
6. File chương trình còn tên `EasyKey.exe` thì được đổi thành `EasyKey Legacy.exe` trong cùng thư mục, trước khi gắn hook (`EasyKeyHelper::takeLegacyFileName`). Giá trị Run và lối tắt đang trỏ vào tên cũ được sửa ngay. Không đè lên file `EasyKey Legacy.exe` có sẵn, không đổi khi tiến trình đang được UAC nâng quyền (có thể là tài khoản khác), và nếu không đổi được thì chạy tiếp với tên cũ rồi thử lại lần sau.
7. Khi khoá gỡ cài đặt của EasyKey mới xuất hiện mà người dùng chưa từng trả lời, Legacy hỏi một lần mỗi lượt chạy: dùng EasyKey mới hay ở lại (`AppDelegate::askWhichToUse`, `app-core/MoveOffer.h`). Câu hỏi này không phụ thuộc công tắc `moveOffer` trong `version.json`.

## 11. Build và phát hành
- `EasyKey.vcxproj` đặt `PlatformToolset` là `v145` và `LanguageStandard` là `stdcpp23`. Chỉ `Release|x64` được phát hành. Visual Studio 2022 dùng toolset v143, không build được cây này. Chi tiết lệnh ở [BUILD](BUILD.md).
- GitHub (`.github/workflows/msbuild.yml`): pull request vào `master` chỉ chạy những gì liên quan tới các file đã đổi (`tools/ci_changes.py`): test engine trên Windows và trên Linux với ASan/UBSan, build x64 kèm artifact `EasyKey`, test công cụ phát hành. Lần chạy phát hành so với bản phát hành trước và luôn build.
- Phát hành trên GitHub: chạy tay workflow MSBuild trên `master`. Push tag không tạo bản phát hành. Lần chạy tay tự tạo tag theo `versionName`. Workflow build, ký Authenticode bằng ECDSA P-256 (`tools/signing/sign.py`), timestamp RFC 3161, đối chiếu thumbprint với `docs/signing/EasyKey-codesign.cer`, ghi `signature.json`, tính `EasyKey.exe.sha256` sau khi ký, đóng zip, tạo chứng thực nguồn gốc và trang phát hành.
- GitLab (`.gitlab-ci.yml`): GitLab là bản mirror. Pipeline chỉ có job `mirror-integrity`, báo lỗi khi đầu `master` trên GitLab khác đầu `master` trên GitHub. Pipeline GitLab không test, không build và không phát hành.
- Phát hành trên GitLab: chạy tay `python tools\release-gitlab.py` trên máy Windows. `-FromGitHub` tải đúng các file của bản GitHub và đăng nguyên các file đó lên GitLab. Workflow MSBuild chỉ chạy script này ở chế độ `-DryRun` để kiểm tra đóng gói. Token đọc từ `GITLAB_TOKEN` hoặc `%LOCALAPPDATA%\EasyKey-signing\gitlab-token.clixml`.
- Bản đang chạy đọc `version.json` trên `master`. Chỉ đổi `versionName` khi bản phát hành tương ứng sắp có.

## 12. Bản đồ mã nguồn
```
Sources/EasyKey/
├── engine/                 gõ tiếng Việt, Anh-Việt, chuyển mã
├── app-core/               GameModeState, DefaultGames, CandidateScore,
│                           PasswordState, VersionInfo
├── tests/                  CMake
└── win32/EasyKey/
    ├── EasyKey.sln
    └── EasyKey/
        ├── main.cpp            điểm vào, tự chạy lại quyền Admin nếu được bật
        ├── AppDelegate         vòng đời, hẹn giờ, lần chạy đầu
        ├── EasyKey.cpp         hook, gửi phím, theo dõi hook
        ├── SystemTrayHelper    menu khay
        ├── SettingsWindow      Cài đặt
        ├── Updater             tự cập nhật
        ├── UpdateSignature     kiểm chữ ký bản tải về
        └── fonts/              Be Vietnam Pro, nhúng vào exe
docs/                       tài liệu, ảnh, chứng chỉ công khai
tools/                      ký số, phát hành, danh sách từ Anh-Việt
version.json                versionName và versionCode bản mới nhất
```

Toàn bộ dự án là GPL-3.0. Các file giao diện viết mới (`Fluent*`, `FlyoutWindow`, `MessageWindow`, `ThemeHelper`, `TrayGlyph`, `Updater`) còn được cấp MIT, ghi ở dòng `SPDX-License-Identifier` đầu file.

## 13. Giới hạn đã biết
- **Hook thay vì TSF.** Xoá rồi gửi lại có thể lộ với trang luyện gõ và với game tự theo dõi từng phím. Đổi lại không có ô ENG/VIE. TSF không nằm trong bản này.
- **Ứng dụng quyền Admin** chỉ nhận phím khi EasyKey cũng chạy quyền Admin.
- **Chứng chỉ tự cấp.** Trình cập nhật ghim đúng chứng chỉ trong `docs/signing/EasyKey-codesign.cer`. Thumbprint SHA-1 là `073FF7FEF09B3E51C8863CA5B2168A79D396976A`. Chứng chỉ hết hạn `2028-11-02T06:53:24Z`. Vì chưa phải chứng chỉ thương mại, SmartScreen vẫn có thể báo "Unknown publisher".
- **Chỉ Windows x64.** Không có bản x86, ARM64, macOS hay Linux.
