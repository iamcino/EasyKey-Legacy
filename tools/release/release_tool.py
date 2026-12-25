"""Orchestrate a prepared EasyKey bump from a clean checkout."""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from urllib.error import HTTPError
from urllib.parse import quote
from urllib.request import Request, urlopen

import release as driver
import verify_notes

ROOT = driver.ROOT
GH = "https://github.com/iamcino/EasyKey-Legacy.git"
GL = "https://gitlab.com/cino-group/easykey-legacy.git"
API = "https://gitlab.com/api/v4/projects/cino-group%2Feasykey"
PLAN = ("pr", "ci", "merge", "sync", "tag", "dispatch", "publish",
        "VirusTotal", "verify", "mirror", "verify-mirror", "refs", "notify", "cleanup")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def run(*args):
    p = subprocess.run(args, cwd=ROOT, capture_output=True, encoding="utf-8",
                       errors="replace", timeout=600)
    require(not p.returncode, f"{args[0]}: {p.stderr or p.stdout}")
    return p.stdout.strip()


def python(script, *args):
    return run(sys.executable, "-B", "tools/" + script + ".py", *args)


def gh(path, *args, optional=False):
    try:
        raw = run("gh", "api", "repos/" + driver.gh_repo() + "/" + path, *args)
    except ValueError as e:
        if optional and "HTTP 404" in str(e):
            return None
        raise
    return json.loads(raw) if raw else None


def gl(path, optional=False):
    headers = {}
    if os.getenv("GITLAB_TOKEN"):
        headers["PRIVATE-TOKEN"] = os.environ["GITLAB_TOKEN"]
    try:
        with urlopen(Request(API + path, headers=headers), timeout=45) as response:
            return json.load(response)
    except HTTPError as e:
        if optional and e.code == 404:
            return None
        raise


def pages(fetch, path, key=None):
    for i in range(1, 10001):
        data = fetch(path + ("&" if "?" in path else "?") + f"per_page=100&page={i}")
        rows = data[key] if key else data
        yield from rows
        if len(rows) < 100:
            return
    raise ValueError("pagination incomplete")


def refs(url):
    return {r: sha for sha, r in (line.split() for line in
            run("git", "ls-remote", url, "refs/heads/*", "refs/tags/*").splitlines())}


def release(io, execute, resume):
    path = io.state_path
    if resume:
        require(path.exists(), "no recorded state for version + SHA")
        state = json.loads(path.read_text())
        require((state["version"], state["sha"]) == (io.version, io.sha), "version/SHA mismatch")
        require(state["done"] == list(PLAN[:len(state["done"])]), "invalid checkpoint")
    else:
        require(not path.exists(), "state exists - use --resume")
        state = dict(version=io.version, sha=io.sha, done=[])
    done = state["done"]
    require(io.plan == PLAN, "unsafe dispatch or VirusTotal order")
    print("plan", " -> ".join(PLAN[len(done):]))
    print("quota (fresh bump): PR and master each Author guard, PR MSBuild for the changed parts, "
          "two skipped VT references, one manual MSBuild incl. signing and inline VT gate, "
          "post-publish VirusTotal reference, GitLab branch/mirror pipelines. Dry-run costs zero.")
    recovered_merge = False
    if state.get("merging") and "merge" not in done:
        pr = gh("pulls/"+str(state["pr"]))
        require(pr["head"]["sha"] == io.sha and pr["base"]["ref"] == "master", "PR drift")
        if pr["merged"]:
            state["target"] = pr["merge_commit_sha"]
            done.append("merge")
            recovered_merge = True
    snap = io.snapshot(state)
    require(snap["version"] == io.version, "version mismatch")
    target = state.get("target", io.sha)
    base = state.setdefault("base", snap["masters"][0])
    expected = [target if "merge" in done else base, target if "sync" in done else base]
    if state.get("syncing") and snap["masters"] == [target, target]:
        expected = [target, target]
    require(base and snap["masters"] == expected, "master mismatch or drift")
    if state.get("dispatching") and "run" not in state and snap["runs"]:
        rows = snap["runs"]
        require(len(rows) == 1 and rows[0]["name"] == "MSBuild", "ambiguous dispatch")
        state["run"] = rows[0]["id"]
    for r in snap["runs"]:
        if r["id"] == state.get("run"):
            print(r["html_url"], r["status"])
        else:
            raise ValueError(f"duplicate {r['html_url']} {r['status']} (waiting = check environment approval)")
    for index, host in enumerate(("GitHub", "GitLab")):
        expected_tag = target if "tag" in done else None
        if state.get("tagging") and snap["tags"][index] == target:
            expected_tag = target
        require(snap["tags"][index] == expected_tag, host + " tag conflict")
        key = host + "_id"
        actual = snap["releases"][index]
        pending = ("run" in state if index == 0 else state.get("mirroring"))
        if actual and pending and key not in state:
            state[key] = actual
        require(actual == state.get(key), host + " release conflict")
    if not execute:
        return
    io.execution_preflight(state)

    def save():
        tmp = path.with_suffix(".tmp")
        tmp.write_text(json.dumps(state, indent=2))
        tmp.replace(path)

    if recovered_merge:
        save()
    if not resume:
        with path.open("x") as f:
            json.dump(state, f)
    for name in PLAN[len(done):]:
        print(name, flush=True)
        io.perform(name, state, save)
        done.append(name)
        save()


