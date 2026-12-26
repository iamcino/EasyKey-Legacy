#!/usr/bin/env python3
"""Decide which CI work a change needs, from the files it touches.

usage: ci_changes.py [--all] BASE [HEAD]

Prints key=value lines for $GITHUB_OUTPUT:
  linux      engine tests on Linux (ASan/UBSan): "all", test names, or empty
  windows    engine tests on Windows: "all", test names, or empty
  signature  true: check the latest release with the updater's signature check
  app        true: build EasyKey.exe
  tools      true: test the release tools and the checkers

A test runs only when the change touches something it is built from. A file this
script does not know, a change to CI itself, or no BASE to compare with runs
everything.
"""
import fnmatch
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TESTS = "Sources/EasyKey/tests/"
WIN32 = "Sources/EasyKey/win32/EasyKey/EasyKey/"
EVERYTHING = {"linux": "all", "windows": "all", "signature": True, "app": True, "tools": True}

# Files of the app that an engine test compiles or reads, and that test. The other
# engine tests do not contain them. check_table() compares this with CMakeLists.txt.
HOOK = {"linux": {"ImeEntryReadTests"}, "app": True}
SIGNATURE = {"windows": {"UpdateSignatureTests"}, "signature": True}
APP_TESTS = {
    WIN32 + "EasyKey.cpp": HOOK,
    WIN32 + "UpdateSignature.*": {**SIGNATURE, "app": True},
    WIN32 + "UpdateCleanup.*": {"windows": {"UpdateCleanupTests"}, "app": True},
    WIN32 + "OwnFolderFile.*": {"windows": {"OwnFolderFileTests"}, "app": True},
    WIN32 + "HttpBody.*": {"windows": {"HttpBodyTests"}, "app": True},
}

# Small decision files that only these tests contain. Every other file of app-core is in
# EngineTestSupport.h or not listed yet, and runs everything.
def only(*names):
    return {"linux": set(names), "windows": set(names), "app": True}


CORE = "Sources/EasyKey/app-core/"
CORE_TESTS = {
    CORE + "AutostartPlan.h": only("AutostartPlanTests"),
    CORE + "CandidateScore.h": only("CandidateScoreTests"),
    CORE + "EditEnter.h": only("EditEnterTests"),
    CORE + "EntryVkRead.h": only("EntryVkReadTests"),
    CORE + "ExcludedApps.h": only("PasswordFocusTests"),
    CORE + "HeldKeyAdmit.h": only("EntryVkReadTests", "HeldKeyAdmitTests"),
    CORE + "HeldKeyQueue.*": only("HeldKeyQueueTests", "Residual1TimeoutFlushTests"),
    CORE + "LegacyIdentity.h": only("LegacyIdentityTests"),
    CORE + "MacroFilter.h": only("MacroFilterTests"),
    CORE + "MoveOffer.h": only("MoveOfferTests"),
    CORE + "OwnWindowInput.h": only("OwnWindowInputTests"),
    CORE + "PacketDelivery.h": only("PacketDeliveryTests"),
    CORE + "SettingsGroupState.h": only("SettingsGroupStateTests"),
    CORE + "SettingsExport.h": only("SettingsExportTests"),
    CORE + "TrayMenuModel.*": only("TrayMenuModelTests"),
    CORE + "UiTextScale.h": only("UiTextScaleTests"),
    CORE + "UpdateAttempts.h": only("UpdateAttemptsTests"),
    CORE + "UpdateNoticePolicy.h": only("UpdateNoticePolicyTests"),
    CORE + "VersionToken.h": only("VersionTokenTests"),
}

