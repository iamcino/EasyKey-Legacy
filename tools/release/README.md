# EasyKey Release Runbook

## Release PR shape (standard: combined fix+bump)

The standard EasyKey release is one PR carrying the fix commit(s) plus one bump
commit on top produced by `python tools/bump-version.py <version> <code> <date>`.
One Lux gate covers the whole PR; branch protection is unchanged. The version
number is auto-derived by the numbering rules; it is not an owner choice.

Verify a combined PR with the same gates CI runs:

```
python tools/check-version-consistency.py
python tools/release/verify_notes.py <version>
python -m unittest discover -s tools/release -p "test_release*.py" -v
```

## Release model (GitHub-only driver)

GitHub Actions (`.github/workflows/msbuild.yml`) is the single build-and-sign path.
GitLab is a mirror only (no release jobs in the driver). The release driver runs the
GitHub publish flow and verifies the published GitHub release.

1. Run the driver from a clean `master` checkout:
   ```
   python tools/release/release.py run <version>
   ```
2. `release.py` runs `preflight`, dispatches `msbuild.yml` on GitHub, approves the `release` environment, and waits for the GitHub release to publish (`wait-github`), recording `github_exe_sha256`.
3. `verify` confirms the GitHub `version.json` asset, the `virustotal-<version>.json` asset (clean `malicious=0` evidence), and release notes replay for the version.
4. `journey` runs the configured release journey (or records a skipped-pending state when prerequisites are not present).
5. `report` writes the local release report under `tools/release/.release-report-<version>.md`. It refuses to write a report unless the saved VirusTotal evidence is clean (`malicious=0`), so a release verdict cannot read as PASS without that evidence.

The GitLab mirror may follow repository mirroring policy, but the release driver does not
play or wait on GitLab release jobs.

## VirusTotal pre-publish gate

A release is fail-closed on VirusTotal evidence:

- Driver `preflight` reads the repository and `release` environment secret names and
  refuses to dispatch when `VT_API_KEY` is absent (or unreadable).
- The MSBuild `release` job runs `tools/virustotal/scan.py` after signing and before
  `gh release create`, then `tools/virustotal/gate.py` with `--require-key`. An empty
  `VT_API_KEY`, a skipped scan, a missing executable result, a hash mismatch, or
  `malicious`/`suspicious` above zero stops the job before publish.
- The clean report is attached to the release as `virustotal-<version>.json`, and the
  driver `verify` step re-validates that asset. Missing or skipped evidence fails
  `verify`, so no release report (and no PASS verdict) is produced.

Negative check (must block before publish):

```
python tools/virustotal/gate.py vt.json --version <version> --require-key
```
with `VT_API_KEY` unset or empty exits non-zero; so does any report whose status is not
`completed` or whose `malicious` count is not 0.

## Recording actions before release

Record `templates/light/manifest.json` actions on the rig BEFORE running
`release.py`. Use an Active, unlocked session 2 at 1280x800 / 96 DPI against
the installed from-version exe. Record all five arrays: `upgrade-trigger`,
`open-tray`, `open-input-method`, `select-vietnamese-telex`, and `uninstall`.
Each array must contain at least one step object with a non-empty `window_class`
or `click:[x,y]` (two numbers), or both. Optional `button` is `left` or `right`
(default `left`); optional `wait` is a finite non-negative number (default 0.25).
Use actual top-level window classes and recorded screen clicks. Validate the
recordings on the fixed rig; preflight checks structure, not coordinate sanity.

Run from clean master after local master and origin/master agree. Preflight enforces
recorded actions before any publish step and retains the clean-tree and host SHA
equality gates.

If journey returns rc2 (rig-failure) after publish, fix the rig/actions, commit any
manifest changes to master and fast-forward the mirror as needed, restore the installed
from-version rig as needed, then run `python tools/release/release.py resume`.
Resume loads `tools/release/.release-state.json`, re-verifies completed steps and
skips them when verification succeeds, then reruns the failed journey without
re-publishing. Preserve the state file and published run identifiers. If a completed
step no longer verifies, stop and investigate before proceeding.

