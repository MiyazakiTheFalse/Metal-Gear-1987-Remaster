"""Validate research references and review mapping; not evidence of actual playtest."""
import csv
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    data=json.loads((ROOT/"data/series_design_research.json").read_text(encoding="utf-8"))
    assert data["schema"]==1 and data["policy"]
    sources={r["id"]:r for r in data["sources"]}
    principles={r["id"]:r for r in data["principles"]}
    assert len(sources)==len(data["sources"]) and len(principles)==len(data["principles"])
    for s in sources.values():
        assert s["url"].startswith("https://") and all(s[k] for k in ("title","scope","type"))
    passes=data["pass_index"]
    for p in principles.values():
        assert p["sources"] and set(p["sources"])<=set(sources)
        assert p["passes"] and set(p["passes"])<=set(passes)
        assert p["application"] and p["test"] and p["evidence_status"]=="comparative_design_hypothesis"
    for k,v in passes.items():
        assert v and len(v)==len(set(v))
        assert set(v)=={p["id"] for p in principles.values() if k in p["passes"]}
    stages={s["id"] for s in json.loads((ROOT/"data/campaign_graph.json").read_text(encoding="utf-8"))["stages"]}
    focus=data["stage_focus"]
    assert len(focus)==len(stages) and {s["stage"] for s in focus}==stages
    for s in focus:
        assert s["focus"] and s["principles"] and set(s["principles"])<=set(principles)
    with (ROOT/"data/production_review.csv").open(encoding="utf-8",newline="") as stream:
        rows=list(csv.DictReader(stream))
    for row in rows:
        assert row["Research principles"].split(";")==passes[row["Pass"]],row["Review ID"]
    print(f"Series research: {len(sources)} references, {len(principles)} principles, {len(rows)} linked reviews. Structural only.")
if __name__=="__main__":
    main()
