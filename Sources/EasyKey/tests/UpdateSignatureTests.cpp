/*----------------------------------------------------------
EasyKey - Vietnamese input for Windows 11.
Copyright (C) 2026 Cino

SPDX-License-Identifier: GPL-3.0-only OR MIT

This file was written for EasyKey and holds no OpenKey code.
Inside EasyKey it is used under the GNU GPL version 3, like
the rest of the program. On its own you may also use it under
the MIT license, see LICENSES/MIT.txt.
-----------------------------------------------------------*/
#include <windows.h>
#include <wincrypt.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../win32/EasyKey/EasyKey/UpdateSignature.h"

static int failures = 0, total = 0;
static void check(bool ok, const char* label) {
    ++total;
    if (!ok) {
        ++failures;
        std::printf("FAIL [%s]\n", label);
    }
}

// A locally installed, Microsoft-signed SDK executable is the positive
// fixture. Tests only: production pins the committed EasyKey DER resource.
static std::vector<BYTE> signerCertificate(const std::wstring& path) {
    HCERTSTORE store = nullptr;
    HCRYPTMSG message = nullptr;
    std::vector<BYTE> der;
    if (!CryptQueryObject(CERT_QUERY_OBJECT_FILE, path.c_str(),
        CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED_EMBED, CERT_QUERY_FORMAT_FLAG_BINARY,
        0, nullptr, nullptr, nullptr, &store, &message, nullptr))
        return der;
    DWORD size = 0;
    if (CryptMsgGetParam(message, CMSG_SIGNER_INFO_PARAM, 0, nullptr, &size)) {
        std::vector<BYTE> buffer(size);
        if (CryptMsgGetParam(message, CMSG_SIGNER_INFO_PARAM, 0, buffer.data(), &size)) {
            const auto signer = reinterpret_cast<PCMSG_SIGNER_INFO>(buffer.data());
            CERT_INFO info = {};
            info.Issuer = signer->Issuer;
            info.SerialNumber = signer->SerialNumber;
            PCCERT_CONTEXT cert = CertFindCertificateInStore(store, X509_ASN_ENCODING |
                PKCS_7_ASN_ENCODING, 0, CERT_FIND_SUBJECT_CERT, &info, nullptr);
            if (cert) {
                der.assign(cert->pbCertEncoded, cert->pbCertEncoded + cert->cbCertEncoded);
                CertFreeCertificateContext(cert);
            }
        }
    }
    CryptMsgClose(message);
    CertCloseStore(store, 0);
    return der;
}

static bool verify(const std::wstring& path, const std::vector<BYTE>& pin) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool ok = verifyUpdateSignature(path, file, pin.data(), static_cast<DWORD>(pin.size()));
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return ok;
}

// the long form of a path, without 8.3 names
static std::wstring realPath(const std::wstring& path) {
    wchar_t text[MAX_PATH] = {};
    const DWORD length = GetLongPathNameW(path.c_str(), text, MAX_PATH);
    return length > 0 && length < MAX_PATH ? text : path;
}

