#!/usr/bin/env python3
"""Guard the six core modules against registry wiring regressions."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
REGISTRY = (ROOT / "module_registry.c").read_text(encoding="utf-8")
X_MACROS = (ROOT / "x_macros.h").read_text(encoding="utf-8")

MODULES = {
    "autonomous": "autonomous",
    "complaints": "complaints",
    "counter_factual": "counter_factual",
    "health": "health",
    "theory_of_mind": "theory_of_mind",
    "working_memory": "working_memory",
}

state_section = REGISTRY.split("static void* module_registry_lookup_state", 1)[1].split(
    "#define REG", 1
)[0]
init_section = REGISTRY.split("int module_registry_init_by_name", 1)[1]

errors = []
for port, symbol in MODULES.items():
    macro = f"MODULE_ENTRY({port.upper()},"
    state = f'if (strcmp(name, "{port}") == 0) return {symbol}_module_state();'
    init = (
        f'if (strcmp(name, "{port}") == 0) '
        f'{{ Module* m = {symbol}_module(); module_init(m); return 0; }}'
    )
    if macro not in X_MACROS:
        errors.append(f"{port}: missing X-macro registration")
    if state not in state_section:
        errors.append(f"{port}: missing state lookup")
    if init not in init_section:
        errors.append(f"{port}: missing initializer dispatch")

if errors:
    print("Module registry checks failed:", file=sys.stderr)
    for error in errors:
        print(f" - {error}", file=sys.stderr)
    raise SystemExit(1)

print(f"Module registry checks passed ({len(MODULES)} modules).")
