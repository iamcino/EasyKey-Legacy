import datetime
import json
from unittest.mock import patch
from types import SimpleNamespace
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

try:
    from tools.release import release
except Exception:
    import release

StepFailure = release.StepFailure


class TestParsing(unittest.TestCase):
    def test_pending_deployments_list(self):
        payload = [{"id": 1}, {"id": 2}]
        out, err = release.parse_pending_deployments(payload)
        self.assertEqual(err, None)
        self.assertEqual(len(out), 2)

    def test_pending_deployments_dict(self):
        payload = {"pending_deployments": [{"id": 3}]}
        out, err = release.parse_pending_deployments(payload)
        self.assertEqual(err, None)
        self.assertEqual(out[0]["id"], 3)

    def test_pending_deployments_dict_unexpected(self):
        out, err = release.parse_pending_deployments({"foo": "bar"})
        self.assertEqual(out, [])
        self.assertIsNotNone(err)

    def test_pending_deployments_none(self):
        out, err = release.parse_pending_deployments(None)
        self.assertEqual(out, [])
        self.assertIsNotNone(err)

    def test_runs_list(self):
        payload = [{"databaseId": 10}]
        self.assertEqual(release.parse_runs(payload), payload)

    def test_runs_dict(self):
        payload = {"workflow_runs": [{"databaseId": 11}]}
        out = release.parse_runs(payload)
        self.assertEqual(out[0]["databaseId"], 11)

    def test_runs_missing(self):
        self.assertEqual(release.parse_runs({"foo": "bar"}), [])


