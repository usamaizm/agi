#!/usr/bin/env python3
"""Validate AGI JSON Schemas and exercise their positive/negative contracts."""

from __future__ import annotations

import json
from pathlib import Path

from jsonschema import Draft202012Validator, ValidationError

ROOT = Path(__file__).resolve().parents[1]


def load_schema(name: str) -> dict:
    path = ROOT / "schemas" / name
    with path.open(encoding="utf-8") as stream:
        schema = json.load(stream)
    Draft202012Validator.check_schema(schema)
    return schema


def expect_valid(validator: Draft202012Validator, instance: dict, label: str) -> None:
    validator.validate(instance)
    print(f"PASS: {label}")


def expect_invalid(validator: Draft202012Validator, instance: dict, label: str) -> None:
    try:
        validator.validate(instance)
    except ValidationError:
        print(f"PASS: rejected invalid {label}")
        return
    raise AssertionError(f"schema incorrectly accepted invalid {label}")


def main() -> None:
    module_schema = load_schema("module-manifest.schema.json")
    experiment_schema = load_schema("experiment-record.schema.json")
    print("PASS: both schemas conform to JSON Schema Draft 2020-12")

    module = {
        "schema_version": "1.0",
        "module_id": "kg-core",
        "name": "Knowledge graph core",
        "interface_version": "1.0.0",
        "implementation_version": "1.0.0",
        "maturity": "experimental",
        "description": "Test fixture for schema validation.",
        "capabilities": [],
        "dependencies": [],
        "permissions": [],
        "resources": {"memory_bytes": 0, "cpu_time_ms": 0, "max_threads": 0},
        "supported_platforms": ["posix"],
        "test_suites": [],
    }
    module_validator = Draft202012Validator(module_schema)
    expect_valid(module_validator, module, "valid module manifest")

    invalid_module = dict(module)
    invalid_module["unexpected"] = True
    expect_invalid(module_validator, invalid_module, "manifest with unknown property")

    invalid_supported_module = dict(module)
    invalid_supported_module["maturity"] = "supported"
    expect_invalid(module_validator, invalid_supported_module,
                   "supported module without evidence or tests")

    experiment = {
        "schema_version": "1.0",
        "experiment_id": "baseline-001",
        "candidate_id": "candidate-001",
        "parent_revision": "abcdef1",
        "candidate_digest": "a" * 64,
        "hypothesis": {
            "statement": "The candidate improves the benchmark.",
            "expected_outcome": "A measurable improvement.",
        },
        "benchmark": {
            "suite_id": "core",
            "suite_version": "1.0",
            "fixture_digest": "b" * 64,
        },
        "environment": {"os": "linux", "architecture": "x86_64"},
        "baseline_metrics": {"score": 0.5},
        "candidate_metrics": {"score": 0.6},
        "checks": [{"id": "unit-tests", "result": "passed"}],
        "resource_usage": {"wall_time_ms": 10, "peak_memory_bytes": 1024},
        "approval": {"required": True, "approved": False},
        "disposition": "needs_revision",
    }
    experiment_validator = Draft202012Validator(experiment_schema)
    expect_valid(experiment_validator, experiment, "valid experiment record")

    invalid_experiment = dict(experiment)
    invalid_experiment["candidate_digest"] = "not-a-sha256"
    expect_invalid(experiment_validator, invalid_experiment,
                   "experiment with malformed candidate digest")

    invalid_experiment = dict(experiment)
    invalid_experiment["disposition"] = "auto_promote"
    expect_invalid(experiment_validator, invalid_experiment,
                   "experiment with unsupported disposition")


if __name__ == "__main__":
    main()
