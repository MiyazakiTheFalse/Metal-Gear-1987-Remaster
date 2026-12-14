"""Run in full UE5.7 Editor, not in game or plain Python. Idempotent native asset preparation."""
import json
import runpy
from pathlib import Path
import unreal

project = Path(unreal.Paths.project_dir()).resolve()
repo = project.parents[1]
manifest = json.loads((project / "Content" / "ContentManifest.json").read_text(encoding="utf-8"))
assets = unreal.EditorAssetLibrary
stamp = project / "Saved" / "ContentPreparation.json"
if stamp.exists():
    stamp.unlink()
for relative in ("tools/build_field_material.py", "tools/import_surveillance_audio.py",
                 "unreal/MGRemaster/Python/import_greybox_assets.py"):
    runpy.run_path(str(repo / relative), run_name="__main__")
level_path = "/Game/Maps/OuterHeavenTest"
subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
map_file = project / "Content" / "Maps" / "OuterHeavenTest.umap"
if not map_file.is_file():
    assets.make_directory("/Game/Maps")
    if not subsystem.new_level(level_path, False):
        raise RuntimeError("Could not create native test map")
    if not subsystem.save_current_level():
        raise RuntimeError("Could not save native test map")
validated = []
for row in manifest["required"]:
    package = row["package"]
    if row["type"] == "World":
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
    validated.append({"package": package, "bytes": file.stat().st_size})
stamp.parent.mkdir(parents=True, exist_ok=True)
stamp.write_text(json.dumps({"validated": validated}, indent=2), encoding="utf-8")
unreal.log("MG content prepared: {} native packages; runtime playtest still required.".format(len(validated)))
