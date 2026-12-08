#!/usr/bin/env python3
"""Enforce that retired unconnected modules stay outside the runtime registry.

Their source is preserved under research/ for reference. Promotion back into
the application requires an explicit architecture review and integration tests.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
ARCHIVED = {
    "goals": {"token": "GOALS", "active": "goal"},
    "emotions": {"token": "EMOTIONS", "active": "emotion"},
    "agent": {"token": "AGENT", "active": None},
    "agents": {"token": "AGENTS", "active": None},
}


def check():
    errors = []
    registry = (ROOT / "x_macros.h").read_text(encoding="utf-8")
    ports = (ROOT / "module_registry.h").read_text(encoding="utf-8")
    chains = (ROOT / "module_registry_chains.inc").read_text(encoding="utf-8")
    manifest = (ROOT / "build_support" / "sources.txt").read_text(encoding="utf-8").splitlines()
    root_sources = list(ROOT.glob("*.c")) + list(ROOT.glob("*.h"))
    archive = ROOT / "research" / "legacy_unconnected_modules"

    for name, policy in ARCHIVED.items():
        token = policy["token"]
        for suffix in (".c", ".h"):
            root_path = ROOT / f"{name}{suffix}"
            archived_path = archive / f"{name}{suffix}"
            if root_path.exists():
                errors.append(f"{root_path.name} must remain outside the application root")
            if not archived_path.is_file():
                errors.append(f"missing preserved research source: {archived_path.relative_to(ROOT)}")
        if re.search(r"MODULE_ENTRY\(\s*" + token + r"\s*,", registry):
            errors.append(f"{name} must not be registered in x_macros.h")
        if re.search(r"^\s*#define\s+PORT_" + token + r"\b", ports, re.MULTILINE):
            errors.append(f"{name} must not have an active module port")
        if re.search(r'"' + re.escape(name) + r'"', chains):
            errors.append(f"{name} must not appear in generated runtime dispatch")
        if f"{name}.c" in manifest:
            errors.append(f"{name}.c must not be compiled into the application")
        active = policy["active"]
        if active:
            active_token = active.upper()
            if not re.search(r"MODULE_ENTRY\(\s*" + active_token + r"\s*,", registry):
                errors.append(f"expected active counterpart {active} is not registered")

    # Match the archived module APIs, not unrelated Theory-of-Mind fields
    # such as agent_count, agent_idx, or the ToM agent collection.
    retired_identifiers = re.compile(
        r"\b(?:goals_[A-Za-z0-9_]*|emotions_[A-Za-z0-9_]*|"
        r"agent_(?:module_state|module|init|run|cleanup|set_name|get_name|"
        r"update_(?:energy|knowledge|performance)|is_active)|"
        r"agents_(?:module_state|module|init|run|cleanup|create|remove|get|count|tick)|"
        r"GoalsState|EmotionsState|AgentState|AgentsState)\b"
    )
    for path in root_sources:
        source = path.read_text(encoding="utf-8", errors="replace")
        if retired_identifiers.search(source):
            errors.append(f"{path.name} still depends on an archived module API")

    return errors


def main():
    errors = check()
    if errors:
        for error in errors:
            print(error)
        return 1
    print("Runtime module-boundary policy passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
