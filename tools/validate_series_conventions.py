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
    doctrines={p.name.split("_")[1] for p in (ROOT/"docs").glob("DOCTRINE_[0-9][0-9][0-9]_*.md")}
    principles={p["id"] for p in json.loads((ROOT/"data/series_design_research.json").read_text(encoding="utf-8"))["principles"]}
    reviews={r["Pass"] for r in read("data/production_review.csv") if r["Stage"]=="all"}
    covered=set()
    ids=set()
    for r in rows:
        key=r["Convention ID"]
        assert key.startswith("MGS-") and key not in ids and all(v.strip() for v in r.values()),key
        ids.add(key)
        assert set(r["Backlog IDs"].split(";"))<=work,key
        refs=r["Fix IDs"].split(";")
        assert set(refs)<=fixes.keys(),key
        assert r["Status"] in {"Planned","Source prototype","Source blocked","Verified"},key
        ds=set(r["Doctrine IDs"].split(";"))
        ps=set(r["Research principles"].split(";"))
        cross=set(r["Cross-pass reviews"].split(";"))
        assert len(ds-{"000","024"})>=2 and ds<=doctrines,key
        assert len(ps)>=2 and ps<=principles,key
        assert len(cross)>=2 and cross<=reviews,key
        assert r["Recognition / counterexample"].strip(),key
        covered |= cross
        if r["Status"]=="Verified":
            assert all(fixes[x]["Status"]=="Closed" for x in refs),key
    assert {f"MGS-{i:02d}" for i in range(1,29)}<=ids
    assert covered==reviews
    assert (ROOT/"docs/DOCTRINE_025_SERIES_IDENTITY.md").is_file()
    print(f"Series conventions: {len(rows)}; structural only.")
if __name__=="__main__":main()
