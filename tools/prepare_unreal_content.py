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
    elif kind == "production_mesh":
        from production_meshes import import_module
        import_module(repo, selection)
    elif kind == "audio":
        if audio_importer is None:
            audio_importer = runpy.run_path(str(repo / "tools/import_surveillance_audio.py"))["import_cues"]
        audio_importer(audio_names({"required": [row for row in selection["required"]
                                                  if row["module"] == module["id"]]}))
    elif kind == "title_texture":
        # Original generated PNGs, not downloaded or embedded licensed art.
        generated=runpy.run_path(str(repo / "tools/generate_title_art.py"))["build"]()
        assets.make_directory("/Game/Title")
        tasks=[]
        for source in generated:
            package="/Game/Title/"+source.stem
            if assets.does_asset_exist(package):
                continue # preserve artist replacements
            task=unreal.AssetImportTask()
            task.filename=str(source);task.destination_path="/Game/Title"
            task.destination_name=source.stem
            task.automated=True;task.replace_existing=False;task.save=True
            tasks.append(task)
        if tasks:
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    elif kind == "production_texture":
        from production_art import import_module
        import_module(repo, selection, module["id"])
    elif kind == "data_table":
        runpy.run_path(str(repo / "tools/import_equipment_catalog.py"))["prepare_equipment_catalog"](repo)
    elif kind == "map":
        for row in selection["required"]:
            if row["module"] == module["id"]:
                prepare_map(row["package"])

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
stamp.parent.mkdir(parents=True, exist_ok=True)
temp = stamp.with_suffix(".tmp")
temp.write_text(json.dumps({"validated": validated, "complete": selection["complete"],
                            "modules": [m["id"] for m in selection["modules"]]}, indent=2), encoding="utf-8")
temp.replace(stamp)
unreal.log("MG content prepared: {} native packages; runtime playtest still required.".format(len(validated)))
