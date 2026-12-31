#!/usr/bin/env python3
"""Ratchet gate: plain strcpy must not return to production code.

Scope: root-level .c/.h files (tests are out of scope). The migration
to safe_strcpy (memory_safety.h) ran in tranches; BASELINE records the
per-file plain-strcpy ceiling; emptied 2026-12-29 when tranches 1-10
landed together on main 8e30c56 (plus the two world_model.c sites
added by #285). Files absent from BASELINE
must stay at zero. As earlier tranches land, counts only fall; lower
(or delete) the corresponding ceiling in the same change. When every
tranche has landed the baseline is empty and this is a plain
zero-strcpy gate. Raising a ceiling is never the fix: use
safe_strcpy(dest, src, sizeof(dest)) with a reject-oversize guard.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
BASELINE = {}  # all tranches landed: plain zero-strcpy gate
CALL = re.compile(r"(?<![A-Za-z0-9_])strcpy\s*\(")


def strip_noise(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])'", "''", text)
    return text


def main():
    failures = []
    total = 0
    for path in sorted(ROOT.glob("*.c")) + sorted(ROOT.glob("*.h")):
        count = len(CALL.findall(strip_noise(path.read_text())))
        total += count
        ceiling = BASELINE.get(path.name, 0)
        if count > ceiling:
            failures.append(
                f"{path.name}: {count} plain strcpy call(s), "
                f"ceiling {ceiling}; use safe_strcpy")
    if failures:
        print("check-no-strcpy: FAIL")
        for failure in failures:
            print(" ", failure)
        return 1
    print(f"check-no-strcpy: OK ({total} baselined site(s) remain, "
          f"ceiling {sum(BASELINE.values())})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
