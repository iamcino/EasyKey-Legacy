"""Refresh stable action tags within each pinned major. Default is diff only."""
import base64
import functools
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from urllib.request import Request, urlopen

PIN = re.compile(r'(?m)^([ \t]*(?:- +)?uses: +([\w.-]+/[\w.-]+)(?:/[\w./-]+)?@)'
                 r'([a-f0-9]{40})( +# +)v(\d+)(?:\.\d+){0,2}\b')
BRANCH = "cino/zed-action-pins"
TITLE = "chore(ci): refresh pinned GitHub Actions"


def git(*args, env=None):
    return subprocess.check_output(["git", *args], text=True, env=env).strip()


@functools.cache
def releases(repo):
    refs = git("ls-remote", "--tags", f"https://github.com/{repo}.git")
    tags = {}
    for line in refs.splitlines():
        sha, ref = line.split()
        match = re.fullmatch(r"refs/tags/v(\d+\.\d+\.\d+)(\^\{\})?", ref)
        if match:
            version = tuple(map(int, match[1].split(".")))
            if match[2] or version not in tags:  # Peel annotated tags.
                tags[version] = sha
    return tags


def bump(match):
    prefix, repo, old, separator, major = match.groups()
    tags = releases(repo)
    candidates = [v for v in tags if v[0] == int(major)]
    if not any(tags[v] == old for v in candidates):
        raise ValueError(f"Unrecognized {repo} v{major} pin {old}")
    latest = max(candidates)
    if tags[latest] == old:
        return match[0]
    return prefix + tags[latest] + separator + "v" + ".".join(map(str, latest))


def publish():
    token = os.environ["CINO_TOKEN"]

    def api(path, data=None):
        req = Request("https://api.github.com/" + path,
                      data=json.dumps(data).encode() if data else None,
                      headers={"Authorization": "Bearer " + token,
                               "Content-Type": "application/json"})
        with urlopen(req, timeout=30) as response:
            return json.load(response)

    if api("user")["login"].lower() != "iamcino":
        raise RuntimeError("Expected Cino's account")
    auth = base64.b64encode(("x-access-token:" + token).encode()).decode()
    env = dict(os.environ, GIT_CONFIG_COUNT="1",
               GIT_CONFIG_KEY_0="http.https://github.com/.extraheader",
               GIT_CONFIG_VALUE_0="Authorization: Basic " + auth)
    git("config", "--local", "user.name", "Cino")
    git("config", "--local", "user.email", "duongtheson@proton.me")
    git("switch", "-c", BRANCH)
    git("commit", "-m", TITLE, "--", ".github/workflows")
    ref = "refs/heads/" + BRANCH
    remote = git("ls-remote", "origin", ref, env=env)
    previous = remote.split()[0] if remote else ""
    if previous:
        git("fetch", "--depth=1", "origin", ref, env=env)
    if not previous or git("rev-parse", previous + "^{tree}") != git("rev-parse", "HEAD^{tree}"):
        git("push", f"--force-with-lease={ref}:{previous}", "origin", "HEAD:" + ref, env=env)
    pulls = "repos/iamcino/EasyKey-Legacy/pulls"
    if not api(f"{pulls}?state=open&base=master&head=iamcino:{BRANCH}"):
        api(pulls, dict(title=TITLE, head=BRANCH, base="master",
                        body="Review the grouped same-major action updates and PR checks."))


def main(workflows, push=False):
    changes = {}
    for path in sorted(workflows.iterdir()):
        if path.suffix in (".yml", ".yaml"):
            original = path.read_bytes()
            updated = PIN.sub(bump, original.decode()).encode()
            if updated != original:
                changes[path] = updated
    if not changes:
        return
    for path, updated in changes.items():
        path.write_bytes(updated)
    if push:
        publish()
    else:
        print(git("diff", "--", str(workflows)))


if __name__ == "__main__":
    main(Path(".github/workflows"), sys.argv[1:] == ["--publish"])
