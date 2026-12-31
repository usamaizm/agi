#!/usr/bin/env python3
"""Gate documentation freshness for the canonical status surface.

Checks, fail-closed:

1. Canonical status is dated: docs/MILESTONE_STATUS.md carries a valid,
   non-future ``**Last updated:** YYYY-MM-DD`` line and a baseline line
   naming the observed ``main`` commit.
2. Stale count claims: handler/module counts in the canonical docs agree
   with each other and with the registry size counted from x_macros.h.
   ("N of M declared modules have real ... handlers" denominators must
   equal the registry count, numerators must agree across docs,
   "N modules still lack real handlers" must equal registry minus the
   agreed numerator, and "N real handlers live" must equal it.)
3. Links: repository-local Markdown links resolve (delegates to
   check_markdown_links, previously CI-only, now also a make gate).
4. Generated docs are not hand-edited: MODULES.md and
   MODULE_MATURITY.md carry their do-not-edit generator banners, their
   stated counts match the registry, and on the real tree their content
   matches generator output exactly.

Scope limit, stated honestly: this catches count/date/link/generated
drift on the canonical surface. It does not prove prose claims true;
a canonical numerator that is itself wrong but consistent everywhere
still needs human review.
"""
from datetime import date
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

ROOT = Path(__file__).resolve().parent.parent

CANONICAL_STATUS = "docs/MILESTONE_STATUS.md"
CANONICAL_DOCS = (
    "README.md",
    "TODO.md",
    "SYSTEM_MAP.md",
    "AGENTS.md",
    "CONTRIBUTING.md",
    "docs/README.md",
    CANONICAL_STATUS,
)
GENERATED_DOCS = {
    "MODULES.md": ("gen_modules_md.py", r"Registered modules: \*\*(\d+)\*\*"),
    "MODULE_MATURITY.md": (
        "gen_module_maturity.py",
        r"Registered modules classified: \*\*(\d+)\*\*",
    ),
}

LAST_UPDATED = re.compile(r"\*\*Last updated:\*\*\s*(\d{4}-\d{2}-\d{2})")
BASELINE = re.compile(r"baseline observed:\*\*\s*`main` at `([0-9a-f]{7,40})`")
HANDLER_FRACTION = re.compile(
    r"(\d+) of (\d+) (?:declared|registered) modules have real[^.\n]*handlers"
)
HANDLERS_LACKING = re.compile(r"(\d+) modules still lack real handlers")
HANDLERS_LIVE = re.compile(r"(\d+) real handlers live")
MODULE_ENTRY = re.compile(r"^MODULE_ENTRY\(", re.MULTILINE)


def registry_count(root):
    """Registered module count from the X-macro registry, or None."""
    x_macros = root / "x_macros.h"
    if not x_macros.is_file():
        return None
    return len(MODULE_ENTRY.findall(x_macros.read_text(encoding="utf-8")))


def check_canonical_status(root, today):
    errors = []
    path = root / CANONICAL_STATUS
    if not path.is_file():
        return [f"{CANONICAL_STATUS}: missing canonical status document"]
    text = path.read_text(encoding="utf-8")
    match = LAST_UPDATED.search(text)
    if not match:
        errors.append(
            f"{CANONICAL_STATUS}: no '**Last updated:** YYYY-MM-DD' line; "
            "canonical status must be dated"
        )
    else:
        try:
            updated = date.fromisoformat(match.group(1))
        except ValueError:
            errors.append(
                f"{CANONICAL_STATUS}: last-updated date {match.group(1)!r} "
                "is not a valid calendar date"
            )
        else:
            if updated > today:
                errors.append(
                    f"{CANONICAL_STATUS}: last-updated date {updated} is in "
                    f"the future (today is {today})"
                )
    if not BASELINE.search(text):
        errors.append(
            f"{CANONICAL_STATUS}: no baseline line naming the observed "
            "`main` commit; canonical status must say what it describes"
        )
    return errors


