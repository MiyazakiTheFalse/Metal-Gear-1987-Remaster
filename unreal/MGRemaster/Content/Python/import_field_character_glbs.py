"""Import original 18-joint prototype GLBs into Unreal Editor, without claiming final art.

Run inside Unreal 5.9 Editor Python after enabling the glTF/Interchange importer.
The import can fail if your engine plugin does not support skinned GLB; failure
is deliberate, never silently downgrade to a static mesh. No project files or
production-ready labels are made by running this script.
"""
from __future__ import annotations
import json
import struct
from pathlib import Path

import unreal

# Source assets are checked into the Unreal project itself, so a tester can
# archive/copy just unreal/MGRemaster without losing the source character rigs.
PROJECT = Path(__file__).resolve().parents[2]
SOURCES = PROJECT / "Content" / "SourceAssets" / "Characters"
ROLES = {
    "snake": ("/Game/Characters/Snake", "SK_Snake_1995_Infiltration"),
    "fox": ("/Game/Characters/GrayFox", "SK_GrayFox_1995_Prisoner"),
    "guard": ("/Game/Characters/Guard", "SK_Guard_1995"),
    "shoot_gunner": ("/Game/Characters/Bosses/Shotmaker", "SK_Shotmaker_1995"),
    "real_big_boss": ("/Game/Characters/BigBoss", "SK_RealBigBoss_1995"),
    "venom_snake": ("/Game/Characters/BigBoss", "SK_Venom_OuterHeaven_1995"),
    "kyle_schneider": ("/Game/Characters/Support", "SK_KyleSchneider_1995"),
    "diane": ("/Game/Characters/Support", "SK_Diane_1995"),
    "steve": ("/Game/Characters/Support", "SK_Steve_1995"),
    "jennifer": ("/Game/Characters/Resistance", "SK_Jennifer_1995"),
    "jennifers_brother": ("/Game/Characters/Prisoners", "SK_JennifersBrother_1995"),
    "drago_madnar": ("/Game/Characters/Prisoners", "SK_DragoMadnar_1995"),
    "ellen_madnar": ("/Game/Characters/Prisoners", "SK_EllenMadnar_1995"),
    "machinegun_kid": ("/Game/Characters/Bosses/MachinegunKid", "SK_MachinegunKid_1995"),
    "fire_trooper": ("/Game/Characters/Bosses/FireTrooper", "SK_FireTrooper_1995"),
    "dirty_duck": ("/Game/Characters/Bosses/DirtyDuck", "SK_DirtyDuck_1995"),
    "pow_informant": ("/Game/Characters/Prisoners", "SK_POWInformant_1995"),
    "madnar_decoy": ("/Game/Characters/Prisoners", "SK_MadnarDecoy_1995"),
    "mercenary_1": ("/Game/Characters/Mercenaries", "SK_Mercenary01_1995"),
    "mercenary_2": ("/Game/Characters/Mercenaries", "SK_Mercenary02_1995"),
    "mercenary_3": ("/Game/Characters/Mercenaries", "SK_Mercenary03_1995"),
    "mercenary_4": ("/Game/Characters/Mercenaries", "SK_Mercenary04_1995"),
}
ROLE_PREFIXES = {
        "snake": "Snake", "fox": "GrayFox",
        "guard": "Guard", "shoot_gunner": "Shotmaker",
        "real_big_boss": "RealBigBoss",
        "venom_snake": "VenomSnake",
        "kyle_schneider": "KyleSchneider",
        "diane": "Diane",
        "steve": "Steve",
        "jennifer": "Jennifer",
        "jennifers_brother": "JennifersBrother",
        "drago_madnar": "DragoMadnar",
        "ellen_madnar": "EllenMadnar",
        "machinegun_kid": "MachinegunKid",
        "fire_trooper": "FireTrooper",
        "dirty_duck": "DirtyDuck",
        "pow_informant": "PowInformant",
        "madnar_decoy": "MadnarDecoy",
        "mercenary_1": "Mercenary_1",
        "mercenary_2": "Mercenary_2",
        "mercenary_3": "Mercenary_3",
        "mercenary_4": "Mercenary_4",
}

REQUIRED_JOINTS = {
    "pelvis", "chest", "neck", "head", "jaw", "brow",
    "hand_L", "hand_R", "foot_L", "foot_R",
}
REQUIRED_ANIMS = {
    "Idle", "IdleAlert", "IdleLook", "IdleWary", "Walk", "Run", "Crouch", "Prone", "Down", "Aim",
    "Cover", "Melee", "Reaching", "Hit", "RadioListen",
    "CrouchAim", "ProneAim",
}