int wmain(int argc, wchar_t** argv) {
    for (int i = 1; i < argc; ++i)
        if (std::wcscmp(argv[i], L"--relaunch-probe") == 0)
            return 0;
    if (argc != 2 && argc != 3) {
        std::printf("Usage: UpdateSignatureTests <timestamped signed SDK executable> [EasyKey.exe signed by the release]\n");
        return 1;
    }
    const std::wstring fixture = argv[1];
    const auto pin = signerCertificate(fixture);
    check(!pin.empty(), "signed fixture certificate available");
    if (pin.empty()) return 1;
    check(verify(fixture, pin), "valid timestamped SHA-256 signature and matching pin");
    check(!verify(fixture, {}), "missing pin rejected");
    check(!verify(fixture, {1, 2, 3}), "invalid DER pin rejected");
    check(!verify(L"missing-updater-signature-fixture.exe", pin), "missing file rejected");
    wchar_t self[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    check(!verify(self, pin), "unsigned executable rejected");

    // The committed publisher certificate must reject a valid Microsoft signer.
    HANDLE publicCert = CreateFileW(EASYKEY_PUBLIC_CERT, GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(publicCert != INVALID_HANDLE_VALUE, "EasyKey public pin available");
    if (publicCert != INVALID_HANDLE_VALUE) {
        std::vector<BYTE> easyKeyPin(GetFileSize(publicCert, nullptr));
        DWORD read = 0;
        bool loaded = ReadFile(publicCert, easyKeyPin.data(), static_cast<DWORD>(easyKeyPin.size()), &read, nullptr) != FALSE;
        CloseHandle(publicCert);
        check(loaded && read == easyKeyPin.size() && !verify(fixture, easyKeyPin),
            "valid signature from wrong publisher rejected");
        // Acceptance: the exe the release job just signed passes the exact check the
        // updater runs, on a runner that has never trusted the EasyKey certificate.
        if (argc == 3) {
            check(loaded && verify(argv[2], easyKeyPin), "release-signed EasyKey.exe accepted with the EasyKey pin");
            check(!verify(argv[2], pin), "release-signed EasyKey.exe rejected with another pin");
        }
    }

    wchar_t temp[MAX_PATH] = {}, copy[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    check(GetTempFileNameW(temp, L"eks", 0, copy) != 0, "temporary fixture created");
    bool copied = CopyFileW(fixture.c_str(), copy, FALSE) != FALSE;
    check(copied, "signed fixture copied");
    if (copied) {
        HANDLE held = CreateFileW(copy, GENERIC_READ | GENERIC_WRITE | DELETE,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        check(held != INVALID_HANDLE_VALUE, "staged file handle opened");
        if (held != INVALID_HANDLE_VALUE) {
            check(verifyUpdateSignature(copy, held, pin.data(), static_cast<DWORD>(pin.size())),
                "signature verification works with updater's held handle");
            HANDLE writer = CreateFileW(copy, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
                FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            check(writer == INVALID_HANDLE_VALUE, "staging lock denies concurrent writes");
            if (writer != INVALID_HANDLE_VALUE) CloseHandle(writer);
            check(!DeleteFileW(copy), "staging lock denies deletion");
            const std::wstring movedPath = std::wstring(copy) + L".moved";
            check(!MoveFileExW(copy, movedPath.c_str(), MOVEFILE_REPLACE_EXISTING),
                "staging lock denies rename by another opener");
            HANDLE writerDeleter = CreateFileW(copy, GENERIC_WRITE | DELETE, FILE_SHARE_READ |
                FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            check(writerDeleter == INVALID_HANDLE_VALUE, "staging lock denies write+delete open");
            if (writerDeleter != INVALID_HANDLE_VALUE) CloseHandle(writerDeleter);

            // Rename using the held handle, exactly the OS operation required to
            // install without reopening the already verified path.
            const std::wstring renamed = std::wstring(copy) + L".exe";
            DWORD bytes = static_cast<DWORD>(renamed.size() * sizeof(wchar_t));
            // sized like the updater's buffer, with room for a terminating null:
            // newer Windows rejects a FILE_RENAME_INFO without it
            std::vector<BYTE> renameBuffer(offsetof(FILE_RENAME_INFO, FileName) + bytes + sizeof(wchar_t));
            auto info = reinterpret_cast<FILE_RENAME_INFO*>(renameBuffer.data());
            info->FileNameLength = bytes;
            std::memcpy(info->FileName, renamed.data(), bytes);
            bool moved = SetFileInformationByHandle(held, FileRenameInfo, info,
                static_cast<DWORD>(renameBuffer.size())) != FALSE;
            if (!moved)
                std::printf("rename by handle failed, error %lu\n", GetLastError());
            check(moved, "verified locked file can be renamed by its handle");
            check(moved && verifyUpdateSignature(renamed, held, pin.data(), static_cast<DWORD>(pin.size())),
                "renamed locked file still verifies");
            // Offset 512 is in the PE's hashed content, outside its checksum and
            // certificate directory. Flip a byte while retaining the signature.
            BYTE byteVal = 0;
            DWORD read = 0, written = 0;
            SetFilePointer(held, 512, nullptr, FILE_BEGIN);
            bool readOk = ReadFile(held, &byteVal, 1, &read, nullptr) && read == 1;
            byteVal ^= 1;
            SetFilePointer(held, 512, nullptr, FILE_BEGIN);
            bool changed = readOk && WriteFile(held, &byteVal, 1, &written, nullptr) && written == 1;
            FlushFileBuffers(held);
            SetFilePointer(held, 0, nullptr, FILE_BEGIN);
            check(changed && !verifyUpdateSignature(moved ? renamed : copy, held, pin.data(), static_cast<DWORD>(pin.size())),
                "tampered executable rejected even with matching signer certificate");
            CloseHandle(held);
            if (moved) DeleteFileW(renamed.c_str());

            // openVerifiedImage: the elevation path opens share-read, verifies,
            // and keeps the handle so nothing can swap the file before exec.
            HANDLE verified = INVALID_HANDLE_VALUE;
            check(CopyFileW(fixture.c_str(), copy, FALSE) != FALSE, "fixture copied for elevation check");
            check(openVerifiedImage(copy, pin.data(), static_cast<DWORD>(pin.size()), verified),
                "openVerifiedImage accepts the signed fixture");
            check(verified != INVALID_HANDLE_VALUE, "openVerifiedImage returns the held handle");
            if (verified != INVALID_HANDLE_VALUE) {
                check(verifiedImagePath(verified, copy) == copy || _wcsicmp(verifiedImagePath(verified, copy).c_str(), realPath(copy).c_str()) == 0,
                    "a file without a junction keeps its path");
                // the folder is a junction that is pointed elsewhere after the check
                const std::wstring link = std::wstring(copy) + L".link";
                const std::wstring whole = realPath(copy);
                const size_t slash = whole.find_last_of(L'\\');
                const std::wstring folder = whole.substr(0, slash), leaf = whole.substr(slash + 1);
                if (_wsystem((L"mklink /J \"" + link + L"\" \"" + folder + L"\" >nul").c_str()) == 0) {
                    HANDLE through = INVALID_HANDLE_VALUE;
                    check(openVerifiedImage(link + L"\\" + leaf, pin.data(), static_cast<DWORD>(pin.size()), through),
                        "a signed file is verified through a junction");
                    if (through != INVALID_HANDLE_VALUE) {
                        RemoveDirectoryW(link.c_str());
                        check(_wcsicmp(verifiedImagePath(through, link + L"\\" + leaf).c_str(), whole.c_str()) == 0,
                            "the verified file is started from where it is, not through the junction");
                        CloseHandle(through);
                    }
                    RemoveDirectoryW(link.c_str());
                } else {
                    check(false, "junction made");
                }
                check(!MoveFileExW(copy, movedPath.c_str(), MOVEFILE_REPLACE_EXISTING),
                    "elevation handle denies rename before exec");
                CloseHandle(verified);
            }
            check(MoveFileExW(copy, movedPath.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE,
                "rename works again after the elevation handle closes");
            DeleteFileW(movedPath.c_str());
        }
    }

    // Changing an unsigned attribute's OID leaves the primary code signature
    // intact but removes the recognized RFC 3161 timestamp. Search only inside
    // the PE certificate table, which Authenticode excludes from the file hash.
    if (CopyFileW(fixture.c_str(), copy, FALSE)) {
        HANDLE file = CreateFileW(copy, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        bool changedTimestamp = false;
        if (file != INVALID_HANDLE_VALUE) {
            DWORD size = GetFileSize(file, nullptr), read = 0;
            std::vector<BYTE> data(size);
            if (ReadFile(file, data.data(), size, &read, nullptr) && read == size &&
                size > sizeof(IMAGE_DOS_HEADER)) {
                IMAGE_DOS_HEADER dos = {};
                std::memcpy(&dos, data.data(), sizeof(dos));
                if (dos.e_lfanew > 0 && static_cast<size_t>(dos.e_lfanew) + sizeof(IMAGE_NT_HEADERS64) <= data.size()) {
                    IMAGE_NT_HEADERS64 nt = {};
                    std::memcpy(&nt, data.data() + dos.e_lfanew, sizeof(nt));
                    const auto table = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY];
                    const BYTE oid[] = {0x06, 0x0a, 0x2b, 0x06, 0x01, 0x04, 0x01, 0x82, 0x37, 0x03, 0x03, 0x01};
                    const size_t end = static_cast<size_t>(table.VirtualAddress) + table.Size;
                    if (end <= data.size()) {
                        for (size_t pos = table.VirtualAddress; pos + sizeof(oid) <= end; ++pos) {
                            if (std::memcmp(data.data() + pos, oid, sizeof(oid)) == 0) {
                                data[pos + sizeof(oid) - 1] = 0x7f;
                                changedTimestamp = true;
                            }
                        }
                    }
                }
                if (changedTimestamp) {
                    DWORD written = 0;
                    SetFilePointer(file, 0, nullptr, FILE_BEGIN);
                    changedTimestamp = WriteFile(file, data.data(), size, &written, nullptr) && written == size;
                }
            }
            CloseHandle(file);
        }
        check(changedTimestamp && !verify(copy, pin), "missing recognized RFC 3161 timestamp rejected");
    } else {
        check(false, "timestamp fixture copied");
    }
    DeleteFileW(copy);

    // Relaunch mechanism (1.2.5 hotfix characterization): install() holds the
    // staged exe open with write access while restartAs calls CreateProcess.
    // Windows refuses to create an image section on a write-held file, so the
    // relaunch fails and the old process exits into nothing. This block pins
    // that mechanism; the reopen assertions land with the fix.
    {
        wchar_t self[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        wchar_t probe[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, probe);
        wcscat_s(probe, L"EasyKey-relaunch-probe.exe");
        DeleteFileW(probe);
        check(CopyFileW(self, probe, FALSE) != FALSE, "relaunch probe staged");
        HANDLE held = CreateFileW(probe, GENERIC_READ | GENERIC_WRITE | DELETE,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        check(held != INVALID_HANDLE_VALUE, "relaunch probe held like install()");
        auto tryLaunch = [&]() {
            STARTUPINFOW si = { sizeof(si) };
            PROCESS_INFORMATION pi = {};
            std::wstring cmd = std::wstring(L"\"") + probe + L"\" --relaunch-probe";
            std::vector<wchar_t> mutableCmd(cmd.begin(), cmd.end());
            mutableCmd.push_back(L'\0');
            BOOL ok = CreateProcessW(probe, mutableCmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi);
            if (!ok)
                return false;
            WaitForSingleObject(pi.hProcess, 10000);
            DWORD code = 1;
            GetExitCodeProcess(pi.hProcess, &code);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return code == 0;
        };
        check(!tryLaunch(), "write-held exe cannot be launched (defect mechanism)");
        CloseHandle(held);
        //the fix sequence: reopen read-only, bind identity by content,
        //launch under the read hold
        auto heldMatches = [&](HANDLE file) {
            LARGE_INTEGER size = {};
            if (!GetFileSizeEx(file, &size))
                return false;
            std::vector<BYTE> staged(size.QuadPart), actual(size.QuadPart);
            DWORD read = 0;
            LARGE_INTEGER beginning = {};
            if (!SetFilePointerEx(file, beginning, nullptr, FILE_BEGIN) || !ReadFile(file, actual.data(), (DWORD)actual.size(), &read, nullptr) || read != actual.size())
                return false;
            HANDLE selfFile = CreateFileW(self, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            bool ok = selfFile != INVALID_HANDLE_VALUE && ReadFile(selfFile, staged.data(), (DWORD)staged.size(), &read, nullptr) && read == staged.size() && staged == actual;
            if (selfFile != INVALID_HANDLE_VALUE)
                CloseHandle(selfFile);
            return ok;
        };
        HANDLE reopened = CreateFileW(probe, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        check(reopened != INVALID_HANDLE_VALUE, "probe reopened read-only");
        check(reopened != INVALID_HANDLE_VALUE && heldMatches(reopened), "reopened probe matches staged bytes");
        check(tryLaunch(), "read-held exe launches (fix)");
        HANDLE writer = CreateFileW(probe, GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        check(writer == INVALID_HANDLE_VALUE, "read hold still denies writers");
        if (writer != INVALID_HANDLE_VALUE)
            CloseHandle(writer);
        check(DeleteFileW(probe) == FALSE, "read hold still denies delete");
        if (reopened != INVALID_HANDLE_VALUE)
            CloseHandle(reopened);
        //gap swap: different bytes at the path must fail the identity bind
        HANDLE swapFile = CreateFileW(probe, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD written = 0;
        SetFilePointer(swapFile, 64, nullptr, FILE_BEGIN);
        WriteFile(swapFile, "ZZZZ", 4, &written, nullptr);
        CloseHandle(swapFile);
        HANDLE swapped = CreateFileW(probe, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        check(swapped != INVALID_HANDLE_VALUE && !heldMatches(swapped), "gap swap fails the identity bind");
        if (swapped != INVALID_HANDLE_VALUE)
            CloseHandle(swapped);
        DeleteFileW(probe);
        check(CopyFileW(self, probe, FALSE) != FALSE, "relaunch probe restaged");
        check(tryLaunch(), "unheld exe launches (control)");
        DeleteFileW(probe);
    }
    std::printf("%d/%d updater signature tests passed\n", total - failures, total);
    return failures ? 1 : 0;
}
