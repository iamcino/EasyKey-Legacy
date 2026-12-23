#!/usr/bin/env python3
"""Session-2 release journey supervisor. No product operations before rig preflight."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import time
try:
    from .journey_types import JourneyFailure
    from . import journey_legs
except ImportError:
    from journey_types import JourneyFailure
    import journey_legs

STEPS = ('rig-preflight', 'pre-state-capture', 'upgrade-trigger', 'restart-detection',
         'tray-label-checks', 'typing-check', 'uninstall-check')

class EventLog:
    def __init__(self, path, attempt):
        self.path, self.attempt = Path(path), attempt
    def emit(self, step, status, *, pid=None, exe_sha256=None, screenshot=None, assertion=None):
        event = dict(ts=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                     attempt=self.attempt, step=step, status=status, pid=pid,
                     exe_sha256=exe_sha256, screenshot=str(screenshot) if screenshot else None,
                     assertion=assertion or {'kind': 'step', 'expected': 'pass', 'actual': status, 'score': None})
        with self.path.open('ab') as stream:
            stream.write((json.dumps(event, ensure_ascii=False) + '\n').encode('utf-8'))
            stream.flush()
            os.fsync(stream.fileno())

def sha256(path):
    with open(path, 'rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def trace_restart(old_pid, expected_path, expected_sha256, snapshot, digest=sha256,
                  *, timeout=45, interval=.25, updater_ran=None, updater_observed=None,
                  update_ui_observed=None, updater_process_observed=None, trigger_fired=None,
                  trigger_menu_open=None, tray_menu_open=None, menu_open=None,
                  exe_changed=None, update_prompt_open=None, update_prompt_observed=None,
                  update_prompt_confirmed=None, **kwargs):
    deadline = time.monotonic() + timeout
    previous = None
    reason = 'new_pid_absent'
    # An update prompt that the rig opened but never confirmed is a trigger/rig
    # defect, not a product failure. Track both the recorded observation and a
    # live probe so a still-open prompt at timeout classifies as a rig reason.
    prompt_seen = bool(update_prompt_observed)
    prompt_class = kwargs.get('update_prompt_class')
    def prompt_present():
        if update_prompt_open is None:
            return False
        try:
            return bool(update_prompt_open())
        except Exception:
            return False
    normalize = lambda path: os.path.normcase(os.path.abspath(path)).casefold()
    # From 1.6.6 a file named EasyKey.exe renames itself to "EasyKey Legacy.exe"
    # in the same folder on its first start; Windows may report either path.
    renamed_path = os.path.join(os.path.dirname(str(expected_path)), 'EasyKey Legacy.exe')
    expected_paths = {normalize(expected_path), normalize(renamed_path)}
    def installed_digest():
        try:
            return digest(renamed_path).lower()
        except OSError:
            return digest(expected_path).lower()
    updater_signal = bool(updater_ran or updater_observed or update_ui_observed
                         or updater_process_observed
                         or kwargs.get('updater') or kwargs.get('update_ui')
                         or kwargs.get('updater_process'))
    if trigger_fired is True:
        updater_signal = True
    if exe_changed is True:
        updater_signal = True
    menu_signal = trigger_menu_open if trigger_menu_open is not None else tray_menu_open
    if menu_signal is None:
        menu_signal = menu_open
    saw_updater = updater_signal
    while time.monotonic() < deadline:
        if prompt_present():
            prompt_seen = True
        processes = snapshot()
        if any('easykeyupdater' in normalize(path) for _, path in processes):
            saw_updater = True
        if any(pid == old_pid for pid, _ in processes):
            reason, previous = 'old_pid_alive', None
            candidates = [pid for pid, path in processes
                          if pid != old_pid and normalize(path) in expected_paths]
            if candidates:
                saw_updater = True
        else:
            candidates = [pid for pid, path in processes if pid != old_pid and normalize(path) in expected_paths]
            if len(candidates) == 1:
                pid = candidates[0]
                saw_updater = True
                try:
                    actual = installed_digest()
                except OSError:
                    previous = None
                else:
                    if actual != expected_sha256.lower():
                        raise JourneyFailure(1, 'exe_sha256_mismatch', details={'expected':expected_sha256,'actual':actual})
                    if previous == pid:
                        return {'new_pid':pid, 'exe_sha256':actual}
                    previous = pid
            else:
                previous = None
                reason = 'new_pid_absent' if not candidates else 'multiple_new_pids'
        time.sleep(interval)
    if reason == 'old_pid_alive':
        # A prompt still showing at timeout (or one explicitly recorded as not
        # confirmed) means the rig never accepted the update offer. That is a
        # trigger/rig classification with its own reason - never a product
        # failure. If the prompt closed but the old pid survived, the product
        # did start the updater and stalled, which stays a product failure.
        prompt_still_open = prompt_present()
        if prompt_still_open or (prompt_seen and update_prompt_confirmed is False):
            details = {'prompt_open': prompt_still_open,
                       'prompt_observed': prompt_seen,
                       'prompt_confirmed': update_prompt_confirmed}
            if prompt_class:
                details['prompt_window_class'] = prompt_class
            raise JourneyFailure(2, 'update_prompt_unconfirmed', details=details)
        if (saw_updater or updater_signal or trigger_fired is True
                or menu_signal is True or exe_changed is True):
            raise JourneyFailure(1, 'old_pid_alive',
                                 details={'updater_observed': True})
        raise JourneyFailure(2, 'trigger_not_fired',
                             details={'updater_observed': False,
                                      'trigger_menu_open': bool(menu_signal) if menu_signal is not None else False})
    raise JourneyFailure(1, reason)

def supervise(backend, root, to_version, *, cooldown=5, legs=None, scope=None):
    for attempt in range(1, 3):
        directory = Path(root) / ('.journey-' + to_version + '-' + str(attempt))
        # Allocate without overwriting evidence from any earlier invocation.
        suffix = 0
        while True:
            candidate = directory if not suffix else directory.with_name(directory.name + '-' + str(suffix))
            try:
                candidate.mkdir(parents=True, exist_ok=False)
                directory = candidate
                break
            except FileExistsError:
                suffix += 1
        log = EventLog(directory / 'events.jsonl', attempt)
        run_steps = list(legs['steps']) if legs else list(STEPS)
        skipped = list(legs['skipped']) if legs else []
        verdict = {'verdict':'pass', 'exit_code':0, 'attempt':attempt,
                   'events_path':str(log.path), 'old_pid':None, 'new_pid':None, 'exe_sha256':None,
                   'scope':scope, 'steps_run':run_steps, 'skipped':skipped}
        for skipped_leg in skipped:
            log.emit(skipped_leg['step'], 'skipped',
                     assertion={'kind':'leg-skip', 'expected':'run in FULL scope',
                                'actual':'skipped', 'score':None,
                                'details':{'reason':skipped_leg['reason']}})
        for step in run_steps:
            log.emit(step, 'start')
            try:
                data = backend.run_step(step, directory) or {}
                for key in ('old_pid','new_pid','exe_sha256'):
                    if key in data:
                        verdict[key] = data[key]
                log.emit(step, 'pass', pid=data.get('pid', verdict.get('new_pid')),
                         exe_sha256=data.get('exe_sha256'), screenshot=data.get('screenshot'),
                         assertion=data.get('assertion'))
            except JourneyFailure as exc:
                status = 'rig-failure' if exc.code == 2 else 'product-failure'
                shot = directory / ('01-preflight.png' if step == 'rig-preflight' else 'failure.png')
                log.emit(step, status, screenshot=shot if shot.exists() else None,
                         assertion={'kind':'failure','expected':'pass','actual':exc.reason,
                                    'score':None, 'details':exc.details})
                verdict.update(verdict=status, exit_code=exc.code, reason=exc.reason)
                retry = exc.code == 2 and exc.transient and exc.reason != 'RIG_NO_INPUT_DESKTOP' and attempt < 2
                if not retry:
                    return verdict
                time.sleep(cooldown)
                try:
                    backend.reset()
                except JourneyFailure as reset_error:
                    verdict.update(reason=reset_error.reason, exit_code=reset_error.code)
                    return verdict
                break
        else:
            return verdict
    return verdict

def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--from-version', required=True)
    parser.add_argument('--to-version', required=True)
    parser.add_argument('--expected-sha256', required=True)
    parser.add_argument('--json-out', type=Path, required=True)
    parser.add_argument('--dry-run', action='store_true')
    parser.add_argument('--from-exe', type=Path)
    parser.add_argument('--to-exe', type=Path)
    parser.add_argument('--templates', type=Path, default=Path(__file__).parent / 'templates' / 'light')
    parser.add_argument('--hook-replay', type=Path, default=Path(__file__).parent / 'HookReplaySpot.exe')
    parser.add_argument('--scope', choices=('FULL', 'CORE'), default='FULL',
                        help='journey leg scope selected by the driver diff classifier')
    parser.add_argument('--scope-reason', default=None,
                        help='classifier reason recorded in the verdict')
    args = parser.parse_args(argv)
    legs = journey_legs.legs_for(args.scope)
    if not re.fullmatch(r'[0-9a-fA-F]{64}', args.expected_sha256):
        parser.error('--expected-sha256 must contain 64 hexadecimal characters')
    if any(not re.fullmatch(r'[A-Za-z0-9._-]+', version) for version in (args.from_version, args.to_version)):
        parser.error('versions must be safe directory names')
    if args.dry_run:
        verdict = {'verdict':'dry-run','exit_code':0,'steps':list(legs['steps']),
                   'skipped':legs['skipped'], 'scope':args.scope,
                   'scope_reason':args.scope_reason,
                   'from_version':args.from_version,'to_version':args.to_version}
    else:
        try:
            try:
                from .journey_windows import WindowsJourney
            except ImportError:
                from journey_windows import WindowsJourney
            backend = WindowsJourney(args)
            verdict = supervise(backend, args.json_out.resolve().parent, args.to_version,
                                legs=legs, scope=args.scope)
            verdict['scope_reason'] = args.scope_reason
        except (ImportError, OSError) as exc:
            verdict = {'verdict':'rig-failure', 'exit_code':2, 'reason':'RIG_DEPENDENCY_ERROR', 'error':str(exc)}
        except JourneyFailure as exc:
            verdict = {'verdict':'rig-failure' if exc.code == 2 else 'product-failure',
                       'exit_code':exc.code,'reason':exc.reason}
    args.json_out.parent.mkdir(parents=True, exist_ok=True)
    with args.json_out.open('wb') as stream:
        stream.write((json.dumps(verdict, indent=2) + '\n').encode('utf-8'))
        stream.flush()
        os.fsync(stream.fileno())
    print(json.dumps(verdict))
    return verdict['exit_code']

if __name__ == '__main__':
    sys.exit(main())
