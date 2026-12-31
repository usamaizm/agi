#!/usr/bin/env python3
"""Enforce the repository's own format-hygiene rules.

The rules come from files already in the tree, not from this script:

* ``.editorconfig``: LF line endings, a final newline in every file,
  and trailing whitespace trimmed everywhere except Markdown, where
  trailing spaces are a hard line break (``trim_trailing_whitespace
  = false`` for ``*.md``).
* ``.clang-format``: ``ColumnLimit: 100`` for C sources and headers.
  Python build/test scripts are held to the same width.

Trailing whitespace, line endings, and final newlines are enforced
absolutely: the tree is clean and must stay clean. Long lines are a
ratchet instead of a cliff: ``format_hygiene_baseline.json`` records
the per-file count of lines over the limit at adoption time, and the
check fails only when a file gains long lines (or a new file arrives
with any). Fixing long lines never fails; regenerate the baseline
with ``--write-baseline`` to lock the improvement in.

This is hygiene, not formatting: it never rewrites code layout, so it
cannot fight ``.clang-format`` or churn untouched modules. Generated
files (``.inc``, ``.json``, Markdown tables) are exempt from the
line-length rule because their width is not hand-maintained.
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

MAX_LINE_LENGTH = 100
LONG_LINE_SUFFIXES = {".c", ".h", ".py"}
TRAILING_WHITESPACE_EXEMPT_SUFFIXES = {".md"}
SKIP_DIRS = {".git", "build", "__pycache__"}


def tracked_files(root):
    """Return repo-relative paths: git's view when available, else a walk."""
    if (root / ".git").exists():
        result = subprocess.run(
            ["git", "-C", str(root), "ls-files"],
            capture_output=True, text=True, check=False)
        if result.returncode == 0:
            return sorted(result.stdout.splitlines())
    found = []
    for path in sorted(root.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(root)
        if any(part in SKIP_DIRS for part in relative.parts):
            continue
        found.append(relative.as_posix())
    return found


def read_text(path):
    """Return decoded text, or None for binary/non-UTF-8 files."""
    data = path.read_bytes()
    if b"\x00" in data:
        return None
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return None


def measure(root, files):
    """Collect hygiene facts for every text file in ``files``."""
    facts = {}
    for name in files:
        path = root / name
        if not path.is_file():
            continue
        text = read_text(path)
        if text is None:
            continue
        lines = text.split("\n")
        trailing = [
            number for number, line in enumerate(lines, 1)
            if line.rstrip("\r") != line.rstrip("\r").rstrip(" \t")
        ]
        long_lines = 0
        if Path(name).suffix in LONG_LINE_SUFFIXES:
            long_lines = sum(
                1 for line in lines
                if len(line.rstrip("\r")) > MAX_LINE_LENGTH)
        facts[name] = {
            "trailing_whitespace": trailing,
            "crlf": "\r" in text,
            "final_newline": text == "" or text.endswith("\n"),
            "long_lines": long_lines,
        }
    return facts


def load_baseline(baseline_path):
    if not baseline_path.is_file():
        return {}
    data = json.loads(baseline_path.read_text(encoding="utf-8"))
    if data.get("max_line_length") != MAX_LINE_LENGTH:
        raise ValueError(
            f"{baseline_path}: max_line_length must be {MAX_LINE_LENGTH}")
    return dict(data.get("long_lines", {}))


def check(root, baseline_path):
    """Return (errors, notes) for the tree at ``root``."""
    facts = measure(root, tracked_files(root))
    baseline = load_baseline(baseline_path)
    errors = []
    notes = []
    for name, fact in sorted(facts.items()):
        if fact["crlf"]:
            errors.append(f"{name}: CR line endings; .editorconfig says LF")
        if not fact["final_newline"]:
            errors.append(f"{name}: missing final newline")
        if Path(name).suffix not in TRAILING_WHITESPACE_EXEMPT_SUFFIXES:
            for number in fact["trailing_whitespace"][:5]:
                errors.append(f"{name}:{number}: trailing whitespace")
            extra = len(fact["trailing_whitespace"]) - 5
            if extra > 0:
                errors.append(f"{name}: and {extra} more trailing-"
                              "whitespace lines")
        allowed = baseline.get(name, 0)
        if fact["long_lines"] > allowed:
            errors.append(
                f"{name}: {fact['long_lines']} lines over "
                f"{MAX_LINE_LENGTH} columns, baseline allows {allowed}; "
                "wrap the new lines instead of raising the baseline")
        elif fact["long_lines"] < allowed:
            notes.append(
                f"{name}: long lines down to {fact['long_lines']} "
                f"from baseline {allowed}; run --write-baseline to lock in")
    for name in sorted(baseline):
        if name not in facts:
            errors.append(
                f"baseline entry for missing file {name}; "
                "run --write-baseline to drop it")
    return errors, notes


def write_baseline(root, baseline_path):
    facts = measure(root, tracked_files(root))
    long_lines = {
        name: fact["long_lines"]
        for name, fact in sorted(facts.items()) if fact["long_lines"]
    }
    payload = {"max_line_length": MAX_LINE_LENGTH, "long_lines": long_lines}
    baseline_path.write_text(
        json.dumps(payload, indent=2, sort_keys=True) + "\n",
        encoding="utf-8")
    return long_lines


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--root", type=Path,
        default=Path(__file__).resolve().parent.parent,
        help="repository root (default: parent of build_support/)")
    parser.add_argument(
        "--baseline", type=Path, default=None,
        help="baseline JSON (default: build_support/"
             "format_hygiene_baseline.json under --root)")
    parser.add_argument(
        "--write-baseline", action="store_true",
        help="regenerate the long-line baseline from the current tree")
    args = parser.parse_args(argv)
    baseline_path = args.baseline or (
        args.root / "build_support" / "format_hygiene_baseline.json")
    if args.write_baseline:
        long_lines = write_baseline(args.root, baseline_path)
        total = sum(long_lines.values())
        print(f"format hygiene baseline: {total} long lines in "
              f"{len(long_lines)} files -> {baseline_path}")
        return 0
    errors, notes = check(args.root, baseline_path)
    for note in notes:
        print(f"note: {note}")
    if errors:
        print("format hygiene check FAILED:", file=sys.stderr)
        for error in errors:
            print(f"  {error}", file=sys.stderr)
        return 1
    print("format hygiene check OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
