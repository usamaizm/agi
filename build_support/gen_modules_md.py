#!/usr/bin/env python3
"""Generate the authoritative registered-module index from the X-macro registry.

The index intentionally records only registry membership. Source line counts,
comment presence, test linkage, and textual prefix matches are volatile heuristic
metrics and belong in dedicated reports rather than this stable inventory.

Usage:
    python3 build_support/gen_modules_md.py
    python3 build_support/gen_modules_md.py --check
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_registry_chains

root = Path(__file__).resolve().parent.parent
OUT_PATH = root / "MODULES.md"


def generate():
    """Render a sorted inventory from the canonical module registry."""
    entries = gen_registry_chains.parse_entries()
    names = sorted(name for name, _ in entries)
    lines = [
        "# Registered module index",
        "",
        "Generated from `x_macros.h` and `module_registry.h` by",
        "`build_support/gen_modules_md.py`. Do not edit by hand; regenerate with",
        "`python3 build_support/gen_modules_md.py`. The build checks this file",
        "for freshness through `build_support/check_source_manifest.py`.",
        "",
        f"Registered modules: **{len(names)}**.",
        "",
        "This is an inventory of names registered with the module registry; it",
        "does not imply that every module has an independent implementation,",
        "is reachable at runtime, or has test coverage. Consult the subsystem",
        "documentation and test targets for implementation and coverage details.",
        "",
        "| Registered module |",
        "|---|",
    ]
    lines.extend(f"| `{name}` |" for name in names)
    return "\n".join(lines) + "\n"


def check():
    """Return an error if the checked-in index differs from the registry."""
    if not OUT_PATH.exists():
        return "MODULES.md is missing; run: python3 build_support/gen_modules_md.py"
    if OUT_PATH.read_text(encoding="utf-8") != generate():
        return "MODULES.md is stale; run: python3 build_support/gen_modules_md.py"
    return None


if __name__ == "__main__":
    if "--check" in sys.argv:
        error = check()
        if error:
            print(error, file=sys.stderr)
            sys.exit(1)
        print("MODULES.md is fresh.")
    else:
        OUT_PATH.write_text(generate(), encoding="utf-8")
        print(f"Wrote {OUT_PATH}")
