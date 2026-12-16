"""Cross-check the script, per-scene hooks and generated implementation map.

Use --write to refresh the map and dialogue CSV from reviewed inputs. This is
source evidence, never a claim that the code was compiled or the scene played.
"""
import argparse
import csv
from functools import lru_cache
import io
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / "unreal/MGRemaster/Source/MGRemaster/Private"
INDEX = ROOT / "docs/CUTSCENE_IMPLEMENTATION.md"
CSV = ROOT / "data/cutscene_dialogue.csv"
LABELS = {"prototype": "Presentation prototype", "event_only": "Gameplay event only",
          "unbound": "No runtime binding"}


def load(name):
    return json.loads((ROOT / "data" / (name + ".json")).read_text(encoding="utf-8"))


def check(ok, context):
    if not ok:
        raise ValueError(context)


@lru_cache(maxsize=None)
def source(name):
    check(re.fullmatch(r"[A-Za-z0-9_]+\.(cpp|h)", name), name)
    return (PRIVATE / name).read_text(encoding="utf-8")


def link(name, lineno, label):
    return f"[{label}](../{PRIVATE.relative_to(ROOT).as_posix()}/{name}#L{lineno})"


def hook_link(hook):
    """Require the marker inside its named top-level member, not just its file."""
    name, symbol, marker = (hook[k] for k in ("file", "symbol", "marker"))
    text = source(name)
    signatures = list(re.finditer(r"(?m)^\w[\w *&:]*[ \t]+(\w+)::(\w+)\(", text))
    matches = [i for i, m in enumerate(signatures) if symbol in (m[2], m[1] + "::" + m[2])]
    check(len(matches) == 1, f"{name}::{symbol} does not identify a unique member")
    match = matches[0]
    begin = signatures[match]
    end = signatures[match + 1].start() if match + 1 < len(signatures) else len(text)
    check(marker and marker in text[begin.start():end], f"{name}::{symbol} missing {marker}")
    line = text.count("\n", 0, begin.start()) + 1
    return link(name, line, f"{name} · {symbol}")


