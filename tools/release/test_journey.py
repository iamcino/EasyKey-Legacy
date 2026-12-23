"""Offline characterization: row isolation, failure taxonomy and restart proof."""
import json
import tempfile
import unittest
from types import SimpleNamespace
from pathlib import Path
from unittest.mock import patch
import numpy as np
from journey_vision import verify_label, check_black_frame
from journey import EventLog, JourneyFailure, trace_restart, supervise

class VisionTests(unittest.TestCase):
    def setUp(self):
        rng = np.random.default_rng(42)
        self.vi = rng.integers(20, 240, (12, 90, 3), dtype=np.uint8)
        self.en = rng.integers(20, 240, (12, 90, 3), dtype=np.uint8)
        self.scene = np.full((50, 100, 3), 245, dtype=np.uint8)
        self.scene[0:12, 0:90] = self.vi
        self.scene[25:37, 0:90] = self.en
    def test_positive_with_rival_elsewhere(self):
        result = verify_label(self.scene, self.vi, [self.en], (0, 0, 90, 12))
        self.assertTrue(result['passed'])
        self.assertGreaterEqual(result['margin'], .15)
    def test_wrong_tray_label_fails(self):
        self.scene[0:12, 0:90] = self.en
        self.assertFalse(verify_label(self.scene, self.vi, [self.en], (0, 0, 90, 12))['passed'])
    def test_black_screenshot_is_rig_failure(self):
        with self.assertRaises(JourneyFailure) as caught:
            verify_label(np.zeros_like(self.scene), self.vi, [self.en], (0, 0, 90, 12))
        self.assertEqual(caught.exception.code, 2)
        self.assertEqual(caught.exception.reason, 'RIG_NO_INPUT_DESKTOP')
    def test_roi_is_mandatory(self):
        with self.assertRaises((ValueError, TypeError)):
            verify_label(self.scene, self.vi, [self.en], None)
    def test_invalid_roi_fails_closed(self):
        with self.assertRaises(JourneyFailure) as caught:
            verify_label(self.scene, self.vi, [self.en], (99, 49, 90, 12))
        self.assertEqual(caught.exception.code, 2)

class TracerTests(unittest.TestCase):
    def trace(self, snapshots, digest='abc', timeout=.01, **kwargs):
        snapshots = iter(snapshots)
        last = []
        def snap():
            nonlocal last
            last = next(snapshots, last)
            return last
        ticks = iter(i * .001 for i in range(1000))
        with patch('journey.time.monotonic', side_effect=lambda: next(ticks)), patch('journey.time.sleep'):
            return trace_restart(10, 'C:/EasyKey.exe', 'abc', snap,
                                 lambda path: digest, timeout=timeout, interval=0, **kwargs)
    def test_renamed_exe_is_the_new_build(self):
        # From 1.6.6 the new exe renames itself on its first start.
        result = self.trace([[(10, 'C:/EasyKey.exe')], [],
                             [(11, 'C:/EasyKey Legacy.exe')], [(11, 'C:/EasyKey Legacy.exe')]],
                            trigger_menu_open=True)
        self.assertEqual(result['new_pid'], 11)
    def test_absent_new_pid_fails(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[]])
        self.assertEqual(caught.exception.reason, 'new_pid_absent')
        self.assertEqual(caught.exception.code, 1)
    def test_old_pid_must_terminate(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe'), (11, 'C:/EasyKey.exe')]])
        self.assertEqual(caught.exception.reason, 'old_pid_alive')

    def test_trigger_not_fired_is_rig_failure(self):
        # 04:42 evidence shape: old pid alive, no updater process or menu.
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe')]])
        self.assertEqual(caught.exception.code, 2)
        self.assertEqual(caught.exception.reason, 'trigger_not_fired')

    def test_product_failure_shape_still_rc1(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe'), (11, 'C:/EasyKey.exe')]])
        self.assertEqual(caught.exception.code, 1)
        self.assertEqual(caught.exception.reason, 'old_pid_alive')

    def test_confirmed_update_prompt_allows_restart(self):
        # The prompt was accepted; the updater restarts the new build.
        result = self.trace([[(10, 'C:/EasyKey.exe')], [],
                             [(11, 'C:/EasyKey.exe')], [(11, 'C:/EasyKey.exe')]],
                            update_prompt_observed=True, update_prompt_confirmed=True,
                            update_prompt_open=lambda: False)
        self.assertEqual(result['new_pid'], 11)
        self.assertEqual(result['exe_sha256'], 'abc')

    def test_unconfirmed_update_prompt_is_rig_failure(self):
        # Defect shape: old pid alive, updater candidate present (the old
        # product-failure classification) but the real prompt is still up
        # because the rig never accepted it. Must be a rig reason, code 2.
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe'), (11, 'C:/EasyKey.exe')]],
                       update_prompt_observed=True, update_prompt_confirmed=False,
                       update_prompt_open=lambda: True)
        self.assertEqual(caught.exception.code, 2)
        self.assertEqual(caught.exception.reason, 'update_prompt_unconfirmed')
        self.assertTrue(caught.exception.details['prompt_open'])

    def test_prompt_recorded_unconfirmed_is_rig_failure(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe'), (11, 'C:/EasyKey.exe')]],
                       update_prompt_observed=True, update_prompt_confirmed=False,
                       update_prompt_open=lambda: False)
        self.assertEqual(caught.exception.code, 2)
        self.assertEqual(caught.exception.reason, 'update_prompt_unconfirmed')

    def test_confirmed_prompt_with_stalled_restart_stays_product_failure(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(10, 'C:/EasyKey.exe'), (11, 'C:/EasyKey.exe')]],
                       update_prompt_observed=True, update_prompt_confirmed=True,
                       update_prompt_open=lambda: False)
        self.assertEqual(caught.exception.code, 1)
        self.assertEqual(caught.exception.reason, 'old_pid_alive')
    def test_two_consecutive_polls(self):
        self.assertEqual(self.trace([[], [(11, 'C:/EasyKey.exe')], [],
                                     [(12, 'C:/EasyKey.exe')], [(12, 'C:/EasyKey.exe')]])['new_pid'], 12)
    def test_wrong_path_is_not_restart(self):
        with self.assertRaises(JourneyFailure):
            self.trace([[(11, 'C:/other/EasyKey.exe')]])
    def test_hash_mismatch_fails(self):
        with self.assertRaises(JourneyFailure) as caught:
            self.trace([[(11, 'C:/EasyKey.exe')]], digest='bad')
        self.assertEqual(caught.exception.reason, 'exe_sha256_mismatch')
    def test_sharing_violation_is_bounded(self):
        with self.assertRaises(JourneyFailure):
            trace_restart(10, 'C:/EasyKey.exe', 'abc', lambda: [(11, 'C:/EasyKey.exe')],
                          lambda p: (_ for _ in ()).throw(PermissionError()), timeout=.01, interval=0)

