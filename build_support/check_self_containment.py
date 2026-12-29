#!/usr/bin/env python3
"""Guard explicit unsupported behavior for transports that are not implemented.

This is intentionally a narrow contract check, not a claim that it audits all
C behavior. A real transport implementation must replace the corresponding
unsupported contract and add focused offline tests before this list is changed.
"""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_manifest import application_source_path, discover_application_sources

ROOT = Path(__file__).resolve().parent.parent
FUNCTIONS = {
    "network.c": {"network_fetch": "NETWORK_ERR_UNSUPPORTED"},
    "http.c": {"http_request": "HTTP_ERR_UNSUPPORTED"},
    "https.c": {"https_request": "HTTP_ERR_UNSUPPORTED"},
    "internet.c": {
        "internet_request": "INTERNET_ERR_UNSUPPORTED",
        "internet_download": "INTERNET_ERR_UNSUPPORTED",
    },
    "networks.c": {
        "networks_connect": "NETWORKS_ERR_UNSUPPORTED",
        "networks_disconnect": "NETWORKS_ERR_UNSUPPORTED",
        "networks_send": "NETWORKS_ERR_UNSUPPORTED",
        "networks_scan_all": "NETWORKS_ERR_UNSUPPORTED",
    },
    "i2p.c": {
        "i2p_create_tunnel": "I2P_ERR_UNSUPPORTED",
        "i2p_add_peer": "I2P_ERR_UNSUPPORTED",
    },
    "p2p.c": {
        "p2p_connect": "P2P_ERR_UNSUPPORTED",
        "p2p_disconnect": "P2P_ERR_UNSUPPORTED",
        "p2p_send": "P2P_ERR_UNSUPPORTED",
    },
    "ipv4.c": {"ipv4_dhcp_request": "IPV4_ERR_UNSUPPORTED"},
    "ipv6.c": {"ipv6_generate_link_local": "IPV6_ERR_UNSUPPORTED"},
    "vision.c": {"vision_detect_motion": "VISION_ERR_UNSUPPORTED"},
    "hearing.c": {"hearing_detect_speech": "HEARING_ERR_UNSUPPORTED"},
    "server.c": {
        "server_start": "SERVER_ERR_UNSUPPORTED",
        "server_stop": "SERVER_ERR_UNSUPPORTED",
        "server_restart": "SERVER_ERR_UNSUPPORTED",
        "server_get_status": "SERVER_ERR_UNSUPPORTED",
    },
    "socket.c": {
        "socket_create": "SOCKET_ERR_UNSUPPORTED",
        "socket_bind": "SOCKET_ERR_UNSUPPORTED",
        "socket_listen": "SOCKET_ERR_UNSUPPORTED",
        "socket_connect": "SOCKET_ERR_UNSUPPORTED",
        "socket_accept": "SOCKET_ERR_UNSUPPORTED",
        "socket_close": "SOCKET_ERR_UNSUPPORTED",
    },
    "tcp.c": {
        "tcp_listen": "TCP_ERR_UNSUPPORTED",
        "tcp_connect": "TCP_ERR_UNSUPPORTED",
        "tcp_accept": "TCP_ERR_UNSUPPORTED",
        "tcp_send": "TCP_ERR_UNSUPPORTED",
        "tcp_close": "TCP_ERR_UNSUPPORTED",
    },
}


def function_body(source, name):
    match = re.search(r"\b" + re.escape(name) + r"\s*\([^;{}]*\)\s*\{", source)
    if not match:
        raise ValueError(f"function {name} not found")
    start = match.end()
    depth = 1
    for index in range(start, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index]
    raise ValueError(f"function {name} has an unterminated body")