class TestStateMachine(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory()
        self.orig_state_file = release.STATE_FILE
        self.orig_step_funcs = dict(release.STEP_FUNCS)
        self.orig_reverify = dict(release.REVERIFY)
        release.STATE_FILE = Path(self.tmpdir.name) / ".release-state.json"

    def tearDown(self):
        release.STATE_FILE = self.orig_state_file
        release.STEP_FUNCS = self.orig_step_funcs
        release.REVERIFY = self.orig_reverify
        self.tmpdir.cleanup()

    def test_failed_blocks_later_steps(self):
        calls = []

        def make_fail(name):
            def f(d):
                calls.append(name)
                if name == "preflight":
                    raise StepFailure(name, "boom")
                return {}
            return f

        release.STEP_FUNCS = {n: make_fail(n) for n in release.STEP_NAMES}
        release.REVERIFY = {n: (lambda d: False) for n in release.STEP_NAMES}
        driver = release.Driver("1.2.6")
        with self.assertRaises(StepFailure):
            driver.run()
        self.assertEqual(calls, ["preflight"])

    def test_resume_picks_first_non_done(self):
        # preflight done, dispatch fails
        release.STATE_FILE.write_text(
            __import__("json").dumps({"version": "1.2.6", "steps": [
                {"name": "preflight", "status": "done", "started_at": None, "finished_at": None, "data": {}, "error": None},
                {"name": "dispatch-github", "status": "pending", "started_at": None, "finished_at": None, "data": {}, "error": None},
            ] + [{"name": n, "status": "pending", "started_at": None, "finished_at": None, "data": {}, "error": None}
                 for n in release.STEP_NAMES if n not in ("preflight", "dispatch-github")]})
        )
        calls = []

        def ok_preflight(d):
            calls.append("preflight")
            return {}

        def fail_dispatch(d):
            calls.append("dispatch-github")
            raise StepFailure("dispatch-github", "nope")

        funcs = dict(release.STEP_FUNCS)
        funcs["preflight"] = ok_preflight
        funcs["dispatch-github"] = fail_dispatch
        release.STEP_FUNCS = funcs
        # reverify preflight True so it skips
        rv = dict(release.REVERIFY)
        rv["preflight"] = lambda d: True
        release.REVERIFY = rv
        driver = release.Driver("1.2.6")
        with self.assertRaises(StepFailure):
            driver.run()
        self.assertNotIn("preflight", calls)

    def test_skip_only_after_reverify(self):
        release.STATE_FILE.write_text(
            __import__("json").dumps({"version": "1.2.6", "steps": [
                {"name": "preflight", "status": "done", "started_at": None, "finished_at": None, "data": {}, "error": None},
            ] + [{"name": n, "status": "pending", "started_at": None, "finished_at": None, "data": {}, "error": None}
                 for n in release.STEP_NAMES if n != "preflight"]})
        )
        calls = []

        def should_not_run(d):
            calls.append("preflight")
            return {}

        funcs = dict(release.STEP_FUNCS)
        funcs["preflight"] = should_not_run
        release.STEP_FUNCS = funcs

        # reverify returns False -> rerun
        rv = dict(release.REVERIFY)
        rv["preflight"] = lambda d: False
        release.REVERIFY = rv
        # make preflight succeed and rest succeed
        for n in release.STEP_NAMES:
            if n != "preflight":
                funcs[n] = lambda d: {}
        release.STEP_FUNCS = funcs
        driver = release.Driver("1.2.6")
        driver.run()
        self.assertIn("preflight", calls)


class TestDryRun(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory()
        self.orig_state_file = release.STATE_FILE
        self.orig_step_funcs = dict(release.STEP_FUNCS)
        self.orig_reverify = dict(release.REVERIFY)
        release.STATE_FILE = Path(self.tmpdir.name) / ".release-state.json"

    def tearDown(self):
        release.STATE_FILE = self.orig_state_file
        release.STEP_FUNCS = self.orig_step_funcs
        release.REVERIFY = self.orig_reverify
        self.tmpdir.cleanup()

    def test_dry_run_table(self):
        # monkeypatch preflight to succeed without network
        release.STEP_FUNCS = dict(release.STEP_FUNCS)
        release.STEP_FUNCS["preflight"] = lambda d: {"master_sha": "abc", "timestamp_urls": []}
        release.REVERIFY = {n: (lambda d: False) for n in release.STEP_NAMES}
        driver = release.Driver("1.2.6", dry_run=True)
        driver.run()
        st = release.load_state()
        self.assertEqual(find_status(st, "preflight"), "done")


class TestCompletedStepList(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory()
        self.orig_state_file = release.STATE_FILE
        self.orig_step_funcs = dict(release.STEP_FUNCS)
        self.orig_reverify = dict(release.REVERIFY)
        release.STATE_FILE = Path(self.tmpdir.name) / ".release-state.json"

    def tearDown(self):
        release.STATE_FILE = self.orig_state_file
        release.STEP_FUNCS = self.orig_step_funcs
        release.REVERIFY = self.orig_reverify
        self.tmpdir.cleanup()

    def test_completed_steps_have_no_gitlab_leg(self):
        release.STEP_FUNCS = {name: (lambda d: {}) for name in release.STEP_NAMES}
        driver = release.Driver("1.2.6")
        driver.run()
        steps = driver.state["steps"]
        names = [step["name"] for step in steps]
        self.assertEqual(names, [
            "preflight",
            "dispatch-github",
            "approve-environment",
            "wait-github",
            "verify",
            "journey",
            "report",
        ])
        self.assertTrue(all(step.get("status") == "done" for step in steps))
        self.assertNotIn("play-gitlab", names)
        self.assertNotIn("wait-gitlab", names)
        self.assertFalse(any("gitlab" in name for name in names))


class TestVerify(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory()
        self.orig_state_file = release.STATE_FILE
        self.orig_run_subprocess = release.run_subprocess
        self.orig_urlopen = release.urllib.request.urlopen
        self.orig_release_dir = release.RELEASE_DIR
        release.STATE_FILE = Path(self.tmpdir.name) / ".release-state.json"

    def tearDown(self):
        release.STATE_FILE = self.orig_state_file
        release.run_subprocess = self.orig_run_subprocess
        release.urllib.request.urlopen = self.orig_urlopen
        release.RELEASE_DIR = self.orig_release_dir
        self.tmpdir.cleanup()

    def _setup_verify_fixtures(self, gh_sha, version_name="1.2.6", notes_rc=0,
                               vt_asset=True, vt_status="completed", vt_malicious=0,
                               move_offer={"enabled": False}):
        rel_dir = Path(self.tmpdir.name) / "rel"
        rel_dir.mkdir(exist_ok=True)
        release.RELEASE_DIR = rel_dir

        class FakeResp:
            def __init__(self, payload):
                self._payload = payload
            def read(self):
                return self._payload
            def __enter__(self):
                return self
            def __exit__(self, *args):
                return False

        sha = gh_sha if gh_sha is not None else "0123456789abcdef" * 4
        vt_url = "https://example.invalid/virustotal-1.2.6.json"
        vdict = {"latestWinVersion": {"versionName": version_name}}
        if move_offer is not None:
            vdict["moveOffer"] = move_offer
        vjson = json.dumps(vdict).encode("utf-8")
        vt_payload = {
            "version": "1.2.6",
            "results": {"EasyKey.exe": {
                "sha256": sha,
                "link": "https://example.invalid/vt",
                "status": vt_status,
                "stats": {"malicious": vt_malicious, "suspicious": 0},
            }},
        }

        def fake_urlopen(req, timeout=60):
            url = getattr(req, "full_url", req)
            if url == vt_url:
                return FakeResp(json.dumps(vt_payload).encode("utf-8"))
            return FakeResp(vjson)

        release.urllib.request.urlopen = fake_urlopen

        assets = [{"name": "version.json", "browser_download_url": "https://example.invalid/version.json"}]
        if vt_asset:
            assets.append({"name": "virustotal-1.2.6.json", "browser_download_url": vt_url})

        def fake_subproc(args, timeout=120, cwd=None):
            if args[:2] == ["gh", "api"]:
                return 0, json.dumps({
                    "body": "notes\nVirusTotal: https://fixture/vt",
                    "assets": assets,
                }), ""
            if "verify_notes.py" in str(args[1]):
                return notes_rc, "notes OK" if notes_rc == 0 else "", "notes failed" if notes_rc else ""
            return 1, "", "unexpected cmd"

        release.run_subprocess = fake_subproc

        driver = release.Driver("1.2.6")
        if gh_sha is not None:
            release.mark_step(driver.state, "wait-github", "done", data={"github_exe_sha256": gh_sha})
        return driver

    def test_verify_github_release_passes(self):
        sha = "0123456789abcdef" * 4
        driver = self._setup_verify_fixtures(sha)
        res = release.step_verify(driver)
        self.assertEqual(res["verify_version_json_github"], "1.2.6")
        self.assertEqual(res["github_vt"],
                         "VirusTotal: https://example.invalid/vt (malicious=0, suspicious=0)")
        self.assertEqual(res["github_vt_malicious"], 0)
        self.assertEqual(res["github_vt_status"], "completed")
        self.assertEqual(res["github_exe_sha256"], sha)
        self.assertNotIn("gitlab_exe_sha256", res)

    def test_verify_missing_vt_evidence_fails(self):
        sha = "0123456789abcdef" * 4
        driver = self._setup_verify_fixtures(sha, vt_asset=False)
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertEqual(ctx.exception.step, "verify")
        self.assertIn("VirusTotal evidence missing", ctx.exception.message)

    def test_verify_skipped_vt_evidence_fails(self):
        sha = "0123456789abcdef" * 4
        driver = self._setup_verify_fixtures(sha, vt_status="skipped")
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertIn("not clean", ctx.exception.message)
        self.assertIn("completed", ctx.exception.message)

    def test_verify_malicious_vt_evidence_fails(self):
        sha = "0123456789abcdef" * 4
        driver = self._setup_verify_fixtures(sha, vt_malicious=2)
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertIn("malicious", ctx.exception.message)

    def test_verify_version_json_mismatch_fails(self):
        driver = self._setup_verify_fixtures("a" * 64, version_name="0.0.0")
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertEqual(ctx.exception.step, "verify")
        self.assertIn("mismatch", ctx.exception.message.lower())

    def test_verify_version_json_without_move_offer_fails(self):
        for move_offer in (None, {}, {"enabled": "false"}, True):
            driver = self._setup_verify_fixtures("a" * 64, move_offer=move_offer)
            with self.assertRaises(StepFailure) as ctx:
                release.step_verify(driver)
            self.assertIn("moveOffer", ctx.exception.message)

    def test_verify_version_json_with_move_offer_on_passes(self):
        driver = self._setup_verify_fixtures("a" * 64, move_offer={"enabled": True})
        self.assertEqual(release.step_verify(driver)["verify_version_json_github"], "1.2.6")

    def test_verify_missing_github_exe_sha256_fails(self):
        driver = self._setup_verify_fixtures(None)
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertEqual(ctx.exception.step, "verify")

    def test_verify_notes_replay_failure_fails(self):
        driver = self._setup_verify_fixtures("a" * 64, notes_rc=1)
        with self.assertRaises(StepFailure) as ctx:
            release.step_verify(driver)
        self.assertEqual(ctx.exception.step, "verify")


class TestReverify(unittest.TestCase):
    def setUp(self):
        self.driver = SimpleNamespace(version='1.2.6', state={"steps": [
            {"name": "dispatch-github", "data": {"github_run_id": 42}},
            {"name": "approve-environment", "data": {"approved": True}},
            {"name": "wait-github", "data": {"github_exe_sha256": "a" * 64}},
            {"name": "verify", "data": {"verify_version_json_github": "1.2.6"}},
        ]})

    def test_approve_requires_live_review(self):
        for reviews, expected in [([], False),
            ([{"state": "rejected", "environments": [{"id": release.ENV_ID}]}], False),
            ([{"state": "approved", "environments": [{"id": 1}]}], False),
            ([{"state": "approved", "environments": [{"id": release.ENV_ID}]}], True)]:
            with self.subTest(reviews=reviews), patch.object(release, 'gh_api', side_effect=[
                ([], None), (reviews, None)
            ]) as api:
                self.assertEqual(release.reverify_approve(self.driver), expected)
                self.assertTrue(api.call_args_list[1].args[0].endswith('/runs/42/approvals'))

    def test_approve_pending_or_unavailable_is_not_verified(self):
        for pending, err in [([{"environment": {"id": release.ENV_ID}}], None),
                             (None, 'HTTP 503'), ({}, None)]:
            with self.subTest(pending=pending), patch.object(release, 'gh_api', return_value=(pending, err)):
                self.assertFalse(release.reverify_approve(self.driver))

    def test_verify_replays_live_version_and_notes(self):
        sha = "a" * 64
        vt_url = "https://fixture/vtjson"
        gh_rel = {"body": "GH notes", "assets": [
            {"name": "version.json", "browser_download_url": "https://fixture/gh"},
            {"name": "virustotal-1.2.6.json", "browser_download_url": vt_url},
        ]}
        vt_payload = {"version": "1.2.6", "results": {"EasyKey.exe": {
            "sha256": sha, "link": "https://fixture/vt", "status": "completed",
            "stats": {"malicious": 0, "suspicious": 0},
        }}}
        import io
        for gh_ver, notes_rc, expected in [
            ('1.2.6', 0, True), ('0.0.0', 0, False), ('1.2.6', 1, False)]:
            def download(req, timeout):
                url = getattr(req, "full_url", req)
                if url == vt_url:
                    return io.BytesIO(json.dumps(vt_payload).encode('utf-8'))
                return io.BytesIO(json.dumps({"latestWinVersion": {"versionName": gh_ver}, "moveOffer": {"enabled": False}}).encode('utf-8'))

            def fake_run(args, timeout=120, cwd=None):
                if args[:2] == ["gh", "api"]:
                    return 0, json.dumps(gh_rel), ''
                return notes_rc, 'notes fixture', ''

            with self.subTest(gh=gh_ver, notes=notes_rc), \
                 tempfile.TemporaryDirectory() as td, \
                 patch.object(release, 'RELEASE_DIR', Path(td)), \
                 patch.object(release, 'run_subprocess', side_effect=fake_run), \
                 patch.object(release.urllib.request, 'urlopen', side_effect=download):
                self.assertEqual(release.reverify_verify(self.driver), expected)

    def test_verify_api_failure(self):
        with patch.object(release, 'run_subprocess', return_value=(1, '', 'offline')):
            self.assertFalse(release.reverify_verify(self.driver))

    def test_wait_github_null_asset_name(self):
        run = {"status": "completed", "conclusion": "success", "jobs": []}
        rel = {"assets": [{"name": None}, {"name": "EasyKey.exe", "browser_download_url": "https://fixture/exe"}]}
        with patch.object(release, 'run_subprocess', side_effect=[(0, json.dumps(run), ''), (0, json.dumps(rel), '')]), \
             patch.object(release, 'download_hash', return_value=('abc', 42)):
            result = release.step_wait_github(self.driver)
            self.assertEqual(result['github_exe_sha256'], 'abc')


class TestApproveEnvironmentCmd(unittest.TestCase):
    def test_environment_ids_uses_typed_flag(self):
        argv = release.approve_environment_cmd(47859698471)
        target = f"environment_ids[]={release.ENV_ID}"
        self.assertIn(target, argv)
        idx = argv.index(target)
        self.assertGreater(idx, 0)
        self.assertEqual(argv[idx - 1], "-F")

    def test_no_string_flag_for_environment_ids(self):
        argv = release.approve_environment_cmd(47859698471)
        for i, arg in enumerate(argv[:-1]):
            if arg == "-f":
                self.assertFalse(argv[i + 1].startswith("environment_ids"))

    def test_env_id_is_int_and_endpoint_contains_run_id(self):
        self.assertIsInstance(release.ENV_ID, int)
        run_id = 47859698471
        argv = release.approve_environment_cmd(run_id)
        self.assertTrue(
            any(f"/actions/runs/{run_id}/pending_deployments" in a for a in argv)
        )


class TestDispatchGithubStep(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory()
        self.orig_state_file = release.STATE_FILE
        self.orig_root = release.ROOT
        self.orig_run_subprocess = release.run_subprocess
        release.STATE_FILE = Path(self.tmpdir.name) / ".release-state.json"

    def tearDown(self):
        release.STATE_FILE = self.orig_state_file
        release.ROOT = self.orig_root
        release.run_subprocess = self.orig_run_subprocess
        self.tmpdir.cleanup()

    def test_dispatch_github_resolves_created_run(self):
        repo = Path(self.tmpdir.name) / "repo"
        workflow_dir = repo / ".github" / "workflows"
        workflow_dir.mkdir(parents=True)
        (workflow_dir / "msbuild.yml").write_text(
            "name: msbuild\n"
            "on:\n"
            "  workflow_dispatch:\n"
            "    inputs:\n"
            "      release:\n"
            "        type: boolean\n",
            encoding="utf-8",
        )
        release.ROOT = repo
        created_at = datetime.datetime.now(datetime.timezone.utc).isoformat().replace("+00:00", "Z")
        calls = []

        def fake_subproc(args, timeout=120, cwd=None):
            calls.append(args)
            if args[:3] == ["gh", "workflow", "run"]:
                return 0, "", ""
            if args[:2] == ["gh", "run"]:
                return 0, json.dumps([{
                    "databaseId": 47859698471,
                    "createdAt": created_at,
                    "status": "queued",
                }]), ""
            return 1, "", "unexpected cmd"

        release.run_subprocess = fake_subproc
        driver = release.Driver("1.2.6")
        res = release.step_dispatch_github(driver)
        self.assertEqual(res["github_run_id"], 47859698471)
        self.assertEqual(calls[0], [
            "gh", "workflow", "run", "msbuild.yml", "--ref", "master",
            "-f", "release=true",
        ])


class TestDispatchRunUsable(unittest.TestCase):
    MASTER = "a" * 40
    STALE = "b" * 40

    def test_cancelled_matching_master_not_usable(self):
        info = {"status": "completed", "conclusion": "cancelled", "headSha": self.MASTER}
        self.assertFalse(release.dispatch_run_usable(info, self.MASTER))

    def test_failure_and_other_terminal_conclusions_not_usable(self):
        for conclusion in ("failure", "timed_out", "action_required", "startup_failure"):
            with self.subTest(conclusion=conclusion):
                info = {"status": "completed", "conclusion": conclusion, "headSha": self.MASTER}
                self.assertFalse(release.dispatch_run_usable(info, self.MASTER))

    def test_head_sha_mismatch_not_usable(self):
        info = {"status": "completed", "conclusion": "success", "headSha": self.STALE}
        self.assertFalse(release.dispatch_run_usable(info, self.MASTER))

    def test_running_empty_conclusion_matching_master_usable(self):
        for conclusion in ("", None):
            with self.subTest(conclusion=conclusion):
                info = {"status": "in_progress", "conclusion": conclusion, "headSha": self.MASTER}
                self.assertTrue(release.dispatch_run_usable(info, self.MASTER))

    def test_completed_success_matching_master_usable(self):
        info = {"status": "completed", "conclusion": "success", "headSha": self.MASTER}
        self.assertTrue(release.dispatch_run_usable(info, self.MASTER))

    def test_reverify_dispatch_uses_preflight_sha_and_rejects_cancelled(self):
        driver = SimpleNamespace(state={"steps": [
            {"name": "preflight", "data": {"master_sha": self.MASTER}},
            {"name": "dispatch-github", "data": {"github_run_id": 47859698471}},
        ]})
        cancelled = json.dumps({"status": "completed", "conclusion": "cancelled", "headSha": self.MASTER})
        with patch.object(release, "run_subprocess", return_value=(0, cancelled, "")) as mock_run:
            self.assertFalse(release.reverify_dispatch(driver))
            argv = mock_run.call_args.args[0]
            self.assertIn("status,conclusion,headSha", argv)

    def test_reverify_dispatch_resolves_live_master_when_preflight_absent(self):
        driver = SimpleNamespace(state={"steps": [
            {"name": "dispatch-github", "data": {"github_run_id": 99999}},
        ]})
        running = json.dumps({"status": "in_progress", "conclusion": "", "headSha": self.MASTER})
        with patch.object(release, "run_subprocess", side_effect=[
            (0, self.MASTER + "\n", ""),
            (0, running, ""),
        ]) as mock_run:
            self.assertTrue(release.reverify_dispatch(driver))
            self.assertEqual(mock_run.call_args_list[0].args[0], ["git", "rev-parse", "master"])


class TestApproveEnvironmentCompleted(unittest.TestCase):
    def _driver(self, run_id=47859698471):
        return SimpleNamespace(state={"steps": [
            {"name": "dispatch-github", "data": {"github_run_id": run_id}},
        ]})

    def test_completed_success_is_approved(self):
        info = {"status": "completed", "conclusion": "success"}
        self.assertTrue(release.check_completed_run_approval(info))
        with patch.object(release, "run_subprocess", side_effect=[
            (0, "[]", ""),
            (0, json.dumps(info), ""),
        ]):
            res = release.step_approve_environment(self._driver())
            self.assertEqual(res, {"environment_id": release.ENV_ID, "approved": True})

    def test_completed_cancelled_raises_step_failure(self):
        info = {"status": "completed", "conclusion": "cancelled"}
        with self.assertRaises(release.StepFailure) as ctx:
            release.check_completed_run_approval(info)
        self.assertIn("cancelled", str(ctx.exception))
        with patch.object(release, "run_subprocess", side_effect=[
            (0, "[]", ""),
            (0, json.dumps(info), ""),
        ]):
            with self.assertRaises(release.StepFailure) as step_ctx:
                release.step_approve_environment(self._driver())
            self.assertIn("cancelled", str(step_ctx.exception))

    def test_completed_failure_and_timed_out_raise_step_failure(self):
        for conclusion in ("failure", "timed_out"):
            with self.subTest(conclusion=conclusion):
                info = {"status": "completed", "conclusion": conclusion}
                with patch.object(release, "run_subprocess", side_effect=[
                    (0, "[]", ""),
                    (0, json.dumps(info), ""),
                ]):
                    with self.assertRaises(release.StepFailure) as ctx:
                        release.step_approve_environment(self._driver())
                    self.assertIn(conclusion, str(ctx.exception))


class TestResumeAfterMasterMove(unittest.TestCase):
    OLD_MASTER = "e4d8466b43f12ed52916233305f3777b387f5d25"
    NEW_MASTER = "6712e41b5a6ce94670fd34fb84813e7d33daddfc"
    EXE_SHA = "5ac88602" + "0" * 56

    def _driver(self, version="1.2.7", exe_sha=EXE_SHA):
        steps = [
            {"name": "preflight", "data": {"master_sha": self.NEW_MASTER}},
            {"name": "dispatch-github", "data": {"github_run_id": 47878241521}},
        ]
        if exe_sha is not None:
            steps.append({"name": "wait-github", "data": {"github_exe_sha256": exe_sha}})
        return SimpleNamespace(version=version, state={"steps": steps})

    def test_published_run_accepted_despite_master_move(self):
        run_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {
            "tag_name": "1.2.7",
            "assets": [{"name": "EasyKey.exe", "browser_download_url": "https://fixture/EasyKey.exe"}],
        }
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(run_info), ""),
            (0, json.dumps(rel_info), ""),
        ]), patch.object(release, "download_hash", return_value=(self.EXE_SHA, 12345)):
            self.assertTrue(release.reverify_dispatch(self._driver()))

    def test_cancelled_run_rejected(self):
        run_info = {"status": "completed", "conclusion": "cancelled", "headSha": self.OLD_MASTER}
        with patch.object(release, "run_subprocess", return_value=(0, json.dumps(run_info), "")) as mock_run:
            self.assertFalse(release.reverify_dispatch(self._driver()))
            self.assertEqual(mock_run.call_count, 1)

    def test_wrong_version_release_rejected(self):
        run_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {
            "tag_name": "1.2.6",
            "assets": [{"name": "EasyKey.exe", "browser_download_url": "https://fixture/EasyKey.exe"}],
        }
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(run_info), ""),
            (0, json.dumps(rel_info), ""),
        ]):
            self.assertFalse(release.reverify_dispatch(self._driver()))

    def test_hash_mismatch_rejected(self):
        run_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {
            "tag_name": "1.2.7",
            "assets": [{"name": "EasyKey.exe", "browser_download_url": "https://fixture/EasyKey.exe"}],
        }
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(run_info), ""),
            (0, json.dumps(rel_info), ""),
        ]), patch.object(release, "download_hash", return_value=("f" * 64, 12345)):
            self.assertFalse(release.reverify_dispatch(self._driver()))

    def test_approve_skip_on_completed_run(self):
        run_info = {"status": "completed", "conclusion": "success"}
        with patch.object(release, "gh_api", side_effect=[([], None), ([], None)]), \
             patch.object(release, "run_subprocess", return_value=(0, json.dumps(run_info), "")):
            self.assertTrue(release.reverify_approve(self._driver()))

    def test_published_run_accepted_without_saved_exe_sha(self):
        run_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {"tag_name": "1.2.7", "assets": []}
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(run_info), ""),
            (0, json.dumps(rel_info), ""),
        ]):
            self.assertTrue(release.reverify_dispatch(self._driver(exe_sha=None)))

    def test_step_approve_environment_skips_completed_run_on_pending_error(self):
        run_info = {"status": "completed", "conclusion": "success"}
        with patch.object(release, "run_subprocess", side_effect=[
            (1, "", "HTTP 500"),
            (0, json.dumps(run_info), ""),
        ]):
            res = release.step_approve_environment(self._driver())
            self.assertEqual(res, {"environment_id": release.ENV_ID, "approved": True})

    def _driver_with_candidate(self, dispatch_run_id=47900026983, wait_run_id=47878241521):
        wait_data = {"github_exe_sha256": self.EXE_SHA}
        if wait_run_id is not None:
            wait_data["github_run_id"] = wait_run_id
        return SimpleNamespace(
            version="1.2.7",
            state={"steps": [
                {"name": "preflight", "data": {"master_sha": self.NEW_MASTER}},
                {"name": "dispatch-github", "data": {"github_run_id": dispatch_run_id}},
                {"name": "wait-github", "data": wait_data},
            ]},
        )

    def test_reverify_dispatch_no_rewrite_on_published_candidate(self):
        driver = self._driver_with_candidate()
        dead_info = {"status": "completed", "conclusion": "cancelled", "headSha": self.OLD_MASTER}
        cand_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {
            "tag_name": "1.2.7",
            "assets": [{"name": "EasyKey.exe", "browser_download_url": "https://fixture/EasyKey.exe"}],
        }
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(dead_info), ""),
        ]), patch.object(release, "save_state") as mock_save:
            self.assertFalse(release.reverify_dispatch(driver))
        self.assertEqual(
            release.find_step(driver.state, "dispatch-github")["data"]["github_run_id"],
            47900026983,
        )
        mock_save.assert_not_called()

    def test_reverify_dispatch_fallback_rejects_exe_sha_mismatch_without_rewrite(self):
        driver = self._driver_with_candidate()
        queued_info = {"status": "queued", "conclusion": None, "headSha": self.OLD_MASTER}
        cand_info = {"status": "completed", "conclusion": "success", "headSha": self.OLD_MASTER}
        rel_info = {
            "tag_name": "1.2.7",
            "assets": [{"name": "EasyKey.exe", "browser_download_url": "https://fixture/EasyKey.exe"}],
        }
        with patch.object(release, "run_subprocess", side_effect=[
            (0, json.dumps(queued_info), ""),
            (0, json.dumps(cand_info), ""),
            (0, json.dumps(rel_info), ""),
        ]), patch.object(release, "download_hash", return_value=("f" * 64, 730968)), \
             patch.object(release, "save_state") as mock_save:
            self.assertFalse(release.reverify_dispatch(driver))
        self.assertEqual(
            release.find_step(driver.state, "dispatch-github")["data"]["github_run_id"],
            47900026983,
        )
        mock_save.assert_not_called()

    def test_reverify_dispatch_rejects_failed_run_with_no_candidate(self):
        driver = self._driver_with_candidate(wait_run_id=None)
        failed_info = {"status": "completed", "conclusion": "failure", "headSha": self.OLD_MASTER}
        with patch.object(release, "run_subprocess", return_value=(0, json.dumps(failed_info), "")), \
             patch.object(release, "save_state") as mock_save:
            self.assertFalse(release.reverify_dispatch(driver))
        self.assertEqual(
            release.find_step(driver.state, "dispatch-github")["data"]["github_run_id"],
            47900026983,
        )
        mock_save.assert_not_called()

    def test_reverify_dispatch_accepts_usable_recorded_run_without_rewrite(self):
        driver = self._driver_with_candidate()
        usable_info = {"status": "in_progress", "conclusion": None, "headSha": self.NEW_MASTER}
        with patch.object(release, "run_subprocess", return_value=(0, json.dumps(usable_info), "")) as mock_run, \
             patch.object(release, "save_state") as mock_save:
            self.assertTrue(release.reverify_dispatch(driver))
        self.assertEqual(mock_run.call_count, 1)
        self.assertEqual(
            release.find_step(driver.state, "dispatch-github")["data"]["github_run_id"],
            47900026983,
        )
        mock_save.assert_not_called()