def check_count_claims(root, count):
    errors = []
    if count is None:
        return ["x_macros.h: missing; cannot verify documentation counts"]
    numerators = {}
    for rel in CANONICAL_DOCS:
        path = root / rel
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        for match in HANDLER_FRACTION.finditer(text):
            numerator, denominator = int(match.group(1)), int(match.group(2))
            line = text.count("\n", 0, match.start()) + 1
            if denominator != count:
                errors.append(
                    f"{rel}:{line}: claims {numerator} of {denominator} "
                    f"modules have real handlers, but the registry has "
                    f"{count} modules; update the stale count"
                )
            if numerator > denominator:
                errors.append(
                    f"{rel}:{line}: handler numerator {numerator} exceeds "
                    f"denominator {denominator}"
                )
            numerators.setdefault(numerator, []).append(f"{rel}:{line}")
    if len(numerators) > 1:
        detail = "; ".join(
            f"{num} at {', '.join(places)}"
            for num, places in sorted(numerators.items())
        )
        errors.append(
            "canonical docs disagree on how many modules have real "
            f"handlers: {detail}; reconcile against the code"
        )
        return errors
    if not numerators:
        errors.append(
            "no canonical doc states how many modules have real handlers; "
            f"{CANONICAL_STATUS} must carry the dated count claim"
        )
        return errors
    agreed = next(iter(numerators))
    for rel in CANONICAL_DOCS:
        path = root / rel
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        for match in HANDLERS_LACKING.finditer(text):
            lacking = int(match.group(1))
            line = text.count("\n", 0, match.start()) + 1
            if lacking != count - agreed:
                errors.append(
                    f"{rel}:{line}: claims {lacking} modules still lack "
                    f"real handlers, but {agreed} of {count} have them "
                    f"({count - agreed} lacking); update the stale count"
                )
        for match in HANDLERS_LIVE.finditer(text):
            live = int(match.group(1))
            line = text.count("\n", 0, match.start()) + 1
            if live != agreed:
                errors.append(
                    f"{rel}:{line}: claims {live} real handlers live, but "
                    f"the canonical count is {agreed}; update the stale "
                    "count"
                )
    return errors


def check_generated_docs(root, count):
    errors = []
    for rel, (generator, count_pattern) in GENERATED_DOCS.items():
        path = root / rel
        if not path.is_file():
            errors.append(f"{rel}: generated document is missing")
            continue
        text = path.read_text(encoding="utf-8")
        if generator not in text or "Do not edit" not in text:
            errors.append(
                f"{rel}: missing do-not-edit generator banner naming "
                f"{generator}; generated docs are regenerated, not "
                "hand-edited"
            )
        match = re.search(count_pattern, text)
        if not match:
            errors.append(f"{rel}: no stated registered-module count")
        elif count is not None and int(match.group(1)) != count:
            errors.append(
                f"{rel}: states {match.group(1)} registered modules but "
                f"the registry has {count}; regenerate with "
                f"python3 build_support/{generator}"
            )
    if root.resolve() == ROOT.resolve():
        # Exact-content proof against generator output on the real tree:
        # any hand edit, however small, fails here.
        import gen_module_maturity
        import gen_modules_md

        for check in (gen_modules_md.check, gen_module_maturity.check):
            error = check()
            if error:
                errors.append(error)
    return errors


def check_links():
    import check_markdown_links

    return check_markdown_links.main()


def check(root=ROOT, today=None, include_links=True):
    """Return a list of freshness errors (empty means fresh)."""
    root = Path(root)
    today = today or date.today()
    count = registry_count(root)
    errors = []
    errors.extend(check_canonical_status(root, today))
    errors.extend(check_count_claims(root, count))
    errors.extend(check_generated_docs(root, count))
    if include_links and root.resolve() == ROOT.resolve():
        if check_links() != 0:
            errors.append("markdown link check failed (see above)")
    return errors


def main():
    errors = check()
    if errors:
        for error in errors:
            print(error, file=sys.stderr)
        print(
            f"Docs freshness check failed: {len(errors)} problem(s).",
            file=sys.stderr,
        )
        return 1
    print(
        "Docs freshness check passed: canonical status dated, count "
        f"claims agree with the {registry_count(ROOT)}-module registry, "
        "generated docs match their generators, links resolve."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
