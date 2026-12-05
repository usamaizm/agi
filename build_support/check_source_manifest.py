#!/usr/bin/env python3
"""Verify that the explicit prototype source list matches tracked root-level C files."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parent.parent
manifest_path = root / "build_support" / "sources.mk"
text = manifest_path.read_text(encoding="utf-8").splitlines()
listed = []
for line in text[1:]:
    value = line.strip()
    if value.endswith("\\"):
        value = value[:-1].strip()
    if value.endswith(".c"):
        listed.append(value)

actual = sorted(path.name for path in root.glob("*.c"))
listed = sorted(listed)
missing = sorted(set(actual) - set(listed))
stale = sorted(set(listed) - set(actual))
if missing or stale or len(listed) != len(set(listed)):
    if missing:
        print("Unlisted C sources:", ", ".join(missing), file=sys.stderr)
    if stale:
        print("Manifest entries without source files:", ", ".join(stale), file=sys.stderr)
    if len(listed) != len(set(listed)):
        print("Duplicate source entries in manifest.", file=sys.stderr)
    sys.exit(1)

print(f"Source manifest valid: {len(listed)} root-level C files.")
