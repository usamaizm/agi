#!/usr/bin/env python3
"""Guard explicit unsupported behavior for transports that are not implemented.

This is intentionally a narrow contract check, not a claim that it audits all
C behavior. A real transport implementation must replace the corresponding
unsupported contract and add focused offline tests before this list is changed.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
FUNCTIONS = {
    "network.c": {"network_fetch": "NETWORK_ERR_UNSUPPORTED"},
    "http.c": {"http_request": "HTTP_ERR_UNSUPPORTED"},
    "internet.c": {
        "internet_request": "INTERNET_ERR_UNSUPPORTED",
        "internet_download": "INTERNET_ERR_UNSUPPORTED",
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
        source = (ROOT / filename).read_text(encoding="utf-8")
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
    registry = (ROOT / "module_registry.c").read_text(encoding="utf-8")
    try:
        handler = function_body(registry, "dummy_handler")
        if "return -1;" not in handler or "return 0;" in handler:
            failures.append("module_registry.c:dummy_handler must reject unhandled messages")
    except ValueError as error:
        failures.append(str(error))

    for filename in ("network.c", "http.c", "internet.c", "socket.c", "tcp.c"):
        source = (ROOT / filename).read_text(encoding="utf-8")
        for function in ("network_run", "http_run", "internet_run", "socket_run", "tcp_run"):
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
    print("Self-containment transport guards passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
