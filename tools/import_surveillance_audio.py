"""Unreal Editor Python import. Preserve hand-authored replacements."""
from pathlib import Path
import json
import unreal
root = Path(__file__).resolve().parents[1] / "build" / "feedback_wav"
manifest = json.loads((root.parents[1] / "unreal" / "MGRemaster" / "Content" / "ContentManifest.json").read_text(encoding="utf-8"))
names = tuple(r["package"].rsplit("/", 1)[-1] for r in manifest["required"] if r["type"] == "SoundWave")
def import_cues(selected=None):
    selected = names if selected is None else selected
    if not set(selected) <= set(names) or len(set(selected)) != len(selected):
        raise ValueError("Unknown or duplicate feedback import")
    for name in selected:
        package = "/Game/Feedback/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(package):
            if not isinstance(unreal.EditorAssetLibrary.load_asset(package), unreal.SoundWave):
                raise RuntimeError("Expected sound wave: "+package)
            continue
        wav = root / (name + ".wav")
        if not wav.is_file():
            raise RuntimeError("Missing generated cue: "+str(wav))
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(wav))
        task.set_editor_property("destination_path", "/Game/Feedback")
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        if not unreal.EditorAssetLibrary.does_asset_exist(package):
            raise RuntimeError("Import failed: "+package)
        unreal.log("Imported "+package)

if __name__ == "__main__":
    import_cues()