Journey rc1 (product-failure) halts before report and is not resumable into a pass.
The driver preserves a saved product failure as terminal. Fix the product and
perform a separately reviewed release attempt; do not clear failed evidence to
claim that the failed release passed.

## Journey harness (P5)

Install dependencies: `python -m pip install -r tools/release/requirements.txt`.
Offline checks: `python -m unittest discover -s tools/release -p "test_*.py" -v`.
CI runs these checks without an interactive desktop.

Live runs require unlocked console session 2, 1280x800, 96 DPI. Stage the verified
from exe at `%LOCALAPPDATA%/Programs/EasyKey/EasyKey.exe` with no EasyKey process
already running. Example:

```
python tools/release/journey.py --from-version 1.2.6 --to-version VERSION --expected-sha256 SHA256 --from-exe C:/projects/easykey-aaa/dl126/EasyKey.exe --json-out tools/release/.journey-verdict.json
```

The driver reads journey_from_version (default 1.2.6) and journey_from_exe from
its state and uses the verified GitHub target hash. The target must be available
to the real updater. The adapter never substitutes exe copies for upgrade or
registry deletion for uninstall. --dry-run produces a plan, never pass evidence.

The upgrade-trigger step now confirms the offer dialog itself. After the tray
action, `WindowsJourney.confirm_update` waits for the prompt (class
`EasyKeyFluentWindow`, configured by the manifest `upgrade_confirm` block, default
timeout 25 s) and sends Enter, which the dialog maps to its focused main button,
Update. The screenshot-verified Update point (673,409 at 1280x800/96 DPI) seeds
the geometry but is not a fixed click: the dialog is placed with CW_USEDEFAULT,
so its absolute origin is not guaranteed across runs at the fixed geometry. A
prompt that never appears fails closed as the rig reason
`update_prompt_not_found`. A prompt still up when restart detection times out is
classified `update_prompt_unconfirmed` (exit 2), never the `old_pid_alive` product
failure. The prompt is selected as the FluentWindow that appears after the
trigger, so a coexisting startup notice ("What's new") does not hide it. Startup
notices are closed before the tray and uninstall checks so their window-class
steps resolve the dialog they mean.

The tray menu is opened with `WM_TRAYMESSAGE` right-click at the fixed cursor
point (970,675), not by clicking a taskbar icon that Windows can move between
the hidden overflow and the visible tray. The menu then lands at the recorded
geometry. 1.3.0 flattened Settings (the former Advanced layer is gone) and moved
"Remove EasyKey from Windows" into the foldable System group; the `uninstall`
array only opens Settings, and `WindowsJourney.remove_account` scrolls the list to
its end, opens System when `vSettingsGroupOpen` says it is folded, clicks Remove,
and accepts the Remove dialog and the post-uninstall notice with Enter. The
`select-vietnamese-telex` array only clicks the open Telex row: the app is
already in the captured Vietnamese/Telex state, so the old Settings toggles
(which flipped two-modes-only on 1.3.0 and hid the Mixed row) are gone.

Capture tray-vietnamese.png (top-level Vietnamese), tray-mixed.png (top-level
Mixed/Anh-Việt), and tray-telex.png (Telex in the Input method submenu) from
shipped 1.2.6 in templates/light. Never synthesize reference images. Record
source_version, source_exe_sha256 and geometry [1280,800,96] in manifest.json.
The templates object maps each shipped-row PNG name to
{roi:[x,y,w,h],checkmark_roi:[x,y,w,h],sha256:hex,rivals:[other PNG names]}.
Label ROIs exclude the check gutter and accelerators; each checkmark_roi encloses
only the check glyph gutter, excluding borders and text. Use unhighlighted rows
with the pointer moved away. Light-theme checkmarks require 8-60% dark pixels
(luma < 128) in that gutter; unchecked gutters require less than 8%. These
thresholds still require validation with the real rig captures.

Record the ruled spec aliases only in manifest.json, using this spec_mapping:

```json
{
  "tray-vi-telex": {"template": "tray-telex.png", "surface": "input-method-submenu"},
  "tray-en": {"template": "tray-vietnamese.png", "checked": false},
  "tray-mixed": {"template": "tray-mixed.png", "surface": "top-level"}
}
```

