#!/usr/bin/env python3
"""Handler contract audit gate (frontier slice 11).

Every registered module handler must declare its message contract in
build_support/handler_contracts.json, and the declaration must match
what the handler source actually accepts:

  kind          wire type        reply discipline
  ------------  ---------------  -------------------------------------
  notify        MSG_NOTIFY       none (fire-and-forget)
  command       MSG_REQUEST      none, or "response" (one MSG_RESPONSE
                                 echoing the correlation id)
  query         MSG_REQUEST      "response" required
  timer         MSG_TIMER        none
  observation   MSG_OBSERVATION  none
  broadcast     MSG_BROADCAST    none
  error         MSG_ERROR        none

The gate is fail-closed. It fails (exit 1) when:

  * a registered module (MODULES.md) has no declared contract, or a
    contract names an unregistered module, or a contract is duplicated;
  * the harness installs no handler for a registered module, installs
    one twice, or installs a handler different from the declared one;
  * a declared handler has no definition in the root sources;
  * the message types measured in the handler body differ from the
    declared accepts list (undeclared acceptance or stale declaration);
  * the handler body has no fail-closed reject path (a null/type guard
    plus a `return -1`);
  * reply discipline drifts: a declared "response" reply with no
    proto_respond()/MSG_RESPONSE in the body, a proto_respond() the
    contract does not declare, or a query without a response reply.

This is contract enforcement, not capability depth: a declared
notify-only contract says nothing about whether the handler does real
work or only records caller-asserted state (see the handler audit).
No workflow file is edited; the gate runs through `make` / `make test`
(check-handler-contracts), which CI already invokes.
"""
from pathlib import Path
import argparse
import json
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
CONTRACTS = Path(__file__).resolve().parent / "handler_contracts.json"

KIND_TO_TYPE = {
    "notify": "MSG_NOTIFY",
    "command": "MSG_REQUEST",
    "query": "MSG_REQUEST",
    "timer": "MSG_TIMER",
    "observation": "MSG_OBSERVATION",
    "broadcast": "MSG_BROADCAST",
    "error": "MSG_ERROR",
}
KNOWN_TYPES = set(KIND_TO_TYPE.values()) | {
    "MSG_NONE", "MSG_RESPONSE", "MSG_SHUTDOWN",
}


def strip_comments_and_literals(src):
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    src = re.sub(r'"(?:\\.|[^"\\])*"', '""', src)
    src = re.sub(r"'(?:\\.|[^'\\])'", "''", src)
    return src


def registered_modules(root):
    text = (root / "MODULES.md").read_text(encoding="utf-8")
    return re.findall(r"\| `([a-z0-9_]+)` \|", text)


