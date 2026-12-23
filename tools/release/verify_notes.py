#!/usr/bin/env python3
# verify_notes.py - release-notes pre-publish gate.
#
# Mirrors the section-extraction logic of:
#   .github/workflows/msbuild.yml  "Write the release notes" step (lines ~268-291)
#   tools/release-gitlab.py       get_section function
# Semantics replicated:
#   - split the changelog into lines
#   - a "## " line starts a section boundary
#   - the target section is the one whose heading is exactly "## <version>"
#     or starts with "## <version> " (space after version)
#   - collect every following line until the next "## " heading
#   - join with "\n" and .strip()
#   - Vietnamese changelog first, then "**English**", then English changelog,
#     then the changelog-link footer line.
"""Usage: python tools/release/verify_notes.py <version> [--root ROOT] [--published FILE]"""

import argparse
import os
import re
import sys


# Mojibake marker set: cp1252-mangled sequences produced when UTF-8 bytes of
# Vietnamese text are decoded as Windows-1252/Latin-1, plus the Unicode
# replacement character. Derived from the known incident class (e.g. a
# Vietnamese bullet rendered as "KiÃªm tra..." instead of "Kiểm tra...").
# Documented explicitly so the gate's notion of "mojibake" is auditable.
MOJIBAKE_MARKERS = [
    "\ufffd",        # U+FFFD replacement character
    "\u00c3",        # Ã  (prefix of many mangled Vietnamese sequences)
    "\u00e1\u00bb",  # á» (cp1252 mangling of Vietnamese tone marks)
    "\u00e1\u00ba",  # áº
    "\u00c6\u00b0",  # Æ°
    "\u00c6\u00a1",  # Æ¡
    "\u00c4",        # Ä
    "\u00e1\u00bb",  # á» (duplicate guard, harmless)
]


def read_text(root, rel):
    # Encoding discipline: bytes in, decode('utf-8') explicitly.
    path = os.path.join(root, rel)
    with open(path, "rb") as f:
        data = f.read()
    return data.decode("utf-8")


def get_section(text, version, label):
    # Mirrors Get-Section in msbuild.yml (~273-286) and get_section in release-gitlab.py.
    lines = text.splitlines()
    section = []
    found = False
    for line in lines:
        if line.startswith("## "):
            if found:
                break
            found = (line == "## " + version) or line.startswith("## " + version + " ")
        elif found:
            section.append(line)
    if not found:
        raise ValueError(label + ": no section for " + version)
    return "\n".join(section).strip()


def first_bullet(section):
    for line in section.splitlines():
        if line.lstrip().startswith("- "):
            return line
    return None


def strip_code_spans(text):
    # Intentional mojibake examples live in Markdown code spans / fenced
    # blocks (e.g. a changelog bullet quoting `khÃ´ng` as the broken text
    # an import fix repairs). Those are examples, not encoding damage, so
    # remove code before scanning. Mojibake outside code still fails.
    text = re.sub(r"```.*?```", "", text, flags=re.DOTALL)
    text = re.sub(r"(`+)(.+?)\1", "", text, flags=re.DOTALL)
    return text


def mojibake_hits(text):
    text = strip_code_spans(text)
    hits = []
    for marker in MOJIBAKE_MARKERS:
        if marker in text:
            hits.append(marker)
    return hits


def heading_ok(text, version):
    # Both changelog headings must match "## <version> - YYYY-MM-DD".
    pattern = re.compile(r"^## " + re.escape(version) + r" - \d{4}-\d{2}-\d{2}\r?$", re.MULTILINE)
    return bool(pattern.search(text))