def validate():
    scenes = load("cutscene_register")["scenes"]
    hooks = load("cutscene_bindings")
    stages = {s["id"] for s in load("campaign_graph")["stages"]}
    areas = {a["id"] for a in load("area_contracts")["areas"]}
    beats = {a["id"] for a in load("beat_contracts")["beats"]}
    work = {i["id"] for i in load("remake_backlog")["items"]}
    bible = (ROOT / "docs/CUTSCENE_BIBLE.md").read_text(encoding="utf-8")
    check({s["stage"] for s in scenes} == stages | {"optional"}, "Stage coverage")
    check(len(scenes) == len(hooks) and {s["id"] for s in scenes} == set(hooks), "Scene coverage")
    check(len(re.findall(r"(?m)^### cin\.", bible)) == len(scenes), "Bible headings")
    rows, sections, seen = [], [], set()
    counts = dict.fromkeys(LABELS, 0)
    for s in scenes:
        key = s["id"]
        h = hooks[key]
        state = h["evidence"]
        counts[state] += 1
        check(s["mode"] in {"full", "in_world", "transition", "codec"}, key)
        check(s["status"] == ("source_prototype" if state == "prototype" else "planned"), key)
        check(all(s[k] for k in ("title", "trigger", "purpose", "handoff", "assets", "source", "shots")), key)
        check(all(h[k] for k in ("work", "location", "implementation", "check")), key)
        for field, ids in (("work", work), ("areas", areas), ("beats", beats)):
            check(set(h[field]) <= ids, f"{key} {field}")
        for field in ("hooks", "areas", "beats"):
            check(bool(h[field]) == (state != "unbound"), f"{key} {field}")
        check(not h["line_sources"] or state == "prototype", key)
        check(set(h["line_sources"]) <= {r["id"] for r in s["dialogue"]}, key)
        title = f"### {key} — {s['title']}"
        check(bible.count(title) == 1, title)
        section = bible.split(title, 1)[1].split("\n### ", 1)[0]
        anchor = key.replace(".", "-")
        check(f'<a id="{anchor}"></a>' in bible, key)
        meta = f"{s['stage']} · {s['mode']} · {s['status']}"
        check(meta in section, f"{key} metadata differs from bible")
        seconds = sum(shot["seconds"] for shot in s["shots"])
        check(f"| {key} | {s['stage']} | {s['title']} | {s['mode']} | {s['status']} | {seconds:g} |" in bible, key)
        for field in ("purpose", "trigger", "handoff", "source", "assets"):
            check(s[field] in section, f"{key} {field} differs from bible")
        for i, shot in enumerate(s["shots"], 1):
            check(shot["seconds"] >= 0 and all(shot[k] for k in ("camera", "action", "sound")), key)
            check(f"| {i} | {shot['seconds']:g} | {shot['camera']} | {shot['action']} | {shot['sound']} |" in section, f"{key} shot {i}")
        code = [hook_link(hook) for hook in h["hooks"]]
        exact = []
        for r in s["dialogue"]:
            line, speaker, body = r["id"], r["speaker"], r["text"]
            check(line.startswith(key + ".") and line not in seen and speaker and body, line)
            check(f"`{line}` **{speaker}:** {body}" in section, line)
            seen.add(line)
            name = h["line_sources"].get(line)
            if name:
                text = source(name)
                check(body in text, f"{line} missing from {name}")
                n = text.count("\n", 0, text.index(body)) + 1
                exact.append(link(name, n, line.split(".")[-1]))
                status = f"Caption in C++ / {name}"
            else:
                status = "Draft / no bound caption"
            rows.append((line, key, s["stage"], speaker, body, status, s["trigger"]))
        if not s["dialogue"]:
            coverage = "No scripted lines"
        else:
            coverage = f"{len(exact)}/{len(s['dialogue'])} in source" + (" · " + ", ".join(exact) if exact else "")
        title_link = f"[{key}](CUTSCENE_BIBLE.md#{anchor})"
        lines = [f"### {title_link} · {s['title']}", "",
                 f"**{LABELS[state]}** · {s['stage']} · {s['mode'].replace('_',' ')} · {seconds:g} s target · {coverage}", "",
                 f"**Location** {h['location'].replace('|', '∣')}", "", f"**Trigger** {s['trigger']}.", "",
                 h["implementation"], ""]
        for contact in h.get("contact_candidates", []):
            group, slot = contact["room"]
            index = contact["index"]
            check(87 <= contact["type"] <= 90 and 0 <= index <= 25, key)
            lines.extend([f"**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** "
                          f"Room {group}/{slot} · object {contact['type']} · index {index} "
                          f"· possible message {115 + index}", ""])
        if "staging_area" in h:
            check(state == "unbound" and h["staging_area"] in areas, key)
            lines.extend(["**Reserved space only** " + h["staging_area"] + " · " +
                          hook_link(h["staging_hook"]), ""])
        if code:
            lines.extend([" · ".join(code), "",
                          "Areas " + ", ".join(f"`{v}`" for v in h["areas"]) +
                          " · Beats " + ", ".join(f"`{v}`" for v in h["beats"]), ""])
        lines.extend(["**Check** " + h["check"] + " · Work " + ", ".join(h["work"]), ""])
        sections.append((state, "\n".join(lines)))
    matches = sum(len(h["line_sources"]) for h in hooks.values())
    summary = f"{len(scenes)} scenes across {len(stages)} stages and the optional transfer. {matches} of {len(rows)} scripted records have matching caption text in C++."
    intro = ["# Where each scene runs", "", summary, "",
             "| Evidence | Scenes | Meaning |", "|---|---:|---|",
             f"| Presentation prototype | {counts['prototype']} | Code controls a camera, a caption or a transition. See each entry for its limits. |",
             f"| Gameplay event only | {counts['event_only']} | An interaction or encounter exists. The proposed scene is pending. |",
             f"| No runtime binding | {counts['unbound']} | Proposed location only. No placed event or active scene. |", "",
             "Each scene ID opens its [shot script](CUTSCENE_BIBLE.md). Source links open member definitions, grouped by scene. The line links point to text matches. Coordinates use Unreal centimetres. Timings are design targets unless the entry confirms a runtime duration. No scene has engine sign-off.", "",
             "[Building 2 floor plans](B2_DRAINAGE.md) · [Dialogue CSV](../data/cutscene_dialogue.csv) · [Delivery tracker](REMAKE_TRACKER.md) · [Binding data](../data/cutscene_bindings.json)", "",
             "The campaign builds its spaces in C++. The stage numbers describe design coverage. They do not dispatch scenes. For example, equipment recovery currently comes before the annex encounter. Transfer 047 is optional.", ""]
    for state, title in zip(LABELS, ("Presentation prototypes", "Events awaiting presentation", "Unbound proposals")):
        intro.extend(["## " + title, ""])
        if state == "unbound":
            intro.extend(["Room numbers in this section refer to the [supplied edition](J2ME_ROOM_AUDIT.md). "
                          "They are investigation points for playback. Any UE marks identify reserved space only. There is no callable scene. "
                          "Text and room records can suggest a location without establishing the trigger or its order.", ""])
        intro.extend(section for kind, section in sections if kind == state)
    intro.extend(["## Maintenance", "",
                  "Review the scene register, bible and bindings together. Run `python tools/validate_cutscene_register.py --write` to refresh links and CSV, then run without flags to check them. Native footage, performance, audio and save testing remain separate.", ""])
    output = io.StringIO()
    output.write("ID,Scene,Stage,Speaker,Dialogue,Status,Trigger\n")
    csv.writer(output, quoting=csv.QUOTE_ALL, lineterminator="\n").writerows(rows)
    return {INDEX: "\n".join(intro), CSV: output.getvalue()}, summary


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    results, message = validate()
    for path, expected in results.items():
        if args.write:
            path.write_bytes(expected.encode("utf-8"))
        else:
            check(path.read_text(encoding="utf-8") == expected, f"Stale {path.name}. Run --write.")
    print(message, "Source checks only.")
