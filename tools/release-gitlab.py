#!/usr/bin/env python3
# Builds, signs and publishes an EasyKey release on GitLab, the same way the GitHub MSBuild
# workflow does: signed EasyKey.exe, zip, .sha256 files, SHA256SUMS.txt, the public certificate,
# signature.json and release notes taken from both changelogs (Vietnamese first).
#
# Run it on a Windows machine with Visual Studio 2026 Build Tools (MSVC 14.52, toolset v145) and the Windows SDK.
# The release is built from a clean temporary worktree of -Ref, so your own checkout is not touched.
#
# Signing, first match wins:
#   1. the pinned EasyKey certificate in Cert:\CurrentUser\My
#   2. <repo>\.signing\EasyKey-codesign.pfx with the DPAPI password file made by new-cert.py
#   3. -PfxPath (you are asked for the password)
#
# GitLab access: a token limited to this project (Packages and Registry, Releases, Repository),
# read from GITLAB_TOKEN, from %LOCALAPPDATA%\EasyKey-signing\gitlab-token.clixml (DPAPI-protected),
# or asked for when the script starts. The script never writes it anywhere.
#
# Same files on both sites: after the GitHub workflow has published a release, -FromGitHub
# downloads that release's files (VirusTotal report included) and publishes exactly those on
# GitLab instead of building again. -AssetsDir does the same from a folder you already have.
# Either way EasyKey.exe must carry the pinned signature and match SHA256SUMS.txt.
#
# -DryRun performs build, sign, updater signature verification, packaging and notes gates,
# prints asset sizes/hashes, then returns before any upload, release or tag creation.
# -DryRun -UnsignedExe <path> reuses a CI build and skips signing and signature checks
# on GitHub where no GitLab PFX is available; the same packaging code runs for real.
# SPDX-License-Identifier: GPL-3.0-only OR MIT

import ctypes
import getpass
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
import uuid
import xml.etree.ElementTree as ET
import zipfile

from signing.common import (
    find_cert,
    free_cert,
    get_signtool,
    load_cert,
    read_password,
    store_close,
    store_open,
    thumbprint,
)


def parse_args(argv):
    values = {
        "repo": str(Path(__file__).resolve().parents[1]),
        "ref": "master",
        "project": os.environ.get("CI_PROJECT_PATH") or "cino-group/easykey-legacy",
        "gitlab": os.environ.get("CI_SERVER_URL") or "https://gitlab.com",
        "pfxpath": None,
        "fromgithub": False,
        "assetsdir": None,
        "skipupdatercheck": False,
        "dryrun": False,
        "unsignedexe": None,
    }
    value_keys = {"repo", "ref", "project", "gitlab", "pfxpath", "assetsdir", "unsignedexe"}
    switch_keys = {"fromgithub", "skipupdatercheck", "dryrun"}
    i = 0
    while i < len(argv):
        arg = argv[i]
        low = arg.lower()
        if low in ("-h", "-?", "--help"):
            print("Usage: release-gitlab.py [-Repo <dir>] [-Ref <ref>] [-Project <group/project>] [-GitLab <url>] [-PfxPath <file>] [-FromGitHub] [-AssetsDir <dir>] [-SkipUpdaterCheck] [-DryRun] [-UnsignedExe <file>]")
            raise SystemExit(0)
        matched = False
        for key in switch_keys:
            if low in ("-" + key, "--" + key):
                values[key] = True
                matched = True
                break
        if not matched:
            for key in value_keys:
                name = "-" + key
                value_found = False
                if low == name or low == "-" + name:
                    i += 1
                    if i >= len(argv):
                        raise ValueError(f"Missing value for {arg}")
                    values[key] = argv[i]
                    value_found = True
                else:
                    for sep in (":", "="):
                        prefix = name + sep
                        if low.startswith(prefix) or low.startswith("-" + prefix):
                            values[key] = arg[len(prefix) + (1 if low.startswith("--") else 0):]
                            value_found = True
                            break
                if value_found:
                    matched = True
                    break
        if not matched:
            raise ValueError(f"Unknown argument: {arg}")
        i += 1
    return values


