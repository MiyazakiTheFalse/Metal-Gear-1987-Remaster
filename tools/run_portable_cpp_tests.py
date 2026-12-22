"""Compile engine-neutral gameplay regressions independently of Unreal."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TESTS = ("test_annex_rules.cpp", "test_combat_rules.cpp",
         "test_boss_roster.cpp", "test_snake_performance.cpp", "test_field_gait.cpp", "test_field_portrait.cpp",
         "test_opening_upper.cpp", "test_ventilation_rules.cpp",
         "test_bell_house.cpp", "test_bell_art.cpp", "test_console_art.cpp", "test_industrial_kit.cpp", "test_exterior_rules.cpp",
         "test_inventory_rules.cpp", "test_inventory_checkpoints.cpp", "test_inventory_stock_maps.cpp",
         "test_fire_input.cpp", "test_stealth_feedback.cpp", "test_surveillance.cpp", "test_camera_routes.cpp", "test_mercenary_store.cpp", "test_cardboard.cpp", "test_binoculars.cpp", "test_personal_kit.cpp", "test_security_response.cpp", "test_dog_rules.cpp", "test_basement_return.cpp", "test_wardrobe.cpp", "test_social_stealth.cpp", "test_utility_rules.cpp", "test_kid_rules.cpp", "test_roof_rules.cpp", "test_rescue_transmitter.cpp", "test_rescue_transaction.cpp", "test_rescue_journal.cpp", "test_keycard_rules.cpp", "test_durable_pickup.cpp", "test_specialist_rules.cpp", "test_fidelity_rules.cpp", "test_hind_rules.cpp", "test_command_rules.cpp", "test_roof_journey.cpp", "test_desert_rules.cpp", "test_tank_game.cpp", "test_codec_expansion.cpp", "test_b2_entry.cpp",
         "test_b2_drainage.cpp", "test_fire_trooper.cpp", "test_late_contacts.cpp", "test_bloody_brad.cpp", "test_desert_two.cpp", "test_flooded.cpp", "test_coward_duck.cpp", "test_tx55_survey.cpp", "test_escape_rehearsal.cpp", "test_late_campaign_integration.cpp", "test_front_end.cpp", "test_mission_record.cpp")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", help="Path/name of cl, g++ or clang++")
    args = parser.parse_args()
    compiler = args.compiler or next(
        (name for name in ("cl", "g++", "clang++") if shutil.which(name)), None)
    if not compiler:
        parser.error("No C++ compiler found; use an MSVC Developer PowerShell or install GCC/Clang.")
    msvc = Path(compiler).stem.lower() == "cl"
    with tempfile.TemporaryDirectory(prefix="mg-portable-tests-") as tmp:
        work = Path(tmp)
        for name in TESTS:
            source = ROOT / "tools" / name
            binary = work / (source.stem + (".exe" if os.name == "nt" else ""))
            if msvc:
                cmd = [compiler, "/nologo", "/std:c++20", "/EHsc", "/W4", "/WX",
                       str(source), "/Fe:" + str(binary)]
            else:
                cmd = [compiler, "-std=c++20", "-Wall", "-Wextra", "-Werror", "-pedantic",
                       str(source), "-o", str(binary)]
            print("Compiling", name, flush=True)
            subprocess.run(cmd, cwd=work, check=True)
            subprocess.run([str(binary)], cwd=work, check=True)
    print("Portable gameplay regressions passed; Unreal compilation is a separate gate.")


if __name__ == "__main__":
    main()
