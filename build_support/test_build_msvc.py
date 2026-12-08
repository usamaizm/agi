#!/usr/bin/env python3
"""Regression tests for the conservative incremental MSVC build planner."""
from pathlib import Path
import os
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_msvc import plan_build, write_header_snapshot


def touch(path, timestamp):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(path.name, encoding="utf-8")
    os.utime(path, ns=(timestamp, timestamp))


def fixture():
    temp = tempfile.TemporaryDirectory()
    root = Path(temp.name)
    obj_dir = root / "build" / "obj"
    obj_dir.mkdir(parents=True)
    source_names = ["one.c", "two.c"]
    for name in source_names:
        touch(root / name, 10)
        touch(obj_dir / Path(name).with_suffix(".obj"), 20)
    touch(root / "shared.h", 10)
    touch(root / "module.inc", 10)
    manifest = root / "sources.txt"
    touch(manifest, 10)
    target = root / "agi.exe"
    touch(target, 30)
    shared = [root / "build.bat", root / "build_msvc.py",
              root / "cl.exe", root / "link.exe"]
    for path in shared:
        touch(path, 10)
    write_header_snapshot(root, obj_dir)
    return temp, root, source_names, obj_dir, target, manifest, shared


def run_plan(root, names, obj_dir, target, manifest, shared):
    return plan_build(root, names, obj_dir, target, manifest, shared)


def test_noop_build_does_no_work():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        compile_names, stale, link = run_plan(root, names, obj_dir, target, manifest, shared)
        assert compile_names == []
        assert stale == []
        assert not link
    finally:
        temp.cleanup()


def test_source_change_recompiles_only_that_translation_unit():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        touch(root / "two.c", 40)
        compile_names, stale, link = run_plan(root, names, obj_dir, target, manifest, shared)
        assert compile_names == ["two.c"]
        assert stale == []
        assert link
    finally:
        temp.cleanup()


def test_header_change_recompiles_all_translation_units():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        touch(root / "shared.h", 40)
        compile_names, stale, link = run_plan(root, names, obj_dir, target, manifest, shared)
        assert compile_names == names
        assert stale == []
        assert link
    finally:
        temp.cleanup()


def test_removed_source_prunes_object_and_relinks():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        compile_names, stale, link = run_plan(
            root, ["one.c"], obj_dir, target, manifest, shared
        )
        assert compile_names == []
        assert [path.name for path in stale] == ["two.obj"]
        assert link
    finally:
        temp.cleanup()


def test_new_source_is_compiled_and_linked():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        touch(root / "three.c", 40)
        compile_names, stale, link = run_plan(
            root, names + ["three.c"], obj_dir, target, manifest, shared
        )
        assert compile_names == ["three.c"]
        assert stale == []
        assert link
    finally:
        temp.cleanup()


def test_manifest_reorder_relinks_without_recompiling():
    temp, root, names, obj_dir, target, manifest, shared = fixture()
    try:
        touch(manifest, 40)
        compile_names, stale, link = run_plan(root, names, obj_dir, target, manifest, shared)
        assert compile_names == []
        assert stale == []
        assert link
    finally:
        temp.cleanup()


if __name__ == "__main__":
    tests = [
        test_noop_build_does_no_work,
        test_source_change_recompiles_only_that_translation_unit,
        test_header_change_recompiles_all_translation_units,
        test_removed_source_prunes_object_and_relinks,
        test_new_source_is_compiled_and_linked,
        test_manifest_reorder_relinks_without_recompiling,
    ]
    for test in tests:
        test()
        print(f"PASS {test.__name__}")
    print(f"{len(tests)} MSVC build-planner tests passed.")
