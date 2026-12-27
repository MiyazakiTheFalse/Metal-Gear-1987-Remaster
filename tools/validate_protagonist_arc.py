"""Validate the original operative growth review; not runtime evidence."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data/protagonist_arc.json"
CAMPAIGN = ROOT / "data/campaign_graph.json"
VIEW = ROOT / "docs/PROTAGONIST_DEVELOPMENT.md"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate(data, campaign):
    require(data.get("schema") == 1, "Unsupported arc schema")
    require(data.get("status") == "design_only", "Design review is not runtime evidence")
    stages = [entry["id"] for entry in campaign["stages"]]
    rows = data["stages"]
    require([row["stage"] for row in rows] == stages,
            "Each campaign stage requires exactly one review, in campaign order")
    require(len({row["id"] for row in rows}) == len(rows), "Duplicate arc IDs")
    phases = data["phase_order"]
    require(len({phase["id"] for phase in phases}) == len(phases), "Duplicate phases")
    require([entry for phase in phases for entry in phase["range"]] == stages,
            "Each stage must belong to one ordered phase")
    bound_phases = {stage: phase["id"] for phase in phases for stage in phase["range"]}
    for phase in phases:
        require(phase.get("inner_change") and phase.get("observable"), "Phase lacks a visible change")
        require(any(row["phase"] == phase["id"] and row["kind"] == "primary" for row in rows),
                f"Phase {phase['id']} lacks a primary review")
    required = ("what", "when", "where", "who", "why", "how", "acceptance")
    for row in rows:
        key = row["id"]
        require(key == f"arc.{row['stage']}", f"{key}: unstable ID")
        require(row["phase"] == bound_phases[row["stage"]], f"{key}: mismatched phase")
        require(all(isinstance(row.get(k), str) and row[k].strip() for k in required),
                f"{key}: incomplete design contract")
        require(row["kind"] in ("primary", "support"), f"{key}: unknown kind")
        require(row["status"] == "planned" and row["verification"] == "design_only"
                and row["event_binding"] is None, f"{key}: unverified runtime claim")
        line = row.get("sample_line")
        if row["kind"] == "support":
            require(line is None and row["line_policy"] == "silent",
                    f"{key}: supporting moment must not add dialogue")
        else:
            require(isinstance(line, str) and 0 < len(line.split()) <= 16
                    and row["line_policy"] == "optional_original_prototype",
                    f"{key}: primary line must be short, original and optional")
    require(len({row["sample_line"] for row in rows if row["sample_line"]}) ==
            sum(bool(row["sample_line"]) for row in rows), "Duplicate prototype dialogue")
    require(all(data["shared_contract"].get(k) for k in
                ("who", "where", "when", "how", "interrupt", "repeat", "evidence")),
            "Missing shared presentation rules")


def render(data):
    lines = [
        "# Protagonist development — playable character growth",
        "",
        "**Status: design only.** " + data["provenance"],
        "",
        "This is a set of original, role-neutral performance and scripting prototypes for an original "
        "or permission-cleared operative, not a new portrayal or script for a named commercial character. "
        "Stage IDs are review checkpoints, not exact event placements. No binding, voice-over, animation "
        "or runtime implementation is claimed.",
        "",
        "The starting point is a trained operative on a first demanding assignment, not an incompetent novice. "
        "The emotional progression starts with excitement: curiosity, anticipation and a desire to prove oneself. "
        "Experience deepens and redirects that excitement; it does not erase humour, warmth, fear or vulnerability. "
        "Earned competence is apparent in actions and judgement before anyone calls the operative exceptional.",
        "",
        "Follows [Doctrine 000](DOCTRINE_000_HOW_WE_BUILD.md) and the presentation/knowledge-boundary "
        "requirements in [Doctrine 015](DOCTRINE_015_NARRATIVE_AND_CODEC.md). The authoritative "
        "[machine-readable review](../data/protagonist_arc.json) owns these prototypes.",
        "",
        "## The five phases",
        "",
        "| Phase | Stages | Inner change | Observable performance |",
        "|---|---|---|---|",
    ]
    for p in data["phase_order"]:
        lines.append(f"| {p['id'].title()} | {p['range'][0]}–{p['range'][-1]} | {p['inner_change']} | {p['observable']} |")
    lines += ["", "## Stage-by-stage script and performance review", "",
              "Primary moments invite a short optional original sample line and a performance cue. Supporting moments "
              "use player action, posture or reaction alone. Every stage is reviewed; none is required to add a cutscene.", ""]
    for r in data["stages"]:
        lines += [
          f"### {r['stage']} · {r['what']}",
          "",
          f"**{r['kind'].title()} · {r['phase'].title()} · {r['id']}**",
          "",
          f"- **Trigger candidate:** {r['when']}",
          f"- **Visible performance:** {r['how']}",
          f"- **Development:** {r['why']}",
          f"- **Original sample line:** “{r['sample_line']}”" if r["sample_line"] else "- **Dialogue:** None.",
          f"- **Acceptance:** {r['acceptance']}",
          "",
        ]
    lines += ["## Implementation and testing gates", ""]
    for k,v in data["shared_contract"].items():
        lines.append(f"- **{k.title()}:** {v}")
    lines += [
        "",
        "Before binding any cue, identify the actual event predicate, approved actors, placement, knowledge "
        "state, and compatible animation/voice/caption assets. Record the event and exact source implementation in "
        "the relevant beat and presentation contracts. No event binding is inferred from stage number.",
        "",
        "### Playtest acceptance",
        "",
        "- Run normal, fast, exploratory and interrupted routes. Repeat after checkpoint reload and on controller.",
        "- Compare the opening and final quiet moments with audio off: can unfamiliar players distinguish eager "
        "anticipation from earned composure? Can they identify a change in decision-making without a speech?",
        "- Separately review with captions only, then audio: early excitement should be genuine, the setback should "
        "register, and later warmth and occasional pleasure should remain visible.",
        "- For every primary moment check its event really happened, the camera and controls were not stolen, "
        "critical cues remained readable, and skip/interruption did not alter gameplay outcomes.",
        "- Log missed or false reactions, contradictory lines and times where performance disrupts player agency. "
        "Review only after native capture and unfamiliar-player evidence; no numerical success threshold is "
        "sign-off without a recorded protocol.",
        "",
        "Run python tools/validate_protagonist_arc.py --write after changing the register; omit --write to verify "
        "the generated view. It certifies coverage and contract structure only.",
    ]
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    data = json.loads(DATA.read_text(encoding="utf-8"))
    campaign = json.loads(CAMPAIGN.read_text(encoding="utf-8"))
    validate(data, campaign)
    expected = render(data)
    if args.write:
        VIEW.write_text(expected, encoding="utf-8")
    else:
        require(VIEW.read_text(encoding="utf-8") == expected, "Generated arc review is stale; run --write")
    primary = sum(row["kind"] == "primary" for row in data["stages"])
    print(f"Arc: {len(data['stages'])} stage reviews, {primary} primary and "
          f"{len(data['stages'])-primary} silent supporting; {len(data['phase_order'])} phases; design only.")


if __name__ == "__main__":
    main()
