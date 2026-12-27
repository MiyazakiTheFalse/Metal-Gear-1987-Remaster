"""Source-owned PBR graph preparation, run only inside Unreal Editor."""
import json
from pathlib import Path

import unreal
from generate_surface_pbr import SURFACES, VERSION, generate, normal_name, orm_name

TEXTURE_ROOT = "/Game/ProductionArt/Textures"
MATERIAL_ROOT = "/Game/ProductionArt/Materials"
assets = unreal.EditorAssetLibrary
editor = unreal.MaterialEditingLibrary


def save(asset, package):
    if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Cannot save " + package)


def import_texture(source):
    package = TEXTURE_ROOT + "/" + source.stem
    if not assets.does_asset_exist(package):
        task = unreal.AssetImportTask()
        for key, value in {"filename": str(source), "destination_path": TEXTURE_ROOT,
                           "automated": True, "replace_existing": False, "save": True}.items():
            task.set_editor_property(key, value)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return assets.load_asset(package)


def configure_texture(image, name, kind):
    if not isinstance(image, unreal.Texture2D):
        raise RuntimeError("Missing or incompatible surface texture: " + name)
    compression = {"colour": unreal.TextureCompressionSettings.TC_DEFAULT,
                   "normal": unreal.TextureCompressionSettings.TC_NORMALMAP,
                   "orm": unreal.TextureCompressionSettings.TC_MASKS}[kind]
    address = unreal.TextureAddress.TA_MIRROR if kind == "colour" else unreal.TextureAddress.TA_WRAP
    settings = {"compression_settings": compression, "srgb": kind == "colour",
                "address_x": address, "address_y": address,
                "compression_no_alpha": True, "virtual_texture_streaming": False,
                "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP,
                "never_stream": False}
    if kind == "normal":
        settings["flip_green_channel"] = False
    changed = False
    for key, value in settings.items():
        if image.get_editor_property(key) != value:
            image.set_editor_property(key, value)
            changed = True
    if changed:
        save(image, TEXTURE_ROOT + "/" + name)
    return image