def required_clips(role: str) -> set[str]:
    expected = set(REQUIRED_ANIMS)
    expected.update({"IdleAlert", "IdleLook", "IdleWary"})
    if role == "fox":
        expected.add("Captive")
    if role == "shoot_gunner":
        expected.update({"Address", "Shoulder", "Recoil", "Search"})
    return expected


def validate_glb(source: Path) -> dict:
    raw = source.read_bytes()
    if len(raw) < 28 or raw[:4] != b"glTF":
        raise ValueError(f"Not a GLB: {source}")
    version, declared, chunk_length = struct.unpack_from("<III", raw, 4)
    if version != 2 or declared != len(raw) or raw[16:20] != b"JSON":
        raise ValueError(f"Malformed GLB header: {source}")
    document = json.loads(raw[20:20 + chunk_length].rstrip(b"\x00"))
    if len(document.get("skins", [])) != 1:
        raise ValueError(f"Expected one skinned body: {source}")
    skin = document["skins"][0]
    if len(skin["joints"]) != 18:
        raise ValueError(f"Expected 18-joint skeleton: {source}")
    joints = {document["nodes"][i]["name"] for i in skin["joints"]}
    if not REQUIRED_JOINTS.issubset(joints):
        raise ValueError(f"Missing joints: {sorted(REQUIRED_JOINTS - joints)}")
    clips = {a["name"] for a in document.get("animations", [])}
    if not REQUIRED_ANIMS.issubset(clips):
        raise ValueError(f"Missing clips: {sorted(REQUIRED_ANIMS - clips)}")
    if not document.get("meshes", [{}])[0].get("primitives"):
        raise ValueError(f"Missing renderable mesh: {source}")
    return document