def step(text):
    print(f"\n== {text}", flush=True)


def run_checked(cmd, cwd=None):
    result = subprocess.run([str(x) for x in cmd], cwd=cwd)
    if result.returncode != 0:
        raise RuntimeError(f"{cmd[0]} failed with exit code {result.returncode}")
    return result


def capture_checked(cmd, cwd=None):
    result = subprocess.run([str(x) for x in cmd], cwd=cwd, capture_output=True)
    if result.returncode != 0:
        detail = (result.stdout + result.stderr).decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"{cmd[0]} failed with exit code {result.returncode}" + (f": {detail}" if detail else ""))
    return result.stdout.decode("utf-8", errors="replace")


def request_bytes(method, url, headers=None, data=None, content_type=None):
    req_headers = dict(headers or {})
    if content_type:
        req_headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=data, headers=req_headers, method=method)
    with urllib.request.urlopen(req) as response:
        return response.read()


def request_json(method, url, headers=None, data=None, content_type=None):
    raw = request_bytes(method, url, headers, data, content_type)
    if not raw:
        return None
    return json.loads(raw.decode("utf-8"))


def download(url, headers, dest):
    req = urllib.request.Request(url, headers=dict(headers))
    with urllib.request.urlopen(req) as response, open(dest, "wb") as out:
        shutil.copyfileobj(response, out)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def pinned_thumbprint_in(work):
    cert_path = work / "docs" / "signing" / "EasyKey-codesign.cer"
    cert = load_cert(cert_path)
    try:
        return thumbprint(cert)
    finally:
        free_cert(cert)


def cert_in_my(pin):
    store = store_open()
    try:
        cert = find_cert(store, pin)
        if cert:
            free_cert(cert)
            return True
        return False
    finally:
        store_close(store)


def get_section(path, version):
    section = []
    found = False
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        if line.startswith("## "):
            if found:
                break
            found = line == f"## {version}" or line.startswith(f"## {version} ")
        elif found:
            section.append(line)
    if not found:
        raise RuntimeError(f"{path} has no section for {version}")
    return "\n".join(section).strip()


def copy_tree_children(source, dest):
    source = Path(source)
    for child in source.iterdir():
        target = Path(dest) / child.name
        if child.is_dir():
            if target.exists():
                shutil.rmtree(target)
            shutil.copytree(child, target)
        else:
            shutil.copy2(child, target)


# the name people download; EasyKey.exe is the same file, for the updaters up to 1.6.6
LEGACY_EXE = "EasyKey-Legacy.exe"