# First match wins; "*" also matches "/".
RULES = [
    (".github/workflows/msbuild.yml", EVERYTHING),
    ("tools/ci_changes.py", EVERYTHING),
    ("tools/release/notes-fixture/*", {"tools": True}),
    ("tools/version-check-fixture*", {"tools": True}),
    ("*.md", {}),
    *APP_TESTS.items(),
    ("Sources/EasyKey/win32/*", {"app": True}),
    ("Sources/EasyKey/engine/*", {"linux": "all", "windows": "all", "app": True}),
    *CORE_TESTS.items(),
    (CORE + "*", {"linux": "all", "windows": "all", "app": True}),
    (TESTS + "UpdateSignatureTests.cpp", SIGNATURE),
    (TESTS + "*", {"linux": "all", "windows": "all"}),
    ("tools/check-bench.py", {"windows": "all"}),
    ("tools/bench-baseline.json", {"windows": "all"}),
    ("tools/check-size-budget.py", {"app": True}),
    ("tools/size-budget.json", {"app": True}),
    ("tools/release-gitlab.py", {"app": True, "tools": True}),
    ("docs/signing/*", SIGNATURE),
    ("docs/*", {}),
    # covered by the guards that run on every change, by Author guard, or by their own workflow
    ("version.json", {}),
    ("tools/junk-guard.py", {}),
    ("tools/leak-guard.py", {}),
    ("tools/test-*-guard.py", {}),
    ("tools/*assert_main_authors.py", {}),
    ("tools/*action_pins.py", {}),
    # run by hand, no CI job uses them
    ("tools/make_*", {}),
    ("tools/HookReplay.cpp", {}),
    ("tools/hot-tu-candidate.patch", {}),
    ("tools/report-hook-profile.py", {}),
    ("tools/size-report.py", {}),
    ("tools/startup_gate.py", {}),
    ("tools/install-pre-push-hook.py", {}),
    ("tools/*", {"tools": True}),
    ("release-tool.cmd", {"tools": True}),
    # the release tool tests read these two
    (".gitlab-ci.yml", {"tools": True}),
    (".github/workflows/author-guard.yml", {"tools": True}),
    (".github/*", {}),
    (".githooks/*", {}),
    (".gitignore", {}),
    ("LICENSE*", {}),
    ("NOTICE", {}),
]


def rule(path):
    for pattern, needs in RULES:
        if fnmatch.fnmatchcase(path, pattern):
            return needs
    return EVERYTHING


def check_table(cmake):
    """App files named in the tests' CMakeLists.txt that APP_TESTS does not list."""
    named = re.findall(r"\.\./win32/EasyKey/EasyKey/([\w.]+)", cmake)
    return sorted({name for name in named
                   if not any(fnmatch.fnmatchcase(WIN32 + name, p) for p in APP_TESTS)})


def plan(files):
    result = {"linux": set(), "windows": set(), "signature": False, "app": False, "tools": False}
    for path in files:
        for key, value in rule(path).items():
            if value is True or value == "all" or result[key] == "all":
                result[key] = value if value is True else "all"
            else:
                result[key] |= value
    return result


def output(result):
    def text(value):
        if isinstance(value, bool):
            return str(value).lower()
        return value if isinstance(value, str) else " ".join(sorted(value))
    return "".join(f"{key}={text(value)}\n" for key, value in result.items())


def changed(base, head):
    # --no-renames: a moved file counts at its old and its new place
    out = subprocess.run(["git", "diff", "--name-only", "--no-renames", "-z", base, head, "--"],
                         cwd=ROOT, check=True, capture_output=True).stdout
    return [name for name in out.decode("utf-8", "surrogateescape").split("\0") if name]


def main(argv):
    if "--all" in argv or not argv or not argv[0]:
        print("No base to compare with: everything runs.", file=sys.stderr)
        result = dict(EVERYTHING)
    else:
        files = changed(argv[0], argv[1] if len(argv) > 1 else "HEAD")
        result = plan(files)
        with open(os.path.join(ROOT, TESTS, "CMakeLists.txt"), encoding="utf-8") as f:
            missing = check_table(f.read())
        if missing:
            print("Add to APP_TESTS in tools/ci_changes.py: " + ", ".join(missing), file=sys.stderr)
            result = dict(EVERYTHING)
        for path in files:
            print(ascii(path), "(everything runs)" if rule(path) is EVERYTHING else "",
                  file=sys.stderr)
    text = output(result)
    print(text, end="")
    print(text, end="", file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv[1:])
