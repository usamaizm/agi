#!/usr/bin/env python3
"""Incremental MSVC build planner and driver for the application target.

The canonical manifest stores repository-relative POSIX paths. Object paths
preserve those directories so same-basename translation units cannot collide.
Any application header/include under the root or src/ conservatively rebuilds
all application translation units.
"""
from pathlib import Path
import json
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_manifest import (application_headers, discover_application_sources,
                             source_names as validate_source_names)

ROOT = Path(__file__).resolve().parent.parent
BUILD_SCRIPT = Path(__file__).resolve()
OBJECT_DIR = ROOT / "build" / "obj"
TARGET = ROOT / "agi.exe"
FLAGS = ["/nologo", "/std:c11", "/experimental:c11atomics", "/O2",
         "/D_CRT_SECURE_NO_WARNINGS", "/W3"]


def source_names(root=ROOT):
    manifest = root / "build_support" / "sources.txt"
    names = validate_source_names(root, manifest.read_text(encoding="utf-8").splitlines())
    actual = discover_application_sources(root)
    if sorted(names) != actual:
        missing = sorted(set(actual) - set(names))
        stale = sorted(set(names) - set(actual))
        raise ValueError(f"source manifest mismatch; unlisted={missing}, missing={stale}")
    return names


def object_path(object_dir, source_name):
    return object_dir / Path(source_name).with_suffix(".obj")


def header_snapshot(root):
    return {
        path.relative_to(root).as_posix(): path.stat().st_mtime_ns
        for path in application_headers(root)
    }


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

    expected_objects = {Path(name).with_suffix(".obj").as_posix() for name in names}
    stale_objects = [
        path for path in object_dir.rglob("*.obj")
        if path.relative_to(object_dir).as_posix() not in expected_objects
    ]
    sources_to_compile = []

    for name in names:
        source = root / name
        obj = object_path(object_dir, name)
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
        object_path(object_dir, name).exists()
        and object_path(object_dir, name).stat().st_mtime_ns > target.stat().st_mtime_ns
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
        obj = object_path(object_dir, name)
        obj.parent.mkdir(parents=True, exist_ok=True)
        print(f"Compiling {name}")
        subprocess.run(
            [compiler, *FLAGS, "/c", str(source), f"/Fo{obj}"],
            cwd=root,
            check=True,
        )

    if link_needed:
        objects = [str(object_path(object_dir, name).relative_to(root)) for name in names]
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
