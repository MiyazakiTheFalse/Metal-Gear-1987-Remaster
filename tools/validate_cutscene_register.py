"""Validate the cinematic design register; not an engine or source test."""
import csv
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
register=json.loads((root/"data/cutscene_register.json").read_text())
stages={x["id"] for x in json.loads((root/"data/campaign_graph.json").read_text())["stages"]}
scenes=register["scenes"]
assert {s["stage"] for s in scenes} == stages|{"optional"}
assert len({s["id"] for s in scenes})==len(scenes)
lines={}
for s in scenes:
    assert s["mode"] in {"full","in_world","transition","codec"}
    assert s["status"] in {"source_prototype","planned"}
    for k in ("title","trigger","purpose","handoff","assets","source","shots"):assert s[k],(s["id"],k)
    assert all(x["seconds"]>=0 and all(x[k] for k in ("camera","action","sound")) for x in s["shots"])
    for l in s["dialogue"]:
        assert l["id"].startswith(s["id"]+".") and l["id"] not in lines and l["speaker"] and l["text"]
        lines[l["id"]]=(s["id"],s["stage"],l["speaker"],l["text"])
with (root/"data/cutscene_dialogue.csv").open(newline="",encoding="utf-8") as fh: rows=list(csv.DictReader(fh))
assert len(rows)==len(lines)
assert {r["ID"]:(r["Scene"],r["Stage"],r["Speaker"],r["Dialogue"]) for r in rows}==lines
bible=(root/"docs/CUTSCENE_BIBLE.md").read_text()
assert all(s["id"] in bible for s in scenes)
print(f"Cinematic register: {len(scenes)} scenes, {len(lines)} scripted records, {len(stages)} campaign stages plus optional mode. Design consistency only.")
