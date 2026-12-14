"""Unreal Editor Python import. Preserve hand-authored replacements."""
from pathlib import Path
import unreal
root = Path(__file__).resolve().parents[1] / "build" / "feedback_wav"
names = ("camera_warn","camera_alarm","camera_jam","boss_aim","boss_strike","boss_recover","boss_wide_aim","boss_wide_strike","boss_search","boss_reposition","boss_hit","boss_defeat")
for name in names:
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
