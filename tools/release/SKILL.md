---
name: easykey-release
description: Prepare, resume and audit EasyKey releases on GitHub and GitLab.
---

# EasyKey release discipline

Run release-tool.cmd VERSION in a clean, up-to-date checkout containing
the prepared version files and both changelog sections. A descendant of
the common master opens a bump PR. At master the tool verifies existing CI.
Use authenticated gh, git access to both hosts and GITLAB_TOKEN for execution.
Keep the checkout fixed through resume. State lives in the git directory
under release-VERSION-HEAD.json. Dry runs never create it.

Only use --execute on owner order. Record the exact owner decisions in
CINO_ORDER_MERGE (Cino merge VERSION HEAD), CINO_ORDER_RELEASE
(Cino release VERSION MERGED_SHA) and CINO_ORDER_APPROVE
(Cino approve VERSION RUN_ID) as needed. Never infer consent from a wait.
Use --execute --resume after a stop. An uncertain dispatch is read back,
never retriggered. A lost squash response can look like master drift.
Recover only from the recorded PR with matching head, base and merged SHA. A failed mirror with partial uploads needs reconciliation
by the coordinator before continuing.

- Duplicate builds consume quota when approval is pending. Inspect the
  printed run URL and approve only the recorded deployment.
- A completed build may lack a publication. Keep the inline evidence gate
  and check publication before the reference scan. Verify release bytes.
- A tag alone leaves GitLab downloads absent. Mirror with -FromGitHub,
  then compare the nine download hashes before notifying issue reporters.
- Old runs and abandoned branches accumulate. Preview release-tool.cmd
  cleanup, check unique counts, then use cleanup --execute only when ordered.
  Refresh the inventory after deletion. Preserve master and open work.
- CI runs only what a change needs. Add new files to tools/ci_changes.py; a
  file it does not know runs everything. Never put paths-ignore on MSBuild:
  the required checks would not report. Author checks stay unfiltered.
