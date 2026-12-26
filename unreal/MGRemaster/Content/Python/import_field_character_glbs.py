"""Import original 18-joint prototype GLBs into Unreal Editor, without claiming final art.

Run inside Unreal 5.9 Editor Python after enabling the glTF/Interchange importer.
The import can fail if your engine plugin does not support skinned GLB; failure
is deliberate, never silently downgrade to a static mesh. No project files or
production-ready labels are made by running this script.
"""
from __future__ import annotations
import json
import sys
from pathlib import Path

import unreal

# runpy callers need the sibling module on the search path.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from glb_integrity import GLBIntegrityError, inspect_glb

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


def validate_glb(source: Path):
    raw = source.read_bytes()
    document, normalised, details = inspect_glb(raw)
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
    return document, raw, normalised, details


def organize_clips(role, mesh):
    destination, desired_name = ROLES[role]
    skeleton = mesh.get_editor_property("skeleton")
    if skeleton is None:
        raise RuntimeError(f"{role}: mesh has no skeleton")
    library = unreal.EditorAssetLibrary
    # Interchange places animation packages alongside skeletal meshes and
    # concatenates the mesh name and clip name without an underscore.
    paths = library.list_assets(f"{destination}/{role}", recursive=True,
                                include_folder=False)
    organized = {}
    for clip in sorted(required_clips(role)):
        target = f"{destination}/Animations/AS_{ROLE_PREFIXES[role]}_{clip}"
        if library.does_asset_exist(target):
            anim = library.load_asset(target)
            if not isinstance(anim, unreal.AnimSequence) or anim.get_editor_property("skeleton") != skeleton:
                raise RuntimeError(f"{role}: incompatible existing asset {target}")
        else:
            names = {clip.casefold(), (desired_name + clip).casefold(),
                     (desired_name + "_" + clip).casefold()}
            candidates = []
            for path in paths:
                name = str(path).rsplit("/", 1)[-1].split(".")[0]
                if name.casefold() not in names:
                    continue
                asset = library.load_asset(path)
                if isinstance(asset, unreal.AnimSequence) and asset.get_editor_property("skeleton") == skeleton:
                    candidates.append(path)
            if len(candidates) != 1:
                raise RuntimeError(f"{role}: {clip}: expected one compatible animation, found {candidates}")
            # Copy rather than move: preserve existing references and artist work.
            if not library.duplicate_asset(candidates[0], target):
                raise RuntimeError(f"{role}: could not recover {candidates[0]} to {target}")
            anim = library.load_asset(target)
            if not isinstance(anim, unreal.AnimSequence) or anim.get_editor_property("skeleton") != skeleton:
                raise RuntimeError(f"{role}: recovered animation failed validation: {target}")
            if not library.save_asset(target, only_if_is_dirty=False):
                raise RuntimeError(f"{role}: could not save {target}")
        organized[clip] = target
    return organized


def describe_materials(meta, mesh):
    """Record source colour channels and native assignments without editing art."""
    primitives = [p for m in meta.get("meshes", []) for p in m.get("primitives", [])]
    report = {
        "source_primitives": len(primitives),
        "source_vertex_colour_primitives": sum("COLOR_0" in p.get("attributes", {}) for p in primitives),
        "source_materials": len(meta.get("materials", [])),
        "source_images": len(meta.get("images", [])),
        "source_textures": len(meta.get("textures", [])),
        "native_material_slots": [],
        "rendering_verified": False,
    }
    try:
        for material in mesh.get_editor_property("materials"):
            interface = material.get_editor_property("material_interface")
            report["native_material_slots"].append({
                "slot": str(material.get_editor_property("material_slot_name")),
                "material": interface.get_path_name() if interface else None,
            })
    except Exception as exc:
        report["native_material_inspection_error"] = str(exc)
    try:
        report["native_has_vertex_colours"] = bool(mesh.has_vertex_colors())
    except Exception as exc:
        report["native_vertex_colour_inspection_error"] = str(exc)
    return report


