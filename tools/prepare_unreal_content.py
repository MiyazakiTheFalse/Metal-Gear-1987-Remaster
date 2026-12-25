"""Module-aware UE5.9 preparation. Existing asset paths and artist assets remain intact."""
import json
import os
import runpy
import sys
from pathlib import Path
import unreal

project = Path(unreal.Paths.project_dir()).resolve()
repo = project.parents[1]
sys.path.insert(0, str(repo / "tools"))
from content_catalog import load, plan, audio_names

assets = unreal.EditorAssetLibrary
stamp = project / "Saved" / "ContentPreparation.json"
if stamp.exists():
    stamp.unlink()

requested = os.environ.get("MG_CONTENT_MODULES", "")
selection = plan(load(project / "Content" / "ContentManifest.json"),
                 requested.split(",") if requested else None)
def run(relative):
    return runpy.run_path(str(repo / relative), run_name="__main__")

def prepare_map(package):
    subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    file = project / "Content" / (package.removeprefix("/Game/") + ".umap")
    if not file.is_file():
        assets.make_directory(package.rsplit("/", 1)[0])
        if not subsystem.new_level(package, False):
            raise RuntimeError("Could not create native map: " + package)
        if not subsystem.save_current_level():
            raise RuntimeError("Could not save native map: " + package)

# Selective module execution, dependency order resolved independently in editor.
# The existing import scripts retain their original standalone entry points.
audio_importer = None
for module in selection["modules"]:
    kind = module["kind"]
    unreal.log("Preparing content module: " + module["id"])
    if kind == "material":
        run("tools/build_field_material.py")
    elif kind == "mesh":
        run("unreal/MGRemaster/Python/import_greybox_assets.py")
    elif kind == "audio":
        if audio_importer is None:
            audio_importer = runpy.run_path(str(repo / "tools/import_surveillance_audio.py"))["import_cues"]
        audio_importer(audio_names({"required": [row for row in selection["required"]
                                                  if row["module"] == module["id"]]}))
    elif kind == "data_table":
        runpy.run_path(str(repo / "tools/import_equipment_catalog.py"))["prepare_equipment_catalog"](repo)
    elif kind == "map":
        for row in selection["required"]:
            if row["module"] == module["id"]:
                prepare_map(row["package"])

# Recovered source art is optional for technical launch, never final art.
if selection["complete"]:
    run("unreal/MGRemaster/Content/Python/import_field_character_glbs.py")
    texture_root = "/Game/ProductionArt/Textures"
    for source in sorted((repo / "assets" / "production_art").glob("*.png")):
        target = texture_root + "/" + source.stem
        if assets.does_asset_exist(target):
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", texture_root)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        if not isinstance(assets.load_asset(target), unreal.Texture2D):
            unreal.log_warning("Recovered texture import failed: " + target)

    # Dedicated runtime surface shader: do not rely on engine cube material
    # exposing a Color parameter (the default checkerboard does not).
    editor = unreal.MaterialEditingLibrary
    material_root = "/Game/ProductionArt/Materials"
    surface_report = []
    for name, texture in [("M_Concrete", "concrete_albedo_v1"),
                          ("M_Steel", "steel_albedo_v1"),
                          ("M_Ripstop", "ripstop_v1"),
                          ("M_Solid", None)]:
        package = material_root + "/" + name
        if assets.does_asset_exist(package):
            material = assets.load_asset(package)
            if not isinstance(material, unreal.Material):
                raise RuntimeError("Incorrect surface asset type: " + package)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, material_root, unreal.Material, unreal.MaterialFactoryNew())
        if not material:
            raise RuntimeError("Cannot create " + package)
        # These four packages are generated, not artist-owned. Repair stale graphs.
        editor.delete_all_material_expressions(material)
        tint = editor.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -600, 0)
        tint.set_editor_property("parameter_name", "Color")
        tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
        color = tint
        if texture:
            image = assets.load_asset(texture_root + "/" + texture)
            if not isinstance(image, unreal.Texture2D):
                raise RuntimeError("Missing surface texture: " + texture)
            sample = editor.create_material_expression(material, unreal.MaterialExpressionTextureSample, -600, 180)
            sample.set_editor_property("texture", image)
            color = editor.create_material_expression(material, unreal.MaterialExpressionMultiply, -250, 0)
            if not editor.connect_material_expressions(tint, "", color, "A") or not editor.connect_material_expressions(sample, "RGB", color, "B"):
                raise RuntimeError("Cannot wire " + package)
        if not editor.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR):
            raise RuntimeError("Cannot connect base colour: " + package)
        rough = editor.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 220)
        rough.set_editor_property("r", 0.42 if name == "M_Steel" else 0.82)
        if not editor.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS):
            raise RuntimeError("Cannot connect roughness: " + package)
        metal = editor.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 320)
        metal.set_editor_property("r", 0.65 if name == "M_Steel" else 0.0)
        if not editor.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC):
            raise RuntimeError("Cannot connect metallic: " + package)
        editor.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        editor.recompile_material(material)
        if not assets.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError("Cannot save " + package)
        surface_report.append({"package": package, "texture": texture, "graph_rebuilt": True, "shader_verified": False})
    (project / "Saved" / "SurfacePreparation.json").write_text(json.dumps(surface_report, indent=2), encoding="utf-8")