class TestReport(unittest.TestCase):
    def test_report_includes_journey_legs_and_github_virustotal(self):
        classification = {
            "scope": "CORE",
            "from_ref": "1.2.6",
            "to_ref": "1.2.7",
            "reason": "diff touches no installer/uninstaller/updater surface",
            "hits": [],
        }
        legs = {
            "steps": ["rig-preflight"],
            "skipped": [{
                "step": "uninstall-check",
                "reason": "core-scope: diff touches no installer/uninstaller/updater surface",
            }],
        }
        driver = SimpleNamespace(version="1.2.7", state={"steps": [
            {"name": "dispatch-github", "status": "done", "data": {"github_run_id": 42}},
            {"name": "wait-github", "status": "done", "data": {
                "github_exe_sha256": "a" * 64,
                "github_exe_size": 123,
            }},
            {"name": "verify", "status": "done", "data": {
                "github_vt": "VirusTotal: https://fixture/vt (malicious=0, suspicious=0)",
                "github_vt_status": "completed",
                "github_vt_malicious": 0,
                "github_vt_suspicious": 0,
                "notes_replay_github": "notes OK",
            }},
            {"name": "journey", "status": "done", "data": {
                "legs": {"classification": classification, "legs": legs},
            }},
        ]})
        with tempfile.TemporaryDirectory() as td, patch.object(release, "RELEASE_DIR", Path(td)):
            res = release.step_report(driver)
            text = Path(res["report"]).read_text(encoding="utf-8")
        self.assertIn("## Journey legs", text)
        self.assertIn("| uninstall-check | skipped: core-scope:", text)
        self.assertIn("## VirusTotal", text)
        self.assertIn("- GitHub: VirusTotal: https://fixture/vt (malicious=0, suspicious=0)", text)
        self.assertIn("malicious=0", text)
        self.assertNotIn("GitLab scan", text)
        self.assertNotIn("Exe sha256 match", text)

    def test_report_refuses_pass_without_malicious_evidence(self):
        driver = SimpleNamespace(version="1.2.7", state={"steps": [
            {"name": "verify", "status": "done", "data": {
                "github_vt": None,
                "notes_replay_github": "notes OK",
            }},
        ]})
        with tempfile.TemporaryDirectory() as td, patch.object(release, "RELEASE_DIR", Path(td)):
            with self.assertRaises(StepFailure) as ctx:
                release.step_report(driver)
            self.assertEqual(ctx.exception.step, "report")
            self.assertIn("VirusTotal evidence", ctx.exception.message)
            self.assertFalse((Path(td) / ".release-report-1.2.7.md").exists())


