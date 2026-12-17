"""Structural issue-log validation; never treats an open issue as fixed."""
import csv
import json
import re
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIELDS = ["ID","Priority","Status","Type","Backlog IDs","Area","Issue / evidence summary","Evidence reference","Next action","Acceptance criteria","Required verification","Owner role","Fix revision / evidence","Updated UTC date"]
STATUSES = {"Open", "Blocked", "In progress", "Ready to verify", "Closed"}
TYPES = {"Build failure", "Verification gap", "Source fidelity", "Missing functionality", "Defect", "Regression failure"}

def main():
    backlog = json.loads((ROOT / "data/remake_backlog.json").read_text(encoding="utf-8"))["items"]
    known = {i["id"] for i in backlog}
    with (ROOT / "data/fix_log.csv").open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        assert reader.fieldnames == FIELDS
        rows = list(reader)
    ids = set()
    open_packages = set()
    for row in rows:
        key = row["ID"]
        assert re.fullmatch(r"FIX-[0-9]{3,}", key) and key not in ids, key
        ids.add(key)
        assert None not in row and all(row[k].strip() for k in FIELDS if k != "Fix revision / evidence"), key
        assert row["Priority"] in {"P0", "P1", "P2", "P3"} and row["Status"] in STATUSES and row["Type"] in TYPES, key
        date.fromisoformat(row["Updated UTC date"])
        packages = set(row["Backlog IDs"].split(";"))
        assert packages <= known, key
        if row["Status"] != "Closed":
            open_packages |= packages
        if row["Status"] in {"Ready to verify", "Closed"}:
            assert row["Fix revision / evidence"].strip(), key
        if row["Status"] == "Closed":
            assert "verified:" in row["Fix revision / evidence"].lower(), f"{key}: closure needs explicit verification evidence"
        ref = row["Evidence reference"]
        assert ref.startswith("https://") or (ROOT / ref).is_file(), f"{key}: missing evidence reference"
    assert {i["id"] for i in backlog if i["priority"] == "P0" and i["status"] == "blocked"} <= open_packages
    print(f"Fix log: {len(rows)} entries; {sum(r['Status'] != 'Closed' for r in rows)} outstanding. Structural only.")

if __name__ == "__main__":
    main()
