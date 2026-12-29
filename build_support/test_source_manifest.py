#!/usr/bin/env python3
"""Tests for portable, path-aware application source manifest validation."""
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_manifest import application_source_path, discover_application_sources, source_names


def test_nested_paths_are_valid_and_discovered():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        (root / "root.c").write_text("int root;")
        (root / "src" / "reasoning").mkdir(parents=True)
        (root / "src" / "reasoning" / "belief.c").write_text("int belief;")
        (root / "tests").mkdir()
        (root / "tests" / "fixture.c").write_text("int fixture;")
        names = ["root.c", "src/reasoning/belief.c"]
        assert source_names(root, names) == names
        assert discover_application_sources(root) == names


def test_rejects_absolute_parent_and_backslash_paths():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        for invalid in ("/tmp/outside.c", "../outside.c", "src/../outside.c",
                        "src\\outside.c", "src/file.h", "src//file.c", "./src/file.c", "C:/temp/file.c", "src/CON.c", "folder./source.c"):
            try:
                source_names(root, [invalid])
            except ValueError:
                pass
            else:
                raise AssertionError(f"accepted invalid path: {invalid}")


def test_rejects_case_insensitive_collisions():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        (root / "src").mkdir()
        (root / "src" / "Belief.c").write_text("int a;")
        (root / "src" / "belief.c").write_text("int b;")
        try:
            source_names(root, ["src/Belief.c", "src/belief.c"])
        except ValueError as error:
            assert "case-insensitive" in str(error)
        else:
            raise AssertionError("accepted case-insensitive path collision")


def test_rejects_symlink_escape():
    with tempfile.TemporaryDirectory() as temporary, tempfile.TemporaryDirectory() as outside:
        root = Path(temporary)
        external = Path(outside) / "outside.c"
        external.write_text("int outside;")
        (root / "src").mkdir()
        try:
            (root / "src" / "linked.c").symlink_to(external)
        except (OSError, NotImplementedError):
            return
        try:
            source_names(root, ["src/linked.c"])
        except ValueError as error:
            assert "escapes repository root" in str(error)
        else:
            raise AssertionError("accepted symlink escaping repository root")



def test_policy_file_resolution_follows_nested_application_source():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        (root / "src" / "transport").mkdir(parents=True)
        expected = root / "src" / "transport" / "network.c"
        expected.write_text("int network;")
        assert application_source_path(root, "network.c") == expected
        assert application_source_path(root, "src/transport/network.c") == expected


def test_policy_file_resolution_rejects_ambiguous_basenames():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        for directory in ("src/one", "src/two"):
            (root / directory).mkdir(parents=True)
            (root / directory / "network.c").write_text("int network;")
        try:
            application_source_path(root, "network.c")
        except ValueError as error:
            assert "ambiguous" in str(error)
        else:
            raise AssertionError("accepted ambiguous policy filename")


if __name__ == "__main__":
    for test in (test_nested_paths_are_valid_and_discovered,
                 test_rejects_absolute_parent_and_backslash_paths,
                 test_rejects_case_insensitive_collisions,
                 test_rejects_symlink_escape,
                 test_policy_file_resolution_follows_nested_application_source,
                 test_policy_file_resolution_rejects_ambiguous_basenames):
        test()
        print(f"PASS {test.__name__}")
    print("6 source-manifest tests passed.")
