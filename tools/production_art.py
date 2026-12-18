"""Versioned original production-art candidates. Source validation also runs without UE."""
import hashlib
import json
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
LEDGER = "data/production_art_sources.json"
SOURCE = "assets/production_art"


def validate_sources(root=ROOT, selection=None):
    root = Path(root)
    ledger = json.loads((root / LEDGER).read_text(encoding="utf-8"))
    if ledger["schema"] != 1 or not ledger["provenance"].strip():
        raise ValueError("Missing art provenance")
    seen = set()
    result = []
    for row in ledger["assets"]:
        package = row["package"]
        file = row["file"]
        if (not re.fullmatch(r"/Game/(Title|Foundry)/[a-z0-9_]+", package)
                or not re.fullmatch(r"[a-z0-9_]+\.png", file)
                or package.rsplit("/", 1)[1] != Path(file).stem
                or package.casefold() in seen
                or not row["id"] or not row["role"] or not row["usage"]
                or row["sampling"] not in {"ui", "mirror"}):
            raise ValueError("Invalid source art record: " + package)
        seen.add(package.casefold())
        source = root / SOURCE / file
        png = source.read_bytes()
        if hashlib.sha256(png).hexdigest() != row["sha256"]:
            raise ValueError("Source art hash changed; use a new versioned path: " + file)
        if png[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR":
            raise ValueError("Invalid PNG header: " + file)
        width, height, depth, color, compression, filter_mode, interlace = struct.unpack(">IIBBBBB", png[16:29])
        if ((width, height, color) != (row["width"],row["height"],row["color_type"])
                or depth != 8 or color not in (2,6) or compression or filter_mode or interlace):
            raise ValueError("Texture format differs from contract: " + file)
        if row["sampling"] == "mirror" and (width != height or width & (width-1)):
            raise ValueError("World texture must be square power of two: " + file)
        result.append((row,source))
    if selection is not None:
        actual = {(row["package"],row["module"]) for row, _ in result}
        selected = {m["id"] for m in selection["modules"] if m["kind"] == "production_texture"}
        expected = {(row["package"],row["module"]) for row in selection["required"] if row["module"] in selected}
        if {(p,m) for p,m in actual if m in selected} != expected:
            raise ValueError("Source art does not close selected native texture catalogue")
    return result


def import_module(root, selection, module_id):
    import unreal
    assets = unreal.EditorAssetLibrary
    for row,source in validate_sources(root, selection):
        if row["module"] != module_id:
            continue
        package = row["package"]
        if assets.does_asset_exist(package):
            if not isinstance(assets.load_asset(package), unreal.Texture2D):
                raise RuntimeError("Wrong type at versioned art path: " + package)
            unreal.log("Preserving existing versioned artist asset " + package)
            continue
        dest,name = package.rsplit("/",1)
        assets.make_directory(dest)
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = dest
        task.destination_name = name
        task.automated = True
        task.replace_existing = False
        task.save = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        texture = assets.load_asset(package)
        if not isinstance(texture,unreal.Texture2D):
            raise RuntimeError("Art import missing Texture2D: " + package)
        texture.set_editor_property("srgb",True)
        if row["sampling"] == "mirror":
            # Mirror addressing avoids edge jumps without asserting true
            # seamless tile generation. Power-of-two source retains mips.
            texture.set_editor_property("address_x",unreal.TextureAddress.TA_MIRROR)
            texture.set_editor_property("address_y",unreal.TextureAddress.TA_MIRROR)
        else:
            texture.set_editor_property("lod_group",unreal.TextureGroup.TEXTUREGROUP_UI)
        if not assets.save_loaded_asset(texture,only_if_is_dirty=False):
            raise RuntimeError("Could not save art texture: " + package)
