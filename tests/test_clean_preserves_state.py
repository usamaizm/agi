#!/usr/bin/env python3
"""Verify that make clean removes build products but preserves application state."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
PERSISTENT_FILES = (
    "state.kb",
    "cognition.dat",
    "ltm.dat",
    "agi_log.txt",
    "agi_backup.dat",
    "knowledge.dat",
    "semantic_web.dat",
    "memory.dat",
    "wm.dat",
    "episodes.dat",
    "counterfactuals.dat",
    "knowledge_graph.dat",
)


def main():
    with tempfile.TemporaryDirectory(prefix="agi-clean-test-") as temp:
        sandbox = Path(temp)
        (sandbox / "build_support").mkdir()
        (sandbox / "tests").mkdir()
        shutil.copy2(ROOT / "Makefile", sandbox / "Makefile")
        shutil.copy2(ROOT / "build_support" / "sources.mk",
                     sandbox / "build_support" / "sources.mk")

        for name in PERSISTENT_FILES:
            (sandbox / name).write_text("preserve-me\\n", encoding="utf-8")
        for name in ("agi", "tests/test_runtime", "tests/test_smoke"):
            path = sandbox / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("generated artifact\\n", encoding="utf-8")
        (sandbox / "build").mkdir()
        (sandbox / "build" / "object.o").write_text("object", encoding="utf-8")

        subprocess.run(["make", "clean"], cwd=sandbox, check=True,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

        for name in PERSISTENT_FILES:
            assert (sandbox / name).is_file(), f"make clean deleted persistent state: {name}"
        for name in ("agi", "tests/test_runtime", "tests/test_smoke"):
            assert not (sandbox / name).exists(), f"make clean left build artifact: {name}"
        assert not (sandbox / "build").exists(), "make clean left build directory"

    print("test_clean_preserves_state: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