def render(version, root):
    failures = []
    vi_path_rel = "CHANGELOG.md"
    en_path_rel = "CHANGELOG.en.md"
    try:
        vi_text = read_text(root, vi_path_rel)
    except (OSError, UnicodeDecodeError) as exc:
        failures.append("CHANGELOG.md: cannot read/decode as UTF-8 (" + str(exc) + ")")
        vi_text = None
    try:
        en_text = read_text(root, en_path_rel)
    except (OSError, UnicodeDecodeError) as exc:
        failures.append("CHANGELOG.en.md: cannot read/decode as UTF-8 (" + str(exc) + ")")
        en_text = None

    # Heading checks (c).
    if vi_text is not None and not heading_ok(vi_text, version):
        failures.append("CHANGELOG.md: heading for " + version + " does not match '## " + version + " - YYYY-MM-DD'")
    if en_text is not None and not heading_ok(en_text, version):
        failures.append("CHANGELOG.en.md: heading for " + version + " does not match '## " + version + " - YYYY-MM-DD'")

    vi_section = None
    en_section = None
    if vi_text is not None:
        try:
            vi_section = get_section(vi_text, version, "CHANGELOG.md")
        except ValueError as exc:
            failures.append(str(exc))
    if en_text is not None:
        try:
            en_section = get_section(en_text, version, "CHANGELOG.en.md")
        except ValueError as exc:
            failures.append(str(exc))

    # Rendered notes (GitHub workflow order: VI first).
    repo = "https://github.com/iamcino/EasyKey-Legacy/blob/master"
    if vi_section is not None and en_section is not None:
        notes = vi_section + "\n\n**English**\n\n" + en_section + "\n\n[Nh\u1eadt k\u00fd thay \u0111\u1ed5i](" + repo + "/CHANGELOG.md) \u00b7 [Changelog](" + repo + "/CHANGELOG.en.md)\n"
    elif vi_section is not None:
        notes = vi_section
    elif en_section is not None:
        notes = en_section
    else:
        notes = ""

    # (a) VI first bullet appears byte-exact in rendered notes.
    if vi_section is not None:
        bullet = first_bullet(vi_section)
        if bullet is None:
            failures.append("CHANGELOG.md: VI section has no bullet for " + version)
        elif bullet not in notes:
            failures.append("rendered notes: VI first bullet not found byte-exact")

    # (b) zero mojibake markers in rendered notes.
    hits = mojibake_hits(notes)
    if hits:
        failures.append("rendered notes: mojibake markers found: " + ", ".join(ascii(h) for h in hits))

    # (d) valid UTF-8 (already decoded) + VI precedes EN.
    # Validity is implicit in successful decode; re-check by re-encoding.
    try:
        notes.encode("utf-8")
    except UnicodeEncodeError as exc:
        failures.append("rendered notes: not valid UTF-8 (" + str(exc) + ")")
    if vi_section is not None and en_section is not None:
        if notes.find(vi_section) > notes.find(en_section) or notes.find(vi_section) < 0:
            failures.append("rendered notes: VI section does not precede EN section")

    return notes, vi_section, failures


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("version")
    parser.add_argument("--root", default=".")
    parser.add_argument("--published")
    args = parser.parse_args()

    root = args.root
    failures = []

    notes, vi_section, render_failures = render(args.version, root)
    failures.extend(render_failures)

    # Published-notes mode.
    if args.published:
        try:
            with open(args.published, "rb") as f:
                published = f.read().decode("utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            failures.append("published file: cannot read/decode as UTF-8 (" + str(exc) + ")")
            published = None
        if published is not None:
            if vi_section is not None:
                bullet = first_bullet(vi_section)
                if bullet is None:
                    failures.append("published: rendered VI first bullet unavailable")
                elif bullet not in published:
                    failures.append("published: rendered VI first bullet not found byte-exact")
            hits = mojibake_hits(published)
            if hits:
                failures.append("published: mojibake markers found: " + ", ".join(ascii(h) for h in hits))

    if failures:
        for f in failures:
            print(f)
        sys.exit(1)
    else:
        print("verify_notes: PASS")
        sys.exit(0)


if __name__ == "__main__":
    main()