import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

import release_tool as t


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name) / "state.json"
        self.base = dict(masters=["a", "a"], tags=[None, None],
                         releases=[None, None], runs=[], version="1.5.0")
        self.io = Mock()
        self.io.sha = "a"
        self.io.version = "1.5.0"
        self.io.state_path = self.path
        self.io.snapshot.return_value = self.base
        self.io.plan = t.PLAN

    def test_refuse_before_writes(self):
        for change, cause in [
            (dict(tags=["a", None]), "tag"), (dict(tags=[None, "a"]), "tag"),
            (dict(releases=[1, None]), "GitHub"), (dict(releases=[None, 1]), "GitLab"),
            (dict(masters=["a", "b"]), "master"), (dict(version="2"), "version"),
            (dict(runs=[dict(id=4, html_url="url", status="waiting")]), "url.*waiting"),
        ]:
            with self.subTest(change=change):
                self.io.snapshot.return_value = {**self.base, **change}
                with self.assertRaisesRegex(ValueError, cause):
                    t.release(self.io, True, False)
                self.io.perform.assert_not_called()
                self.assertFalse(self.path.exists())

    def test_checker_failure(self):
        for cause in ("changelog", "author"):
            self.io.snapshot.side_effect = ValueError(cause)
            with self.assertRaisesRegex(ValueError, cause):
                t.release(self.io, True, False)
            self.io.perform.assert_not_called()
            self.assertFalse(self.path.exists())

    def test_plan(self):
        for bad in [("VirusTotal",) + t.PLAN, t.PLAN + ("dispatch",)]:
            self.io.plan = bad
            with self.assertRaises(ValueError):
                t.release(self.io, True, False)
            self.io.perform.assert_not_called()
            self.assertFalse(self.path.exists())

    def test_dry(self):
        with patch("builtins.print") as out:
            t.release(self.io, False, False)
            self.assertIn("quota", str(out.call_args_list))
            self.assertIn("dispatch", str(out.call_args_list))
        self.io.perform.assert_not_called()
        self.assertFalse(self.path.exists())

    def test_resume(self):
        calls = []

        def step(name, state, save):
            calls.append(name)
            if name == "ci" and calls.count(name) == 1:
                raise ValueError("stop")

        self.io.perform.side_effect = step
        with self.assertRaisesRegex(ValueError, "stop"):
            t.release(self.io, True, False)
        self.io.sha = "b"
        with self.assertRaisesRegex(ValueError, "SHA"):
            t.release(self.io, True, True)
        self.io.sha = "a"
        t.release(self.io, True, True)
        self.assertEqual(calls, ["pr", "ci"] + list(t.PLAN[1:]))

    def test_partial_tag_and_dispatch(self):
        with patch.object(t, "run", return_value="a") as cmd, patch.object(t, "refs") as remote:
            candidate = t.Candidate("1.5.0")
            remote.side_effect = [{"refs/heads/master": "a", candidate.tag: "a"},
                                  {"refs/heads/master": "a"}]
            candidate.runs = Mock(return_value=[])
            candidate.perform("tag", {"tagging": True}, Mock())
            cmd.assert_called_with("git", "push", t.GL, "a:"+candidate.tag)
            self.assertEqual(sum("push" in c.args for c in cmd.call_args_list), 1)
            candidate.check_tips = Mock()
            candidate.runs.return_value = [dict(id=7, name="MSBuild", html_url="url")]
            state = {"dispatching": True}
            with patch.object(t, "gh") as api:
                candidate.perform("dispatch", state, Mock())
                api.assert_not_called()
                self.assertEqual(state["run"], 7)

    def test_resume_lost_merge_response(self):
        with patch.object(t, "run", return_value="a"), patch.object(t, "gh") as api:
            candidate = t.Candidate("1.5.0")
            candidate.state_path = self.path
            state = dict(version="1.5.0", sha="a", base="base", pr=9,
                         done=["pr", "ci"], merging=True)
            self.path.write_text(t.json.dumps(state))
            api.return_value = dict(head=dict(sha="a"), base=dict(ref="master"),
                                    merged=True, merge_commit_sha="merged")
            candidate.snapshot = Mock(return_value={**self.base, "masters": ["merged", "base"]})
            candidate.execution_preflight = Mock()
            candidate.perform = Mock(side_effect=ValueError("stop"))
            with self.assertRaisesRegex(ValueError, "stop"):
                t.release(candidate, True, True)
            self.assertEqual(candidate.perform.call_args.args[0], "sync")
            api.assert_called_once_with("pulls/9")

    def test_missing_after_mirror_command(self):
        with patch.object(t, "run", return_value="a"), patch.object(t, "gl", return_value=None), \
                patch.object(t, "python") as mirror, patch.dict(t.os.environ, GITLAB_TOKEN="fixture"):
            candidate = t.Candidate("1.5.0")
            state = {}
            with self.assertRaisesRegex(ValueError, "GitLab"):
                candidate.perform("mirror", state, Mock())
            mirror.assert_called_once()
            self.assertIn("-FromGitHub", mirror.call_args.args)
            with self.assertRaisesRegex(ValueError, "GitLab"):
                candidate.perform("mirror", state, Mock())
            mirror.assert_called_once()

    def test_missing_mirror(self):
        with self.assertRaisesRegex(ValueError, "GitLab"):
            t.verify_mirror(None, "a", "1.5.0")

    def test_cleanup(self):
        items = [
            t.Item("run", "1", 0, status="cancelled"),
            t.Item("run", "2", 0, status="failure", vt=True),
            t.Item("run", "3", 8),
            t.Item("run", "4", 10, protected=True),
            t.Item("run", "5", 7, status="failure"),
            t.Item("run", "6", 1, status="skipped", vt=True),
            t.Item("gh", "master", 12, closed=True),
            t.Item("gl", "old", 9, unique=1),
            t.Item("gh", "live", 10, opened=True, closed=True),
            t.Item("gh", "merged", 1, closed=True),
        ]
        self.io.inventory.side_effect = lambda: items.copy()
        self.io.delete.side_effect = items.remove
        expected = ["1", "2", "3", "6", "old", "merged"]
        self.assertEqual([i.name for i in t.cleanup(self.io, False)], expected)
        self.io.delete.assert_not_called()
        self.assertEqual([i.name for i in t.cleanup(self.io, True)], expected)
        self.assertEqual(t.cleanup(self.io, True), [])
        self.assertIn("master", [i.name for i in items])

    def test_docs(self):
        workflows = t.ROOT / ".github/workflows"
        yml = (workflows / "msbuild.yml").read_text()
        # a skipped workflow never reports the checks master requires, skipped jobs do
        self.assertNotIn("paths-ignore:", yml)
        self.assertNotIn("\n  push:", yml)
        for name in ("engine-tests (windows-latest)", "engine-tests (ubuntu-latest)"):
            self.assertIn("\n    name: " + name + "\n", yml)
        build = yml.split("\n  build:\n")[1]
        self.assertTrue(build.startswith('    needs: changes\n    if: "!cancelled()"\n'))

    def test_push_to_master_needs_the_author_guard_only(self):
        for event, count in (("push", 1), ("pull_request", 2)):
            row = {"head_sha": "a", "conclusion": "success"}
            with patch.object(t, "gh", return_value={"workflow_runs": [row]}) as api:
                t.Candidate.green(None, "a", event)
            self.assertEqual(api.call_count, count)

    def test_author_guard_is_unfiltered(self):
        workflows = t.ROOT / ".github/workflows"
        guard = (workflows / "author-guard.yml").read_text()
        self.assertNotIn("paths-ignore", guard)
        self.assertIn("assert_main_authors.py", guard)