class JournalTests(unittest.TestCase):
    def test_schema_utf8_and_fsync(self):
        with tempfile.TemporaryDirectory() as tmp, patch('journey.os.fsync') as sync:
            log = EventLog(Path(tmp) / 'events.jsonl', 1)
            log.emit('typing-check', 'pass', assertion={'kind':'text','expected':'tiếng','actual':'tiếng','score':1})
            record = json.loads(log.path.read_text(encoding='utf-8'))
            self.assertEqual(set(record), {'ts','attempt','step','status','pid','exe_sha256','screenshot','assertion'})
            self.assertEqual(record['attempt'], 1)
            sync.assert_called_once()
    def test_no_retry_for_product_or_no_desktop(self):
        for failure in [JourneyFailure(1, 'wrong_label'), JourneyFailure(2, 'RIG_NO_INPUT_DESKTOP')]:
            with tempfile.TemporaryDirectory() as tmp:
                class Fake:
                    calls = 0
                    def run_step(self, step, directory):
                        self.calls += 1
                        raise failure
                    def reset(self):
                        raise AssertionError('must not reset')
                fake = Fake()
                verdict = supervise(fake, Path(tmp), '1.2.6', cooldown=0)
                self.assertEqual(fake.calls, 1)
                self.assertEqual(verdict['exit_code'], failure.code)
    def test_transient_retry_has_unique_attempt_dirs(self):
        with tempfile.TemporaryDirectory() as tmp:
            class Fake:
                calls = 0
                resets = 0
                def run_step(self, step, directory):
                    self.calls += 1
                    raise JourneyFailure(2, 'RIG_FOCUS_LOST', transient=True)
                def reset(self):
                    self.resets += 1
            fake = Fake()
            verdict = supervise(fake, Path(tmp), '1.2.6', cooldown=0)
            self.assertEqual(fake.calls, 2)
            self.assertEqual(fake.resets, 1)
            self.assertEqual(len(list(Path(tmp).glob('.journey-*'))), 2)
            self.assertEqual(verdict['exit_code'], 2)

    def test_find_template_center_locates_embedded_template(self):
        import numpy as np
        import journey_vision as vision
        rng = np.random.default_rng(7)
        scene = rng.integers(0, 255, (200, 300, 3), dtype=np.uint8)
        template = scene[60:80, 120:170].copy()
        center, score = vision.find_template_center(scene, template, [50, 40, 220, 140])
        self.assertGreaterEqual(score, vision.MATCH_THRESHOLD)
        self.assertEqual(center, (145, 70))

    def test_find_template_center_absent_scores_low(self):
        import numpy as np
        import journey_vision as vision
        rng = np.random.default_rng(11)
        scene = rng.integers(0, 255, (200, 300, 3), dtype=np.uint8)
        template = rng.integers(0, 255, (20, 50, 3), dtype=np.uint8)
        _, score = vision.find_template_center(scene, template, [0, 0, 300, 200])
        self.assertLess(score, vision.MATCH_THRESHOLD)


