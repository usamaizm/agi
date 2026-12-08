#!/usr/bin/env python3
"""Check repository-local Markdown and HTML links for missing targets.

External URLs and fragment-only links are left to the documentation renderer.
This intentionally checks path existence, not remote link availability.
"""
from pathlib import Path
import re
import sys
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parent.parent
SKIP_PARTS = {".git", "build", "__pycache__"}
LINK_PATTERNS = (
    re.compile(r"!?(?:\[[^\]]*\])\(\s*(?:<([^>]+)>|([^\s)]+))", re.MULTILINE),
    re.compile(r"^\s*\[[^\]]+\]:\s*(?:<([^>]+)>|([^\s]+))", re.MULTILINE),
    re.compile(r"\b(?:href|src)\s*=\s*[\"']([^\"']+)[\"']", re.IGNORECASE),
)


def markdown_files():
    return sorted(
        path for path in ROOT.rglob("*.md")
        if not any(part in SKIP_PARTS for part in path.relative_to(ROOT).parts)
    )


def remove_code(text):
    tick = chr(96)
    fence = re.escape(tick * 3)
    text = re.sub(r"(?ms)^\s*" + fence + r".*?^\s*" + fence + r"[^\n]*$", "", text)
    text = re.sub(r"(?ms)^\s*~~~.*?^\s*~~~[^\n]*$", "", text)
    return re.sub(r"(?s)(" + re.escape(tick) + r"+).*?\1", "", text)


def destinations(text):
    source = remove_code(text)
    found = []
    for pattern in LINK_PATTERNS:
        for match in pattern.finditer(source):
            destination = next((group for group in match.groups() if group), None)
            if destination:
                found.append(destination.strip())
    return found


def resolve_target(document, destination):
    parsed = urlsplit(destination)
    if parsed.scheme or parsed.netloc:
        return None
    raw_path = unquote(parsed.path)
    if not raw_path:
        return document
    target = (ROOT / raw_path.lstrip("/")) if raw_path.startswith("/") else (document.parent / raw_path)
    try:
        target = target.resolve(strict=False)
        target.relative_to(ROOT)
    except ValueError:
        return target
    if target.is_dir():
        for index_name in ("README.md", "index.md"):
            index = target / index_name
            if index.is_file():
                return index
    return target


def main():
    failures = []
    documents = markdown_files()
    checked_links = 0

    for document in documents:
        text = document.read_text(encoding="utf-8")
        for destination in destinations(text):
            checked_links += 1
            target = resolve_target(document, destination)
            if target is None:
                continue
            try:
                relative_target = target.relative_to(ROOT)
            except ValueError:
                failures.append(
                    f"{document.relative_to(ROOT)}: link escapes repository root: "
                    f"{destination!r}"
                )
                continue
            if not target.is_file():
                failures.append(
                    f"{document.relative_to(ROOT)}: missing link target "
                    f"{destination!r} (resolved to {relative_target})"
                )

    if failures:
        for failure in failures:
            print(failure, file=sys.stderr)
        print(f"{len(failures)} broken local link(s) across {len(documents)} Markdown files.",
              file=sys.stderr)
        return 1

    print(f"Markdown links valid: checked {checked_links} link(s) across "
          f"{len(documents)} files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
