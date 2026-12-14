"""Validate the design bible register and fairness gates, not gameplay."""
from pathlib import Path
import csv

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / "data/design_register.csv"
BALANCE = ROOT / "data/balance_contracts.csv"
DESIGN_FIELDS = ("ID", "Category", "What", "When / prerequisites", "Where / anchor (cm)",
                 "Who", "Why / player value", "How / interaction", "If missed / counterplay",
                 "Risk / limitation", "Provenance", "Source / contract", "Implementation",
                 "Normal difficulty test", "Verification")
BALANCE_FIELDS = ("ID", "Dimension", "Normal target / rule", "Stress case",
                  "Acceptance gate", "Observed result", "Status", "Reference")

def read(path, required):
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        assert tuple(reader.fieldnames or ()) == required, f"{path}: unexpected fields"
        rows = list(reader)
    assert rows, f"{path}: empty"
    seen = set()
    for line, row in enumerate(rows, 2):
        assert None not in row and all(row.get(k, "").strip() for k in required), f"{path}:{line}: missing field"
        assert row["ID"] not in seen, f"{path}:{line}: duplicate ID"
        seen.add(row["ID"])
    return rows

def main():
    design = read(DESIGN, DESIGN_FIELDS)
    balance = read(BALANCE, BALANCE_FIELDS)
    for row in design:
        assert row["Provenance"] in {"Original extension", "Later-series homage", "1987 comparative"}, row["ID"]
        assert row["Verification"] in {"Unverified", "Source checked", "Engine tested", "Packaged playtested"}, row["ID"]
        if row["Implementation"] == "Blocked: source":
            assert row["Verification"] not in {"Engine tested", "Packaged playtested"}, row["ID"]
    for row in balance:
        assert row["Status"] in {"Target", "Audit required", "Design only", "Blocked: source", "Measured"}, row["ID"]
        if row["Status"] == "Measured":
            assert not row["Observed result"].startswith("Not measured"), row["ID"]
    print(f"Design register: {len(design)} rows; balance contracts: {len(balance)} rows. Structural check only.")

if __name__ == "__main__":
    main()
