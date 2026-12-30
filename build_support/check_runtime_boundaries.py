#!/usr/bin/env python3
"""Enforce that retired unconnected modules stay outside the runtime registry."""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_manifest import application_headers, discover_application_sources

ROOT = Path(__file__).resolve().parent.parent
ARCHIVED = {
    "goals": {"token": "GOALS", "active": "goal"},
    "emotions": {"token": "EMOTIONS", "active": "emotion"},
    "agent": {"token": "AGENT", "active": None},
    "agents": {"token": "AGENTS", "active": None},
    "dream": {"token": "DREAM", "active": None},
    "dreams": {"token": "DREAMS", "active": None},
    "sleep": {"token": "SLEEP", "active": None},
    "sleeping": {"token": "SLEEPING", "active": None},
    "core": {"token": "CORE", "active": None},
}
RETIRED_SYMBOLS = {
    "goals_module_state", "goals_module", "goals_init", "goals_run",
    "goals_cleanup", "goals_add", "goals_evaluate", "GoalsState",
    "emotions_module_state", "emotions_module", "emotions_init",
    "emotions_run", "emotions_cleanup", "emotions_feel",
    "emotions_get_intensity", "emotions_dominant", "emotions_decay",
    "EmotionsState",
    "agent_module_state", "agent_module", "agent_init", "agent_run",
    "agent_cleanup", "agent_set_name", "agent_get_name",
    "agent_update_energy", "agent_update_knowledge",
    "agent_update_performance", "agent_is_active", "AgentState",
    "agents_module_state", "agents_module", "agents_init", "agents_run",
    "agents_cleanup", "agents_create", "agents_remove", "agents_get",
    "agents_count", "agents_tick", "AgentsState",
    "dream_module_state", "dream_module", "dream_init", "dream_run",
    "dream_cleanup", "dream_begin", "dream_end", "dream_get_vividness",
    "DreamState",
    "dreams_module_state", "dreams_module", "dreams_init", "dreams_run",
    "dreams_cleanup", "dreams_record", "dreams_recall", "dreams_analyze",
    "DreamsState",
    "sleep_module_state", "sleep_module", "sleep_init", "sleep_run",
    "sleep_cleanup", "sleep_begin", "sleep_end", "sleep_get_quality",
    "SleepState",
    "sleeping_module_state", "sleeping_module", "sleeping_init",
    "sleeping_run", "sleeping_cleanup", "sleeping_process_stage",
    "sleeping_get_stage", "sleeping_get_rem_count", "SleepingState",
    "AGICore", "core_init", "core_think", "core_observe", "core_believe",
    "core_infer", "core_plan", "core_motivate", "agi_belief_strength",
    "agi_core_think_impl",
}


def check():
    errors = []
    registry = (ROOT / "x_macros.h").read_text(encoding="utf-8")
    ports = (ROOT / "module_registry.h").read_text(encoding="utf-8")
    chains = (ROOT / "module_registry_chains.inc").read_text(encoding="utf-8")
    manifest = (ROOT / "build_support" / "sources.txt").read_text(encoding="utf-8").splitlines()
    root_sources = ([ROOT / name for name in discover_application_sources(ROOT)]
                    + [header for header in application_headers(ROOT) if header.suffix == ".h"])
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
        if any(Path(source).name == f"{name}.c" for source in manifest):
            errors.append(f"{name}.c must not be compiled into the application")
        if any(header.name == f"{name}.h" for header in application_headers(ROOT)):
            errors.append(f"{name}.h must remain outside application header roots")
        active = policy["active"]
        if active and not re.search(
            r"MODULE_ENTRY\(\s*" + active.upper() + r"\s*,", registry
        ):
            errors.append(f"expected active counterpart {active} is not registered")

    symbol_pattern = re.compile(
        r"\b(?:" + "|".join(re.escape(symbol) for symbol in sorted(RETIRED_SYMBOLS)) + r")\b"
    )
    for path in root_sources:
        source = path.read_text(encoding="utf-8", errors="replace")
        if symbol_pattern.search(source):
            errors.append(f"{path.relative_to(ROOT).as_posix()} still depends on an archived module API")
        if re.search(r'^\s*#include\s+"core\.h"', source, re.MULTILINE):
            errors.append(f"{path.relative_to(ROOT).as_posix()} still includes the archived core.h header")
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
