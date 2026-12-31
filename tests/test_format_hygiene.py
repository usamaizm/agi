#!/usr/bin/env python3
"""Prove the format-hygiene gate fails on each violation it claims to catch.

A checker that only passes on a clean tree proves nothing, so every
rule gets a fixture that must fail: trailing whitespace, missing final
newline, CR line endings, a new long line, a long-line count above the
baseline, and a stale baseline entry. The exemptions get fixtures too:
Markdown trailing spaces (hard line break, per .editorconfig) and
binary files must pass, and shrinking below the baseline must pass
with a note instead of failing.
"""
import importlib.util
import json
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SPEC = importlib.util.spec_from_file_location(
    "check_format_hygiene",
    ROOT / "build_support" / "check_format_hygiene.py")
hygiene = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(hygiene)

LONG = "x" * (hygiene.MAX_LINE_LENGTH + 1) + "\n"


def run_case(files, baseline=None):
    """Check a fixture tree; return (errors, notes)."""
    with tempfile.TemporaryDirectory(prefix="agi-hygiene-test-") as temp:
        root = Path(temp)
        for name, content in files.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            if isinstance(content, bytes):
                path.write_bytes(content)
            else:
                path.write_text(content, encoding="utf-8", newline="")
        baseline_path = root / "baseline.json"
        payload = {"max_line_length": hygiene.MAX_LINE_LENGTH,
                   "long_lines": baseline or {}}
        baseline_path.write_text(json.dumps(payload) + "\n",
                                 encoding="utf-8")
        return hygiene.check(root, baseline_path)


def expect_failure(label, files, baseline, needle):
    errors, _ = run_case(files, baseline)
    assert any(needle in error for error in errors), \
        f"{label}: expected failure containing {needle!r}, got {errors}"


def expect_clean(label, files, baseline=None):
    errors, notes = run_case(files, baseline)
    assert not errors, f"{label}: expected clean, got {errors}"
    return notes


def main():
    expect_clean("clean tree", {"a.c": "int main(void);\n",
                                "notes.md": "# Title\n\ntext\n"})
    expect_failure("trailing whitespace", {"a.c": "int x;  \n"}, None,
                   "trailing whitespace")
    expect_clean("markdown hard break is exempt",
                 {"notes.md": "line one  \nline two\n"})
    expect_failure("missing final newline", {"a.h": "int x;"}, None,
                   "missing final newline")
    expect_failure("CR line endings", {"a.c": "int x;\r\n"}, None,
                   "CR line endings")
    expect_failure("new long line", {"a.c": LONG}, None,
                   "baseline allows 0")
    expect_clean("long line at baseline", {"a.c": LONG}, {"a.c": 1})
    expect_failure("long lines above baseline",
                   {"a.c": LONG + LONG}, {"a.c": 1},
                   "baseline allows 1")
    notes = expect_clean("shrinking below baseline passes",
                         {"a.c": "int x;\n"}, {"a.c": 3})
    assert any("lock in" in note for note in notes), \
        f"expected a lock-in note, got {notes}"
    expect_failure("stale baseline entry", {"a.c": "int x;\n"},
                   {"gone.c": 2}, "missing file gone.c")
    expect_clean("binary file skipped",
                 {"blob.dat": b"\x00\x01trailing   \nno newline"})
    expect_clean("generated widths exempt",
                 {"table.md": LONG, "chains.inc": LONG,
                  "data.json": LONG})
    print("test_format_hygiene: OK")


if __name__ == "__main__":
    main()