def make_zip(exe_path, zip_path):
    # Compress-Archive in the ps1 stored the exe at the zip root, deflated.
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        zf.write(exe_path, LEGACY_EXE)


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    try:
        args = parse_args(argv)
    except ValueError as exc:
        print(str(exc), file=sys.stderr)
        return 1

    work = None
    repo = Path(args["repo"]).resolve()
    original_cwd = Path.cwd()
    try:
        unsigned_exe = args["unsignedexe"]
        if unsigned_exe:
            if not args["dryrun"] or args["fromgithub"] or args["assetsdir"]:
                raise RuntimeError("-UnsignedExe requires -DryRun and cannot mirror assets")
            unsigned_exe = str(Path(unsigned_exe).resolve(strict=True))

        project_id = urllib.parse.quote(args["project"], safe="")
        api = f"{args['gitlab']}/api/v4/projects/{project_id}"

        token = os.environ.get("GITLAB_TOKEN")
        token_file = Path(os.environ.get("LOCALAPPDATA", "")) / "EasyKey-signing" / "gitlab-token.clixml"
        if not token and token_file.is_file():
            token = read_password(token_file)
        headers = {"PRIVATE-TOKEN": token} if token else {"PRIVATE-TOKEN": None}
        if not token and os.environ.get("CI_JOB_TOKEN"):
            headers = {"JOB-TOKEN": os.environ["CI_JOB_TOKEN"]}
        elif not token and not args["dryrun"]:
            token = getpass.getpass("GitLab access token (scope: api): ")
            headers = {"PRIVATE-TOKEN": token}

        step(f"Preparing a clean copy of {args['ref']}")
        refspec = args["ref"] + "^{commit}"
        result = subprocess.run(["git", "-C", str(repo), "rev-parse", "--verify", refspec], capture_output=True)
        if result.returncode != 0:
            raise RuntimeError(f"Unknown ref {args['ref']}")
        commit = result.stdout.decode("utf-8", errors="replace").strip()
        temp_root = Path(os.environ.get("TEMP") or os.environ.get("TMP") or os.getcwd())
        work = temp_root / f"easykey-release-{commit[:8]}-{uuid.uuid4().hex}"
        run_checked(["git", "-C", repo, "worktree", "add", "--detach", work, commit])

        os.chdir(work)
        version = json.loads(Path("version.json").read_text(encoding="utf-8"))["latestWinVersion"]["versionName"]
        print(f"Version {version}, commit {commit}")
        if os.environ.get("CI_COMMIT_TAG") and os.environ["CI_COMMIT_TAG"] != version:
            raise RuntimeError(f"Tag {os.environ['CI_COMMIT_TAG']} does not match version.json versionName {version}")

        if not args["dryrun"]:
            exists = True
            try:
                request_json("GET", f"{api}/releases/{version}", headers)
            except Exception:
                exists = False
            if exists:
                raise RuntimeError(f"GitLab release {version} already exists. Delete it first or raise versionName.")

        step("Version and notes preflight")
        run_checked([sys.executable, "tools/check-version-consistency.py"])
        run_checked([sys.executable, "tools/release/verify_notes.py", version])

        out = work / "release-out"
        if args["fromgithub"] or args["assetsdir"]:
            out.mkdir(parents=True, exist_ok=True)
            if args["fromgithub"]:
                step(f"Downloading GitHub release {version}")
                gh_headers = {"User-Agent": "easykey-release"}
                gh = request_json("GET", f"https://api.github.com/repos/iamcino/EasyKey-Legacy/releases/tags/{version}", gh_headers)
                assets = gh.get("assets") or []
                if not assets:
                    raise RuntimeError(f"GitHub release {version} has no assets")
                for asset in assets:
                    download(asset["browser_download_url"], gh_headers, out / asset["name"])
                    print(f"  {asset['name']}")
            else:
                copy_tree_children(args["assetsdir"], out)

            step("Checking the files")
            zip_name = f"EasyKey{version}-Windows.zip"
            required = [LEGACY_EXE, LEGACY_EXE + ".sha256", "EasyKey.exe", "EasyKey.exe.sha256", zip_name, zip_name + ".sha256", "SHA256SUMS.txt", "EasyKey-codesign.cer", "version.json"]
            for req in required:
                if not (out / req).is_file():
                    raise RuntimeError(f"Missing required release asset: {req}")
            asset_ver = json.loads((out / "version.json").read_text(encoding="utf-8"))["latestWinVersion"]["versionName"]
            if asset_ver != version:
                raise RuntimeError(f"Asset version.json ({asset_ver}) does not match {version}")
            verify = subprocess.run([
                sys.executable, "tools/signing/verify.py", "-Path", str(out / "EasyKey.exe"),
                "-ExpectedThumbprint", "073FF7FEF09B3E51C8863CA5B2168A79D396976A"
            ])
            if verify.returncode != 0:
                raise RuntimeError(f"verify.py failed with exit code {verify.returncode}")
            if sha256_file(out / LEGACY_EXE) != sha256_file(out / "EasyKey.exe"):
                raise RuntimeError(f"{LEGACY_EXE} and EasyKey.exe are not the same file")
            verified_exe = False
            for line in (out / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
                if not line.strip():
                    continue
                parts = line.strip().split(None, 1)
                if len(parts) != 2:
                    continue
                hash_expected, name = parts
                name = name.lstrip("*")
                target = out / name
                if not target.is_file():
                    raise RuntimeError(f"{name} listed in SHA256SUMS.txt is missing")
                actual = sha256_file(target).lower()
                if actual != hash_expected.lower():
                    raise RuntimeError(f"{name} does not match SHA256SUMS.txt")
                if name == "EasyKey.exe":
                    verified_exe = True
                print(f"  {name} OK")
            if not verified_exe:
                raise RuntimeError("SHA256SUMS.txt does not list EasyKey.exe")
        else:
            if unsigned_exe:
                built = unsigned_exe
                print("signing skipped on GH (no GL PFX)")
            else:
                step("Building Release|x64")
                program_files_x86 = os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")
                vswhere = Path(program_files_x86) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
                result = subprocess.run([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.Component.MSBuild", "-find", r"MSBuild\**\Bin\MSBuild.exe"], capture_output=True)
                msbuild = result.stdout.decode("utf-8", errors="replace").splitlines()[0].strip() if result.stdout else ""
                if not msbuild:
                    raise RuntimeError("MSBuild not found. Install Visual Studio 2026 Build Tools (MSVC 14.52, toolset v145) with Desktop development with C++.")
                sln = r"Sources\EasyKey\win32\EasyKey\EasyKey.sln"
                run_checked([msbuild, "/m", "/nologo", "/v:minimal", "/t:Rebuild", "/p:Configuration=Release", "/p:Platform=x64", sln])
                built = r"Sources\EasyKey\win32\EasyKey\x64\Release\EasyKey.exe"

                step("Signing")
                pinned = pinned_thumbprint_in(work)
                local_pfx = repo / ".signing" / "EasyKey-codesign.pfx"
                pfx_path = args["pfxpath"]
                if cert_in_my(pinned):
                    print("Using the certificate in CurrentUser\\My")
                    run_checked([sys.executable, "tools/signing/sign.py", "-Path", built])
                else:
                    if not pfx_path and local_pfx.is_file():
                        pfx_path = str(local_pfx)
                    if not pfx_path:
                        raise RuntimeError(f"No signing key: certificate {pinned} is not in CurrentUser\\My and no PFX was given (-PfxPath).")
                    if not os.environ.get("EASYKEY_SIGN_PFX_PASSWORD"):
                        pw_file = Path(os.environ.get("LOCALAPPDATA", "")) / "EasyKey-signing" / "pfx-password.clixml"
                        if pw_file.is_file():
                            password = read_password(pw_file)
                        else:
                            password = getpass.getpass("PFX password: ")
                        os.environ["EASYKEY_SIGN_PFX_PASSWORD"] = password
                    print(f"Using {pfx_path}")
                    try:
                        run_checked([sys.executable, "tools/signing/sign.py", "-Path", built, "-PfxPath", pfx_path])
                    finally:
                        os.environ.pop("EASYKEY_SIGN_PFX_PASSWORD", None)
                run_checked([sys.executable, "tools/signing/verify.py", "-Path", built, "-JsonPath", str(work / "signature.json")])

                if not args["skipupdatercheck"]:
                    step("Checking the signature the way the updater does")
                    cmake = shutil.which("cmake")
                    if not cmake:
                        vs_root = capture_checked([str(vswhere), "-latest", "-products", "*", "-property", "installationPath"]).strip()
                        candidate = Path(vs_root) / "Common7" / "IDE" / "CommonExtensions" / "Microsoft" / "CMake" / "CMake" / "bin" / "cmake.exe"
                        if candidate.is_file():
                            cmake = str(candidate)
                    if not cmake:
                        raise RuntimeError('cmake not found. Run "winget install Kitware.CMake", open a new PowerShell and try again (or pass -SkipUpdaterCheck).')
                    run_checked([cmake, "-S", "Sources/EasyKey/tests", "-B", "build/signature-check"])
                    run_checked([cmake, "--build", "build/signature-check", "--config", "Release", "--target", "UpdateSignatureTests"])
                    run_checked([str(work / "build" / "signature-check" / "Release" / "UpdateSignatureTests.exe"), get_signtool(), str(Path(built).resolve())])

            step("Packaging")
            out.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(built, out / "EasyKey.exe")
            shutil.copyfile(built, out / LEGACY_EXE)
            if not unsigned_exe:
                shutil.copyfile(work / "signature.json", out / "signature.json")
            shutil.copyfile(work / "docs" / "signing" / "EasyKey-codesign.cer", out / "EasyKey-codesign.cer")
            shutil.copyfile(work / "version.json", out / "version.json")
            zip_name = f"EasyKey{version}-Windows.zip"
            make_zip(out / "EasyKey.exe", out / zip_name)
            hash_exe = sha256_file(out / "EasyKey.exe").lower()
            hash_zip = sha256_file(out / zip_name).lower()
            (out / "EasyKey.exe.sha256").write_bytes(f"{hash_exe}  EasyKey.exe\n".encode("utf-8"))
            (out / (LEGACY_EXE + ".sha256")).write_bytes(f"{hash_exe}  {LEGACY_EXE}\n".encode("utf-8"))
            (out / (zip_name + ".sha256")).write_bytes(f"{hash_zip}  {zip_name}\n".encode("utf-8"))
            (out / "SHA256SUMS.txt").write_bytes(f"{hash_exe}  {LEGACY_EXE}\n{hash_exe}  EasyKey.exe\n{hash_zip}  {zip_name}\n".encode("utf-8"))
            print(f"EasyKey.exe sha256 {hash_exe}")

        blob = f"{args['gitlab']}/{args['project']}/-/blob/master"
        notes = (
            get_section(work / "CHANGELOG.md", version)
            + "\n\n**English**\n\n"
            + get_section(work / "CHANGELOG.en.md", version)
            + f"\n\n[Nhật ký thay đổi]({blob}/CHANGELOG.md) · [Changelog]({blob}/CHANGELOG.en.md)\n"
        )
        (out / "release-notes.md").write_bytes(notes.encode("utf-8"))

        files = sorted(p.name for p in out.iterdir() if p.is_file() and p.name != "release-notes.md")
        if args["dryrun"]:
            step(f"Dry run: nothing uploaded. Files are in {out}")
            for name in files:
                fp = out / name
                size = fp.stat().st_size
                sha = sha256_file(fp).lower()
                print(f"would upload {name} ({size} bytes, {sha})")
            if (out / "EasyKey.exe").is_file():
                signed_exe_hash = sha256_file(out / "EasyKey.exe").lower()
                if unsigned_exe:
                    print(f"unsigned exe sha256: {signed_exe_hash}")
                else:
                    print(f"signed exe sha256: {signed_exe_hash}")
            print(f"would create release {version} at {commit} (dry-run; no tag or release created)")
            return 0

        step("Uploading to the GitLab package registry")
        links = []
        for name in files:
            url = f"{api}/packages/generic/easykey/{version}/{name}"
            request_bytes("PUT", url, headers, data=(out / name).read_bytes(), content_type="application/octet-stream")
            print(f"  {name}")
            links.append({
                "name": name,
                "url": url,
                "direct_asset_path": f"/{name}",
                "link_type": "package" if name.lower().endswith((".exe", ".zip")) else "other",
            })

        step(f"Creating release {version}")
        body = json.dumps({
            "name": f"EasyKey {version}",
            "tag_name": version,
            "ref": commit,
            "description": notes,
            "assets": {"links": links},
        }, ensure_ascii=False).encode("utf-8")
        request_json("POST", f"{api}/releases", headers, data=body, content_type="application/json; charset=utf-8")
        print(f"Done: {args['gitlab']}/{args['project']}/-/releases/{version}")
        print(f"Latest download: {args['gitlab']}/{args['project']}/-/releases/permalink/latest/downloads/{LEGACY_EXE}")
        return 0
    except Exception as exc:
        print(str(exc), file=sys.stderr)
        return 1
    finally:
        try:
            os.chdir(repo)
        except Exception:
            os.chdir(original_cwd)
        if work is not None:
            subprocess.run(["git", "-C", str(repo), "worktree", "remove", "--force", str(work)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


if __name__ == "__main__":
    sys.exit(main())
