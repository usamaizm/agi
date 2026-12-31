#!/usr/bin/env python3
"""Tests for build_support/check_handler_contracts.py (frontier slice 11).

The real-tree test pins 281/281 declared contracts. Fixture tests prove
the gate is fail-closed: undeclared modules, stale declarations,
missing reject paths, and reply drift all fail.
"""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location(
    "check_handler_contracts",
    ROOT / "build_support" / "check_handler_contracts.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)

ALPHA = """
int alpha_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY) return -1;
    return 0;
}
"""
BETA = """
int beta_handle_message(const Message* msg) {
    if (!msg) return -1;
    if (msg->type == MSG_REQUEST) {
        return proto_respond(1, msg, "ok", 3);
    }
    return -1;
}
"""


def make_tree(tmp, contracts, alpha=ALPHA, beta=BETA, modules=("alpha", "beta")):
    root = Path(tmp)
    (root / "MODULES.md").write_text(
        "".join(f"| `{name}` |\n" for name in modules), encoding="utf-8")
    (root / "harness.c").write_text(
        "static const struct { const char* name; int (*handler)(const Message*); }"
        " handlers[] = {\n"
        '    { "alpha", alpha_handle_message },\n'
        '    { "beta", beta_handle_message }\n'
        "};\n", encoding="utf-8")
    (root / "alpha.c").write_text(alpha, encoding="utf-8")
    (root / "beta.c").write_text(beta, encoding="utf-8")
    contracts_path = root / "contracts.json"
    contracts_path.write_text(
        json.dumps({"version": 1, "contracts": contracts}),
        encoding="utf-8")
    return root, contracts_path


GOOD = [
    {"module": "alpha", "handler": "alpha_handle_message",
     "kinds": ["notify"], "reply": "none"},
    {"module": "beta", "handler": "beta_handle_message",
     "kinds": ["query"], "reply": "response"},
]


class HandlerContractsTest(unittest.TestCase):
    def run_check(self, contracts, **kwargs):
        with tempfile.TemporaryDirectory() as tmp:
            root, path = make_tree(tmp, contracts, **kwargs)
            return checker.check(root, path)

    def test_real_tree_all_declared(self):
        self.assertEqual(checker.check(), [])
        total, by_kind, replies = checker.summary()
        self.assertEqual(total, 281)
        self.assertEqual(by_kind["notify"], 269)
        self.assertEqual(by_kind["command"], 68)
        self.assertEqual(replies, 25)

    def test_fixture_passes(self):
        self.assertEqual(self.run_check(GOOD), [])

    def test_undeclared_module_fails(self):
        errors = self.run_check(GOOD[:1])
        self.assertTrue(any("beta" in e and "no declared" in e
                            for e in errors), errors)

    def test_stale_declaration_fails(self):
        contracts = [dict(GOOD[0], kinds=["notify", "command"]), GOOD[1]]
        errors = self.run_check(contracts)
        self.assertTrue(any("alpha" in e and "declared accepts" in e
                            for e in errors), errors)

    def test_undeclared_acceptance_fails(self):
        alpha = ALPHA.replace("MSG_NOTIFY", "MSG_TIMER")
        errors = self.run_check(GOOD, alpha=alpha)
        self.assertTrue(any("alpha" in e and "declared accepts" in e
                            for e in errors), errors)

    def test_missing_fail_closed_reject_fails(self):
        alpha = """
int alpha_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_NOTIFY) return 0;
    return 0;
}
"""
        errors = self.run_check(GOOD, alpha=alpha)
        self.assertTrue(any("fail-closed" in e for e in errors), errors)

    def test_missing_null_guard_fails(self):
        alpha = """
int alpha_handle_message(const Message* msg) {
    if (msg->type != MSG_NOTIFY) return -1;
    return 0;
}
"""
        errors = self.run_check(GOOD, alpha=alpha)
        self.assertTrue(any("null-message guard" in e for e in errors),
                        errors)

    def test_declared_response_without_respond_fails(self):
        beta = BETA.replace('return proto_respond(1, msg, "ok", 3);',
                            "return 0;")
        errors = self.run_check(GOOD, beta=beta)
        self.assertTrue(any("never responds" in e for e in errors), errors)

    def test_undeclared_response_fails(self):
        contracts = [GOOD[0], dict(GOOD[1], kinds=["command"],
                                   reply="none")]
        errors = self.run_check(contracts)
        self.assertTrue(any("declares reply 'none'" in e for e in errors),
                        errors)

    def test_query_without_response_fails(self):
        contracts = [GOOD[0], dict(GOOD[1], reply="none")]
        errors = self.run_check(contracts)
        self.assertTrue(any("query contract" in e for e in errors), errors)

    def test_duplicate_contract_fails(self):
        errors = self.run_check(GOOD + [GOOD[0]])
        self.assertTrue(any("duplicate" in e for e in errors), errors)

    def test_wrong_installed_handler_fails(self):
        contracts = [dict(GOOD[0], handler="beta_handle_message"), GOOD[1]]
        errors = self.run_check(contracts)
        self.assertTrue(any("harness installs" in e for e in errors),
                        errors)


if __name__ == "__main__":
    unittest.main()