The check asserts Vietnamese checked only in Vietnamese mode, Mixed present
(and checked only in Mixed mode), and Telex present in its submenu and checked
when input type is Telex. English means Vietnamese unchecked; there is no English
label assertion. Expected typing mode/input type come from pre-upgrade vLanguage,
vMixedEnglish and vInputType registry values and are checked after restart.
Synthetic wrong-label unit fixtures remain unchanged.

ROIs are mandatory absolute screen coordinates from the same known-good fixed
rig. The actions object contains recorded arrays for upgrade-trigger, open-tray,
open-input-method, select-vietnamese-telex and uninstall. open-tray exposes the
top-level rows; open-input-method exposes the Telex submenu without changing
selection. Each action is {click:[x,y],button:"right",wait:1} or
{window_class:"top-level class"}. Missing templates or actions fail closed.
03-tray-menu.png records the top-level rows; 03-tray-input-method.png records
the submenu. select-vietnamese-telex returns from that submenu and selects the
Vietnamese/Telex state for the following typing probe.

Build the probe in a Visual Studio x64 developer command prompt:

```
cl /nologo /O2 /MT /std:c++17 /DEASYKEY_RIG_SPOT /utf-8 /EHsc tools/HookReplay.cpp /Fe:tools/release/HookReplaySpot.exe /link /SUBSYSTEM:WINDOWS user32.lib
```

The exe is a local generated artifact. Evidence gets a fresh directory per attempt,
with fsynced UTF-8 JSONL records. Exit codes: 0 pass, 1 product failure, 2 rig failure.
Only explicitly transient rig failures get up to two attempts with a five-second
cooldown. No-input-desktop and product failures never retry. A transient failure
after product launch requires clean rig reset; unrelated processes are never killed.

The current reference PNGs come from shipped 1.4.0; see
`templates/light/README.md` for how they were captured. The first
Light-theme reference PNGs and their manifest were captured from shipped
1.2.6 (exe SHA-256 0fe0cc863a9c5151703acaf9e8f87cd3c1445e96c7119387416663d70d257596)
at 1280x800/96 DPI on console session 2. Label scores exceed 0.99999 with rival
margins above 0.67; the actual Telex checkmark occupies 12.5% of its 8x8 gutter.
The captured state is English with Telex input: Vietnamese and Mixed unchecked,
Telex checked. Capture hashes are recorded in manifest.json; original full frames
and real-template-validation.json remain in the local p5-task evidence directory.

Per Cino Ruling C (2026-12-07 16:17 +07, gateway 185c8f), live acceptance 4
and recorded action arrays are deferred to 1.2.7 release verification:
shipped 1.2.6 and current master both report 1.2.6, while the real updater offers
only strictly newer release versions. No target-feed override or exe-copy upgrade
is used. The full seven-step journey remains a hard gate in release.py after
publish and before report; recorded actions are gated before publish.
P5 is submitted for review on real captures and offline evidence;
no JOURNEY PASS is claimed. Missing actions continue to fail closed. A failed screen capture produces
an explicitly labeled black diagnostic placeholder, not screenshot evidence.
The events record capture_error and screenshot_kind.

## Move offer (from 1.6.0)

`version.json` carries `"moveOffer": { "enabled": false }` after `latestWinVersion`.
EasyKey Legacy 1.6.0 and later read it from the same file the update check
already downloads, and only `true` written exactly as a JSON boolean turns the
offer to move to the new EasyKey on (`Sources/EasyKey/app-core/MoveOffer.h`).
The text of the offer and the page it opens are in the binary, not in the file.

The update check reads the `version.json` attached to the latest release and
reads master only when that file cannot settle the check. So to switch the
offer on or off (it is also the kill switch for new moves):

1. Edit `moveOffer.enabled` in `version.json` on master.
2. Replace the `version.json` asset of the latest Legacy release on both hosts
   with that file (`gh release upload <tag> version.json --clobber` on GitHub,
   and the matching asset on GitLab).

`step_verify` fails a release whose GitHub `version.json` has no `moveOffer`
block with a boolean `enabled`, so the switch is never dropped by a release.
