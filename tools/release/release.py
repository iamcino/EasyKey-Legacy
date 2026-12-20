#!/usr/bin/env python3
"""Resumable GitHub-only release driver (P4)."""
import argparse
import datetime
import hashlib
import json
import re
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from tools.virustotal.gate import validate_report

RELEASE_DIR = ROOT / "tools" / "release"
STATE_FILE = RELEASE_DIR / ".release-state.json"
ENV_ID = 29679553574
VT_SECRET_NAME = "VT_API_KEY"
VT_RELEASE_ENVIRONMENT = "release"
STEP_NAMES = [
    "preflight",
    "dispatch-github",
    "approve-environment",
    "wait-github",
    "verify",
    "journey",
    "report",
]

VK_MAP = {'down', 'up', 'left', 'right', 'enter', 'return', 'escape', 'esc', 'tab', 'space'}


class StepFailure(Exception):
    def __init__(self, step, message):
        super().__init__(f"{step}: {message}")
        self.step = step
        self.message = message


def log(msg):
    print(msg, flush=True)


def now_iso():
    return datetime.datetime.now(datetime.timezone.utc).isoformat()


def run_subprocess(args, timeout=120, cwd=None):
    if cwd is None:
        cwd = ROOT
    try:
        p = subprocess.run(args, cwd=str(cwd), capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return 124, "", f"timeout after {timeout}s"
    except Exception as exc:
        return 1, "", str(exc)
    try:
        out = p.stdout.decode("utf-8")
    except UnicodeDecodeError:
        out = p.stdout.decode("utf-8", errors="replace")
    try:
        err = p.stderr.decode("utf-8")
    except UnicodeDecodeError:
        err = p.stderr.decode("utf-8", errors="replace")
    return p.returncode, out, err


def read_text(path):
    with open(path, "rb") as f:
        data = f.read()
    return data.decode("utf-8")


def g(obj, key, default=None):
    if isinstance(obj, dict):
        return obj.get(key, default)
    return default


def load_state():
    if STATE_FILE.exists():
        try:
            with open(STATE_FILE, "rb") as f:
                data = json.loads(f.read().decode("utf-8"))
            if isinstance(data, dict):
                data.setdefault("steps", [])
                return data
        except Exception:
            pass
    return {"version": None, "started_at": None, "steps": []}


def save_state(state):
    STATE_FILE.parent.mkdir(parents=True, exist_ok=True)
    STATE_FILE.write_text(json.dumps(state, indent=2, ensure_ascii=False), encoding="utf-8")


def find_step(state, name):
    for s in state.get("steps", []):
        if s.get("name") == name:
            return s
    return None


def ensure_step(state, name):
    if find_step(state, name) is None:
        state["steps"].append(
            {"name": name, "status": "pending", "started_at": None,
             "finished_at": None, "data": {}, "error": None}
        )


def mark_step(state, name, status, data=None, error=None):
    s = find_step(state, name)
    if s is None:
        ensure_step(state, name)
        s = find_step(state, name)
    s["status"] = status
    if status == "running" and s.get("started_at") is None:
        s["started_at"] = now_iso()
    if status in ("done", "failed", "skipped", "skipped-pending"):
        s["finished_at"] = now_iso()
    if data is not None:
        s["data"] = data
    if error is not None:
        s["error"] = error


def parse_pending_deployments(payload):
    if payload is None:
        return [], "pending_deployments: empty response"
    if isinstance(payload, list):
        return payload, None
    if isinstance(payload, dict):
        for key in ("pending_deployments", "deployments", "items"):
            if key in payload and isinstance(payload[key], list):
                return payload[key], None
        return [], "pending_deployments: unexpected dict response"
    return [], "pending_deployments: unexpected type"


def parse_runs(payload):
    if isinstance(payload, list):
        return payload
    if isinstance(payload, dict):
        for key in ("workflow_runs", "runs", "items"):
            if isinstance(payload.get(key), list):
                return payload[key]
    return []


def parse_datetime(s):
    if not s:
        return None
    try:
        return datetime.datetime.fromisoformat(s.replace("Z", "+00:00"))
    except Exception:
        return None


def gh_api(path, method="GET", fields=None, timeout=30):
    args = ["gh", "api", path, "--method", method]
    if fields:
        for k, v in fields.items():
            args += ["-f", f"{k}={v}"]
    rc, out, err = run_subprocess(args, timeout=timeout)
    if rc != 0:
        return None, (err.strip() or out.strip() or f"gh api failed ({rc})")
    text = out.strip()
    if not text:
        return None, None
    try:
        return json.loads(text), None
    except json.JSONDecodeError:
        return None, "gh api: invalid JSON"


def download_hash(url, headers=None, timeout=300):
    req = urllib.request.Request(url, headers=headers or {})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        data = resp.read()
    return hashlib.sha256(data).hexdigest(), len(data)


def extract_workflow_inputs(text):
    lines = text.splitlines()
    inputs = []
    i = 0
    n = len(lines)
    while i < n:
        if lines[i].strip() == "workflow_dispatch:":
            base_indent = len(lines[i]) - len(lines[i].lstrip())
            i += 1
            while i < n and (lines[i].strip() == "" or (len(lines[i]) - len(lines[i].lstrip())) > base_indent):
                if lines[i].strip().startswith("inputs:"):
                    inp_indent = len(lines[i]) - len(lines[i].lstrip())
                    i += 1
                    while i < n and (lines[i].strip() == "" or (len(lines[i]) - len(lines[i].lstrip())) > inp_indent):
                        stripped = lines[i].strip()
                        if stripped and not stripped.startswith("#") and ":" in stripped:
                            name = stripped.split(":", 1)[0].strip()
                            if name and name not in ("type", "description", "required", "default", "options"):
                                inputs.append(name)
                        i += 1
                    break
                i += 1
            break
        i += 1
    return inputs


def extract_timestamp_urls(root):
    urls = []
    try:
        msbuild_text = read_text(root / ".github" / "workflows" / "msbuild.yml")
    except Exception:
        msbuild_text = ""
    var_names = set()
    for line in msbuild_text.splitlines():
        if "TIMESTAMP_URL" in line and "${{ vars." in line:
            for m in re.finditer(r"\$\{\{\s*vars\.([A-Za-z0-9_]+)\s*\}\}", line):
                var_names.add(m.group(1))
    for name in sorted(var_names):
        rc, out, err = run_subprocess(["gh", "variable", "get", name], timeout=30)
        if rc == 0:
            val = out.strip()
            if val:
                urls.append(val)
    if not urls:
        try:
            common_text = read_text(root / "tools" / "signing" / "common.py")
            m = re.search(r"DEFAULT_TIMESTAMP_URLS\s*=\s*\[([^]]*)\]", common_text, re.S)
            if m:
                for u in re.findall(r'"([^"]+)"', m.group(1)):
                    urls.append(u)
        except Exception:
            pass
    seen = set()
    out_urls = []
    for u in urls:
        if u not in seen:
            seen.add(u)
            out_urls.append(u)
    if not out_urls:
        out_urls = ["http://timestamp.digicert.com", "http://timestamp.sectigo.com"]
    return out_urls


def check_url_reachable(url, timeout=10):
    try:
        req = urllib.request.Request(url, method="GET")
        urllib.request.urlopen(req, timeout=timeout)
        return True, None
    except urllib.error.HTTPError:
        return True, None
    except Exception as exc:
        return False, str(exc)


def gh_repo():
    return "iamcino/EasyKey-Legacy"


class Driver:
    def __init__(self, version, dry_run=False):
        self.version = version
        self.dry_run = dry_run
        self.state = load_state()
        self.state["version"] = version
        self.state.setdefault("started_at", now_iso())
        self.state.setdefault("steps", [])
        for name in STEP_NAMES:
            ensure_step(self.state, name)
        save_state(self.state)
        self.reverify = dict(REVERIFY)

    def run(self):
        journey = find_step(self.state, "journey")
        if (journey and journey.get("status") == "failed"
                and "product-failure:" in (journey.get("error") or "")):
            raise StepFailure("journey", "product-failure: saved failure is terminal; cannot resume into a pass")
        steps_to_run = ["preflight"] if self.dry_run else list(STEP_NAMES)
        for name in steps_to_run:
            st = find_step(self.state, name)
            if st and st.get("status") in ("done", "skipped-pending"):
                if st.get("status") == "skipped-pending":
                    log(f"[skip] {name} (skipped-pending)")
                    continue
                ok = False
                try:
                    ok = self.reverify.get(name, lambda d: True)(self)
                except Exception as exc:
                    log(f"[reverify] {name} failed: {exc}")
                    ok = False
                if ok:
                    log(f"[skip] {name} (re-verified)")
                    continue
                mark_step(self.state, name, "pending")
                save_state(self.state)
            mark_step(self.state, name, "running")
            save_state(self.state)
            log(f"[run] {name}")
            try:
                func = STEP_FUNCS[name]
                data = func(self)
                if isinstance(data, dict) and data.get("status") == "skipped-pending":
                    mark_step(self.state, name, "skipped-pending", data=data)
                elif name == "journey" and isinstance(data, dict) and str(data.get("journey", "")).startswith("skipped"):
                    mark_step(self.state, name, "skipped-pending", data=data)
                else:
                    mark_step(self.state, name, "done", data=data if isinstance(data, dict) else {})
                save_state(self.state)
                log(f"[done] {name}")
            except StepFailure as exc:
                mark_step(self.state, name, "failed", error=str(exc))
                save_state(self.state)
                log(f"[FAILED] {name}: {exc}")
                raise
            except Exception as exc:
                mark_step(self.state, name, "failed", error=str(exc))
                save_state(self.state)
                log(f"[FAILED] {name}: {exc}")
                raise
        if self.dry_run:
            log("")
            log("Planned step table:")
            log(f"{'step':22}{'status':16}")
            for name in STEP_NAMES:
                st = find_step(self.state, name)
                log(f"{name:22}{st.get('status', 'pending'):16}")
            log("")
            log("dry-run: preflight executed; no dispatch performed.")
            return
        bad = [s for s in self.state.get("steps", []) if s.get("status") not in ("done", "skipped-pending")]
        if bad:
            raise StepFailure("run", "not all steps done: " + ", ".join(s["name"] for s in bad))


# ---------- step implementations ----------

REQUIRED_ACTIONS = (
    "upgrade-trigger", "open-tray", "open-input-method",
    "select-vietnamese-telex", "uninstall",
)


def validate_manifest_actions(path):
    """Validate the recorded fields consumed by WindowsJourney.actions."""
    remedy = "record actions before release.py per tools/release/README.md (Recording actions before release)"
    try:
        manifest = json.loads(path.read_bytes().decode("utf-8"))
    except (OSError, ValueError) as exc:
        raise StepFailure("preflight", f"invalid actions manifest: {exc}; {remedy}") from exc
    actions = manifest.get("actions") if isinstance(manifest, dict) else None
    problems = []
    for key in REQUIRED_ACTIONS:
        steps = actions.get(key) if isinstance(actions, dict) else None
        if not isinstance(steps, list) or not steps:
            problems.append(f"{key}: required non-empty list of steps")
            continue
        for index, step in enumerate(steps):
            fields = []
            if not isinstance(step, dict):
                problems.append(f"{key}[{index}]: required step object")
                continue
            allowed_fields = {"window_class", "post_message", "wparam", "lparam",
                              "verify_menu", "menu", "tray_menu", "keys", "key",
                              "click", "cursor", "wheel", "button", "wait"}
            unknown = set(step) - allowed_fields
            if unknown:
                fields.append("allowed action fields only")
            meta = {"button", "wait"}
            if not any(k not in meta for k in step):
                fields.append("window_class, click, or another action field")
            if "window_class" in step and (not isinstance(step["window_class"], str)
                                            or not step["window_class"].strip()):
                fields.append("non-empty window_class")
            if "post_message" in step and (not isinstance(step["post_message"], str)
                                            or not step["post_message"].strip()):
                fields.append("non-empty post_message")
            if "click" in step:
                click = step["click"]
                if (not isinstance(click, list) or len(click) != 2
                        or any(type(value) not in (int, float) for value in click)):
                    fields.append("click [x,y]")
            if "cursor" in step:
                cursor = step["cursor"]
                if (not isinstance(cursor, list) or len(cursor) != 2
                        or any(type(value) not in (int, float) for value in cursor)
                        or not (0 <= cursor[0] < 1280 and 0 <= cursor[1] < 800)):
                    fields.append("cursor [x,y] inside 1280x800")
            if "wheel" in step:
                if type(step["wheel"]) is not int or not -12000 <= step["wheel"] <= 12000:
                    fields.append("wheel int delta")
            if "button" in step and step["button"] not in ("left", "right"):
                fields.append("button left/right")
            if "wait" in step and (type(step["wait"]) not in (int, float)
                                    or not 0 <= step["wait"] < float("inf")):
                fields.append("non-negative finite wait")
            for field_name in ("keys", "key"):
                if field_name in step:
                    keys = step[field_name]
                    if isinstance(keys, str):
                        keys = [keys]
                    if not isinstance(keys, list) or not keys:
                        fields.append("non-empty keys list")
                    else:
                        for item in keys:
                            if isinstance(item, bool) or isinstance(item, int):
                                continue
                            if not isinstance(item, str) or not item.strip():
                                fields.append("valid key name")
                                break
                            parts = item.split()
                            if len(parts) == 2 and parts[1].isdigit():
                                base = parts[0]
                            else:
                                base = item
                            if base.lower().strip() not in VK_MAP:
                                fields.append("valid key name")
                                break
            if fields:
                problems.append(f"{key}[{index}]: required " + ", ".join(fields))
    if problems:
        raise StepFailure("preflight", "; ".join(problems) + "; " + remedy)


def _secret_names(args):
    """Return the set of secret names from `gh secret list`, or None if unreadable."""
    rc, out, err = run_subprocess(args, timeout=30)
    if rc != 0:
        return None
    try:
        payload = json.loads(out)
    except json.JSONDecodeError:
        return None
    if not isinstance(payload, list):
        return None
    names = set()
    for entry in payload:
        if isinstance(entry, dict) and isinstance(entry.get("name"), str):
            names.add(entry["name"])
    return names


def require_vt_secret():
    """Fail closed unless VT_API_KEY is configured for the repo or release environment.

    Secret values cannot be read back from GitHub; the release workflow's
    pre-publish gate additionally rejects an empty value. This check stops a
    release from ever being dispatched when the secret is absent.
    """
    repo_secrets = _secret_names(
        ["gh", "secret", "list", "--repo", gh_repo(), "--json", "name"])
    if repo_secrets is not None and VT_SECRET_NAME in repo_secrets:
        return "repository"
    env_secrets = _secret_names(
        ["gh", "secret", "list", "--repo", gh_repo(), "--env",
         VT_RELEASE_ENVIRONMENT, "--json", "name"])
    if env_secrets is not None and VT_SECRET_NAME in env_secrets:
        return "environment:" + VT_RELEASE_ENVIRONMENT
    if repo_secrets is None and env_secrets is None:
        raise StepFailure(
            "preflight",
            "VT gate: cannot read GitHub repository secrets; refusing to publish "
            "without proof that VT_API_KEY is configured")
    raise StepFailure(
        "preflight",
        "VT gate: VT_API_KEY secret is not configured for the repository or the "
        f"{VT_RELEASE_ENVIRONMENT} environment; refusing to publish without VirusTotal evidence")


def _find_asset(rel, name):
    target = name.lower()
    for asset in g(rel, "assets", []) or []:
        if str(g(asset, "name", "")).lower() == target:
            return asset
    return None


def fetch_vt_evidence(rel, version, expected_sha):
    """Download and validate the release's virustotal-<version>.json asset.

    Fails closed when the asset is missing, unreadable, skipped, for a different
    executable hash, or not malicious=0: a release verdict cannot PASS without
    clean VirusTotal evidence.
    """
    asset_name = f"virustotal-{version}.json"
    asset = _find_asset(rel, asset_name)
    if asset is None:
        raise StepFailure(
            "verify",
            f"VirusTotal evidence missing: release has no {asset_name} asset; "
            "the release verdict cannot PASS without malicious=0 evidence")
    url = g(asset, "browser_download_url")
    if not url:
        raise StepFailure("verify", f"VirusTotal evidence {asset_name} has no download url")
    try:
        req = urllib.request.Request(url)
        with urllib.request.urlopen(req, timeout=60) as resp:
            payload = json.loads(resp.read().decode("utf-8"))
    except Exception as exc:
        raise StepFailure("verify", f"VirusTotal evidence unreadable: {exc}") from exc
    problems = validate_report(payload, expected_sha=expected_sha, expected_version=version)
    if problems:
        raise StepFailure(
            "verify", "VirusTotal evidence not clean: " + "; ".join(problems))
    return payload


def step_preflight(driver):
    rc, out, err = run_subprocess([sys.executable, str(ROOT / "tools" / "check-version-consistency.py")], timeout=120)
    log(out.strip())
    if rc != 0:
        raise StepFailure("preflight", "version consistency failed: " + (err.strip() or out.strip()))
    rc, out, err = run_subprocess([sys.executable, str(RELEASE_DIR / "verify_notes.py"), driver.version], timeout=120)
    log(out.strip())
    if rc != 0:
        raise StepFailure("preflight", "notes gate failed: " + (err.strip() or out.strip()))
    validate_manifest_actions(RELEASE_DIR / "templates" / "light" / "manifest.json")
    vt_secret_scope = require_vt_secret()
    log(f"VT secret: configured ({vt_secret_scope})")
    run_subprocess(["git", "fetch", "origin"], timeout=120)
    rc, local_out, _ = run_subprocess(["git", "rev-parse", "master"], timeout=30)
    local_sha = local_out.strip() if rc == 0 else None
    rc, origin_out, _ = run_subprocess(["git", "rev-parse", "origin/master"], timeout=30)
    origin_sha = origin_out.strip() if rc == 0 else None
    if not (local_sha and origin_sha):
        raise StepFailure("preflight", "could not resolve master SHAs")
    if local_sha != origin_sha:
        raise StepFailure("preflight", f"master SHA mismatch: local={local_sha} origin={origin_sha}")
    urls = extract_timestamp_urls(ROOT)
    for url in urls:
        ok, terr = check_url_reachable(url)
        log(f"timestamp {url}: {'OK' if ok else 'FAIL'}")
        if not ok:
            raise StepFailure("preflight", f"timestamp service unreachable: {url}: {terr}")
    rc, out, err = run_subprocess(["git", "status", "--porcelain"], timeout=30)
    dirty = []
    for line in out.splitlines():
        if not line.strip():
            continue
        if ".release-state.json" in line:
            continue
        dirty.append(line)
    if dirty:
        raise StepFailure("preflight", "working tree not clean: " + "; ".join(dirty))
    return {"master_sha": local_sha, "timestamp_urls": urls,
            "vt_secret_scope": vt_secret_scope}


def step_dispatch_github(driver):
    text = read_text(ROOT / ".github" / "workflows" / "msbuild.yml")
    inputs = extract_workflow_inputs(text)
    args = ["gh", "workflow", "run", "msbuild.yml", "--ref", "master"]
    if "release" in inputs:
        args += ["-f", "release=true"]
    rc, out, err = run_subprocess(args, timeout=120)
    if rc != 0:
        raise StepFailure("dispatch-github", (err.strip() or out.strip()))
    dispatch_time = datetime.datetime.now(datetime.timezone.utc)
    run_id = None
    deadline = time.time() + 300
    while time.time() < deadline:
        rc, out, err = run_subprocess(
            ["gh", "run", "list", "--workflow", "msbuild.yml", "--branch", "master",
             "--json", "databaseId,createdAt,status", "--limit", "10"], timeout=60)
        if rc == 0:
            try:
                runs = json.loads(out)
            except json.JSONDecodeError:
                runs = []
            for r in parse_runs(runs):
                created = parse_datetime(g(r, "createdAt"))
                if created is not None and created >= dispatch_time - datetime.timedelta(seconds=10):
                    run_id = g(r, "databaseId")
                    break
            if run_id is not None:
                break
        time.sleep(5)
    if run_id is None:
        raise StepFailure("dispatch-github", "could not resolve dispatched run id")
    return {"github_run_id": run_id}


def approve_environment_cmd(run_id):
    return [
        "gh", "api", "-X", "POST",
        f"repos/{gh_repo()}/actions/runs/{run_id}/pending_deployments",
        "-F", f"environment_ids[]={ENV_ID}",
        "-f", "state=approved",
        "-f", "comment=P4 driver approval",
    ]


def check_completed_run_approval(info):
    """Return True if a gh run JSON dict is completed with conclusion 'success'.

    Returns False if the run is not yet completed. Raises StepFailure naming
    the conclusion when completed with any non-success conclusion (fail closed).
    """
    if not isinstance(info, dict) or g(info, "status") != "completed":
        return False
    conclusion = g(info, "conclusion")
    if conclusion == "success":
        return True
    label = conclusion if isinstance(conclusion, str) and conclusion else (repr(conclusion) if conclusion is not None else "none")
    raise StepFailure("approve-environment", f"GitHub run completed with conclusion {label}")


def step_approve_environment(driver):
    st = find_step(driver.state, "dispatch-github")
    run_id = g(g(st, "data", {}), "github_run_id")
    if run_id is None:
        raise StepFailure("approve-environment", "missing github_run_id")
    deadline = time.time() + 15 * 60
    approved = False
    while time.time() < deadline:
        rc, out, err = run_subprocess(
            ["gh", "api", f"repos/{gh_repo()}/actions/runs/{run_id}/pending_deployments"], timeout=30)
        payload = None
        if rc == 0:
            try:
                payload = json.loads(out)
            except json.JSONDecodeError:
                payload = None
        deploys, perr = parse_pending_deployments(payload)
        target = None
        if perr:
            log(f"approve-environment: {perr}")
        else:
            for d in deploys:
                env_obj = g(d, "environment", {})
                if g(env_obj, "id") == ENV_ID or g(d, "id") == ENV_ID:
                    target = d
                    break
        if target is not None:
            rc, out, err = run_subprocess(approve_environment_cmd(run_id), timeout=60)
            if rc != 0:
                raise StepFailure("approve-environment", (err.strip() or out.strip()))
            approved = True
            break
        rc, out, err = run_subprocess(
            ["gh", "run", "view", str(run_id), "--json", "status,conclusion"], timeout=30)
        if rc == 0:
            try:
                info = json.loads(out)
            except json.JSONDecodeError:
                info = None
            if check_completed_run_approval(info):
                approved = True
                break
        log("approve-environment: waiting for pending deployment")
        time.sleep(10)
    if not approved:
        raise StepFailure("approve-environment", "timeout waiting for/approving environment")
    return {"environment_id": ENV_ID, "approved": True}


def step_wait_github(driver):
    st = find_step(driver.state, "dispatch-github")
    run_id = g(g(st, "data", {}), "github_run_id")
    if run_id is None:
        raise StepFailure("wait-github", "missing github_run_id")
    deadline = time.time() + 60 * 60
    while time.time() < deadline:
        rc, out, err = run_subprocess(
            ["gh", "run", "view", str(run_id), "--json", "status,conclusion,jobs"], timeout=60)
        if rc != 0:
            raise StepFailure("wait-github", (err.strip() or out.strip()))
        try:
            info = json.loads(out)
        except json.JSONDecodeError:
            raise StepFailure("wait-github", "invalid gh run view JSON")
        status = g(info, "status")
        log(f"wait-github: run {run_id} status={status}")
        if status == "completed":
            conclusion = g(info, "conclusion")
            if conclusion != "success":
                failing = []
                for j in g(info, "jobs", []) or []:
                    c = g(j, "conclusion")
                    if c not in ("success", "skipped", None):
                        failing.append(g(j, "name", "unknown"))
                raise StepFailure("wait-github", "GitHub run failed: " + ", ".join(failing))
            break
        time.sleep(20)
    rc, out, err = run_subprocess(["gh", "api", f"repos/{gh_repo()}/releases/tags/{driver.version}"], timeout=60)
    if rc != 0:
        raise StepFailure("wait-github", "release not published: " + (err.strip() or out.strip()))
    try:
        rel = json.loads(out)
    except json.JSONDecodeError:
        raise StepFailure("wait-github", "invalid release JSON")
    exe_asset = None
    for a in g(rel, "assets", []) or []:
        name = str(g(a, "name", ""))
        if name.lower().endswith(".exe"):
            exe_asset = a
            break
    if exe_asset is None:
        raise StepFailure("wait-github", "exe asset not found in GitHub release")
    url = g(exe_asset, "browser_download_url")
    if not url:
        raise StepFailure("wait-github", "exe asset has no download url")
    sha, size = download_hash(url, timeout=300)
    return {"github_run_id": run_id, "github_release_published": True,
            "github_exe_sha256": sha, "github_exe_size": size}


def step_verify(driver):
    rc, out, err = run_subprocess(["gh", "api", f"repos/{gh_repo()}/releases/tags/{driver.version}"], timeout=60)
    if rc != 0:
        raise StepFailure("verify", "GitHub release fetch failed: " + (err.strip() or out.strip()))
    try:
        gh_rel = json.loads(out)
    except json.JSONDecodeError:
        raise StepFailure("verify", "invalid GitHub release JSON")
    gh_st = find_step(driver.state, "wait-github")
    gh_sha = g(g(gh_st, "data", {}), "github_exe_sha256")
    if not gh_sha:
        raise StepFailure("verify", "missing exe sha256 from wait-github")
    vt_payload = fetch_vt_evidence(gh_rel, driver.version, gh_sha)
    vt_entry = (vt_payload.get("results") or {}).get("EasyKey.exe") or {}
    vt_stats = vt_entry.get("stats") or {}
    gh_vt = "VirusTotal: {0} (malicious={1}, suspicious={2})".format(
        vt_entry.get("link"), vt_stats.get("malicious"), vt_stats.get("suspicious"))
    gh_notes_body = g(gh_rel, "body", "") or ""
    gh_ver = None
    gh_move_ok = False
    gh_vjson_url = None
    for a in g(gh_rel, "assets", []) or []:
        if str(g(a, "name", "")).lower() == "version.json":
            gh_vjson_url = g(a, "browser_download_url")
            break
    if gh_vjson_url:
        try:
            req = urllib.request.Request(gh_vjson_url)
            with urllib.request.urlopen(req, timeout=60) as resp:
                vdata = json.loads(resp.read().decode("utf-8"))
            gh_ver = g(g(vdata, "latestWinVersion", {}), "versionName")
            move = g(vdata, "moveOffer", None)
            gh_move_ok = isinstance(move, dict) and isinstance(move.get("enabled"), bool)
        except Exception:
            gh_ver = None
    if gh_ver != driver.version:
        raise StepFailure("verify", f"GitHub version.json mismatch: {gh_ver} != {driver.version}")
    # From 1.6.0 every Legacy release carries the move-offer switch: replacing this
    # asset is how the offer is switched on or off, so a release without it would
    # silently drop the switch for everyone on that release
    if not gh_move_ok:
        raise StepFailure("verify", "GitHub version.json has no moveOffer block with a boolean enabled")

    def replay(published_text):
        tmp = RELEASE_DIR / ".tmp-published.md"
        tmp.write_bytes(published_text.encode("utf-8"))
        rc, out, err = run_subprocess(
            [sys.executable, str(RELEASE_DIR / "verify_notes.py"), driver.version, "--published", str(tmp)],
            timeout=120, cwd=ROOT)
        return rc == 0, (out.strip() or err.strip())

    gh_ok, gh_msg = replay(gh_notes_body)
    if not gh_ok:
        raise StepFailure("verify", "GitHub notes replay failed: " + gh_msg)
    return {"verify_version_json_github": gh_ver,
            "github_vt": gh_vt,
            "github_vt_status": vt_entry.get("status"),
            "github_vt_malicious": vt_stats.get("malicious"),
            "github_vt_suspicious": vt_stats.get("suspicious"),
            "github_vt_link": vt_entry.get("link"),
            "notes_replay_github": gh_msg,
            "github_exe_sha256": gh_sha}


def step_journey(driver):
    journey_path = RELEASE_DIR / "journey.py"
    published = g(find_step(driver.state, "wait-github"), "data", {}) or {}
    expected = published.get("github_exe_sha256")
    if not expected:
        raise StepFailure("journey", "missing verified GitHub exe SHA-256")
    verdict_path = RELEASE_DIR / ".journey-verdict.json"
    # A failed invocation must never consume a previous successful verdict.
    if verdict_path.exists():
        verdict_path.unlink()
    source_version = driver.state.get("journey_from_version", "1.2.6")
    # Leg selection by diff scope (Cino 2026-12-09 patch journey law):
    # FULL when the release diff touches installer/uninstaller/updater
    # surfaces, CORE otherwise; any scope error fails closed to FULL.
    import journey_legs
    from_ref = driver.state.get("journey_from_ref") or source_version
    to_ref = driver.state.get("journey_to_ref") or driver.version
    classification = journey_legs.classify_refs(from_ref, to_ref, cwd=ROOT)
    legs = journey_legs.legs_for(classification["scope"])
    args = [sys.executable, str(journey_path), "--from-version", source_version,
            "--to-version", driver.version, "--expected-sha256", expected,
            "--json-out", str(verdict_path),
            "--scope", classification["scope"],
            "--scope-reason", classification["reason"]]
    source_exe = driver.state.get("journey_from_exe")
    if source_exe:
        args += ["--from-exe", source_exe]
    rc, out, err = run_subprocess(args, timeout=600, cwd=ROOT)
    if rc == 2:
        raise StepFailure("journey", "rig-failure: fix rig and resume; " + (err.strip() or out.strip()))
    if rc != 0:
        raise StepFailure("journey", "product-failure: halt before report; " + (err.strip() or out.strip()))
    try:
        verdict = json.loads(verdict_path.read_bytes().decode("utf-8"))
    except (OSError, ValueError) as exc:
        raise StepFailure("journey", "invalid or missing journey verdict") from exc
    if (verdict.get("verdict") != "pass" or verdict.get("exit_code") != 0
            or not verdict.get("new_pid") or verdict.get("new_pid") == verdict.get("old_pid")
            or verdict.get("exe_sha256", "").lower() != expected.lower()
            or not verdict.get("events_path")):
        raise StepFailure("journey", "product-failure: invalid journey pass evidence")
    return {"status": "done", "journey": "done",
            "legs": {"classification": classification, "legs": legs}, **verdict}


def step_report(driver):
    lines = []
    lines.append(f"# Release report {driver.version}")
    lines.append("")
    lines.append("## Step table")
    lines.append("")
    lines.append("| step | status |")
    lines.append("|------|--------|")
    for s in driver.state.get("steps", []):
        lines.append(f"| {s['name']} | {s.get('status')} |")
    lines.append("")
    jstep = find_step(driver.state, "journey")
    jdata = (g(jstep, "data", {}) or {}) if jstep else {}
    legs_data = jdata.get("legs") if isinstance(jdata, dict) else None
    if legs_data:
        import journey_legs
        lines.append("## Journey legs")
        lines.append("")
        lines.extend(journey_legs.legs_table_lines(
            legs_data["classification"], legs_data["legs"]))
        lines.append("")
    gh_run = gh_sha = gh_size = None
    for s in driver.state.get("steps", []):
        d = s.get("data", {}) or {}
        if s["name"] == "dispatch-github":
            gh_run = d.get("github_run_id")
        if s["name"] == "wait-github":
            gh_sha = d.get("github_exe_sha256")
            gh_size = d.get("github_exe_size")
    lines.append("## Identifiers")
    lines.append(f"- GitHub run id: {gh_run}")
    lines.append(f"- GitHub exe sha256: {gh_sha} ({gh_size} bytes)")
    lines.append("")
    vst = find_step(driver.state, "verify")
    vd = g(vst, "data", {}) if vst else {}
    if vd.get("github_vt_malicious") != 0:
        raise StepFailure(
            "report",
            "VirusTotal evidence missing or not clean; refusing to write a release "
            "report that could read as PASS")
    lines.append("## VirusTotal")
    lines.append(f"- GitHub: {vd.get('github_vt')}")
    lines.append(f"- GitHub status: {vd.get('github_vt_status')}, "
                 f"malicious={vd.get('github_vt_malicious')}, "
                 f"suspicious={vd.get('github_vt_suspicious')}")
    lines.append("")
    lines.append("## Notes replay")
    lines.append(f"- GitHub: {vd.get('notes_replay_github')}")
    lines.append("")
    content = "\n".join(lines)
    report_path = RELEASE_DIR / f".release-report-{driver.version}.md"
    report_path.write_text(content, encoding="utf-8")
    log(content)
    return {"report": str(report_path)}


STEP_FUNCS = {
    "preflight": step_preflight,
    "dispatch-github": step_dispatch_github,
    "approve-environment": step_approve_environment,
    "wait-github": step_wait_github,
    "verify": step_verify,
    "journey": step_journey,
    "report": step_report,
}


def reverify_preflight(driver):
    try:
        data = step_preflight(driver)
        mark_step(driver.state, "preflight", "done", data=data if isinstance(data, dict) else {})
        save_state(driver.state)
        return True
    except Exception:
        return False


UNUSABLE_DISPATCH_CONCLUSIONS = frozenset({
    "cancelled", "failure", "timed_out", "action_required", "startup_failure",
})


def dispatch_run_usable(info, master_sha):
    """Return True iff a fetched gh run JSON dict is usable for current master_sha."""
    if not isinstance(info, dict) or not master_sha:
        return False
    head_sha = g(info, "headSha")
    if not isinstance(head_sha, str) or head_sha != master_sha:
        return False
    conclusion = g(info, "conclusion")
    if conclusion is None:
        conclusion = ""
    if not isinstance(conclusion, str):
        return False
    if conclusion in UNUSABLE_DISPATCH_CONCLUSIONS:
        return False
    return True


def _resolve_master_sha(driver):
    pre = find_step(driver.state, "preflight")
    sha = g(g(pre, "data", {}), "master_sha")
    if sha:
        return sha
    rc, out, _ = run_subprocess(["git", "rev-parse", "master"], timeout=30)
    return out.strip() if rc == 0 and out.strip() else None


def _find_release_exe_asset(rel):
    for a in g(rel, "assets", []) or []:
        name = str(g(a, "name", ""))
        if name.lower().endswith(".exe"):
            return a
    return None


def _published_release_matches(driver):
    """Return True iff the GitHub release for driver.version exists and matches saved exe sha256 when present."""
    version = getattr(driver, "version", None)
    if not version:
        return False
    rc, out, _ = run_subprocess(
        ["gh", "api", f"repos/{gh_repo()}/releases/tags/{version}"],
        timeout=30,
    )
    if rc != 0:
        return False
    try:
        rel = json.loads(out)
    except json.JSONDecodeError:
        return False
    if not isinstance(rel, dict):
        return False
    tag_name = g(rel, "tag_name")
    if tag_name is not None and tag_name != version:
        return False
    wait_st = find_step(driver.state, "wait-github")
    expected_sha = g(g(wait_st, "data", {}), "github_exe_sha256")
    if expected_sha:
        exe_asset = _find_release_exe_asset(rel)
        if exe_asset is None:
            return False
        url = g(exe_asset, "browser_download_url")
        if not url:
            return False
        try:
            sha, _ = download_hash(url, timeout=300)
        except Exception:
            return False
        if sha != expected_sha:
            return False
    return True


def _fetch_gh_run_info(run_id):
    """Fetch status, conclusion, and headSha for a GitHub Actions run, or None on error."""
    rc, out, _ = run_subprocess(
        ["gh", "run", "view", str(run_id), "--json", "status,conclusion,headSha"],
        timeout=30,
    )
    if rc != 0:
        return None
    try:
        info = json.loads(out)
    except json.JSONDecodeError:
        return None
    return info if isinstance(info, dict) else None


def _is_completed_success(info):
    return (isinstance(info, dict)
            and g(info, "status") == "completed"
            and g(info, "conclusion") == "success")


def reverify_dispatch(driver):
    st = find_step(driver.state, "dispatch-github")
    run_id = g(g(st, "data", {}), "github_run_id")
    if run_id is None:
        return False
    master_sha = _resolve_master_sha(driver)
    if not master_sha:
        return False
    info = _fetch_gh_run_info(run_id)
    if info is not None:
        if dispatch_run_usable(info, master_sha):
            return True
        if _is_completed_success(info) and _published_release_matches(driver):
            return True
    return False


def reverify_approve(driver):
    st = find_step(driver.state, "dispatch-github")
    run_id = g(g(st, "data", {}), "github_run_id")
    if run_id is None:
        return False
    pending, err = gh_api(f"repos/{gh_repo()}/actions/runs/{run_id}/pending_deployments")
    deployments, parse_err = parse_pending_deployments(pending)
    if err or parse_err:
        return False
    if any(g(g(d, "environment", {}), "id") == ENV_ID or g(d, "id") == ENV_ID
           for d in deployments):
        return False
    reviews, err = gh_api(f"repos/{gh_repo()}/actions/runs/{run_id}/approvals")
    if not err and isinstance(reviews, list) and any(
            g(review, "state") == "approved" and
            any(g(env, "id") == ENV_ID for env in g(review, "environments", []) or [])
            for review in reviews):
        return True
    rc, out, _ = run_subprocess(
        ["gh", "run", "view", str(run_id), "--json", "status,conclusion"],
        timeout=30,
    )
    if rc != 0:
        return False
    try:
        info = json.loads(out)
    except json.JSONDecodeError:
        return False
    return (isinstance(info, dict)
            and g(info, "status") == "completed"
            and g(info, "conclusion") == "success")


def reverify_wait_github(driver):
    st = find_step(driver.state, "wait-github")
    d = g(st, "data", {})
    if not d.get("github_exe_sha256"):
        return False
    rc, out, err = run_subprocess(["gh", "api", f"repos/{gh_repo()}/releases/tags/{driver.version}"], timeout=30)
    return rc == 0


def reverify_verify(driver):
    # Replay the read-only verification, including live asset version.json and
    # published notes on GitHub, rather than trusting saved success fields.
    try:
        step_verify(driver)
        return True
    except Exception:
        return False


def reverify_journey(driver):
    st = find_step(driver.state, "journey")
    return st is not None and st.get("status") in ("done", "skipped-pending")


def reverify_report(driver):
    report_path = RELEASE_DIR / f".release-report-{driver.version}.md"
    return report_path.exists()


REVERIFY = {
    "preflight": reverify_preflight,
    "dispatch-github": reverify_dispatch,
    "approve-environment": reverify_approve,
    "wait-github": reverify_wait_github,
    "verify": reverify_verify,
    "journey": reverify_journey,
    "report": reverify_report,
}


def reset_step(step, reason, force_done=False):
    if step not in STEP_NAMES:
        raise StepFailure("reset-step", f"unknown step: {step}")
    state = load_state()
    for name in STEP_NAMES:
        ensure_step(state, name)
    st = find_step(state, step)
    status = st.get("status")
    if status not in ("failed", "pending"):
        if status == "done" and force_done:
            pass
        else:
            raise StepFailure("reset-step",
                              f"cannot reset step in status {status!r}" +
                              ("; use --force-done" if status == "done" else ""))
    log_entry = {"step": step, "reason": reason, "timestamp": now_iso(),
                 "previous_status": status, "previous_error": st.get("error")}
    if force_done:
        log_entry["force_done"] = True
    state.setdefault("reset_log", []).append(log_entry)
    mark_step(state, step, "pending", data={}, error=None)
    find_step(state, step)["error"] = None
    save_state(state)
    log(f"{'step':22}{'status':16}")
    for name in STEP_NAMES:
        s = find_step(state, name)
        log(f"{name:22}{s.get('status', 'pending'):16}")
    return 0


cmd_reset_step = reset_step
do_reset_step = reset_step


def cmd_status():
    st = load_state()
    print(json.dumps(st, indent=2, ensure_ascii=False))


def main():
    parser = argparse.ArgumentParser(prog="release.py")
    sub = parser.add_subparsers(dest="cmd", required=True)
    run_p = sub.add_parser("run")
    run_p.add_argument("version")
    run_p.add_argument("--dry-run", action="store_true")
    sub.add_parser("status")
    resume_p = sub.add_parser("resume")
    resume_p.add_argument("version", nargs="?")
    reset_p = sub.add_parser("reset-step")
    reset_p.add_argument("step")
    reset_p.add_argument("--reason", required=True)
    reset_p.add_argument("--force-done", action="store_true", dest="force_done",
                         help="allow resetting a done step")
    args = parser.parse_args()

    if args.cmd == "status":
        cmd_status()
        return
    if args.cmd == "reset-step":
        try:
            reset_step(args.step, args.reason, force_done=args.force_done)
        except StepFailure as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        except Exception as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        sys.exit(0)
    if args.cmd == "run":
        driver = Driver(args.version, dry_run=args.dry_run)
        try:
            driver.run()
        except StepFailure as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        except Exception as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        sys.exit(0)
    if args.cmd == "resume":
        v = args.version
        if not v:
            v = load_state().get("version")
        if not v:
            print("no version in state; pass version", file=sys.stderr)
            sys.exit(2)
        driver = Driver(v, dry_run=False)
        try:
            driver.run()
        except StepFailure as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        except Exception as exc:
            print(str(exc), file=sys.stderr)
            sys.exit(1)
        sys.exit(0)


if __name__ == "__main__":
    main()
