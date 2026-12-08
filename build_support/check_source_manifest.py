#!/usr/bin/env python3
"""Verify the canonical source list and all generated registry inventories.

The Windows build consumes sources.txt directly; GNU Make consumes the
sources.mk file generated from that canonical list. Also verify that the
generated module-registry chains
(module_registry_chains.inc) are fresh against x_macros.h, so a stale
chain fails the build instead of silently unwiring a module at
runtime (issues #10/#16), and that MODULES.md is fresh against the
registry (issue #17).
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_registry_chains
import gen_modules_md
import gen_module_maturity
import gen_sources_mk
import check_runtime_boundaries

root = Path(__file__).resolve().parent.parent
support = root / "build_support"
manifest_sources = (support / "sources.txt").read_text(encoding="utf-8").splitlines()
actual_sources = sorted(path.name for path in root.glob("*.c"))

errors = []
if any(not name.endswith(".c") or Path(name).name != name for name in manifest_sources):
    errors.append("Source manifest entries must be root-level .c filenames.")
if len(manifest_sources) != len(set(manifest_sources)):
    errors.append("Duplicate source entries in canonical source manifest.")
if sorted(manifest_sources) != actual_sources:
    missing = sorted(set(actual_sources) - set(manifest_sources))
    stale = sorted(set(manifest_sources) - set(actual_sources))
    if missing:
        errors.append("Unlisted C sources: " + ", ".join(missing))
    if stale:
        errors.append("Manifest entries without source files: " + ", ".join(stale))

sources_mk_error = gen_sources_mk.check()
if sources_mk_error:
    errors.append(sources_mk_error)

chain_error = gen_registry_chains.check()
if chain_error:
    errors.append(chain_error)

modules_error = gen_modules_md.check()
if modules_error:
    errors.append(modules_error)

maturity_error = gen_module_maturity.check()
if maturity_error:
    errors.append(maturity_error)

boundary_errors = check_runtime_boundaries.check()
errors.extend(boundary_errors)

if errors:
    for error in errors:
        print(error, file=sys.stderr)
    sys.exit(1)

print(f"Canonical source manifest valid: {len(actual_sources)} root-level C files.")