@dataclass
class Item:
    host: str
    name: str
    days: float
    status: str = ""
    vt: bool = False
    protected: bool = False
    opened: bool = False
    closed: bool = False
    unique: int = 0
    sha: str = ""

    def junk(self):
        if self.protected:
            return False
        if self.host == "run":
            return self.days > 7 or self.status == "cancelled" or (
                self.vt and self.status in ("skipped", "failure"))
        return self.name != "master" and not self.opened and (self.closed or self.days > 7)


def cleanup(io, execute):
    before = io.inventory()
    junk = [i for i in before if i.junk()]
    for i in junk:
        print(i.host, i.name, f"{i.days:.2f} days", "unique", i.unique, i.status)
    if execute:
        for i in junk:
            io.delete(i)
        after = io.inventory()
        print("before", len(before), "after", len(after))
        require(not any(i.junk() for i in after), "cleanup incomplete")
    else:
        print("before", len(before), "planned deletions", len(junk), "projected after", len(before)-len(junk))
    return junk


def names(v):
    z = f"EasyKey{v}-Windows.zip"
    return {"EasyKey-Legacy.exe", "EasyKey-Legacy.exe.sha256", "EasyKey.exe", "EasyKey.exe.sha256", z, z+".sha256", "SHA256SUMS.txt",
            "EasyKey-codesign.cer", "signature.json", "version.json", f"virustotal-{v}.json"}


def verify_mirror(data, sha, v):
    require(data and data["tag_name"] == v and data["commit"]["id"] == sha, "GitLab release missing or wrong SHA")
    links = data["assets"]["links"]
    require(len(links) == len(names(v)) and {a["name"] for a in links if a["url"]} == names(v), "GitLab assets")


def verify_assets(data, v):
    assets = data["assets"]
    require(not data["draft"] and data["tag_name"] == v and len(assets) == len(names(v)) and
            {a["name"] for a in assets} == names(v), "GitHub assets")
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        (folder / "notes").write_bytes(data["body"].encode())
        python("release/verify_notes", v, "--published", folder / "notes")
        hashes = {}
        for a in assets:
            with urlopen(a["browser_download_url"], timeout=180) as stream:
                content = stream.read()
            name = a["name"]
            hashes[name] = hashlib.sha256(content).hexdigest()
            require(a.get("digest") == "sha256:" + hashes[name], name + " digest")
            (folder / name).write_bytes(content)
        for name in ("EasyKey-Legacy.exe", "EasyKey.exe", f"EasyKey{v}-Windows.zip"):
            require(hashes[name] in (folder / (name+".sha256")).read_text().lower()
                    and hashes[name] in (folder / "SHA256SUMS.txt").read_text().lower(), name + " checksum")
        require(hashes["EasyKey-Legacy.exe"] == hashes["EasyKey.exe"], "the two exe names are not the same file")
        def read(name):
            return json.loads((folder / name).read_bytes())
        require(read("version.json") == json.loads((ROOT / "version.json").read_bytes()), "version.json")
        require(read("signature.json")["sha256"].lower() == hashes["EasyKey.exe"], "signature.json")
        python("signing/verify", "-Path", folder / "EasyKey.exe")
        errors = driver.validate_report(read(f"virustotal-{v}.json"), hashes["EasyKey.exe"], v)
        require(not errors, str(errors))
        return hashes


