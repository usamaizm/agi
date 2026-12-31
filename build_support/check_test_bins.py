#!/usr/bin/env python3
"""Fail if Makefile TEST_BINS contains duplicates or missing test sources.

A duplicated entry silently runs one test twice and hides the fact that the
suite is one test shorter than it looks; a missing source fails late and
confusingly. Both are cheap to catch before any compilation.
"""
import collections
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def main() -> int:
    makefile = (ROOT / "Makefile").read_text(encoding="utf-8")
    match = re.search(r"^TEST_BINS\s*[:+]?=(.*?)(?:\n\S|\Z)", makefile, re.S | re.M)
    if not match:
        print("check-test-bins: TEST_BINS assignment not found", file=sys.stderr)
        return 1
    entries = [t for t in match.group(1).replace("\\\n", " ").split()
               if t.startswith("tests/")]
    counts = collections.Counter(entries)
    duplicates = sorted(name for name, n in counts.items() if n > 1)
    missing = sorted({name for name in entries
                      if not (ROOT / (name + ".c")).is_file()})
    if duplicates:
        print("check-test-bins: duplicate TEST_BINS entries: "
              + ", ".join(duplicates), file=sys.stderr)
    if missing:
        print("check-test-bins: TEST_BINS without source: "
              + ", ".join(missing), file=sys.stderr)
    if duplicates or missing:
        return 1
    print(f"check-test-bins: OK ({len(entries)} entries, all unique)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
