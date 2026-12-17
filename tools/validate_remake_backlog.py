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
    policy = data["next_action_policy"]
    assert policy["note"]
    gates = policy["gates"]
    assert set(gates) == ids, "Every work package requires a next-action gate"
    baseline = data["reviewed_baseline"]
    assert baseline["source_result"] == "success" and len(baseline["revision"]) == 40
    assert baseline["native_build"] == "not verified" or baseline["native_build"] == "verified"
    for key, entry in gates.items():
        assert entry["gate"] in ("native", "source", "dependency", "implementation"), key
        assert entry["action"].strip(), key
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

The [delivery backlog](../data/remake_backlog.json) owns status and acceptance criteria. Preserve existing code and placement contracts. Dependencies govern integration and acceptance. Parallel prototypes can proceed. The [mobile audit](J2ME_ROOM_AUDIT.md) covers static room, item and event data. Mobile playback and Unreal verification remain open. MSX provides comparisons and modern MGS informs presentation.

The [fix log](../data/fix_log.csv) is the issue-level record; see [triage rules](FIX_LOG.md) and [campaign acceptance](CAMPAIGN_ACCEPTANCE.md).

Follow Doctrine 000 for acceptance tests, evidence and compatible saves and controls. Reserve done for a packaged playtest with all dependencies complete.

| ID | Priority | Work | Status | Dependencies |
|---|---|---|---|---|
"""
    baseline = data["reviewed_baseline"]
    intro = intro.replace("| ID | Priority | Work | Status | Dependencies |", 
        f"Reviewed source baseline: PR #{baseline['pr']} at `{baseline['revision']}` (CI {baseline['source_run']}: {baseline['source_result']}). Main remains at `{baseline['main_revision']}`. Native build: {baseline['native_build']}; native playthrough: {baseline['native_playthrough']}; packaged: {baseline['packaged']}.\n\n| ID | Priority | Work | Status | Dependencies |")
    rows = ["| {id} | {priority} | {title} | {status} | {deps} |".format(
        **item, deps=", ".join(item["depends"]) or "—") for item in data["items"]]
    dispatch = "\n\n## Next-action register (not delivery status)\n\n" + data["next_action_policy"]["note"] + "\n\n| ID | Next gate | Specific remaining action |\n|---|---|---|\n"
    dispatch += "\n".join("| {} | {} | {} |".format(item["id"], entry["gate"], entry["action"])
                          for item in data["items"] if (entry := data["next_action_policy"]["gates"].get(item["id"])))
    return intro + "\n".join(rows) + dispatch + "\n\nFor subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.\n"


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
