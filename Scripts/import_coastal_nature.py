"""Import selected CC0 foliage/rocks and inexpensive stylized sky/water surfaces."""
from pathlib import Path
import json
import unreal
project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/EnvironmentPolish'
root='/Game/HumanFishing/EnvironmentPolish';tools=unreal.AssetToolsHelpers.get_asset_tools()
assets=unreal.EditorAssetLibrary;ml=unreal.MaterialEditingLibrary
info=json.loads((source/'KenneyNature/manifest.json').read_text())
for item in info['selected']+[{'source':'FacetedCoastWater'},{'source':'PromenadeDeck'},{'source':'MoonCourt'}]:
    name=item['source']; water=name=='FacetedCoastWater'
    procedural=name in ['FacetedCoastWater','PromenadeDeck','MoonCourt']
    if name in ['rock_tallB','cliff_cave_rock']: continue
    file=source/('Procedural/SM_'+name+'.fbx' if procedural else 'KenneyNature/'+name+'.fbx')
    path=root if procedural else root+'/Nature'
    options=unreal.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    options.import_as_skeletal=False;options.import_materials=not procedural;options.import_textures=False
    data=options.static_mesh_import_data;data.combine_meshes=True;data.auto_generate_collision=False
    data.generate_lightmap_u_vs=False;data.convert_scene_unit=True
    data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
    task=unreal.AssetImportTask();task.filename=str(file);task.destination_path=path
    task.destination_name='SM_'+(name if procedural else 'Nature_'+name)
    task.automated=True;task.replace_existing=True;task.save=True;task.options=options
    tools.import_asset_tasks([task]);mesh=unreal.load_asset(path+'/'+task.destination_name);assert mesh
    mesh.set_editor_property('support_ray_tracing',False);mesh.set_editor_property('generate_mesh_distance_field',False)
    assets.save_loaded_asset(mesh)

def mat(name):
    m=unreal.load_asset(root+'/'+name)
    if not m:m=tools.create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    return m
def node(m,kind,**props):
    n=ml.create_material_expression(m,kind)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def scalar(m,v):return node(m,unreal.MaterialExpressionConstant,r=v)
def color(m,v):return node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(*v,1))
def connect(a,out,b,pin):assert ml.connect_material_expressions(a,out,b,pin),(a.get_class().get_name(),out,b.get_class().get_name(),pin)
def finish(m):ml.recompile_material(m);assets.save_loaded_asset(m)
for name,horizon,zenith in [('M_CoveSky',(.43,.66,.78),(.045,.24,.56)),
                            ('M_MoonSky',(.035,.060,.15),(.006,.012,.055))]:
    m=mat(name);m.set_editor_property('two_sided',True);m.set_editor_property('is_sky',True)
    v=node(m,unreal.MaterialExpressionCameraVectorWS)
    z=node(m,unreal.MaterialExpressionComponentMask,r=False,g=False,b=True,a=False);connect(v,'',z,'')
    height=node(m,unreal.MaterialExpressionAbs);connect(z,'',height,'')
    gain=node(m,unreal.MaterialExpressionMultiply);connect(height,'',gain,'A');connect(scalar(m,3),'',gain,'B')
    alpha=node(m,unreal.MaterialExpressionSaturate);connect(gain,'',alpha,'')
    mix=node(m,unreal.MaterialExpressionLinearInterpolate)
    connect(color(m,horizon),'',mix,'A');connect(color(m,zenith),'',mix,'B');connect(alpha,'',mix,'Alpha')
    ml.connect_material_property(mix,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);finish(m)
