"""Validate review coverage and evidence fields; never certify experiential quality."""
import csv
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
PASSES = ["NUANCE","UX","LEVEL","CIN","PACE","DRESS","UI","ART","SOUND","LIGHT"]
STATUSES = {"Planned", "In review", "Changes required", "Ready to verify", "Verified", "Blocked"}

def read_csv(path):
    with (ROOT/path).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))

def main():
    stages = {s["id"] for s in json.loads((ROOT/"data/campaign_graph.json").read_text(encoding="utf-8"))["stages"]} | {"all"}
    fixes = {r["ID"]:r for r in read_csv("data/fix_log.csv")}
    backlog = {r["id"]:r for r in json.loads((ROOT/"data/remake_backlog.json").read_text(encoding="utf-8"))["items"]}
    rows = read_csv("data/production_review.csv")
    seen, ids = set(), set()
    for r in rows:
        key = (r["Stage"], r["Pass"])
        assert key not in seen and key[0] in stages and key[1] in PASSES, key
        seen.add(key)
        assert r["Review ID"] not in ids, r["Review ID"]
        ids.add(r["Review ID"])
        assert r["Status"] in STATUSES, key
        assert r["Research principles"].strip(), key
        assert r["Backlog ID"] == "PASS_" + r["Pass"] and r["Backlog ID"] in backlog, key
        assert r["Fix ID"] in fixes and r["Backlog ID"] in fixes[r["Fix ID"]]["Backlog IDs"].split(";"), key
        assert all(r[k].strip() for k in ("Review ID","Area","Owner role","Review task","Acceptance","Evidence to collect")), key
        if r["Status"] in {"Changes required","Ready to verify","Verified"}:
            assert r["Revision / evidence"].strip() and r["Finding / linked fix IDs"].strip() and r["Reviewer"].strip(), key
    assert seen == {(s,p) for s in stages for p in PASSES}
    for p in PASSES:
        group = [r for r in rows if r["Pass"] == p]
        if backlog["PASS_"+p]["status"] == "done" or any(fixes[r["Fix ID"]]["Status"] == "Closed" for r in group):
            assert all(r["Status"] == "Verified" for r in group), p
    print(f"Production review: {len(rows)} required reviews, {sum(r['Status']=='Verified' for r in rows)} recorded verified. Structural only.")

if __name__ == "__main__":
    main()
