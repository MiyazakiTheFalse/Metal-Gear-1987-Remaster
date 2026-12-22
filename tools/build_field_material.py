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


def build_coastal(detail=None):
    """Separate environment PBR material; do not alter existing character material."""
    name = {"concrete": "M_ConcreteDetailV1", "steel": "M_SteelDetailV1", None: "M_CoastalSurface"}[detail]
    package = path + "/" + name
    assets = unreal.EditorAssetLibrary
    if assets.does_asset_exist(package):
        if not isinstance(assets.load_asset(package), unreal.MaterialInterface):
            raise RuntimeError("Expected material: " + package)
        unreal.log("Preserving existing " + package)
        return
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, path, unreal.Material, unreal.MaterialFactoryNew())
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
    if detail:
        # Original generated albedo: world-space triplanar mapping keeps scale
        # consistent across the existing floor, wall and prop instances.
        # RGB only; never modifies normals, displacement, opacity, collision,
        # material evidence/footsteps, light emission or simulation.
        source=assets.load_asset(path + {"concrete": "/concrete_albedo_v1", "steel": "/steel_albedo_v1"}[detail])
        if not isinstance(source,unreal.Texture2D):
            raise RuntimeError("Missing verified surface source texture: " + detail)
        scale=node("Constant",-1600,850)
        scale.set_editor_property("r",.01) # one metre per texture tile
        coords=binary("Multiply",pos,scale,-1350,850)
        normal=node("PixelNormalWS",-1600,1050)
        weight_vectors=binary("Multiply",normal,normal,-1350,1050)
        def mask(src,channels,x,y):
            n=node("ComponentMask",x,y)
            for channel in "rgba":
                n.set_editor_property(channel,channel in channels)
            connect(src,n,"Input")
            return n
        weighted=[]
        for ix,(uv,axis) in enumerate((("gb","r"),("rb","g"),("rg","b"))):
            y=900+ix*260
            sample=node("TextureSample",-850,y)
            sample.set_editor_property("texture",source)
            connect(mask(coords,uv,-1100,y),sample,"UVs")
            luminance=node("Constant3Vector",-850,y+100)
            luminance.set_editor_property("constant",unreal.LinearColor(.2126,.7152,.0722,1))
            value=binary("DotProduct",sample,luminance,-620,y)
            weighted.append(binary("Multiply",value,mask(weight_vectors,axis,-1100,y+110),-400,y))
        total=binary("Add",binary("Add",weighted[0],weighted[1],-200,950),weighted[2],0,1100)
        # Preserve authored palette and physical properties: concrete [0.85, 1.25],
        # steel [0.90, 1.12] for source samples in [0,1]. No wear-based affordance.
        amount=node("Constant",0,1300);amount.set_editor_property("r",.4 if detail=="concrete" else 1.3)
        bias=node("Constant",0,1400);bias.set_editor_property("r",.85 if detail=="concrete" else .766)
        modulation=binary("Add",bias,binary("Multiply",total,amount,200,1100),400,1100)
        if detail=="steel":
            # Centre on measured neutral albedo (~0.18 linear), with deliberate
            # gain for fine scuffs. Cap extremes to keep route contrast intact.
            lo=node("Constant",400,1280);lo.set_editor_property("r",.90)
            hi=node("Constant",400,1380);hi.set_editor_property("r",1.12)
            modulation=binary("Min",binary("Max",modulation,lo,600,1100),hi,800,1100)
        color=binary("Multiply",color,modulation,1000 if detail=="steel" else 600,0)
    prop(color,unreal.MaterialProperty.MP_BASE_COLOR)
    prop(rough,unreal.MaterialProperty.MP_ROUGHNESS)
    prop(metal,unreal.MaterialProperty.MP_METALLIC)
    prop(glow,unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ed.recompile_material(material)
    if not assets.save_loaded_asset(material,only_if_is_dirty=False):
        raise RuntimeError("Unable to save " + package)
    unreal.log("Saved " + package)


build_coastal()
build_coastal(detail="concrete")
build_coastal(detail="steel")


def build_console_housing():
    """UV-anchored neutral detail; independent of world position or gameplay."""
    name="M_ConsoleHousingV1"
    package=path+"/"+name
    assets=unreal.EditorAssetLibrary
    if assets.does_asset_exist(package):
        if not isinstance(assets.load_asset(package),unreal.MaterialInterface):
            raise RuntimeError("Expected material: "+package)
        return
    texture=assets.load_asset(path+"/steel_albedo_v1")
    if not isinstance(texture,unreal.Texture2D):
        raise RuntimeError("Missing steel source for console housing")
    material=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,path,unreal.Material,unreal.MaterialFactoryNew())
    if not material:raise RuntimeError("Unable to create "+package)
    ed=unreal.MaterialEditingLibrary
    def node(kind,x,y):
        return ed.create_material_expression(material,getattr(unreal,"MaterialExpression"+kind),x,y)
    def binary(kind,a,b,x,y):
        n=node(kind,x,y)
        for src,pin in ((a,"A"),(b,"B")):
            if not ed.connect_material_expressions(src,"",n,pin):raise RuntimeError("Console surface pin: "+pin)
        return n
    def constant(value,x,y):
        n=node("Constant",x,y);n.set_editor_property("r",value);return n
    def scalar(name,value,x,y):
        n=node("ScalarParameter",x,y);n.set_editor_property("parameter_name",name);n.set_editor_property("default_value",value);return n
    def output(n,p):
        if not ed.connect_material_property(n,"",p):raise RuntimeError("Console surface output: "+str(p))
    tint=node("VectorParameter",-700,0)
    tint.set_editor_property("parameter_name","Color")
    tint.set_editor_property("default_value",unreal.LinearColor(.08,.1,.12,1))
    sample=node("TextureSample",-1000,200)
    sample.set_editor_property("texture",texture) # UV0; texture stays on the prop
    luma=node("Constant3Vector",-1000,400)
    luma.set_editor_property("constant",unreal.LinearColor(.2126,.7152,.0722,1))
    value=binary("DotProduct",sample,luma,-760,240)
    detail=binary("Add",constant(.766,-760,480),binary("Multiply",value,constant(1.3,-760,600),-560,240),-360,240)
    detail=binary("Min",binary("Max",detail,constant(.90,-360,460),-140,200),constant(1.12,-140,460),60,200)
    output(binary("Multiply",tint,detail,280,20),unreal.MaterialProperty.MP_BASE_COLOR)
    output(scalar("Roughness",.6,0,580),unreal.MaterialProperty.MP_ROUGHNESS)
    output(scalar("Metallic",.3,0,720),unreal.MaterialProperty.MP_METALLIC)
    ed.recompile_material(material)
    if not assets.save_loaded_asset(material,only_if_is_dirty=False):raise RuntimeError("Unable to save "+package)


