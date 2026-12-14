"""Validate the delivery tracker and regenerate its human-readable view."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data/remake_backlog.json"
VIEW = ROOT / "docs/REMAKE_TRACKER.md"
STATUSES = {"planned", "partial", "blocked", "source_implemented", "engine_verified", "done"}


def validate(data):
    assert data["schema"] == 1
    items = data["items"]
    ids = {item["id"] for item in items}
    assert len(ids) == len(items) and ids
    by_id = {item["id"]: item for item in items}
    for item in items:
        assert item["status"] in STATUSES, item["id"]
        assert item["priority"] in ("P0", "P1", "P2", "P3"), item["id"]
        assert all(item.get(k) for k in ("title", "area", "basis", "acceptance", "verification")), item["id"]
        assert set(item["depends"]) <= ids and item["id"] not in item["depends"], item["id"]
        if item["status"] not in ("planned",):
            assert item["evidence"], item["id"]
        if item["status"] in ("engine_verified", "done"):
            assert item["verification"] in ("engine_tested", "packaged_playtested"), item["id"]
        if item["status"] == "done":
            assert item["verification"] == "packaged_playtested", item["id"]
            assert all(by_id[d]["status"] == "done" for d in item["depends"]), item["id"]
    visiting, seen = set(), set()
    def visit(key):
        assert key not in visiting, "Cyclic dependency: " + key
        if key in seen:
            return
        visiting.add(key)
        for dep in by_id[key]["depends"]:
            visit(dep)
        visiting.remove(key)
        seen.add(key)
    for key in ids:
        visit(key)


def render(data):
    intro = """# Remake delivery tracker

**Single status source:** [data/remake_backlog.json](../data/remake_backlog.json). Preserve all existing code and placement contracts. Dependencies indicate integration/acceptance, not a prohibition on parallel prototypes. The supplied J2ME edition remains unverified; MSX is comparative. Modern MGS references inform player experience, not new canon.

Statuses: planned, partial, blocked, source_implemented, engine_verified, done. Never promote a source-only implementation to done. Every gap needs its acceptance test, evidence path and compatible save/controls; follow Doctrine 000.

| ID | Priority | Work | Status | Dependencies |
|---|---|---|---|---|
"""
    rows = ["| {id} | {priority} | {title} | {status} | {deps} |".format(
        **item, deps=", ".join(item["depends"]) or "—") for item in data["items"]]
    return intro + "\n".join(rows) + "\n\nFor subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    data = json.loads(DATA.read_text(encoding="utf-8"))
    validate(data)
    expected = render(data)
    if args.write:
        VIEW.write_text(expected, encoding="utf-8")
    else:
        assert VIEW.read_text(encoding="utf-8") == expected, "Tracker view stale: run --write"
    print("Remake tracker: {} work packages; structural validation only.".format(len(data["items"])))
