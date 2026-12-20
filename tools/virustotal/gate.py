#!/usr/bin/env python3
"""VirusTotal release gate.

Fail-closed checks for the VirusTotal evidence that every EasyKey release
must carry:

- the VT_API_KEY secret is present and not empty (release preflight);
- the scan produced a report at all (status "skipped" or no results FAIL);
- the released EasyKey.exe is "completed" and its sha256 matches the
  released executable;
- the report records malicious=0 (and suspicious=0 when present).

The MSBuild release job runs this before `gh release create`, so a release
is refused before publish when the key is absent/empty or the evidence is
missing or skipped. The release driver runs the same validation on the
published `virustotal-<version>.json` asset, so a release verdict cannot
PASS without malicious=0 evidence.

Usage:
  python tools/virustotal/gate.py vt.json [--exe EasyKey.exe]
      [--version VERSION] [--require-key]
"""

import argparse
import hashlib
import json
import os
import sys

EXE_NAME = "EasyKey.exe"


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _non_negative_int(value):
    return isinstance(value, int) and not isinstance(value, bool) and value >= 0


def _exe_entry(results):
    if not isinstance(results, dict):
        return None, None
    if isinstance(results.get(EXE_NAME), dict):
        return EXE_NAME, results[EXE_NAME]
    for name, entry in results.items():
        if not isinstance(name, str) or not isinstance(entry, dict):
            continue
        if os.path.basename(name).lower() == EXE_NAME.lower():
            return name, entry
    return None, None


def key_error():
    key = os.environ.get("VT_API_KEY", "")
    if not key.strip():
        return "VT_API_KEY is missing or empty; refusing to publish without VirusTotal evidence"
    return None


def validate_report(payload, expected_sha=None, expected_version=None):
    """Return every reason a VirusTotal report is not clean release evidence."""
    errors = []
    if not isinstance(payload, dict):
        return ["report is not a JSON object"]

    if expected_version is not None:
        version = payload.get("version")
        if version != expected_version:
            errors.append("report version {0!r} does not match {1!r}".format(version, expected_version))

    results = payload.get("results")
    if not isinstance(results, dict) or not results:
        errors.append("report has no results (scan missing or skipped)")
        return errors

    name, entry = _exe_entry(results)
    if entry is None:
        errors.append("report has no {0} result".format(EXE_NAME))
        return errors

    status = entry.get("status")
    if status != "completed":
        errors.append("{0} status is {1!r}, not 'completed' (scan missing or skipped)".format(name, status))

    sha = entry.get("sha256")
    if expected_sha:
        if not isinstance(sha, str) or sha.lower() != expected_sha.lower():
            errors.append("{0} sha256 {1!r} does not match released executable {2!r}".format(name, sha, expected_sha))

    stats = entry.get("stats")
    if not isinstance(stats, dict):
        errors.append("report has no analysis stats for {0}".format(name))
        return errors

    malicious = stats.get("malicious")
    if not _non_negative_int(malicious):
        errors.append("malicious count is missing or not an integer")
    elif malicious != 0:
        errors.append("malicious count is {0}, not 0".format(malicious))

    suspicious = stats.get("suspicious")
    if suspicious is not None and (not _non_negative_int(suspicious) or suspicious != 0):
        errors.append("suspicious count is {0!r}, not 0".format(suspicious))

    return errors


def main(argv=None):
    parser = argparse.ArgumentParser(prog="gate.py")
    parser.add_argument("report")
    parser.add_argument("--exe")
    parser.add_argument("--version")
    parser.add_argument("--require-key", action="store_true", dest="require_key")
    args = parser.parse_args(argv)

    errors = []
    if args.require_key:
        problem = key_error()
        if problem:
            errors.append(problem)

    expected_sha = None
    if args.exe:
        if not os.path.isfile(args.exe):
            errors.append("executable not found: " + args.exe)
        else:
            expected_sha = sha256_file(args.exe)

    payload = None
    try:
        with open(args.report, "rb") as handle:
            payload = json.loads(handle.read().decode("utf-8"))
    except (OSError, ValueError, UnicodeDecodeError) as exc:
        errors.append("cannot read report {0}: {1}".format(args.report, exc))

    if payload is not None:
        errors.extend(validate_report(payload, expected_sha, args.version))

    if errors:
        for problem in errors:
            print("vt-gate: FAIL: " + problem)
        if payload is not None:
            _name, _entry = _exe_entry(payload.get("results") or {})
            if isinstance(_entry, dict):
                for fe in _entry.get("flagged_engines") or []:
                    print("vt-gate: FLAGGED " + str(fe.get("engine")) + " " + str(fe.get("category")) + " " + str(fe.get("result")))
        return 1

    print("vt-gate: PASS malicious=0")
    return 0


if __name__ == "__main__":
    sys.exit(main())
