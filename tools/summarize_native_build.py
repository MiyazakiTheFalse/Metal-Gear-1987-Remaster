"""Summarise one native build attempt without treating UBT exit 6 as a cause."""
import argparse
import json
import re
from pathlib import Path

# Prefer actionable errors over generic UBT failure summaries and upgrade notices.
DIAGNOSTIC = re.compile(
    r"\bfatal error\b|\berror (?:C|LNK|MSB|CS|RC)\d+\b|"
    r"\berror\[E\d+\]|(?:^|\s)error:\s+|"
    r"\b(?:Unable to|Could not|Cannot find|Missing):?\s+|"
    r"^\s*(?:AssertionError|FileNotFoundError|ModuleNotFoundError|ImportError|ValueError|RuntimeError|OSError):|"
    r"MG_EXCEPTION:", re.IGNORECASE)
SUMMARY = re.compile(
    r"\[Upgrade\]|(?:^|\s)warning(?:\s|:)|"
    r"error:\s*(?:build failed|compilation failed|"
    r"could not compile|aborting build)|"
    r"error MSB3073:|returned exit code|exited with code|"
    r"compilationresult|result:\s*failed", re.IGNORECASE)

def read_log(path):
    data = path.read_bytes()
    if data.startswith((b"\xff\xfe", b"\xfe\xff")):
        return data.decode("utf-16", errors="replace")
    return data.decode("utf-8-sig", errors="replace")

def first_diagnostic(lines, source, offset=0):
    for index, line in enumerate(lines):
        if DIAGNOSTIC.search(line) and not SUMMARY.search(line):
            return {
                "log": source,
                "line": index + 1 + offset,
                "message": line.strip(),
                "context": lines[max(0, index - 3):index + 5],
            }
    return None

def summarize(text, ubt_text=None):
    lines = text.splitlines()
    stages = [(i, m.group(1)) for i, line in enumerate(lines)
              if (m := re.fullmatch(r"MG_STAGE: (preflight|rust|ubt)", line.strip()))]
    stage_index, stage = stages[-1] if stages else (-1, "unknown")
    exits = [int(m.group(1)) for line in lines
             if (m := re.fullmatch(r"Exit code: (-?\d+)", line.strip()))]
    code = exits[-1] if exits else None
    revision = next((line.removeprefix("Revision: ").strip() for line in lines
                     if line.startswith("Revision: ")), None)
    engine = next((line.removeprefix("Engine version: ").strip() for line in lines
                   if line.startswith("Engine version: ")), None)
    success = code == 0 and stage == "ubt"
    expected = next((line.removeprefix("Expected revision: ").strip() for line in lines
                     if line.startswith("Expected revision: ")), None)
    tree = next((line.removeprefix("Working tree status: ").strip() for line in lines
                 if line.startswith("Working tree status: ")), "unknown")
    pinned = bool(expected and re.fullmatch(r"[0-9a-fA-F]{40}", expected) and revision and
                  revision.lower() == expected.lower() and tree == "clean")
    diagnostic = None
    if not success:
        diagnostic = first_diagnostic(lines[stage_index + 1:], "editor_build", stage_index + 1)
        # A wrapper exception may be the only console error; prefer the actual
        # compiler diagnostic from the fresh UBT log when it exists.
        if stage == "ubt" and ubt_text and (not diagnostic or
                diagnostic["message"].startswith("MG_EXCEPTION:")):
            diagnostic = first_diagnostic(ubt_text.splitlines(), "ubt") or diagnostic
    # Exit zero without a recorded native stage is not a verified editor build.
    return {"schema": 2, "revision": revision, "engine_version": engine,
            "expected_revision": expected, "working_tree_status": tree,
            "revision_pinned_clean": pinned,
            "baseline_build_candidate": bool(success and pinned and engine and re.fullmatch(r"5\.9\.\d+", engine)),
            "last_stage": stage, "exit_code": code, "editor_build_succeeded": success,
            "status": "editor_build_succeeded" if success else
                      "failed" if code is not None and code != 0 else "incomplete",
            "first_actionable_diagnostic": diagnostic,
            "native_playtest_verified": False, "packaged_build_verified": False}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--ubt-log", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = summarize(read_log(args.log), read_log(args.ubt_log) if args.ubt_log else None)
    report["logs"] = {"editor_build": args.log.name,
                      "ubt": args.ubt_log.name if args.ubt_log else None}
    args.output.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print("Native diagnostic:", report["status"])
    first = report["first_actionable_diagnostic"]
    if first:
        print(f"{first['log']}:{first['line']}: {first['message']}")
    elif not report["editor_build_succeeded"]:
        print("No actionable diagnostic found; inspect full logs. Exit code alone is not a cause.")

if __name__ == "__main__":
    main()
