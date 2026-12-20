#!/usr/bin/env python3
# Attaches a VirusTotal report to an already published GitLab release: downloads the
# published EasyKey.exe, verifies it against the release SHA256SUMS.txt, scans it with
# tools\virustotal\scan.py (the same scanner the GitHub workflow runs) and uploads the
# report as the release asset virustotal-<version>.json.
#
# Runs after the release job in the scan stage of .gitlab-ci.yml (allow_failure: the
# release is already published and is never touched by this script), or by hand to
# backfill an older release: pass -Version and provide GITLAB_TOKEN and VT_API_KEY.
#
# Failure is loud, never a quiet green: a missing VT_API_KEY, a release that does not
# exist, or an exe that does not match SHA256SUMS.txt all exit non-zero. Only the scan
# verdict itself is informational.
#
# GitLab access mirrors release-gitlab.py: GITLAB_TOKEN, the DPAPI token file,
# or the CI job token. VT_API_KEY is a protected, masked CI/CD variable holding the
# same VirusTotal key the GitHub workflow uses (owner decision, 2026-11-14).
# SPDX-License-Identifier: GPL-3.0-only OR MIT

import ctypes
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
import xml.etree.ElementTree as ET


def parse_args(argv):
    values = {
        "version": None,
        "repo": str(Path(__file__).resolve().parents[2]),
        "project": os.environ.get("CI_PROJECT_PATH") or "cino-group/easykey-legacy",
        "gitlab": os.environ.get("CI_SERVER_URL") or "https://gitlab.com",
    }
    names = {"version": "version", "repo": "repo", "project": "project", "gitlab": "gitlab"}
    i = 0
    while i < len(argv):
        arg = argv[i]
        low = arg.lower()
        if low in ("-h", "-?", "--help"):
            print("Usage: scan-gitlab.py [-Version <version>] [-Repo <dir>] [-Project <group/project>] [-GitLab <url>]")
            raise SystemExit(0)
        matched = False
        for key in names:
            dash = "-" + key
            if low in (dash, "--" + key):
                i += 1
                if i >= len(argv):
                    raise ValueError(f"Missing value for -{key.capitalize()}")
                values[key] = argv[i]
                matched = True
                break
            for sep in (":", "="):
                prefix = dash + sep
                if low.startswith(prefix) or low.startswith("-" + prefix):
                    values[key] = arg[len(prefix) + (1 if low.startswith("--") else 0):]
                    matched = True
                    break
            if matched:
                break
        if not matched:
            raise ValueError(f"Unknown argument: {arg}")
        i += 1
    return values


def step(text):
    print(f"\n== {text}")


class DataBlob(ctypes.Structure):
    _fields_ = [("cbData", ctypes.c_ulong), ("pbData", ctypes.c_void_p)]


