# Tự build EasyKey

**Tiếng Việt** · [English](BUILD.en.md)

Bạn có thể tự build EasyKey thay vì tải bản phát hành. Cách chương trình chạy nằm ở [tài liệu thiết kế](DESIGN.md).

**Build trên máy**

1. Cài Visual Studio có workload **Desktop development with C++** và toolset **v145**. `EasyKey.vcxproj` đặt `PlatformToolset` là `v145` và `LanguageStandard` là `stdcpp23`. Visual Studio 2022 chỉ có toolset v143, nên bản đó không build được cây mã này. Visual Studio 2026 có toolset này.
2. Lấy mã: `git clone https://github.com/iamcino/EasyKey-Legacy.git`, hoặc Code › Download ZIP trên GitHub.
3. Mở `Sources/EasyKey/win32/EasyKey/EasyKey.sln`. Chọn cấu hình `Release` và nền `x64`, rồi Build › Build Solution.
4. File chạy nằm ở `Sources/EasyKey/win32/EasyKey/x64/Release/EasyKey.exe`.

Hoặc, trong Developer PowerShell của bản Visual Studio đó:

```
msbuild Sources\EasyKey\win32\EasyKey\EasyKey.sln -p:Configuration=Release -p:Platform=x64
```

**Build trên GitHub, không cần cài Visual Studio**

Fork repo. Mở pull request vào nhánh `master` của fork, workflow MSBuild sẽ chỉ chạy những gì liên quan tới phần vừa đổi: sửa engine thì chạy test engine (Windows, và Linux với ASan/UBSan), sửa ứng dụng thì build `EasyKey.exe`, sửa tài liệu thì không build. Bảng phân chia nằm trong `tools/ci_changes.py`. Vào tab Actions, mở lần chạy, tải artifact tên `EasyKey`.

Push tag không tạo bản phát hành. Bản phát hành chỉ được tạo khi chạy tay workflow trên `master`: Actions › MSBuild › Run workflow. Lần chạy đó tự tạo tag theo `versionName` trong `version.json` (hiện là `1.5.1`) rồi đăng bản phát hành. Bản phát hành được ký. Artifact của một lần build thường thì không ký.

**Chạy test engine**

Cần [CMake](https://cmake.org) và một trình biên dịch C++. Lệnh này chạy được trên Windows và Linux:

```
cmake -S Sources/EasyKey/tests -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

File tự build không có chữ ký của bản phát hành, nên có thể gặp cảnh báo như mục [Cảnh báo của Windows](../README.md#cảnh-báo-của-windows).