class RemoveAccountTests(unittest.TestCase):
    def adapter(self):
        import journey_windows
        rig = object.__new__(journey_windows.WindowsJourney)
        rig.old_pid = 10
        rig.new_pid = 11
        return rig

    def test_occluder_dismissed_then_point_owned(self):
        rig = self.adapter()
        owners = [(900, 777), (901, 11)]
        posts = []
        rig._point_root_pid = lambda x, y: owners.pop(0) if owners else (901, 11)
        rig.user = SimpleNamespace(PostMessageW=lambda hwnd, msg, w, l: posts.append((hwnd, msg)))
        self.assertTrue(rig._dismiss_occluder_at(100, 100, 11))
        self.assertEqual(posts, [(900, 0x0010)])

    def test_occluder_never_clears_fails_closed(self):
        rig = self.adapter()
        rig._point_root_pid = lambda x, y: (900, 777)
        rig.user = SimpleNamespace(PostMessageW=lambda *a: None)
        rig.foreground = lambda hwnd: None
        rig.send_key = lambda key: None
        rig._uia_button_center = lambda hwnd, names: None
        rig.click = lambda x, y: None
        self.assertFalse(rig._dismiss_occluder_at(100, 100, 11))

    def test_occluder_clears_on_escape_step(self):
        rig = self.adapter()
        state = {'cleared': False}
        rig._point_root_pid = lambda x, y: (901, 11) if state['cleared'] else (900, 777)
        rig.user = SimpleNamespace(PostMessageW=lambda *a: None)
        rig.foreground = lambda hwnd: None
        rig.send_key = lambda key: state.update(cleared=True)
        rig._uia_button_center = lambda hwnd, names: None
        rig.click = lambda x, y: None
        self.assertTrue(rig._dismiss_occluder_at(100, 100, 11))

    def test_vanished_process_error_is_only_87(self):
        import journey_windows
        self.assertTrue(journey_windows.WindowsJourney._process_vanished(87))
        self.assertFalse(journey_windows.WindowsJourney._process_vanished(5))
        self.assertFalse(journey_windows.WindowsJourney._process_vanished(0))

    def test_missing_remove_button_is_rig_failure(self):
        import journey_windows
        from journey_types import JourneyFailure
        rig = self.adapter()
        rig._settings_hwnd = lambda pid: 42
        rig.foreground = lambda hwnd: None
        rig._scroll_settings_bottom = lambda hwnd, pid: None
        # Restored-expander contract (2026-12-10): no registry state
        # probes exist anymore; the window is modelled already
        # expanded - its height sits well past the compact baseline
        # the rig recorded for it - so the flow reaches the Remove
        # button search, which is the failure under test.
        def get_window_rect(hwnd, ref):
            rect = ref._obj
            rect.left, rect.top, rect.right, rect.bottom = (0, 0, 440, 700)
            return True
        rig.user = SimpleNamespace(GetWindowRect=get_window_rect)
        rig._settings_compact_height = {42: 250}
        rig._dismiss_occluder_at = lambda x, y, pid: True
        rig.click = lambda x, y: None
        rig.shot = lambda directory, name: None
        # The System header point derives from a fresh advanced-row
        # match; the Remove template stays absent, which is the
        # failure under test.
        rig.templates = {'advanced-row.png': object()}
        vision_module = journey_windows.vision
        original_find = vision_module.find_template_center
        original_capture = vision_module.capture
        vision_module.find_template_center = (
            lambda scene, template, roi: ((320, 300), 0.99))
        vision_module.capture = lambda: None
        try:
            with self.assertRaises(JourneyFailure) as ctx:
                rig.remove_account(Path('.'))
        finally:
            vision_module.find_template_center = original_find
            vision_module.capture = original_capture
        self.assertEqual(ctx.exception.code, 2)
        self.assertEqual(ctx.exception.reason, 'RIG_REMOVE_BUTTON_NOT_FOUND')


if __name__ == '__main__':
    unittest.main()