def main():
    failures = []
    for filename, functions in FUNCTIONS.items():
        source_path = application_source_path(ROOT, filename)
        source = source_path.read_text(encoding="utf-8")
        for name, status in functions.items():
            try:
                body = function_body(source, name)
            except ValueError as error:
                failures.append(f"{filename}: {error}")
                continue
            if f"return {status};" not in body:
                failures.append(f"{filename}:{name} must return {status}")
            if re.search(r"\breturn\s+0\s*;", body):
                failures.append(f"{filename}:{name} must not report success")
    # Logging and metadata callbacks are observational. Presence/counts of
    # stored diagnostics, metrics, snapshots, or inventory entries are not
    # evidence of task success and must never synthesize reward.
    observational_callbacks = (
        ("log.c", "log_run"),
        ("logs.c", "logs_run"),
        ("logging.c", "logging_run_module"),
        ("metrics.c", "metrics_run"),
        ("snapshot.c", "snapshot_run"),
        ("module_manifest.c", "module_manifest_run"),
    )
    for filename, function in observational_callbacks:
        source = application_source_path(ROOT, filename).read_text(encoding="utf-8")
        try:
            body = function_body(source, function)
        except ValueError as error:
            failures.append(f"{filename}: {error}")
            continue
        if re.search(r"\b(?:context_add_reward|emit_action|rand)\s*\(", body) or "ACTION_REWARD" in body:
            failures.append(f"{filename}:{function} must not synthesize reward from observational state")

    main_source_path = application_source_path(ROOT, "main.c")
    main_source = main_source_path.read_text(encoding="utf-8")
    if "agi_entry_point" in main_source or any(
        Path(name).name == "agi.c" for name in discover_application_sources(ROOT)
    ):
        failures.append("main.c must remain the sole entry point; legacy agi.c is retired")
    if "run_interactive" in main_source or "execute_one_shot(request.command)" not in main_source:
        failures.append("legacy REPL must stay removed; one-shot commands dispatch via execute_one_shot()")

    # Registered module initializers must tolerate unavailable state. The
    # registry can encounter a partially constructed module during startup;
    # never let a defensive lifecycle path turn into a NULL dereference.
    null_safe_initializers = (
        ("complaints.c", "complaints_init"),
        ("health.c", "health_init"),
        ("working_memory.c", "working_memory_init"),
        ("counter_factual.c", "counter_factual_init"),
        ("theory_of_mind.c", "theory_of_mind_init"),
        ("autonomous.c", "autonomous_init"),
    )
    for filename, function in null_safe_initializers:
        source = application_source_path(ROOT, filename).read_text(encoding="utf-8")
        try:
            body = function_body(source, function)
        except ValueError as error:
            failures.append(f"{filename}: {error}")
            continue
        guard = re.search(r"if\s*\(\s*!\w+\s*\)\s*return\s*;", body)
        clear = body.find("memset(")
        if not guard or (clear >= 0 and guard.start() > clear):
            failures.append(f"{filename}:{function} must reject NULL state before initialization")
    # Global reward and penalty signals are disabled until an evidence-bearing,
    # task-correlated outcome API has a real consumer. Periodic modules must not synthesize them.
    for relative_name in discover_application_sources(ROOT):
        source_path = ROOT / relative_name
        source = source_path.read_text(encoding="utf-8")
        if source_path.name != "context.c" and re.search(r"\bcontext_add_(?:reward|penalty)\s*\(", source):
            failures.append(f"{source_path.name} must not call global reward/penalty APIs directly")
        run_names = re.findall(r"\b(?:void|int)\s+(\w+_run)\s*\([^;{}]*\)\s*\{", source)
        for name in run_names:
            try:
                body = function_body(source, name)
            except ValueError as error:
                failures.append(f"{source_path.name}: {error}")
                continue
            if re.search(r"\bcontext_add_(?:reward|penalty)\s*\(", body):
                failures.append(f"{source_path.name}:{name} must not synthesize reward/penalty from periodic state")
            if re.search(r"\bemit_action\s*\(\s*[^,]+,\s*(?:ACTION_REWARD|ACTION_PENALTY|1|2)\s*,", body):
                failures.append(f"{source_path.name}:{name} must not emit global reward/penalty from a periodic callback")

    registry = application_source_path(ROOT, "module_registry.c").read_text(encoding="utf-8")
    try:
        handler = function_body(registry, "dummy_handler")
        if "return -1;" not in handler or "return 0;" in handler:
            failures.append("module_registry.c:dummy_handler must reject unhandled messages")
    except ValueError as error:
        failures.append(str(error))

    for filename in ("network.c", "http.c", "internet.c", "socket.c", "tcp.c", "networks.c", "i2p.c", "p2p.c", "server.c", "ip.c", "vision.c", "hearing.c", "speech.c", "motor.c"):
        source = application_source_path(ROOT, filename).read_text(encoding="utf-8")
        for function in ("network_run", "http_run", "internet_run", "socket_run", "tcp_run", "networks_run", "i2p_run", "p2p_run", "server_run", "ip_run", "vision_run", "hearing_run", "speech_run", "motor_run"):
            if function not in source:
                continue
            try:
                body = function_body(source, function)
            except ValueError:
                continue
            if "rand(" in body or "emit_action(" in body:
                failures.append(f"{filename}:{function} must not simulate transport activity")

    if failures:
        for failure in failures:
            print(failure, file=sys.stderr)
        return 1
    print("Self-containment transport and signal-integrity guards passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