def prepare(repo, project):
    stamp = project / "Saved" / "SurfacePreparation.json"
    if stamp.exists():
        stamp.unlink()
    # Preserve all existing PNG package paths, including unrelated title/portrait art.
    for source in sorted((repo / "assets" / "production_art").glob("*.png")):
        if not isinstance(import_texture(source), unreal.Texture2D):
            unreal.log_warning("Recovered texture import failed: " + source.stem)
    colour_names = {row[0] for row in SURFACES.values()}
    textures = {name: configure_texture(assets.load_asset(TEXTURE_ROOT + "/" + name), name, "colour")
                for name in sorted(colour_names)}
    generated = generate(project / "Saved" / "PBRSource")
    for name, record in generated.items():
        textures[name] = configure_texture(import_texture(Path(record["path"])), name, record["kind"])
    # All required textures are present before rebuilding any material graph.
    report = []
    for name in [*SURFACES, "M_Solid", "M_PracticalLamp"]:
        package = MATERIAL_ROOT + "/" + name
        if assets.does_asset_exist(package):
            material = assets.load_asset(package)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, MATERIAL_ROOT, unreal.Material, unreal.MaterialFactoryNew())
        if not isinstance(material, unreal.Material):
            raise RuntimeError("Incorrect surface asset type: " + package)
        # Only the named, source-owned runtime material packages are rebuilt.
        editor.delete_all_material_expressions(material)
        material.set_editor_property("tangent_space_normal", True)
        def node(cls, x, y, **properties):
            expression = editor.create_material_expression(material, cls, x, y)
            if not expression:
                raise RuntimeError("Cannot create expression: " + package)
            for key, value in properties.items():
                if value is not None:
                    expression.set_editor_property(key, value)
            return expression
        def wire(src, output, dst, input_name):
            # Pin labels can differ between engine minor releases.
            input_names = input_name if isinstance(input_name, tuple) else (input_name,)
            for label in input_names:
                if editor.connect_material_expressions(src, output, dst, label):
                    return
            raise RuntimeError(f"Cannot wire {package}: {output} -> {input_names}")
        def output(src, pin, prop):
            if not editor.connect_material_property(src, pin, prop):
                raise RuntimeError(f"Cannot connect {package}: {prop}")
        tint = node(unreal.MaterialExpressionVectorParameter, -500, -200,
                    parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
        texture_names = []
        if name in ("M_Solid", "M_PracticalLamp"):
            output(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
            for constant, prop in ((.82, unreal.MaterialProperty.MP_ROUGHNESS),
                                   (0, unreal.MaterialProperty.MP_METALLIC)):
                output(node(unreal.MaterialExpressionConstant, -250, 100, r=constant), "", prop)
            if name == "M_PracticalLamp":
                strength = node(unreal.MaterialExpressionScalarParameter, -500, 200,
                                parameter_name="EmissionStrength", default_value=3.5)
                emit = node(unreal.MaterialExpressionMultiply, -220, 260)
                wire(tint, "RGB", emit, "A")
                wire(strength, "", emit, "B")
                output(emit, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        else:
            albedo, family, _, _, tiling = SURFACES[name]
            texture_names = [albedo, normal_name(family), orm_name(name)]
            # Shared local UVs: per-instance metres, with a safe default for non-ISM meshes.
            # No world-space texture swimming and no triplanar nine-sample shader.
            uv = node(unreal.MaterialExpressionTextureCoordinate, -1050, 0)
            repeats = node(unreal.MaterialExpressionScalarParameter, -1050, 180,
                           parameter_name="UVTiling", default_value=tiling)
            multiplier = repeats
            if name != "M_Ripstop":
                scale = node(unreal.MaterialExpressionPerInstanceCustomData, -1350, 340,
                             data_index=0, const_default_value=1.0)
                interpolator = node(unreal.MaterialExpressionVertexInterpolator, -1150, 340)
                wire(scale, "", interpolator, ("Input", ""))
                lower = node(unreal.MaterialExpressionConstant, -1150, 475, r=.125)
                floor = node(unreal.MaterialExpressionMax, -940, 340)
                wire(interpolator, "", floor, "A")
                wire(lower, "", floor, "B")
                multiplier = node(unreal.MaterialExpressionMultiply, -735, 200)
                wire(repeats, "", multiplier, "A")
                wire(floor, "", multiplier, "B")
            coordinates = node(unreal.MaterialExpressionMultiply, -525, 50)
            wire(uv, "", coordinates, "A")
            wire(multiplier, "", coordinates, "B")
            def sample(texture, sampler, y):
                expression = node(unreal.MaterialExpressionTextureSample, -280, y,
                                  texture=textures[texture], sampler_type=sampler)
                wire(coordinates, "", expression, ("UVs", "Coordinates"))
                return expression
            colour = sample(albedo, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -250)
            normal = sample(normal_name(family), unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 75)
            orm = sample(orm_name(name), unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, 400)
            base = node(unreal.MaterialExpressionMultiply, 30, -200)
            wire(tint, "", base, "A")
            wire(colour, "RGB", base, "B")
            output(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
            output(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
            output(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
            output(orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)
            output(orm, "B", unreal.MaterialProperty.MP_METALLIC)
        editor.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        editor.recompile_material(material)
        save(material, package)
        report.append({"package": package, "texture": texture_names[0] if texture_names else None,
                       "textures": texture_names, "texture_samples": len(texture_names),
                       "graph_rebuilt": True, "shader_verified": False})
    stamp.write_text(json.dumps(report, indent=2), encoding="utf-8")
    (project / "Saved" / "PBRSource" / "manifest.json").write_text(
        json.dumps({"version": VERSION, "generated": generated}, indent=2), encoding="utf-8")
    unreal.log(f"MG_PBR prepared {len(report)} surface graphs with {len(generated)} shared data maps; "
               "native shader verification remains required.")
