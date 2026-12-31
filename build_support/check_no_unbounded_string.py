#!/usr/bin/env python3
"""Ban unbounded string append/format calls in C sources.

`strcat`, `sprintf`, `vsprintf`, and `gets` take no destination size,
so no call site can prove it stays in bounds; use `safe_strcat` /
`snprintf` / `safe_snprintf` with the total destination size instead.
Also flag the `safe_strcat(dest, src, sizeof(dest) - strlen(dest) - 1)`
misuse: the third argument is the total destination size, and passing
the remaining space silently truncates (and drops later appends once
the buffer is more than half full).

Comments and string/character literals are stripped before scanning,
so mentions in prose do not fail the gate. This is a lexical check,
not a proof that every bounded call passes a correct size.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
BANNED = re.compile(r"\b(strcat|sprintf|vsprintf|gets)\s*\(")
SAFE_STRCAT = re.compile(r"\bsafe_strcat\s*\(")


def strip_comments_and_literals(text):
    out = []
    i, n = 0, len(text)
    while i < n:
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            out.append("".join(c if c == "\n" else " " for c in text[i:end]))
            i = end
        elif text.startswith("//", i):
            end = text.find("\n", i)
            end = n if end < 0 else end
            out.append(" " * (end - i))
            i = end
        elif text[i] in "\"'":
            quote = text[i]
            j = i + 1
            while j < n:
                if text[j] == "\\":
                    j += 2
                    continue
                if text[j] == quote or text[j] == "\n":
                    j += 1
                    break
                j += 1
            out.append("".join(c if c == "\n" else " " for c in text[i:j]))
            i = j
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def call_args(text, open_paren):
    depth = 0
    for i in range(open_paren, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return text[open_paren + 1:i]
    return text[open_paren + 1:]


def main():
    failures = []
    for path in sorted(ROOT.rglob("*")):
        if path.suffix not in (".c", ".h"):
            continue
        if any(part in (".git", "build") for part in path.parts):
            continue
        text = strip_comments_and_literals(
            path.read_text(errors="ignore"))
        rel = path.relative_to(ROOT)
        for match in BANNED.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            failures.append(
                f"{rel}:{line}: unbounded {match.group(1)}() call; "
                "use safe_strcat/snprintf with the total size")
        for match in SAFE_STRCAT.finditer(text):
            args = call_args(text, match.end() - 1)
            if re.search(r"\bstrlen\s*\(", args):
                line = text.count("\n", 0, match.start()) + 1
                failures.append(
                    f"{rel}:{line}: safe_strcat() size argument uses "
                    "strlen(); pass the total destination size, "
                    "not the remaining space")
    if failures:
        print("check_no_unbounded_string: FAIL")
        for failure in failures:
            print(f"  {failure}")
        return 1
    print("check_no_unbounded_string: OK "
          "(no strcat/sprintf/vsprintf/gets; "
          "safe_strcat sizes are total sizes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