def read_securestring_clixml(path):
    root = ET.parse(path).getroot()
    node = root.find(".//{*}SS")
    if node is None or not node.text:
        raise RuntimeError("No DPAPI SecureString in token file")
    raw = bytes.fromhex("".join(node.text.split()))
    inbuf = ctypes.create_string_buffer(raw)
    source = DataBlob(len(raw), ctypes.cast(inbuf, ctypes.c_void_p))
    result = DataBlob()
    crypt32 = ctypes.WinDLL("crypt32", use_last_error=True)
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    crypt32.CryptUnprotectData.argtypes = [
        ctypes.POINTER(DataBlob), ctypes.c_void_p, ctypes.c_void_p,
        ctypes.c_void_p, ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(DataBlob)
    ]
    crypt32.CryptUnprotectData.restype = ctypes.c_bool
    if not crypt32.CryptUnprotectData(ctypes.byref(source), None, None, None, None, 1, ctypes.byref(result)):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        return ctypes.string_at(result.pbData, result.cbData).decode("utf-16-le")
    finally:
        kernel32.LocalFree(ctypes.c_void_p(result.pbData))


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


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    try:
        args = parse_args(argv)
    except ValueError as exc:
        print(str(exc), file=sys.stderr)
        return 1

    try:
        if not os.environ.get("VT_API_KEY"):
            raise RuntimeError("VT_API_KEY is not set. Add it as a protected, masked CI/CD variable.")

        project_id = urllib.parse.quote(args["project"], safe="")
        api = f"{args['gitlab']}/api/v4/projects/{project_id}"

        token = os.environ.get("GITLAB_TOKEN")
        token_file = Path(os.environ.get("LOCALAPPDATA", "")) / "EasyKey-signing" / "gitlab-token.clixml"
        if not token and token_file.is_file():
            token = read_securestring_clixml(token_file)
        headers = {"PRIVATE-TOKEN": token} if token else {}
        if not token and os.environ.get("CI_JOB_TOKEN"):
            headers = {"JOB-TOKEN": os.environ["CI_JOB_TOKEN"]}
        elif not token:
            raise RuntimeError("No GitLab token: set GITLAB_TOKEN or run inside GitLab CI (job token).")

        version = args["version"]
        repo = Path(args["repo"]).resolve()
        if not version:
            version = json.loads((repo / "version.json").read_text(encoding="utf-8"))["latestWinVersion"]["versionName"]
        if os.environ.get("CI_COMMIT_TAG") and os.environ["CI_COMMIT_TAG"] != version:
            raise RuntimeError(f"Tag {os.environ['CI_COMMIT_TAG']} does not match version {version}")

        step(f"VirusTotal report for GitLab release {version}")
        try:
            release = request_json("GET", f"{api}/releases/{version}", headers)
        except Exception as exc:
            raise RuntimeError(f"GitLab release {version} could not be read ({exc}). The scan stage only runs after a published release.") from exc
        links = ((release.get("assets") or {}).get("links")) or []
        exe_link = next((x for x in links if x.get("name") == "EasyKey.exe"), None)
        sums_link = next((x for x in links if x.get("name") == "SHA256SUMS.txt"), None)
        if not exe_link or not sums_link:
            raise RuntimeError(f"Release {version} lacks the EasyKey.exe or SHA256SUMS.txt asset link.")

        job_tag = os.environ.get("CI_JOB_ID") or str(os.getpid())
        temp_root = Path(os.environ.get("TEMP") or os.environ.get("TMP") or os.getcwd())
        work = temp_root / f"easykey-vt-{job_tag}"
        dl = work / "dl"
        dl.mkdir(parents=True, exist_ok=True)
        try:
            download(exe_link["url"], headers, dl / "EasyKey.exe")
            download(sums_link["url"], headers, dl / "SHA256SUMS.txt")

            step("Verifying the published exe against SHA256SUMS.txt")
            expected = None
            for line in (dl / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
                parts = line.strip().split(None, 1)
                if len(parts) == 2 and parts[1].strip("*") == "EasyKey.exe":
                    expected = parts[0]
            if not expected:
                raise RuntimeError("SHA256SUMS.txt has no EasyKey.exe line.")
            actual = sha256_file(dl / "EasyKey.exe")
            if actual.lower() != expected.lower():
                raise RuntimeError(f"EasyKey.exe hash {actual.upper()} does not match SHA256SUMS.txt {expected}")
            print(f"  EasyKey.exe OK ({actual.lower()})")

            step("Scanning with VirusTotal")
            os.environ.pop("EASYKEY_SIGN_PFX_BASE64", None)
            os.environ.pop("EASYKEY_SIGN_PFX_PASSWORD", None)
            os.environ["RELEASE_TAG"] = version
            scan = subprocess.run([sys.executable, str(repo / "tools" / "virustotal" / "scan.py")], cwd=work)
            if scan.returncode != 0:
                raise RuntimeError(f"scan.py failed with exit code {scan.returncode} (Python 3 must be a real install, not the Microsoft Store stub).")
            report = work / "vt.json"
            if not report.is_file():
                raise RuntimeError("scan.py produced no vt.json.")
            parsed = json.loads(report.read_text(encoding="utf-8"))
            if parsed.get("status") == "skipped":
                raise RuntimeError("scan.py reported status skipped; refusing to treat that as success.")

            step("Attaching the report to the release")
            name = f"virustotal-{version}.json"
            named = work / name
            shutil.copyfile(report, named)
            package_url = f"{api}/packages/generic/easykey/{version}/{name}"
            try:
                request_bytes("DELETE", package_url, headers)
            except Exception:
                pass
            request_bytes("PUT", package_url, headers, data=named.read_bytes(), content_type="application/octet-stream")
            links_now = request_json("GET", f"{api}/releases/{version}/assets/links", headers) or []
            for link in links_now:
                if link.get("name") == name:
                    request_bytes("DELETE", f"{api}/releases/{version}/assets/links/{link['id']}", headers)
            link_body = json.dumps({"name": name, "url": package_url, "direct_asset_path": f"/{name}", "link_type": "other"}, separators=(",", ":")).encode("utf-8")
            request_json("POST", f"{api}/releases/{version}/assets/links", headers, data=link_body, content_type="application/json; charset=utf-8")
            print(f"Attached {name} to release {version}")
            entry = (parsed.get("results") or {}).get("EasyKey.exe")
            if entry:
                print(f"VirusTotal: {entry.get('link')} ({entry.get('status')})")
        finally:
            shutil.rmtree(work, ignore_errors=True)
        return 0
    except Exception as exc:
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