class TestGitlabMirrorIntegrity(unittest.TestCase):
    def test_gitlab_ci_is_mirror_integrity_only(self):
        ci_text = (Path(__file__).resolve().parents[2] / ".gitlab-ci.yml").read_text(encoding="utf-8")
        self.assertIn("mirror-integrity:", ci_text)
        self.assertIn("refs/heads/master", ci_text)
        self.assertNotIn("EASYKEY_RELEASE_FALLBACK", ci_text)
        self.assertNotIn("release-fallback", ci_text)
        self.assertNotIn("engine-tests", ci_text)


class TestVtSecretPreflight(unittest.TestCase):
    def test_secret_in_repository_passes(self):
        with patch.object(release, "run_subprocess",
                          return_value=(0, json.dumps([{"name": "VT_API_KEY"}]), "")):
            self.assertEqual(release.require_vt_secret(), "repository")

    def test_secret_in_release_environment_passes(self):
        with patch.object(release, "run_subprocess", side_effect=[
            (0, "[]", ""),
            (0, json.dumps([{"name": "VT_API_KEY"}]), ""),
        ]):
            self.assertEqual(release.require_vt_secret(), "environment:release")

    def test_absent_secret_blocks(self):
        with patch.object(release, "run_subprocess", side_effect=[
            (0, "[]", ""),
            (0, "[]", ""),
        ]):
            with self.assertRaises(StepFailure) as ctx:
                release.require_vt_secret()
            self.assertEqual(ctx.exception.step, "preflight")
            self.assertIn("VT_API_KEY", ctx.exception.message)
            self.assertIn("refusing to publish", ctx.exception.message)

    def test_unreadable_secrets_block(self):
        with patch.object(release, "run_subprocess", return_value=(1, "", "HTTP 403")):
            with self.assertRaises(StepFailure) as ctx:
                release.require_vt_secret()
            self.assertIn("cannot read", ctx.exception.message)

    def test_preflight_blocks_before_git_or_dispatch(self):
        with patch.object(release, "validate_manifest_actions"), \
             patch.object(release, "require_vt_secret",
                          side_effect=StepFailure("preflight", "VT gate: VT_API_KEY absent")), \
             patch.object(release, "run_subprocess", return_value=(0, "OK", "")) as run:
            with self.assertRaisesRegex(StepFailure, "VT_API_KEY"):
                release.step_preflight(SimpleNamespace(version="1.2.7"))
            self.assertEqual(run.call_count, 2)


class TestReverifyPreflight(unittest.TestCase):
    def test_reverify_preflight_refreshes_master_sha(self):
        driver = SimpleNamespace(state={"steps": [
            {"name": "preflight", "status": "done", "data": {"master_sha": "stale_sha_000"}},
        ]})
        with patch.object(release, "step_preflight", return_value={"master_sha": "fresh_sha_111", "timestamp_urls": []}), \
             patch.object(release, "save_state") as mock_save:
            ok = release.reverify_preflight(driver)
        self.assertTrue(ok)
        self.assertEqual(release.find_step(driver.state, "preflight")["data"]["master_sha"], "fresh_sha_111")
        mock_save.assert_called_once_with(driver.state)


def find_status(state, name):
    for s in state.get("steps", []):
        if s.get("name") == name:
            return s.get("status")
    return None


if __name__ == "__main__":
    unittest.main()