def prepare_vertex_colour_material(role, meta, mesh):
    """Restore the source channel without touching artist-authored materials."""
    report = describe_materials(meta, mesh)
    report["repair_status"] = "not_attempted"
    library = unreal.EditorAssetLibrary
    package = "/Game/ProductionArt/Materials/M_ImportedVertexColour_V1"
    generated = package + ".M_ImportedVertexColour_V1"
    expected = f"{ROLES[role][0]}/{role}/Materials/Uniform_and_skin.Uniform_and_skin"
    try:
        if not report.get("native_has_vertex_colours"):
            report["repair_status"] = "native_vertex_colours_missing_or_unverified"
            return report
        primitives = report["source_primitives"]
        materials = meta.get("materials", [])
        # This generated shader is specifically for the texture-free,
        # single-material vertex-coloured source. Leave other art untouched.
        if (not primitives or primitives != report["source_vertex_colour_primitives"]
                or report["source_images"] or report["source_textures"]
                or len(materials) != 1 or materials[0].get("pbrMetallicRoughness") !=
                {"metallicFactor": 0, "roughnessFactor": .86}
                or not materials[0].get("doubleSided")):
            report["repair_status"] = "different_source_material_contract"
            return report
        slots = list(mesh.get_editor_property("materials"))
        paths = report["native_material_slots"]
        if not slots or len(slots) != len(paths) or any(
            row["slot"] != "Uniform_and_skin" or row["material"] not in (expected, generated)
            for row in paths
        ):
            report["repair_status"] = "preserved_non_import_material"
            return report
        if library.does_asset_exist(package):
            material = library.load_asset(package)
            if not isinstance(material, unreal.Material) or library.get_metadata_tag(
                material, "MGGeneratedMaterial") != "vertex-colour-v1":
                raise RuntimeError("Preserving unowned generated-material path: " + package)
        else:
            root, name = package.rsplit("/", 1)
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, root, unreal.Material, unreal.MaterialFactoryNew())
            if not material:
                raise RuntimeError("Could not create vertex-colour material")
            editor = unreal.MaterialEditingLibrary
            vertex = editor.create_material_expression(material, unreal.MaterialExpressionVertexColor, -400, 0)
            if not editor.connect_material_property(vertex, "RGB", unreal.MaterialProperty.MP_BASE_COLOR):
                raise RuntimeError("Could not connect vertex colour")
            for value, prop, y in ((.86, unreal.MaterialProperty.MP_ROUGHNESS, 180),
                                   (0., unreal.MaterialProperty.MP_METALLIC, 300)):
                node = editor.create_material_expression(material, unreal.MaterialExpressionConstant, -400, y)
                node.set_editor_property("r", value)
                if not editor.connect_material_property(node, "", prop):
                    raise RuntimeError("Could not wire PBR constant")
            material.set_editor_property("two_sided", True)
            editor.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
            editor.recompile_material(material)
            library.set_metadata_tag(material, "MGGeneratedMaterial", "vertex-colour-v1")
            if not library.save_loaded_asset(material, only_if_is_dirty=False):
                raise RuntimeError("Could not save vertex-colour material")
        if any(row["material"] != generated for row in paths):
            for slot in slots:
                slot.set_editor_property("material_interface", material)
            mesh.set_editor_property("materials", slots)
            if not library.save_loaded_asset(mesh, only_if_is_dirty=False):
                raise RuntimeError("Could not save material assignments")
        after = describe_materials(meta, mesh)
        after["previous_material_slots"] = paths
        after["repair_status"] = ("assigned_vertex_colour_material"
            if all(row["material"] == generated for row in after["native_material_slots"])
            and len(after["native_material_slots"]) == len(slots) else "assignment_not_verified")
        return after
    except Exception as exc:
        report["repair_status"] = "error"
        report["repair_error"] = str(exc)
        unreal.log_warning(f"{role}: vertex colour preparation: {exc}")
        return report


def import_report(role, mesh, target, clips, source_kind, integrity, meta):
    result = {"mesh": target, "animations": clips, "source": source_kind,
              "source_integrity": integrity,
              "material_report": prepare_vertex_colour_material(role, meta, mesh)}
    if role == "snake":
        try:
            from prepare_crouch_gait import prepare_player_gaits
            root = f"{ROLES[role][0]}/Animations/AS_{ROLE_PREFIXES[role]}"
            result["generated_crouch_gaits"] = prepare_player_gaits(mesh, clips, root)
        except Exception as exc:
            result["generated_crouch_gaits"] = {"error": str(exc)}
            unreal.log_warning(f"MG optional crouch gait preparation: {exc}")
    return result


def import_prototype(role: str):
    destination, desired_name = ROLES[role]
    source = SOURCES / f"{role}.glb"
    if not source.exists():
        raise FileNotFoundError(source)
    meta, raw, normalised, integrity = validate_glb(source)
    missing = required_clips(role) - {a["name"] for a in meta["animations"]}
    if missing:
        raise ValueError(f"{role}: missing role-specific source clips: {sorted(missing)}")
    # Write only mechanically verified JSON padding fixes to Saved.
    if normalised != raw:
        repaired = PROJECT / "Saved" / "RecoveredGLB" / source.name
        repaired.parent.mkdir(parents=True, exist_ok=True)
        repaired.write_bytes(normalised)
        source = repaired
    target = f"{destination}/{desired_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(target):
        current = unreal.EditorAssetLibrary.load_asset(target)
        if not isinstance(current, unreal.SkeletalMesh):
            raise TypeError(f"Existing target is NOT skeletal: {target}")
        if current.get_editor_property("skeleton") is None:
            raise RuntimeError(f"{role}: existing native mesh has no Skeleton: {target}")
        existing = organize_clips(role, current)
        return import_report(role, current, target, existing, "recovered_existing", integrity, meta)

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
    organized = organize_clips(role, mesh)
    return import_report(role, mesh, target, organized, "new_import", integrity, meta)


def main():
    results = {}
    for role in ROLES:
        try:
            results[role] = import_prototype(role)
        except GLBIntegrityError as exc:
            results[role] = {"error": str(exc), "source_integrity": exc.details}
            unreal.log_warning(f"{role}: invalid source GLB: {exc}; {exc.details}")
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
