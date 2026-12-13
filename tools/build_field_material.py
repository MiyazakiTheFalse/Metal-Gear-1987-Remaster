"""Run in Unreal Editor's Python environment. Existing artist assets are preserved."""
import unreal

path = "/Game/Foundry"
name = "M_FieldSurface"


def build():
    assets = unreal.EditorAssetLibrary
    package = path + "/" + name
    if assets.does_asset_exist(package):
        if not isinstance(assets.load_asset(package), unreal.MaterialInterface):
            raise RuntimeError("Expected a material at " + package)
        unreal.log("Preserving existing " + package)
        return
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, path, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Unable to create " + package)
    editor = unreal.MaterialEditingLibrary
    vertex = editor.create_material_expression(material, unreal.MaterialExpressionVertexColor, -400, 0)
    # RGB is already linear. Alpha carries roughness, never opacity.
    for pin, prop in [("", unreal.MaterialProperty.MP_BASE_COLOR),
                      ("A", unreal.MaterialProperty.MP_ROUGHNESS)]:
        if not editor.connect_material_property(vertex, pin, prop):
            raise RuntimeError("Failed to connect vertex channel " + str(prop))
    editor.recompile_material(material)
    if not assets.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError("Unable to save " + package)
    unreal.log("Saved " + package)


build()