water=mat('M_FacetedCoastWater');water.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
water.set_editor_property('two_sided',True)
vertices=node(water,unreal.MaterialExpressionVertexColor)
assert ml.connect_material_property(vertices,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
ml.connect_material_property(scalar(water,.7),'',unreal.MaterialProperty.MP_OPACITY)
position=node(water,unreal.MaterialExpressionWorldPosition)
dot=node(water,unreal.MaterialExpressionDotProduct);connect(position,'',dot,'A');connect(color(water,(.002,.0015,0)),'',dot,'B')
t=node(water,unreal.MaterialExpressionTime)
slow=node(water,unreal.MaterialExpressionMultiply);connect(t,'',slow,'A');connect(scalar(water,.2),'',slow,'B')
phase=node(water,unreal.MaterialExpressionAdd);connect(dot,'',phase,'A');connect(slow,'',phase,'B')
wave=node(water,unreal.MaterialExpressionSine);connect(phase,'',wave,'')
strength=node(water,unreal.MaterialExpressionMultiply);connect(wave,'',strength,'A');connect(scalar(water,.05),'',strength,'B')
brightness=node(water,unreal.MaterialExpressionAdd);connect(strength,'',brightness,'A');connect(scalar(water,.95),'',brightness,'B')
moving=node(water,unreal.MaterialExpressionMultiply);connect(vertices,'',moving,'A');connect(brightness,'',moving,'B')
ml.connect_material_property(moving,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);finish(water)
for name,rgb in [('M_FarCoastWater',(.033,.361,.342)),('M_MoonDisc',(.7,.78,1.))]:
    m=mat(name);ml.connect_material_property(color(m,rgb),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);finish(m)
for path in assets.list_assets(root+'/Nature',recursive=True,include_folder=False):
    m=unreal.load_asset(path)
    if isinstance(m,unreal.Material):
        m.set_editor_property('two_sided',True)
        rough=ml.create_material_expression(m,unreal.MaterialExpressionConstant);rough.set_editor_property('r',.85)
        ml.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
        zero=ml.create_material_expression(m,unreal.MaterialExpressionConstant);zero.set_editor_property('r',0.)
        ml.connect_material_property(zero,'',unreal.MaterialProperty.MP_METALLIC);finish(m)
assets.save_directory(root,only_if_is_dirty=True,recursive=True)
for unused in ['rock_tallB','cliff_cave_rock']:
    path=root+'/Nature/SM_Nature_'+unused
    if assets.does_asset_exist(path):assets.delete_asset(path)
# Assign explicit palette materials: legacy FBX reimport can retain default
# material slots instead of creating the colors from the glTF source.
def matte(name,rgb,glow=0):
    path=root+'/Nature/'+name;m=unreal.load_asset(path)
    if m:return m
    m=tools.create_asset(name,root+'/Nature',unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('two_sided',True)
    ml.connect_material_property(color(m,rgb),'',unreal.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(scalar(m,.85),'',unreal.MaterialProperty.MP_ROUGHNESS)
    if glow:ml.connect_material_property(color(m,tuple(v*glow for v in rgb)),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m);return m
palette={'leaf':matte('M_NatureLeaf',(.16,.34,.065)),'wood':matte('M_NatureBark',(.30,.16,.055)),
         'purple':matte('M_NaturePurple',(.43,.14,.58)),'gold':matte('M_NatureGold',(.7,.48,.12)),
         'white':matte('M_NatureWhite',(.78,.78,.70)),
         'rock':matte('M_NatureRock',(.48,.44,.35)),'ivory':matte('M_CourtIvory',(.46,.46,.59)),
         'rim':matte('M_CourtRim',(.30,.34,.48)),'inlay':matte('M_CourtInlay',(.66,.48,.19),.25)}
for item in info['selected']:
    mesh=unreal.load_asset(root+'/Nature/SM_Nature_'+item['source'])
    if not mesh:continue
    for i,slot in enumerate(mesh.static_materials):
        label=str(slot.material_slot_name).lower()
        if not any(s in label for s in ['leaf','grass','wood','bark','purple','white','dirt','yellow']):
            label=item['materials'][min(i,len(item['materials'])-1)].lower()
        key='leaf' if any(s in label for s in ['leaf','grass','stem']) else 'wood' if any(s in label for s in ['wood','bark']) else 'white' if 'white' in label else 'purple' if any(s in label for s in ['purple','flower','petal']) else 'gold' if any(s in label for s in ['yellow','center']) else 'rock'
        mesh.set_material(i,palette[key])
        unreal.log('HF_NATURE_BIND '+item['source']+' '+str(i)+' '+label+' -> '+key)
    assets.save_loaded_asset(mesh)
court=unreal.load_asset(root+'/SM_MoonCourt')
for i,slot in enumerate(court.static_materials):
    label=str(slot.material_slot_name).lower()
    court.set_material(i,palette['inlay' if 'gold' in label else 'rim' if 'rim' in label else 'ivory'])
assets.save_loaded_asset(court)
unreal.log('HF_COAST_NATURE_IMPORT_COMPLETE')