validated = []
for row in selection["required"]:
    package = row["package"]
    if row["type"] == "World":
        subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if not subsystem.load_level(package):
            raise RuntimeError("Unable to load native test map: " + package)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if not isinstance(world, unreal.World):
            raise RuntimeError("Incorrect native world: " + package)
    else:
        asset = assets.load_asset(package)
        if not asset or not isinstance(asset, getattr(unreal, row["type"])):
            raise RuntimeError("Missing or incorrect native asset: " + package)
    file = project / "Content" / (package.removeprefix("/Game/") + row["extension"])
    if not file.is_file() or file.stat().st_size == 0:
        raise RuntimeError("Missing native package on disk: " + str(file))
    validated.append({"package": package, "module": row["module"], "bytes": file.stat().st_size})
# Inventory every project package, not just the launch manifest. This is a
# structural audit, never a claim of production or shader readiness.
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
registered = {}
for item in registry.get_assets_by_path("/Game", recursive=True):
    registered.setdefault(str(item.package_name), []).append(item)
audit = []
for file in sorted((project / "Content").rglob("*")):
    if file.suffix.lower() not in (".uasset", ".umap"):
        continue
    package = "/Game/" + file.relative_to(project / "Content").with_suffix("").as_posix()
    issues = []
    if file.stat().st_size == 0:
        issues.append("empty package")
    entries = registered.get(package, [])
    if not entries:
        issues.append("not registered; inspect package or external actor ownership")
    for item in entries:
        asset = item.get_asset()
        if not asset:
            issues.append("asset load failed")
        elif isinstance(asset, unreal.StaticMesh):
            try:
                if asset.get_num_triangles(0) <= 0:
                    issues.append("zero LOD0 triangles")
                if not asset.get_editor_property("static_materials"):
                    issues.append("no material slots")
            except Exception as exc:
                issues.append("mesh inspection unavailable: " + str(exc))
    audit.append({"package": package, "bytes": file.stat().st_size,
                  "issues": issues, "production_status": "unreviewed"})
report = project / "Saved" / "ProductionAssetAudit.json"
report.parent.mkdir(parents=True, exist_ok=True)
report.write_text(json.dumps({"assets": audit, "rendering_verified": False,
                              "production_approved": False}, indent=2), encoding="utf-8")
unreal.log("Production audit: {} packages; {} flagged; see {}".format(
    len(audit), sum(bool(row["issues"]) for row in audit), report))
if any("empty package" in row["issues"] or "asset load failed" in row["issues"]
       or "zero LOD0 triangles" in row["issues"] for row in audit):
    raise RuntimeError("Native asset integrity audit failed; see " + str(report))

stamp.parent.mkdir(parents=True, exist_ok=True)
temp = stamp.with_suffix(".tmp")
temp.write_text(json.dumps({"validated": validated, "complete": selection["complete"],
                            "modules": [m["id"] for m in selection["modules"]]}, indent=2), encoding="utf-8")
temp.replace(stamp)
unreal.log("MG content prepared: {} native packages; runtime playtest still required.".format(len(validated)))
