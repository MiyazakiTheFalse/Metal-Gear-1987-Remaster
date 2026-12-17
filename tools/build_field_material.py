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


def build_coastal():
    """Separate environment PBR material; do not alter existing character material."""
    package = path + "/M_CoastalSurface"
    assets = unreal.EditorAssetLibrary
    if assets.does_asset_exist(package):
        if not isinstance(assets.load_asset(package), unreal.MaterialInterface):
            raise RuntimeError("Expected material: " + package)
        unreal.log("Preserving existing " + package)
        return
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_CoastalSurface", path, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Unable to create " + package)
    ed = unreal.MaterialEditingLibrary
    def node(kind, x, y):
        return ed.create_material_expression(material, getattr(unreal, "MaterialExpression"+kind), x, y)
    def connect(src, dest, pin, output=""):
        if not ed.connect_material_expressions(src, output, dest, pin):
            raise RuntimeError("Coastal material connection failed: " + pin)
    def prop(src, p):
        if not ed.connect_material_property(src, "", p):
            raise RuntimeError("Coastal material output failed: " + str(p))
    def scalar(name, value, x, y):
        n=node("ScalarParameter",x,y)
        n.set_editor_property("parameter_name",name)
        n.set_editor_property("default_value",value)
        return n
    def binary(kind, a,b,x,y):
        n=node(kind,x,y);connect(a,n,"A");connect(b,n,"B");return n
    tint=node("VectorParameter",-900,0)
    tint.set_editor_property("parameter_name","Color")
    tint.set_editor_property("default_value",unreal.LinearColor(.2,.28,.25,1))
    rough=scalar("Roughness",.7,-900,220)
    metal=scalar("Metallic",0,-900,340)
    variation=scalar("Variation",.12,-900,460)
    flow=scalar("Flow",0,-900,580)
    emission=scalar("Emission",0,-900,700)
    # Two inexpensive world-position waves break flat cube colour, anchored
    # across neighbouring instances. Time only affects the water finish.
    pos=node("WorldPosition",-1600,0)
    time=node("Time",-1600,450)
    phase=binary("Multiply",time,flow,-1350,450)
    def wave(direction,y):
        axis=node("Constant3Vector",-1600,y)
        axis.set_editor_property("constant",unreal.LinearColor(*direction,1))
        dot=binary("DotProduct",pos,axis,-1350,y)
        shifted=binary("Add",dot,phase,-1100,y)
        sine=node("Sine",-900,y)
        connect(shifted,sine,"Input")
        return sine
    a=wave((.007,.013,.004),-500)
    b=wave((.021,-.017,.012),-230)
    mix=binary("Multiply",a,b,-660,-360)
    modulation=binary("Multiply",mix,variation,-440,-240)
    one=node("Constant",-440,-420)
    one.set_editor_property("r",1.)
    weight=binary("Add",one,modulation,-230,-240)
    color=binary("Multiply",tint,weight,0,0)
    glow=binary("Multiply",tint,emission,0,650)
    prop(color,unreal.MaterialProperty.MP_BASE_COLOR)
    prop(rough,unreal.MaterialProperty.MP_ROUGHNESS)
    prop(metal,unreal.MaterialProperty.MP_METALLIC)
    prop(glow,unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ed.recompile_material(material)
    if not assets.save_loaded_asset(material,only_if_is_dirty=False):
        raise RuntimeError("Unable to save " + package)
    unreal.log("Saved " + package)


build_coastal()
