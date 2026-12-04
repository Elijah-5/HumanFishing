"""Import compact shared fixtures and create ordinary, inexpensive floor shaders."""
from pathlib import Path
import unreal

project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/EnvironmentPolish/Procedural'
root='/Game/HumanFishing/EnvironmentPolish';gallery='/Game/HumanFishing/Gallery'
tools=unreal.AssetToolsHelpers.get_asset_tools();assets=unreal.EditorAssetLibrary;ml=unreal.MaterialEditingLibrary
def perform(file,path,name,options=None):
    task=unreal.AssetImportTask();task.filename=str(file);task.destination_path=path;task.destination_name=name
    task.automated=True;task.replace_existing=True;task.save=True
    if file.suffix=='.png':task.factory=unreal.TextureFactory()
    if options:task.options=options
    tools.import_asset_tasks([task]);obj=unreal.load_asset(path+'/'+name);assert obj,name;return obj
def node(m,cls,**values):
    n=ml.create_material_expression(m,cls)
    for key,value in values.items():n.set_editor_property(key,value)
    return n
def scalar(m,x):return node(m,unreal.MaterialExpressionConstant,r=x)
def color(m,c):return node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(*c,1))
def link(a,b,pin,channel=''):assert ml.connect_material_expressions(a,channel,b,pin)
def mul(m,a,b):
    n=node(m,unreal.MaterialExpressionMultiply);link(a,n,'A');link(b,n,'B');return n
def material(path,name):
    m=unreal.load_asset(path+'/'+name) or tools.create_asset(name,path,unreal.Material,unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m);return m
def save(m):ml.recompile_material(m);assets.save_loaded_asset(m);return m
def matte(path,name,rgb,emission=0):
    m=material(path,name);c=color(m,rgb)
    ml.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(scalar(m,.85),'',unreal.MaterialProperty.MP_ROUGHNESS)
    if emission:ml.connect_material_property(mul(m,c,scalar(m,emission)),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return save(m)
frame=matte(root,'M_FixtureBrass',(.35,.22,.075))
glow=matte(root,'M_FixtureGlowWarm',(1.,.69,.28),3.)
pearl=matte(gallery,'M_GalleryPearlLight',(1.,.83,.55),2.)
matte(gallery,'M_GalleryPlinth',(.57,.55,.45))
mask=perform(source/'T_CausticMask.png',root,'T_CausticMask');mask.set_editor_property('srgb',False)
mask.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS);mask.set_editor_property('max_texture_size',256);assets.save_loaded_asset(mask)
for path,name,rgb,scale,strength in [(root,'M_OceanSandCaustic',(.28,.40,.33),.0028,.16),
        (gallery,'M_GalleryAisleStone',(.50,.56,.51),.004,.10)]:
    m=material(path,name)
    position=node(m,unreal.MaterialExpressionWorldPosition)
    xy=node(m,unreal.MaterialExpressionComponentMask,r=True,g=True,b=False,a=False);link(position,xy,'')
    uv=mul(m,xy,scalar(m,scale));pan=node(m,unreal.MaterialExpressionPanner,speed_x=.015,speed_y=.009);link(uv,pan,'Coordinate')
    tex=node(m,unreal.MaterialExpressionTextureSample,texture=mask,sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS);link(pan,tex,'UVs')
    ridge=node(m,unreal.MaterialExpressionMultiply);link(tex,ridge,'A','R');link(scalar(m,strength),ridge,'B')
    gain=node(m,unreal.MaterialExpressionAdd);link(scalar(m,1),gain,'A');link(ridge,gain,'B')
    ml.connect_material_property(mul(m,color(m,rgb),gain),'',unreal.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(mul(m,color(m,rgb),mul(m,ridge,scalar(m,.3))),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.connect_material_property(scalar(m,.85),'',unreal.MaterialProperty.MP_ROUGHNESS);save(m)
for name,path in [('SM_HarborLantern',root),('SM_GalleryRoofGlass',gallery)]:
    options=unreal.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;options.import_as_skeletal=False
    options.import_materials=False;options.import_textures=False
    options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.auto_generate_collision=False
    options.static_mesh_import_data.convert_scene_unit=True;options.static_mesh_import_data.generate_lightmap_u_vs=False
    mesh=perform(source/(name+'.fbx'),path,name,options)
    for i,slot in enumerate(mesh.static_materials):
        mesh.set_material(i,unreal.load_asset(gallery+'/M_GalleryGlass') if 'Glass' in name else glow if 'Glow' in str(slot.material_slot_name) else frame)
    mesh.set_editor_property('support_ray_tracing',False);mesh.set_editor_property('generate_mesh_distance_field',False)
    assets.save_loaded_asset(mesh)
unreal.log('HF_ATMOSPHERE_FIXTURES_IMPORTED')
