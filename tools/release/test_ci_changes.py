"""Which CI work each kind of change starts (tools/ci_changes.py)."""
import re
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# at the end: tools/release is also a package, and would hide release.py for the other tests
sys.path.append(str(ROOT / "tools"))
import ci_changes as c

NOTHING = "linux=\nwindows=\nsignature=false\napp=false\ntools=false\n"
EVERYTHING = "linux=all\nwindows=all\nsignature=true\napp=true\ntools=true\n"
WIN32 = "Sources/EasyKey/win32/EasyKey/EasyKey/"


def run(*files):
    return c.output(c.plan(files))


class TestPlan(unittest.TestCase):
    def test_documents_start_nothing(self):
        self.assertEqual(run("README.md", "docs/BUILD.md", "docs/screenshots/a.png",
                             "docs/website/index.html", "tools/release/README.md",
                             "Sources/EasyKey/engine/NOTES.md"), NOTHING)

    def test_interface_builds_the_app_only(self):
        self.assertEqual(run(WIN32 + "SettingsWindow.cpp"),
                         NOTHING.replace("app=false", "app=true"))

    def test_engine_runs_every_engine_test(self):
        for path in ("engine/Engine.cpp", "engine/platforms/win32.h", "app-core/x.h"):
            self.assertEqual(run("Sources/EasyKey/" + path),
                             "linux=all\nwindows=all\nsignature=false\napp=true\ntools=false\n")

    def test_test_only_change_does_not_build_the_app(self):
        self.assertEqual(run("Sources/EasyKey/tests/EngineTests.cpp"),
                         "linux=all\nwindows=all\nsignature=false\napp=false\ntools=false\n")

    def test_app_files_with_their_own_test(self):
        self.assertEqual(run(WIN32 + "EasyKey.cpp"),
                         "linux=ImeEntryReadTests\nwindows=\nsignature=false\napp=true\ntools=false\n")
        self.assertEqual(run(WIN32 + "UpdateSignature.h", WIN32 + "HttpBody.cpp"),
                         "linux=\nwindows=HttpBodyTests UpdateSignatureTests\n"
                         "signature=true\napp=true\ntools=false\n")

    def test_small_core_file_runs_its_own_test(self):
        self.assertEqual(run("Sources/EasyKey/app-core/UiTextScale.h"),
                         "linux=UiTextScaleTests\nwindows=UiTextScaleTests\n"
                         "signature=false\napp=true\ntools=false\n")

    def test_core_table_names_every_test_with_the_file(self):
        tests = ROOT / c.TESTS
        cmake = (tests / "CMakeLists.txt").read_text(encoding="utf-8")
        sources = {p: p.read_text(encoding="utf-8", errors="replace")
                   for p in (*tests.glob("*.cpp"), *tests.glob("*.h"), *tests.glob("*.inc"))}
        core = {p: p.read_text(encoding="utf-8") for p in (ROOT / c.CORE).iterdir()}
        for pattern, needs in c.CORE_TESTS.items():
            header = pattern.rsplit("/", 1)[1].replace(".*", ".h")
            include = re.compile(r'#include "(?:[^"]*/)?' + re.escape(header) + '"')
            users = {p.stem for p, text in sources.items() if include.search(text)}
            self.assertEqual(users, needs["linux"], header)
            others = {p.name for p, text in core.items() if include.search(text)}
            self.assertLessEqual(others, {header.replace(".h", ".cpp")}, header)
            for name in needs["linux"]:
                self.assertRegex(cmake, r"add_executable\(" + name + r"\b")

    def test_all_wins_over_single_tests_in_any_order(self):
        files = [WIN32 + "EasyKey.cpp", "Sources/EasyKey/engine/Engine.cpp"]
        self.assertEqual(run(*files), run(*reversed(files)))
        self.assertIn("linux=all\n", run(*files))

    def test_version_bump_starts_no_test(self):
        self.assertEqual(run("version.json", "CHANGELOG.md", "CHANGELOG.en.md", WIN32 + "EasyKey.rc"),
                         NOTHING.replace("app=false", "app=true"))

    def test_release_tools(self):
        for path in ("tools/release/release.py", "tools/release/notes-fixture/CHANGELOG.md",
                     "tools/version-check-fixture/CHANGELOG.md", "tools/new-tool.py"):
            self.assertEqual(run(path), NOTHING.replace("tools=false", "tools=true"))

    def test_unknown_file_and_ci_itself_run_everything(self):
        for path in ("something-new.txt", "Sources/Other/a.cpp", "tools/ci_changes.py",
                     ".github/workflows/msbuild.yml"):
            self.assertEqual(run("README.md", path), EVERYTHING)

    def test_no_base_runs_everything(self):
        out = subprocess.run([sys.executable, str(ROOT / "tools/ci_changes.py"), ""],
                             check=True, capture_output=True, text=True).stdout
        self.assertEqual(out, EVERYTHING)

    def test_table_matches_cmake(self):
        cmake = (ROOT / c.TESTS / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertEqual(c.check_table(cmake), [])
        self.assertEqual(c.check_table(cmake + "\n../win32/EasyKey/EasyKey/New.cpp"), ["New.cpp"])
        for needs in c.APP_TESTS.values():
            for key in ("linux", "windows"):
                for name in needs.get(key, ()):
                    self.assertIn(name, cmake)


if __name__ == "__main__":
    unittest.main()