def age(date):
    return (datetime.now(timezone.utc) - datetime.fromisoformat(date.replace("Z", "+00:00"))).total_seconds()/86400


def branches():
    opened, closed = set(), set()
    for p in pages(gh, "pulls?state=all"):
        head = p["head"]
        if (head["repo"] or {}).get("full_name") == driver.gh_repo():
            (opened if p["state"] == "open" else closed).add(head["ref"])
    for p in pages(gl, "/merge_requests?scope=all"):
        if p["source_project_id"] == p["target_project_id"]:
            (opened if p["state"] == "opened" else closed).add(p["source_branch"])
    return opened, closed


class Hosts:
    def inventory(self):
        latest = gh("releases/latest")["tag_name"]
        remote = refs(GH)
        latest_sha = remote.get("refs/tags/"+latest+"^{}") or remote["refs/tags/"+latest]
        items = []
        for r in pages(gh, "actions/runs", "workflow_runs"):
            vt = r["name"] == "VirusTotal reference"
            release_run = vt or (r["name"] == "MSBuild" and r["event"] == "workflow_dispatch")
            items.append(Item("run", str(r["id"]), age(r["created_at"]), r["conclusion"], vt,
                              r["status"] != "completed" or (release_run and r["head_sha"] == latest_sha)))
        opened, closed = branches()
        for host, mapping in [("gh", remote), ("gl", refs(GL))]:
            base = mapping["refs/heads/master"]
            for ref, sha in mapping.items():
                if not ref.startswith("refs/heads/"):
                    continue
                name = ref[11:]
                try:
                    date = run("git", "show", "-s", "--format=%cI", sha)
                    count = int(run("git", "rev-list", "--count", base+".."+sha))
                except ValueError:
                    if host == "gh":
                        info = gh(f"compare/{base}...{sha}?per_page=1")
                        count = info["ahead_by"]
                        date = gh("commits/"+sha)["commit"]["committer"]["date"]
                    else:
                        date = gl("/repository/commits/"+sha)["committed_date"]
                        diff = gl(f"/repository/compare?from={base}&to={sha}")
                        require(not diff.get("compare_timeout"), "GitLab compare timeout")
                        count = len(diff["commits"])
                items.append(Item(host, name, age(date), opened=name in opened,
                                  closed=name in closed, unique=count, sha=sha))
        return items

    def delete(self, item):
        if item.host == "run":
            gh("actions/runs/"+item.name, "-X", "DELETE")
        else:
            require(item.name != "master" and item.name not in branches()[0], "protected branch")
            ref = "refs/heads/"+item.name
            run("git", "push", "--force-with-lease="+ref+":"+item.sha,
                GH if item.host == "gh" else GL, ":"+ref)


