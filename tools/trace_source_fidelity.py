"""Private exact-edition progression audit; exports metadata and questions, not game data."""
import argparse
import csv
import json
from pathlib import Path
from collections import Counter
from audit_j2me_rooms import audit, REFERENCE

ROOT = Path(__file__).resolve().parents[1]
CASE_FILE = ROOT / "data/source_fidelity_cases.json"

def load_cases(path=CASE_FILE):
    data = json.loads(path.read_text(encoding="utf-8"))
    if data["schema"] != 1 or data["jar_sha256"] != REFERENCE:
        raise ValueError("case edition mismatch")
    return data["cases"]

def card_locations(report):
    """A missing static pickup does not mean the card is absent: it may be an event award."""
    result = {str(i): [] for i in range(1, 9)}
    unknown = []
    for r in report["rooms"]:
        for p in r["pickups"]:
            if p["type"] != 56:
                continue
            row = {"room": [r["group"], r["slot"]], "variant": p["variant"]}
            if 0 <= p["variant"] <= 7:
                result[str(p["variant"] + 1)].append(row)
            else:
                unknown.append(row)
    return {"static_pickups": result, "unmapped_variants": unknown,
            "note": "Type 56 variants are interpreted as candidate numbered cards; no award or access predicate is inferred."}

def evaluate(report, cases):
    if report.get("jar_sha256") != REFERENCE:
        raise ValueError("expected exact audited JAR digest")
    rooms = {(r["group"], r["slot"]): r for r in report["rooms"]}
    cards = card_locations(report)
    findings = []
    for case in cases:
        missing = []
        def room(g, s):
            return rooms.get((g, s), {})
        for g, s in case["rooms"]:
            if not room(g, s):
                missing.append(f"room {g}/{s}")
        for g, s, actor, count in case["actors"]:
            if Counter(room(g, s).get("actor_types", []))[actor] != count:
                missing.append(f"actor count {g}/{s}: {actor} x{count}")
        for g, s, script in case["scripts"]:
            if script not in [e["script"] for e in room(g, s).get("events", [])]:
                missing.append(f"script {script} at {g}/{s}")
        for g, s, typ, index in case["contacts"]:
            if {"type": typ, "index": index} not in room(g, s).get("contact_candidates", []):
                missing.append(f"contact {typ}/{index} at {g}/{s}")
        for g, s, message in case["radio"]:
            if message not in [c["base_message_id"] for c in room(g, s).get("radio", [])]:
                missing.append(f"radio {message} at {g}/{s}")
        for path in case["paths"]:
            for (g,s), target in zip(path, path[1:]):
                if target not in [[e["group"], e["slot"]] for e in room(g,s).get("exits", [])]:
                    missing.append(f"static port {g}/{s} -> {target[0]}/{target[1]}")
        findings.append({"id": case["id"], "fix": case["fix"], "stage": case["stage"],
                         "static_result": "mismatch" if missing else "matches_recorded_candidates",
                         "mismatches": missing,
                         "card_candidates": {str(i): cards["static_pickups"][str(i)] for i in case["cards"]},
                         "playback_status": "not_observed",
                         "canonical_binding_authorized": False,
                         "checks": case["checks"]})
    return {"schema": 1, "jar_sha256": REFERENCE, "evidence": "static_only",
            "cards": cards, "cases": findings, "canonical_binding_authorized": False}

def validate_cases(cases, fix_ids, stage_ids):
    ids = set()
    for c in cases:
        assert c["id"] not in ids and c["id"].startswith("SF-")
        ids.add(c["id"])
        assert c["fix"] and set(c["fix"]) <= fix_ids
        assert c["stage"] in stage_ids and c["title"] and c["checks"]
        assert c["evidence_status"] == "static_candidate_pending_playback"
        assert all(1 <= i <= 8 for i in c["cards"])
        for key, width in (("rooms",2),("actors",4),("scripts",3),("contacts",4),("radio",3)):
            for row in c[key]:
                assert len(row) == width and all(isinstance(i,int) and i>=0 for i in row)
                assert row[0]<18 and row[1]<52
        for route in c["paths"]:
            assert len(route)>=2
            for i, pos in enumerate(route):
                assert len(pos)==2 and (0<=pos[0]<18 and 0<=pos[1]<52 or i==len(route)-1 and pos[0]==99)
    return len(ids)

def validate_public():
    with (ROOT/"data/fix_log.csv").open(encoding="utf-8",newline="") as stream:
        fixes = {r["ID"] for r in csv.DictReader(stream)}
    stages = {r["id"] for r in json.loads((ROOT/"data/campaign_graph.json").read_text(encoding="utf-8"))["stages"]}
    return validate_cases(load_cases(), fixes, stages)

def write_observations(path, cases):
    """Create a blank private worksheet once; never overwrite actual observations."""
    with path.open("x", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["case_id","check","room_before","room_after","equipment_before",
                         "equipment_after","observed_event","checkpoint_and_reload",
                         "negative_or_repeat_test","evidence_reference","result"])
        for c in cases:
            for question in c["checks"]:
                writer.writerow([c["id"],question,"","","","","","","","","not_observed"])

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", nargs="?", type=Path)
    parser.add_argument("--validate-cases", action="store_true")
    args = parser.parse_args()
    count = validate_public()
    if args.validate_cases and args.archive is None:
        print(f"Source fidelity cases: {count}; all pending playback.")
        return 0
    if args.archive is None:
        parser.error("supply exact reference ZIP/JAR or --validate-cases")
    result = evaluate(audit(args.archive), load_cases())
    out = ROOT/"content"/"source_fidelity"
    out.mkdir(parents=True, exist_ok=True)
    report = out/"static_report.json"
    report.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    observations = out/"playback_observations.csv"
    if not observations.exists():
        write_observations(observations,load_cases())
    mismatches = sum(c["static_result"]=="mismatch" for c in result["cases"])
    print(f"{count} static cases, {mismatches} mismatches; playback not certified.")
    print(f"Private report: {report}; private worksheet: {observations}")
    return int(mismatches>0)

if __name__ == "__main__":
    raise SystemExit(main())