def installed_handlers(root):
    """module -> [handler names installed by harness.c]."""
    # Strip comments only: the module names live in string literals.
    text = re.sub(r"/\*.*?\*/", "",
                  (root / "harness.c").read_text(encoding="utf-8"),
                  flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    # The stock adoption table references already-installed handlers
    # to wrap them in the node-bus shim; it is not a second install.
    text = re.sub(r"stock_adopt_table\[\] = \{.*?\n\};", "", text,
                  flags=re.S)
    installed = {}
    # Table entries: { "name", name_handle_message }
    for name, fn in re.findall(
            r'\{\s*"([a-z0-9_]+)"\s*,\s*([a-z0-9_]+_handle_message)\s*\}',
            text):
        installed.setdefault(name, []).append(fn)
    # Direct installs: kernel_set_module_handler("name", fn) possibly
    # split across lines, and the remaining direct-install call sites
    # that pass the module name on an earlier line.
    for name, fn in re.findall(
            r'kernel_set_module_handler\(\s*"([a-z0-9_]+)"\s*,\s*'
            r'([a-z0-9_]+_handle_message)\s*\)', text):
        installed.setdefault(name, []).append(fn)
    return installed


def handler_bodies(root):
    """handler name -> (source file, body text), one pass over root .c."""
    bodies = {}
    pattern = re.compile(
        r"\bint\s+([a-z0-9_]+_handle_message)\s*\([^)]*\)\s*\{")
    for path in sorted(root.glob("*.c")):
        src = strip_comments_and_literals(
            path.read_text(encoding="utf-8", errors="ignore"))
        for match in pattern.finditer(src):
            start = match.end() - 1
            depth = 0
            for i in range(start, len(src)):
                if src[i] == "{":
                    depth += 1
                elif src[i] == "}":
                    depth -= 1
                    if depth == 0:
                        bodies.setdefault(match.group(1),
                                          (path.name, src[start:i + 1]))
                        break
    return bodies


def measured_accepted(body):
    """Message types a handler body accepts, from msg->type checks."""
    accepted = set(re.findall(
        r"msg->type\s*(?:==|!=)\s*(MSG_[A-Z_]+)", body))
    accepted |= set(re.findall(
        r"(MSG_[A-Z_]+)\s*(?:==|!=)\s*msg->type", body))
    if re.search(r"switch\s*\(\s*msg->type\s*\)", body):
        accepted |= set(re.findall(r"case\s+(MSG_[A-Z_]+)\s*:", body))
    return accepted


def load_contracts(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict) or not isinstance(
            data.get("contracts"), list):
        raise ValueError("contracts file must be an object with a "
                         "'contracts' list")
    return data["contracts"]


def check(root=ROOT, contracts_path=CONTRACTS):
    errors = []
    modules = registered_modules(root)
    if len(modules) != len(set(modules)):
        errors.append("MODULES.md registers a module more than once")
    module_set = set(modules)

    try:
        contracts = load_contracts(contracts_path)
    except (OSError, ValueError) as exc:
        return [f"cannot load handler contracts: {exc}"]

    declared = {}
    for entry in contracts:
        if not isinstance(entry, dict):
            errors.append(f"contract entry is not an object: {entry!r}")
            continue
        name = entry.get("module")
        if name in declared:
            errors.append(f"{name}: duplicate contract declaration")
        declared[name] = entry
    for name in sorted(module_set - set(declared)):
        errors.append(f"{name}: registered module has no declared "
                      "handler contract")
    for name in sorted(set(declared) - module_set):
        errors.append(f"{name}: contract declared for unregistered module")

    installed = installed_handlers(root)
    bodies = handler_bodies(root)

    for name in modules:
        entry = declared.get(name)
        if entry is None:
            continue
        handler = entry.get("handler")
        kinds = entry.get("kinds")
        reply = entry.get("reply")
        if not isinstance(handler, str) or not handler.endswith(
                "_handle_message"):
            errors.append(f"{name}: contract handler {handler!r} is not "
                          "a *_handle_message function")
            continue
        if (not isinstance(kinds, list) or not kinds
                or any(k not in KIND_TO_TYPE for k in kinds)
                or len(kinds) != len(set(kinds))):
            errors.append(f"{name}: contract kinds {kinds!r} must be a "
                          f"non-empty duplicate-free subset of "
                          f"{sorted(KIND_TO_TYPE)}")
            continue
        unknown = entry.get("unknown", "reject")
        if unknown not in ("reject", "absorb"):
            errors.append(f"{name}: contract unknown {unknown!r} must be "
                          "'reject' or 'absorb'")
            continue
        if reply not in ("none", "response"):
            errors.append(f"{name}: contract reply {reply!r} must be "
                          "'none' or 'response'")
            continue
        if "query" in kinds and reply != "response":
            errors.append(f"{name}: query contract must declare a "
                          "response reply")
        if reply == "response" and not ({"command", "query"} & set(kinds)):
            errors.append(f"{name}: response reply declared without a "
                          "command/query kind")

        installs = installed.get(name, [])
        if installs != [handler]:
            errors.append(f"{name}: harness installs {installs or 'nothing'}"
                          f", contract declares {handler}")
        found = bodies.get(handler)
        if found is None:
            errors.append(f"{name}: handler {handler} has no definition "
                          "in the root sources")
            continue
        _source, body = found

        accepted = measured_accepted(body)
        unknown_types = accepted - KNOWN_TYPES
        if unknown_types:
            errors.append(f"{name}: handler accepts unknown message "
                          f"types {sorted(unknown_types)}")
        declared_types = {KIND_TO_TYPE[k] for k in kinds}
        if accepted != declared_types:
            errors.append(
                f"{name}: declared accepts {sorted(declared_types)} but "
                f"handler body measures {sorted(accepted)}")

        if "return -1" not in body:
            errors.append(f"{name}: handler has no fail-closed "
                          "'return -1' reject path")
        if "!msg" not in body and "msg &&" not in body:
            errors.append(f"{name}: handler has no null-message guard")

        source_text = ""
        try:
            source_text = (root / _source).read_text(errors="ignore")
        except OSError:
            pass
        responds = ("proto_respond" in body or "MSG_RESPONSE" in body
                    or "proto_reply" in body
                    or f'proto_reply_module("{name}"' in source_text
                    or re.search(r"\b\w*_cmd_reply\s*\(", body) is not None
                    # Delegated command helpers (mind tranche): the
                    # handler forwards MSG_REQUEST to a *_handle_command
                    # helper whose *_cmd_reply emits via proto_respond.
                    or (re.search(r"\b\w*_cmd_reply\s*\(", source_text)
                        and "proto_respond" in source_text))
        if reply == "response" and not responds:
            errors.append(f"{name}: contract declares a response reply "
                          "but the handler never responds")
        if reply == "none" and responds:
            errors.append(f"{name}: handler responds but the contract "
                          "declares reply 'none'")

    return errors


def summary(root=ROOT, contracts_path=CONTRACTS):
    contracts = load_contracts(contracts_path)
    by_kind = {}
    replies = 0
    for entry in contracts:
        for kind in entry.get("kinds", []):
            by_kind[kind] = by_kind.get(kind, 0) + 1
        if entry.get("reply") == "response":
            replies += 1
    return len(contracts), by_kind, replies


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--contracts", type=Path, default=CONTRACTS)
    args = parser.parse_args(argv)
    errors = check(args.root, args.contracts)
    if errors:
        for error in errors:
            print(f"handler-contract: {error}", file=sys.stderr)
        print(f"handler-contract: FAIL ({len(errors)} error(s))",
              file=sys.stderr)
        return 1
    total, by_kind, replies = summary(args.root, args.contracts)
    kinds = ", ".join(f"{k}={by_kind[k]}" for k in sorted(by_kind))
    print(f"handler-contract: OK ({total}/{total} declared; {kinds}; "
          f"response-reply={replies})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
