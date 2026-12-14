#!/usr/bin/env python3
"""Incremental MSVC build planner and driver for the application target.

The Windows build uses the canonical sources.txt manifest. Header dependency
tracking is deliberately conservative: any root-level .h or .inc change
rebuilds every application translation unit. Source-only changes rebuild only
their corresponding object files.
"""
from pathlib import Path
import json
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
BUILD_SCRIPT = Path(__file__).resolve()
OBJECT_DIR = ROOT / "build" / "obj"
TARGET = ROOT / "agi.exe"
FLAGS = ["/nologo", "/std:c11", "/experimental:c11atomics", "/O2", "/D_CRT_SECURE_NO_WARNINGS", "/W3"]


def source_names(root=ROOT):
    names = (root / "build_support" / "sources.txt").read_text(encoding="utf-8").splitlines()
    if any(not name.endswith(".c") or Path(name).name != name or "/" in name or "\\" in name
           for name in names):
        raise ValueError("sources.txt entries must be root-level .c filenames")
    if len(names) != len(set(names)):
        raise ValueError("sources.txt contains duplicate source entries")
    actual = sorted(path.name for path in root.glob("*.c"))
    if sorted(names) != actual:
        missing = sorted(set(actual) - set(names))
        stale = sorted(set(names) - set(actual))
        raise ValueError(f"source manifest mismatch; unlisted={missing}, missing={stale}")
    return names


def header_snapshot(root):
    headers = sorted(list(root.glob("*.h")) + list(root.glob("*.inc")))
    return {path.name: path.stat().st_mtime_ns for path in headers}


def write_header_snapshot(root, object_dir):
    snapshot = header_snapshot(root)
    destination = object_dir / ".headers.json"
    temporary = destination.with_suffix(".json.tmp")
    temporary.write_text(json.dumps(snapshot, sort_keys=True, indent=2) + "\n",
                          encoding="utf-8")
    temporary.replace(destination)


def plan_build(root, names, object_dir, target, manifest, shared_inputs):
    """Return (sources_to_compile, stale_objects, should_link)."""
    object_dir.mkdir(parents=True, exist_ok=True)
    snapshot_path = object_dir / ".headers.json"
    try:
        previous_headers = json.loads(snapshot_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        previous_headers = None
    headers_changed = previous_headers != header_snapshot(root)

    expected_objects = {Path(name).with_suffix(".obj").name for name in names}
    stale_objects = [path for path in object_dir.glob("*.obj")
                     if path.name not in expected_objects]
    sources_to_compile = []

    for name in names:
        source = root / name
        obj = object_dir / Path(name).with_suffix(".obj").name
        if not obj.exists():
            sources_to_compile.append(name)
            continue
        object_time = obj.stat().st_mtime_ns
        shared_changed = any(path.exists() and path.stat().st_mtime_ns > object_time
                             for path in shared_inputs)
        if headers_changed or source.stat().st_mtime_ns > object_time or shared_changed:
            sources_to_compile.append(name)

    link_needed = (not target.exists() or bool(sources_to_compile) or bool(stale_objects)
                   or (target.exists() and manifest.stat().st_mtime_ns > target.stat().st_mtime_ns))
    if target.exists() and any(
        (object_dir / Path(name).with_suffix(".obj").name).exists()
        and (object_dir / Path(name).with_suffix(".obj").name).stat().st_mtime_ns
            > target.stat().st_mtime_ns
        for name in names
    ):
        link_needed = True
    return sources_to_compile, stale_objects, link_needed


def build(root=ROOT):
    manifest = root / "build_support" / "sources.txt"
    names = source_names(root)
    object_dir = root / "build" / "obj"
    target = root / "agi.exe"
    compiler = shutil.which("cl.exe") or shutil.which("cl")
    linker = shutil.which("link.exe") or shutil.which("link")
    if not compiler or not linker:
        raise RuntimeError("MSVC cl.exe and link.exe must be available on PATH")

    shared_inputs = [root / "build.bat", Path(__file__).resolve(),
                     Path(compiler), Path(linker)]
    compile_names, stale_objects, link_needed = plan_build(
        root, names, object_dir, target, manifest, shared_inputs
    )

    for stale in stale_objects:
        stale.unlink()

    for name in compile_names:
        source = root / name
        obj = object_dir / Path(name).with_suffix(".obj").name
        print(f"Compiling {name}")
        subprocess.run(
            [compiler, *FLAGS, "/c", str(source), f"/Fo{obj}"],
            cwd=root,
            check=True,
        )

    if link_needed:
        objects = [str((object_dir / Path(name).with_suffix(".obj").name).relative_to(root))
                   for name in names]
        print("Linking agi.exe")
        subprocess.run([linker, "/nologo", f"/OUT:{target}", *objects, "ws2_32.lib"],
                       cwd=root, check=True)
    else:
        print("agi.exe is up to date; no compilation or link required.")

    write_header_snapshot(root, object_dir)


if __name__ == "__main__":
    try:
        build()
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f"MSVC build failed: {error}", file=sys.stderr)
        raise SystemExit(1)