class Candidate(Hosts):
    def __init__(self, v):
        require(re.fullmatch(r"(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)", v), "invalid version")
        self.version = v
        self.sha = run("git", "rev-parse", "HEAD")
        self.state_path = Path(run("git", "rev-parse", "--absolute-git-dir")) / f"release-{v}-{self.sha}.json"
        self.plan = PLAN
        self.tag = "refs/tags/"+v
        self.branch = "cino/zed-easykey-bump-"+v

    def runs(self, sha):
        for r in pages(gh, "actions/runs?head_sha="+sha, "workflow_runs"):
            if (r["name"] == "MSBuild" and r["event"] == "workflow_dispatch") or (
                    r["name"] == "VirusTotal reference" and r["status"] != "completed"):
                yield r

    def require_idle(self, sha):
        for r in self.runs(sha):
            raise ValueError(f"duplicate {r['html_url']} {r['status']}")

    def snapshot(self, state):
        require(not run("git", "status", "--porcelain", "--untracked-files=no"), "dirty checkout")
        python("check-version-consistency")
        python("release/verify_notes", self.version)
        remote = [refs(GH), refs(GL)]
        masters = [r["refs/heads/master"] for r in remote]
        base = state.get("base", masters[0])
        run("git", "merge-base", "--is-ancestor", base, self.sha)
        python("assert_main_authors", base+"^.."+self.sha)
        target = state.get("target", self.sha)
        releases = [gh("releases/tags/"+self.version, optional=True),
                    gl("/releases/"+self.version, optional=True)]
        return dict(masters=masters, version=json.loads((ROOT/"version.json").read_bytes())["latestWinVersion"]["versionName"],
                    releases=[r["id"] if i == 0 and r else r["commit"]["id"] if r else None
                              for i, r in enumerate(releases)],
                    tags=[r.get(self.tag+"^{}", r.get(self.tag)) for r in remote],
                    runs=list(self.runs(target)))

    def execution_preflight(self, state):
        if "dispatch" not in state["done"] and not state.get("dispatching"):
            driver.require_vt_secret()
            require(os.getenv("GITLAB_TOKEN"), "set GITLAB_TOKEN before release execution")
            project = gl("")
            access = project["permissions"]
            level = max((value or {}).get("access_level", 0) for value in access.values())
            require(level >= 30, "GitLab project write access required")

    def order(self, action, identity, state, save):
        record = f"Cino {action} {self.version} {identity}"
        if record not in state.setdefault("orders", []):
            require(os.getenv("CINO_ORDER_"+action.upper()) == record, "recorded owner order required: "+record)
            state["orders"].append(record)
            save()

    def perform(self, name, s, save):
        v = self.version
        target = s.get("target", self.sha)
        if name == "pr":
            if self.sha != s["base"]:
                ref = "refs/heads/"+self.branch
                existing = refs(GH).get(ref)
                require(existing in (None, self.sha), "bump branch conflict")
                if not existing:
                    run("git", "push", GH, self.sha+":"+ref)
                prs = gh("pulls?state=open&head=iamcino:"+quote(self.branch)+"&base=master")
                if not prs:
                    require(not s.get("opening"), "ambiguous PR creation")
                    s["opening"] = True
                    save()
                    prs = [gh("pulls", "-f", "base=master", "-f", "head="+self.branch,
                              "-f", "title=Release "+v, "-f", "body=Prepared version and changelogs")]
                require(prs[0]["head"]["sha"] == self.sha, "wrong PR head")
                s["pr"] = prs[0]["number"]
        elif name == "ci":
            if "pr" in s:
                run("gh", "pr", "checks", str(s["pr"]), "--watch", "--fail-fast")
            self.green(self.sha, "pull_request" if "pr" in s else "push")
        elif name == "merge":
            if "pr" in s:
                self.order("merge", self.sha, s, save)
                require(run("gh", "api", "user", "--jq", ".login") == "iamcino", "owner identity")
                path = "pulls/"+str(s["pr"])
                pr = gh(path)
                require(pr["head"]["sha"] == self.sha and pr["base"]["ref"] == "master", "PR drift")
                if not pr["merged"]:
                    require(refs(GH)["refs/heads/master"] == s["base"], "base changed")
                    self.green(self.sha, "pull_request")
                    s["merging"] = True
                    save()
                    result = gh(path+"/merge", "-X", "PUT", "-f", "merge_method=squash", "-f", "sha="+self.sha)
                    require(result["merged"], "merge declined")
                    s["target"] = result["sha"]
                else:
                    s["target"] = pr["merge_commit_sha"]
            else:
                s["target"] = self.sha
        elif name == "sync":
            run("git", "fetch", "--no-tags", GH, target)
            require(run("git", "rev-parse", target+"^{tree}") == run("git", "rev-parse", self.sha+"^{tree}"), "merged tree changed")
            python("assert_main_authors", target+"^.."+target)
            self.order("release", target, s, save)
            s["syncing"] = True
            save()
            if target != s["base"] and refs(GL)["refs/heads/master"] != target:
                run("git", "push", GL, target+":refs/heads/master")
        elif name == "tag":
            if not s.get("tagging"):
                self.check_tips(target)
                s["tagging"] = True
                save()
            self.require_idle(target)
            for url in (GH, GL):
                mapping = refs(url)
                require(mapping["refs/heads/master"] == target, "master drift")
                if mapping.get(self.tag) != target:
                    require(self.tag not in mapping, "tag conflict")
                    run("git", "push", url, target+":"+self.tag)
        elif name == "dispatch":
            self.check_tips(target, True)
            if s.get("run"):
                return
            if not s.get("dispatching"):
                self.require_idle(target)
                s["dispatching"] = True
                save()
                gh("actions/workflows/msbuild.yml/dispatches", "-f", "ref=master")
            for _ in range(12):
                runs = list(self.runs(target))
                if runs:
                    require(len(runs) == 1 and runs[0]["name"] == "MSBuild", "ambiguous run")
                    s["run"] = runs[0]["id"]
                    print(runs[0]["html_url"])
                    save()
                    return
                time.sleep(5)
            raise ValueError("dispatch uncertain - no automatic retry")
        elif name == "publish":
            self.wait(s, save)
        elif name == "VirusTotal":
            data = gh("releases/tags/"+v)
            require(not data["draft"], "not published")
            s["GitHub_id"] = data["id"]
        elif name == "verify":
            s["hashes"] = verify_assets(gh("releases/tags/"+v), v)
        elif name == "mirror":
            if not s.get("mirroring"):
                require(os.getenv("GITLAB_TOKEN"), "set GITLAB_TOKEN for the mirror")
                s["mirroring"] = True
                save()
                python("release-gitlab", "-FromGitHub", "-Ref", target, "-Project", "cino-group/easykey-legacy",
                       "-GitLab", "https://gitlab.com")
            verify_mirror(gl("/releases/"+v, optional=True), target, v)
            s["GitLab_id"] = target
        elif name == "verify-mirror":
            data = gl("/releases/"+v)
            verify_mirror(data, target, v)
            for link in data["assets"]["links"]:
                digest, size = driver.download_hash(link["url"])
                require(size and digest == s["hashes"][link["name"]], "GitLab asset mismatch")
        elif name == "refs":
            self.check_tips(target, True)
        elif name == "notify":
            self.notify(s, save)
        elif name == "cleanup":
            cleanup(self, False)
        else:
            raise ValueError(name)

    def green(self, sha, event):
        # MSBuild runs on the pull request and again for the release, not on the push to master
        for workflow in ("author-guard",) if event == "push" else ("msbuild", "author-guard"):
            rows = gh(f"actions/workflows/{workflow}.yml/runs?event={event}&head_sha={sha}")["workflow_runs"]
            require(rows and rows[0]["head_sha"] == sha and rows[0]["conclusion"] == "success",
                    workflow+" CI not green at "+sha)

    def check_tips(self, sha, tagged=False):
        for url in (GH, GL):
            mapping = refs(url)
            require(mapping["refs/heads/master"] == sha, url+" master drift")
            require(mapping.get(self.tag) == (sha if tagged else None), url+" tag drift")

    def wait(self, s, save):
        path = "actions/runs/"+str(s["run"])
        for _ in range(240):
            info = gh(path)
            require(info["head_sha"] == s["target"] and info["event"] == "workflow_dispatch"
                    and info["name"] == "MSBuild", "run changed")
            if driver.check_completed_run_approval(info):
                return
            if info["status"] == "waiting" and not s.get("approved"):
                print(info["html_url"], "waiting for environment approval", flush=True)
                pending, error = driver.parse_pending_deployments(gh(path+"/pending_deployments"))
                require(not error and any(x["environment"]["id"] == driver.ENV_ID for x in pending),
                        "unknown deployment")
                self.order("approve", s["run"], s, save)
                run(*driver.approve_environment_cmd(s["run"]))
                s["approved"] = True
                save()
            time.sleep(15)
        raise ValueError("run timeout "+info["html_url"])

    def notify(self, s, save):
        issues = set()
        for file in ("CHANGELOG.md", "CHANGELOG.en.md"):
            section = verify_notes.get_section((ROOT/file).read_text(encoding="utf-8"), self.version, file)
            issues.update(re.findall(r"(?:#|/issues/)(\d+)\b", section))
        for number in sorted(issues):
            if number in s.setdefault("notified", []):
                continue
            path = "issues/"+number
            issue = gh(path)
            if "pull_request" in issue:
                continue
            msg = f"@{issue['user']['login']} released in https://github.com/iamcino/EasyKey-Legacy/releases/tag/{self.version}"
            if not any(c["body"] == msg for c in pages(gh, path+"/comments")):
                gh(path+"/comments", "-f", "body="+msg)
            s["notified"].append(number)
            save()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version")
    parser.add_argument("--execute", action="store_true")
    parser.add_argument("--resume", action="store_true")
    args = parser.parse_args()
    try:
        if args.version == "cleanup":
            require(not args.resume, "cleanup is repeatable without --resume")
            cleanup(Hosts(), args.execute)
        else:
            candidate = Candidate(args.version)
            release(candidate, args.execute, args.resume)
        return 0
    except Exception as exc:
        print("STOP", exc, file=sys.stderr)
        if args.execute:
            resume = " --resume" if "candidate" in locals() and candidate.state_path.exists() else ""
            print(f"after resolving: release-tool {args.version} --execute{resume}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
