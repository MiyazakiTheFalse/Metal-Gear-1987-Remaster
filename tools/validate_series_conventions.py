"""Structural check of MGS conventions and linked work, not a quality certification."""
import csv,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(path):
    with (ROOT/path).open(encoding="utf-8",newline="") as stream:
        return list(csv.DictReader(stream))
def main():
    work={x["id"] for x in json.loads((ROOT/"data/remake_backlog.json").read_text(encoding="utf-8"))["items"]}
    fixes={r["ID"]:r for r in read("data/fix_log.csv")}
    rows=read("data/series_conventions.csv")
    ids=set()
    for r in rows:
        key=r["Convention ID"]
        assert key.startswith("MGS-") and key not in ids and all(v.strip() for v in r.values()),key
        ids.add(key)
        assert set(r["Backlog IDs"].split(";"))<=work,key
        refs=r["Fix IDs"].split(";")
        assert set(refs)<=fixes.keys(),key
        assert r["Status"] in {"Planned","Source prototype","Source blocked","Verified"},key
        if r["Status"]=="Verified":
            assert all(fixes[x]["Status"]=="Closed" for x in refs),key
    assert {"MGS-01","MGS-02","MGS-03","MGS-16"}<=ids
    print(f"Series conventions: {len(rows)}; structural only.")
if __name__=="__main__":main()
