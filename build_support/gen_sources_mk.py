#!/usr/bin/env python3
"""Generate the POSIX Make source list from the canonical cross-platform manifest."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_manifest import source_names as validate_source_names

ROOT = Path(__file__).resolve().parent.parent
MANIFEST = ROOT / "build_support" / "sources.txt"
OUTPUT = ROOT / "build_support" / "sources.mk"


def source_names():
    names = MANIFEST.read_text(encoding="utf-8").splitlines()
    return validate_source_names(ROOT, names)


def generate():
    names = source_names()
    lines = [
        "# Generated from build_support/sources.txt by build_support/gen_sources_mk.py.",
        "# Do not edit by hand; run: python3 build_support/gen_sources_mk.py",
        "AGI_SOURCES := \\",
    ]
    for index, name in enumerate(names):
        suffix = " \\" if index + 1 < len(names) else ""
        lines.append(f"    {name}{suffix}")
    return "\n".join(lines) + "\n"


def check():
    try:
        expected = generate()
    except (OSError, ValueError) as error:
        return f"source manifest error: {error}"
    if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != expected:
        return "build_support/sources.mk is stale; run: python3 build_support/gen_sources_mk.py"
    return None


def main():
    if "--check" in sys.argv:
        error = check()
        if error:
            print(error, file=sys.stderr)
            return 1
        print("Generated POSIX source list is fresh.")
        return 0
    try:
        OUTPUT.write_text(generate(), encoding="utf-8")
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    print(f"Wrote {OUTPUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
