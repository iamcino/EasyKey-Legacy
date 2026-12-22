#!/usr/bin/env python3
"""Fixture suite for tools/assert_main_authors.py (owner identity rulings
2026-12-11: six owner emails). Builds throwaway git repositories and runs the guard:
owner proton range 0; GitHub squash shape (iamcino@yahoo.com author,
GitHub web-flow committer) 0; third email 1 naming SHA; bot author 1
naming SHA; wrong name with owner email 1; bogus range 2.
"""
import os
import subprocess
import sys
import tempfile
import unittest

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                      "assert_main_authors.py")
CINO = ("Cino", "duongtheson@proton.me")


def git(cwd, *args, **env):
    full_env = dict(os.environ)
    full_env.update(env)
    return subprocess.run(["git", *args], cwd=cwd,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          env=full_env)


def commit_as(cwd, name, email, message, committer=None):
    env = {}
    if committer:
        env = {"GIT_COMMITTER_NAME": committer[0],
               "GIT_COMMITTER_EMAIL": committer[1]}
    proc = git(cwd, "-c", "user.name=%s" % name, "-c", "user.email=%s" % email,
               "-c", "commit.gpgsign=false", "commit", "--allow-empty",
               "--author=%s <%s>" % (name, email), "-m", message, **env)
    assert proc.returncode == 0, proc.stderr.decode("utf-8", errors="replace")
    return sha_of(cwd, "HEAD")


def make_repo():
    tmp = tempfile.mkdtemp(prefix="guard-fixture-")
    proc = git(tmp, "init", "-b", "master", "-q")
    assert proc.returncode == 0, proc.stderr
    commit_as(tmp, *CINO, "base")
    return tmp


def guard(cwd, range_expr):
    return subprocess.run([sys.executable, SCRIPT, range_expr], cwd=cwd,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def sha_of(cwd, rev):
    proc = git(cwd, "rev-parse", rev)
    assert proc.returncode == 0, proc.stderr
    return proc.stdout.decode("utf-8").strip()


class TestAssertMainAuthors(unittest.TestCase):
    def test_owner_proton_range_exits_0(self):
        repo = make_repo()
        commit_as(repo, *CINO, "second")
        proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)

    def test_github_squash_shape_exits_0(self):
        repo = make_repo()
        commit_as(repo, "iamcino", "iamcino@yahoo.com", "web squash",
                  committer=("GitHub", "noreply@github.com"))
        proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)

    def test_owner_noreply_web_merge_exits_0(self):
        for name in ("Cino", "iamcino"):
            with self.subTest(name=name):
                repo = make_repo()
                commit_as(repo, name, "3177672+iamcino@users.noreply.github.com", "web merge",
                          committer=("GitHub", "noreply@github.com"))
                proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
                self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)

    def test_other_noreply_exits_1(self):
        for email in ("1+iamcino@users.noreply.github.com",
                      "iamcino@users.noreply.github.com"):
            with self.subTest(email=email):
                repo = make_repo()
                commit_as(repo, "Cino", email, "someone else",
                          committer=("GitHub", "noreply@github.com"))
                proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
                self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)

    def test_third_email_exits_1_naming_sha(self):
        repo = make_repo()
        bad = commit_as(repo, "Cino", "agent@example.com", "third email")
        proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        self.assertIn(bad.encode("utf-8"), proc.stdout)

    def test_bot_author_exits_1_naming_sha(self):
        repo = make_repo()
        bad = commit_as(repo, "github-actions[bot]",
                        "41898282+github-actions[bot]@users.noreply.github.com",
                        "bot commit")
        proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        self.assertIn(bad.encode("utf-8"), proc.stdout)

    def test_wrong_name_owner_email_exits_1(self):
        repo = make_repo()
        commit_as(repo, "NotCino", CINO[1], "wrong name")
        proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)

    def test_bogus_range_exits_2(self):
        repo = make_repo()
        proc = guard(repo, "bogus-old..bogus-new")
        self.assertEqual(proc.returncode, 2)


    def test_each_owner_email_exits_0(self):
        # Six-email ruling 2026-12-11: Cino under each of his six
        # emails (author and committer) passes the guard.
        for email in ["duongtheson@proton.me", "iamcino@yahoo.com", "dtson.us@gmail.com",
                     "bmt.cino@gmail.com", "techlab.cino@gmail.com",
                     "iamcino@live.com"]:
            with self.subTest(email=email):
                repo = make_repo()
                commit_as(repo, "Cino", email, "owner email leg")
                proc = guard(repo, "%s..HEAD" % sha_of(repo, "HEAD~1"))
                self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)

if __name__ == "__main__":
    unittest.main(verbosity=2)