build_console_housing()


def build_field_detail(material_name, texture_name):
    """Versioned UV materials. Leave the artist and vertex-only fallback intact."""
    assets = unreal.EditorAssetLibrary
    package = path + "/" + material_name
    if assets.does_asset_exist(package):
        if not isinstance(assets.load_asset(package), unreal.MaterialInterface):
            raise RuntimeError("Expected a field surface material at " + package)
        unreal.log("Preserving existing " + package)
        return
    texture = assets.load_asset(path + "/" + texture_name)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError("Missing verified field texture " + texture_name)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        material_name, path, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Unable to create " + package)
    ed = unreal.MaterialEditingLibrary
    vertex = ed.create_material_expression(material, unreal.MaterialExpressionVertexColor, -610, 40)
    sample = ed.create_material_expression(material, unreal.MaterialExpressionTextureSample, -610, -280)
    sample.set_editor_property("texture", texture)
    tint = ed.create_material_expression(material, unreal.MaterialExpressionMultiply, -240, -100)
    if not (ed.connect_material_expressions(sample, "", tint, "A")
            and ed.connect_material_expressions(vertex, "", tint, "B")
            and ed.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
            and ed.connect_material_property(vertex, "A", unreal.MaterialProperty.MP_ROUGHNESS)):
        raise RuntimeError("Field material connection failed at " + package)
    ed.recompile_material(material)
    if not assets.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError("Cannot save " + package)


build_field_detail("M_FieldPortraitV1", "portraits_v1")
build_field_detail("M_FieldTextileV1", "ripstop_v1")