def import_prototype(role: str):
    destination, desired_name = ROLES[role]
    source = SOURCES / f"{role}.glb"
    if not source.exists():
        raise FileNotFoundError(source)
    meta = validate_glb(source)
    # Normalise legacy exporter JSON padding in a generated copy, never the source.
    raw = source.read_bytes()
    length = struct.unpack_from("<I", raw, 12)[0]
    chunk = raw[20:20 + length]
    if chunk.endswith(b"\x00"):
        clean = chunk.rstrip(b"\x00").ljust(length, b" ")
        repaired = PROJECT / "Saved" / "RecoveredGLB" / source.name
        repaired.parent.mkdir(parents=True, exist_ok=True)
        repaired.write_bytes(raw[:20] + clean + raw[20 + length:])
        source = repaired
    target = f"{destination}/{desired_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(target):
        current = unreal.EditorAssetLibrary.load_asset(target)
        if not isinstance(current, unreal.SkeletalMesh):
            raise TypeError(f"Existing target is NOT skeletal: {target}")
        if current.get_editor_property("skeleton") is None:
            raise RuntimeError(f"{role}: existing native mesh has no Skeleton: {target}")
        # Previously, ANY skeletal asset at target caused early success,
        # including an interrupted import with zero animations. That made
        # reruns silently 'succeed' yet shipped frozen, idle-only bosses.
        expected_names = required_clips(role)
        existing = {}
        missing = []
        for clip in sorted(expected_names):
            asset_path = f"{destination}/Animations/AS_{ROLE_PREFIXES[role]}_{clip}"
            anim = unreal.EditorAssetLibrary.load_asset(asset_path)
            if not isinstance(anim, unreal.AnimSequence):
                missing.append(asset_path)
            else:
                existing[clip] = asset_path
        if missing:
            raise RuntimeError(
                f"{role}: existing skeletal import is incomplete. Missing "
                f"{len(missing)} native AnimationSequences: {missing}. "
                "Do NOT overwrite artist work. Resolve the incomplete "
                "source import in Editor or restore a clean Content/Characters "
                "copy and re-run the importer."
            )
        unreal.log(
            f"{role}: verified existing skinned mesh and "
            f"{len(existing)} native clips. No overwrite: {target}"
        )
        return {"mesh": target, "animations": existing, "source": "existing"}

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", desired_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    # Interchange may emit a different asset name. Inspect task results,
    # rather than assuming a GLB is imported as a SkeletalMesh.
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = list(task.get_editor_property("imported_object_paths") or [])
    if not imported:
        raise RuntimeError(
            f"{role}: importer produced no assets. Verify UE 5.9 Interchange "
            f"skeletal glTF plugin is enabled; source={source}"
        )
    skeletal = [p for p in imported
                if isinstance(unreal.EditorAssetLibrary.load_asset(p), unreal.SkeletalMesh)]
    if len(skeletal) != 1:
        raise RuntimeError(
            f"{role}: expected exactly one SkeletalMesh, found {skeletal}. "
            f"Imported paths: {imported}. Check glTF/Interchange skeletal importer."
        )
    if not unreal.EditorAssetLibrary.does_asset_exist(target):
        # UE5.9 Interchange ignores AssetImportTask.destination_name for glTF;
        # safely rename only our newly imported SkeletalMesh to the exact path
        # consumed by the C++ characters. Never replace existing artist assets.
        if not unreal.EditorAssetLibrary.rename_asset(skeletal[0], target):
            raise RuntimeError(
                f"{role}: imported {skeletal[0]} but could not rename to "
                f"the runtime path {target}. Resolve in Content Browser."
            )
    if not unreal.EditorAssetLibrary.does_asset_exist(target):
        raise RuntimeError(f"{role}: missing runtime target even after import: {target}")
    mesh = unreal.EditorAssetLibrary.load_asset(target)
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise TypeError(f"Target {target} does not resolve to a skeletal mesh.")
    skeleton = mesh.get_editor_property("skeleton")
    if skeleton is None:
        raise RuntimeError(f"{role}: no real Skeleton after import")
    unreal.log(
        f"{role}: skeletal source imported at {target}, "
        f"{len(meta['animations'])} authored source animation clips. "
        "Retarget orientation, verify all AnimationSequences, AnimBP, PBR and "
        "720p appearance separately. NOT production art."
    )
    # Convert imported clips to STABLE named assets so native C++ can play a
    # genuinely breathing idle even when an artist AnimBlueprint is not built.
    # Reject an importer which silently produces a static skeleton only.
    sequences = [p for p in imported
                 if isinstance(unreal.EditorAssetLibrary.load_asset(p),
                               unreal.AnimSequence)]
    if not sequences:
        raise RuntimeError(
            f"{role}: skinned mesh imported, but UE Interchange produced NO "
            "AnimationSequence. Install/enable skeletal animation import; "
            "an unanimated character is not acceptable for a playtest."
        )
    role_prefix = ROLE_PREFIXES[role]
    expected_names = required_clips(role)
    found = set()
    organized = {}
    for source_path in sequences:
        name = str(source_path).split("/")[-1].split(".")[0]
        matches = [clip for clip in expected_names
                   if name.lower() == clip.lower()
                   or name.lower().endswith("_" + clip.lower())]
        if len(matches) != 1:
            unreal.log_warning(
                f"{role}: cannot uniquely identify imported animation "
                f"{name} from {source_path}; retaining its original path"
            )
            continue
        clip = matches[0]
        target_anim = f"{destination}/Animations/AS_{role_prefix}_{clip}"
        if source_path != target_anim:
            if unreal.EditorAssetLibrary.does_asset_exist(target_anim):
                raise RuntimeError(
                    f"{role}: refusing to overwrite existing animation "
                    f"{target_anim}"
                )
            if not unreal.EditorAssetLibrary.rename_asset(source_path, target_anim):
                raise RuntimeError(
                    f"{role}: could not move {source_path} to {target_anim}"
                )
        found.add(clip)
        organized[clip] = target_anim
    missing = expected_names - found
    if missing:
        raise RuntimeError(
            f"{role}: missing real Unreal AnimationSequences: {sorted(missing)}. "
            "Check Interchange import clip naming or use Editor import settings."
        )
    unreal.log(
        f"{role}: imported 18-joint skinned mesh {target}; "
        f"{len(found)} verified animation sequences: {organized}. "
        "These are procedural source performances, not mocap/PBR final art."
    )
    return {"mesh": target, "animations": organized}


def main():
    results = {}
    for role in ROLES:
        try:
            results[role] = import_prototype(role)
        except Exception as exc:
            results[role] = {"error": str(exc)}
            unreal.log_warning(f"{role}: recovered asset not ready: {exc}")
    report = PROJECT / "Saved" / "RecoveredCharacterImport.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps(results, indent=2), encoding="utf-8")
    unreal.log("PROTOTYPE CHARACTER IMPORT RESULT: " + json.dumps(results))
    if len(results) != len(ROLES):
        raise RuntimeError("Character import completed fewer roles than expected")
    unreal.log(f"MG_CHARACTER_IMPORT_RESULT ready={sum('mesh' in v for v in results.values())}/{len(results)}")
    unreal.log_warning(
        "Import script does not create finished animation Blueprints or "
        "realistic/PBR character art. Open Content Browser, confirm imported "
        "skeletons, assign animation graphs and verify movement in PIE."
    )


if __name__ == "__main__":
    main()
