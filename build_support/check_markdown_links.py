#!/usr/bin/env python3
"""Check repository-local Markdown and HTML links for missing targets.

External URLs and fragment-only links are skipped. This validates local
paths, not remote uptime or whether heading fragments exist.
"""
from pathlib import Path
import re
import sys
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parent.parent
SKIP_DIRS = {".git", ".venv", "node_modules", "__pycache__", "build"}
INLINE_LINK = re.compile(
    r"!?\]\(\s*(<[^>]+>|[^)\s]+)(?:\s+[\"'][^\"']*[\"'])?\s*\)"
)
REFERENCE_LINK = re.compile(
    r"^\s*\[[^\]]+\]:\s*(<[^>]+>|[^\s]+)", re.MULTILINE
)
HTML_ATTRIBUTE = re.compile(
    r"""\b(?:href|src)\s*=\s*["']([^"']+)["']""", re.IGNORECASE
)
FENCE_START = re.compile(r"^\s*(\x60{3,}|~{3,})")


def without_code(text: str) -> str:
    """Blank fenced and inline code while preserving offsets and line numbers."""
    lines = text.splitlines(keepends=True)
    output = []
    fence_char = None
    fence_size = 0

    for line in lines:
        match = FENCE_START.match(line)
        if fence_char is None and match:
            fence_char = match.group(1)[0]
            fence_size = len(match.group(1))
            output.append("".join("\n" if ch == "\n" else " " for ch in line))
            continue
        if fence_char is not None:
            marker = re.match(
                r"^\s*(" + re.escape(fence_char) + r"{" + str(fence_size) + r",})",
                line,
            )
            output.append("".join("\n" if ch == "\n" else " " for ch in line))
            if marker:
                fence_char = None
                fence_size = 0
            continue
        output.append(line)

    text = "".join(output)
    return re.sub(
        r"(?<!\\)(\x60+)[^\x60\n]*?\1",
        lambda match: "".join("\n" if ch == "\n" else " " for ch in match.group(0)),
        text,
    )


def markdown_files():
    for path in sorted(ROOT.rglob("*.md")):
        if not any(part in SKIP_DIRS for part in path.relative_to(ROOT).parts):
            yield path


def local_targets(text: str):
    cleaned = without_code(text)
    for pattern in (INLINE_LINK, REFERENCE_LINK, HTML_ATTRIBUTE):
        for match in pattern.finditer(cleaned):
            destination = match.group(1).strip()
            if destination.startswith("<") and destination.endswith(">"):
                destination = destination[1:-1]
            yield match.start(1), destination


def resolve_target(source: Path, destination: str):
    parsed = urlsplit(destination)
    if parsed.scheme or parsed.netloc or not parsed.path:
        return None

    relative = Path(unquote(parsed.path))
    candidate = (
        ROOT / relative.lstrip("/")
        if parsed.path.startswith("/")
        else source.parent / relative
    )
    return candidate.resolve()


def main() -> int:
    failures = []
    file_count = 0
    link_count = 0

    for source in markdown_files():
        file_count += 1
        try:
            text = source.read_text(encoding="utf-8")
        except UnicodeDecodeError as error:
            failures.append(f"{source.relative_to(ROOT)}: not valid UTF-8 ({error})")
            continue

        for offset, destination in local_targets(text):
            resolved = resolve_target(source, destination)
            if resolved is None:
                continue
            try:
                resolved.relative_to(ROOT)
            except ValueError:
                failures.append(
                    f"{source.relative_to(ROOT)}: local link {destination!r} "
                    "escapes the repository root"
                )
                continue

            link_count += 1
            exists = resolved.exists()
            if resolved.is_dir():
                exists = exists or (resolved / "README.md").is_file() or (resolved / "index.md").is_file()
            if not exists:
                line = text.count("\n", 0, offset) + 1
                failures.append(
                    f"{source.relative_to(ROOT)}:{line}: broken local link "
                    f"{destination!r} (resolved to {resolved.relative_to(ROOT)})"
                )

    if failures:
        print("\n".join(failures), file=sys.stderr)
        print(
            f"Markdown link check failed: {len(failures)} problem(s) "
            f"across {file_count} files.",
            file=sys.stderr,
        )
        return 1

    print(
        f"Markdown link check passed: {link_count} local targets "
        f"checked across {file_count} files."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
