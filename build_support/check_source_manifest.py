#!/usr/bin/env python3
"""Verify POSIX and Windows manifests enumerate every root-level C source once."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parent.parent
support = root / "build_support"
make_lines = (support / "sources.mk").read_text(encoding="utf-8").splitlines()
make_sources = []
for line in make_lines[1:]:
    value = line.strip()
    if value.endswith("\\"):
        value = value[:-1].strip()
    if value.endswith(".c"):
        make_sources.append(value)

windows_sources = (support / "sources.txt").read_text(encoding="utf-8").splitlines()
actual_sources = sorted(path.name for path in root.glob("*.c"))

errors = []
if sorted(make_sources) != sorted(windows_sources):
    errors.append("POSIX and Windows source manifests differ.")
if sorted(make_sources) != actual_sources:
    missing = sorted(set(actual_sources) - set(make_sources))
    stale = sorted(set(make_sources) - set(actual_sources))
    if missing:
        errors.append("Unlisted C sources: " + ", ".join(missing))
    if stale:
        errors.append("Manifest entries without source files: " + ", ".join(stale))
if len(make_sources) != len(set(make_sources)):
    errors.append("Duplicate source entries in manifest.")
if len(windows_sources) != len(set(windows_sources)):
    errors.append("Duplicate source entries in Windows manifest.")

if errors:
    for error in errors:
        print(error, file=sys.stderr)
    sys.exit(1)

print(f"Source manifests valid: {len(actual_sources)} root-level C files.")
