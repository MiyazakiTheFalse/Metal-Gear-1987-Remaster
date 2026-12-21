"""Repeatable public source gate; does not require Unreal or private source material."""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
VALIDATORS = (
    "validate_remake_backlog.py",
    "validate_fix_log.py",
    "validate_production_review.py",
    "validate_series_design_research.py",
    "validate_series_conventions.py",
    "validate_design_register.py",
    "validate_cutscene_register.py",
    "validate_campaign_balance.py",
    "validate_area_contracts.py",
    "validate_beat_contracts.py",
    "validate_event_ledger.py",
    "validate_bell_house.py",
    "validate_exterior_layout.py",
    "validate_ventilation_layout.py",
)
TESTS = ("test_platform_policy.py", "test_campaign_presentation.py",
         "test_validate_area_contracts.py", "test_validate_beat_contracts.py",
         "test_validate_event_ledger.py", "test_transceiver_contract.py",
         "test_wall_interaction_contract.py", "test_summarize_native_build.py", "test_trace_source_fidelity.py", "test_front_end_contract.py", "test_mission_record_contract.py", "test_content_catalog.py",
         "test_validate_asset_dimensions.py", "test_native_content_preflight.py", "test_production_art.py", "test_production_meshes.py", "test_camera_assets.py", "test_field_performance.py",
         "test_inspect_and_extract.py", "test_j2me_rooms.py")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", help="Compiler passed to portable C++ suite")
    args = parser.parse_args()
    commands = [[sys.executable, str(ROOT / "tools" / f)] for f in VALIDATORS]
    # This validator defaults to a path relative to the current directory.
    commands[VALIDATORS.index("validate_event_ledger.py")].append(str(ROOT / "data/event_ledger.json"))
    # Presentation test imports sibling modules: run test discovery separately
    # from the tools directory so Python puts that directory on sys.path.
    commands.extend([sys.executable, "-m", "unittest", f.removesuffix(".py")] for f in TESTS)
    cpp = [sys.executable, str(ROOT / "tools/run_portable_cpp_tests.py")]
    if args.compiler:
        cpp.extend(["--compiler", args.compiler])
    commands.append(cpp)
    failures = []
    for command in commands:
        print("SOURCE GATE:", " ".join(command[1:]), flush=True)
        result = subprocess.run(command, cwd=ROOT / "tools", check=False)
        if result.returncode:
            failures.append((command[1:], result.returncode))
    if failures:
        for command, code in failures:
            print("FAILED", code, " ".join(command), file=sys.stderr)
        return 1
    print("Public source gate passed. Unreal build, packaging and playtest remain separate.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
