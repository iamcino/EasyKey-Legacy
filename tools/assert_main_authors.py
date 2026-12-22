#!/usr/bin/env python3
"""Author guard: every commit in the given range must be authored by
the owner and committed by the owner (or the GitHub web-flow committer
of a squash-merge whose author is the owner). Owner identities (Cino
rulings 2026-12-11): all six of Cino's emails (see OWNER_EMAILS
below; duongtheson@proton.me primary contact for local lands,
iamcino <iamcino@yahoo.com> GitHub squash-merge). Bot/agent authors stay banned.
Usage: assert_main_authors.py BASE..HEAD
Exit 0 when the range is clean, 1 on any violation, 2 on usage/git
errors (never 0 on error)."""
import subprocess
import sys

# Owner identity set (Cino rulings 2026-12-11): all six of Cino's
# emails are the owner - duongtheson@proton.me (primary contact; local
# lands, Agent commits), iamcino@yahoo.com (GitHub account email;
# GitHub squash-merge authors as "iamcino" <iamcino@yahoo.com>),
# dtson.us@gmail.com, bmt.cino@gmail.com, techlab.cino@gmail.com,
# iamcino@live.com. Name "Cino" is accepted for every email, plus
# "iamcino" for the yahoo pair. Bot/agent authors stay banned. Agents
# still commit only as Cino <duongtheson@proton.me> (Layer 0).
OWNER_EMAILS = (
    "duongtheson@proton.me",
    "iamcino@yahoo.com",
    "dtson.us@gmail.com",
    "bmt.cino@gmail.com",
    "techlab.cino@gmail.com",
    "iamcino@live.com",
)
OWNER_IDENTITIES = {("Cino", email) for email in OWNER_EMAILS} | {
    ("iamcino", "iamcino@yahoo.com"),
    # GitHub web merges since 2026-12-22, when the account began keeping its
    # email addresses private. Exact address only: any account has one.
    ("Cino", "3177672+iamcino@users.noreply.github.com"),
    ("iamcino", "3177672+iamcino@users.noreply.github.com"),
}
# Committer of a GitHub web squash-merge; acceptable only because the
# author check binds the commit to the owner first.
WEB_FLOW_COMMITTER = ("GitHub", "noreply@github.com")


def author_ok(name, email):
    return (name, email) in OWNER_IDENTITIES


def committer_ok(name, email):
    return (name, email) in OWNER_IDENTITIES or (name, email) == WEB_FLOW_COMMITTER


def main() -> int:
    if len(sys.argv) != 2 or ".." not in sys.argv[1]:
        print("usage: assert_main_authors.py BASE..HEAD", file=sys.stderr)
        return 2
    rng = sys.argv[1]
    try:
        out = subprocess.check_output(
            ["git", "log", "--format=%H%x09%an%x09%ae%x09%cn%x09%ce", rng],
            text=True,
        )
    except (subprocess.CalledProcessError, OSError) as exc:
        print(f"assert_main_authors ERROR on {rng}: {exc}", file=sys.stderr)
        return 2
    bad = []
    count = 0
    for line in out.splitlines():
        if not line.strip():
            continue
        count += 1
        sha, an, ae, cn, ce = line.split("\t")
        if not author_ok(an, ae) or not committer_ok(cn, ce):
            bad.append(f"{sha} author={an} <{ae}> committer={cn} <{ce}>")
    if bad:
        print(f"assert_main_authors FAIL on {rng}:")
        for b in bad:
            print(" ", b)
        return 1
    print(f"assert_main_authors OK: {count} commit(s) in {rng} owner author+committer")
    return 0


if __name__ == "__main__":
    sys.exit(main())
