"""Import approved Doctor art, cape wind material and legacy-compatible catalog entry."""
import json,shutil
from pathlib import Path
import unreal

project=Path(unreal.Paths.project_dir()).resolve()
source=project/'SourceArt/Elijah/DoctorGame'
root='/Game/HumanFishing/Fishing/Visitors/Doctor'
assets=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
backup=project/'Saved/DoctorReview/BeforeImport';backup.mkdir(parents=True,exist_ok=True)
for relative in ['Content/HumanFishing/UI/Backpack/DA_HumanFishingCatalog.uasset','Content/HumanFishing/Fishing/Art/SK_BeachHuman_Skeleton.uasset']:
    path=project/relative
    if path.exists() and not (backup/path.name).exists():shutil.copy2(path,backup/path.name)

def perform(file,name,options=None):
    task=unreal.AssetImportTask();task.filename=str(source/file);task.destination_path=root;task.destination_name=name
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False
    if options:task.options=options
    else:task.factory=unreal.TextureFactory()
    tools.import_asset_tasks([task]);obj=unreal.load_asset(root+'/'+name);assert obj,(name,task.imported_object_paths)
    return obj
textures={}
for name in ['Base','Normal','FacePaint','TorsoPaint','Portrait']:
    texture=perform('T_Doctor'+name+'.png','T_Doctor'+name)
    if name=='Normal':
        texture.set_editor_property('srgb',False)
        texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
        # The preview uses OpenGL tangent normals; Unreal expects the Y-flipped map.
        texture.set_editor_property('flip_green_channel',True)
    elif name=='Portrait':
        texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property('never_stream',True)
    else:
        texture.set_editor_property('srgb',True);texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
    assets.save_loaded_asset(texture,False);textures[name]=texture

material=unreal.load_asset(root+'/M_Doctor') or tools.create_asset('M_Doctor',root,unreal.Material,unreal.MaterialFactoryNew())
edit=unreal.MaterialEditingLibrary;edit.delete_all_material_expressions(material)
material.set_editor_property('two_sided',True)
def node(kind,x=0,y=0):return edit.create_material_expression(material,kind,x,y)
def connect(a,output,b,input):
    actual='UVs' if input=='Coordinates' else input
    ok=edit.connect_material_expressions(a,output,b,actual)
    # UE 5.2 leaves unary expression inputs unnamed in the graph.
    if not ok and input in ['Input','VectorInput']:ok=edit.connect_material_expressions(a,output,b,'')
    assert ok,(a,b,input)
def constant(value):
    n=node(unreal.MaterialExpressionConstant);n.set_editor_property('r',float(value));return n
def vector(value):
    n=node(unreal.MaterialExpressionConstant3Vector);n.set_editor_property('constant',unreal.LinearColor(*value,1));return n
def binary(kind,a,b):
    n=node(kind);connect(a,'',n,'A');connect(b,'',n,'B');return n
def multiply(a,b):return binary(unreal.MaterialExpressionMultiply,a,b)
def add(a,b):return binary(unreal.MaterialExpressionAdd,a,b)
def uv(index):
    n=node(unreal.MaterialExpressionTextureCoordinate);n.set_editor_property('coordinate_index',index);return n
def channel(n,output):
    mask=node(unreal.MaterialExpressionComponentMask)
    for c in ['r','g','b','a']:mask.set_editor_property(c,c==output.lower())
    connect(n,'',mask,'Input');return mask
def sample(name,coordinates=None):
    n=node(unreal.MaterialExpressionTextureSample);n.set_editor_property('texture',textures[name])
    if name=='Normal':n.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if coordinates:connect(coordinates,'',n,'Coordinates')
    return n
color=node(unreal.MaterialExpressionVertexColor)
base=sample('Base');face=sample('FacePaint',uv(1));torso_uv=uv(2);torso=sample('TorsoPaint',torso_uv)
face_mix=node(unreal.MaterialExpressionLinearInterpolate);connect(base,'RGB',face_mix,'A');connect(face,'RGB',face_mix,'B');connect(color,'G',face_mix,'Alpha')
torso_mix=node(unreal.MaterialExpressionLinearInterpolate);connect(face_mix,'',torso_mix,'A');connect(torso,'RGB',torso_mix,'B');connect(color,'B',torso_mix,'Alpha')
edit.connect_material_property(torso_mix,'',unreal.MaterialProperty.MP_BASE_COLOR)
normal=sample('Normal');normal_mix=node(unreal.MaterialExpressionLinearInterpolate)
connect(vector((0,0,1)),'',normal_mix,'A');connect(normal,'RGB',normal_mix,'B');connect(color,'R',normal_mix,'Alpha')
normalize=node(unreal.MaterialExpressionNormalize);connect(normal_mix,'',normalize,'VectorInput')
edit.connect_material_property(normalize,'',unreal.MaterialProperty.MP_NORMAL)
edit.connect_material_property(constant(.84),'',unreal.MaterialProperty.MP_ROUGHNESS)
edit.connect_material_property(constant(.15),'',unreal.MaterialProperty.MP_SPECULAR)
edit.connect_material_property(constant(0),'',unreal.MaterialProperty.MP_METALLIC)

# Time/normal based wind affects only alpha-painted free cape panels. UV phase
# moves with the garment; skin, hands, shoulders and held props have zero mask.
time=node(unreal.MaterialExpressionTime);time.set_editor_property('ignore_pause',False)
u=channel(torso_uv,'R');v=channel(torso_uv,'G')
phase=add(multiply(time,constant(.35)),add(multiply(u,constant(.35)),multiply(v,constant(.27))))
wave=node(unreal.MaterialExpressionSine);connect(phase,'',wave,'Input')
phase2=add(multiply(time,constant(.57)),add(multiply(v,constant(.5)),constant(.17)))
wave2=node(unreal.MaterialExpressionSine);connect(phase2,'',wave2,'Input')
motion=node(unreal.MaterialExpressionScalarParameter);motion.set_editor_property('parameter_name','CapeMotion');motion.set_editor_property('default_value',.75)
strength=node(unreal.MaterialExpressionMultiply);connect(color,'A',strength,'A');connect(motion,'',strength,'B')
vertex_normal=node(unreal.MaterialExpressionVertexNormalWS)
outward=multiply(vertex_normal,multiply(wave,constant(6.)))
vertical=multiply(vector((0,0,1)),multiply(wave2,constant(4.)))
offset=multiply(add(outward,vertical),strength)
assert unreal.HumanFishingEditorLibrary.connect_world_position_offset(material,offset)
edit.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
edit.recompile_material(material);assets.save_loaded_asset(material,False)

base_mesh=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman');skeleton=base_mesh.get_editor_property('skeleton')
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
options.import_as_skeletal=True;options.import_animations=False;options.create_physics_asset=False;options.import_materials=False;options.import_textures=False;options.skeleton=skeleton
# This file keeps the original Quaternius armature object transform, unlike
# the hand-authored Moonlit visitors. Applying their extra +90 turns him sideways.
data=options.skeletal_mesh_import_data;data.force_front_x_axis=False;data.convert_scene_unit=True;data.import_rotation=unreal.Rotator(yaw=0)
data.normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
existing=unreal.load_asset(root+'/SK_Doctor')
if existing:existing.get_editor_property('asset_import_data').set_editor_property('import_rotation',unreal.Rotator(yaw=0))
mesh=perform('SK_Doctor.fbx','SK_Doctor',options)
slots=list(mesh.get_editor_property('materials'))
for slot in slots:slot.set_editor_property('material_interface',material)
mesh.set_editor_property('materials',slots)
assert unreal.HumanFishingEditorLibrary.rebind_visitor_reference_pose(mesh,base_mesh),'Shared skeleton hierarchy mismatch'
assets.save_loaded_asset(mesh,False);assets.save_loaded_asset(skeleton,False)
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog');types=catalog.get_editor_property('types')
entry=types['Elijah']
def rules(profile):
    result={}
    for k in ['rarity','size','required_catches','unique_per_session','spawn_regions','seaweed_per_cell_override','struggle','catch_finish']:
        value=profile.get_editor_property(k)
        result[k]=[value.x,value.y] if k=='size' else [str(v) for v in value] if k=='spawn_regions' else value.name if k in ['rarity','struggle','catch_finish'] else value
    return result
preserved=rules(entry)
entry.set_editor_property('display_name','The Doctor');entry.set_editor_property('beach_mesh',mesh)
entry.set_editor_property('portrait',textures['Portrait']);entry.set_editor_property('accessories',[])
entry.set_editor_property('animated_oracle_arms',True);entry.set_editor_property('animated_cape',True)
entry.set_editor_property('field_notes','An enigmatic scholar in ceremonial robes, travelling with a well-loved bear. A rare visitor to these shores.')
types['Elijah']=entry;catalog.set_editor_property('types',types)
assert rules(types['Elijah'])==preserved,(rules(types['Elijah']),preserved)
assets.save_loaded_asset(catalog,False)
(project/'Saved/DoctorReview/import-report.json').write_text(json.dumps({'legacy_id':'Elijah','display_name':'The Doctor','mesh':mesh.get_path_name(),'materials':len(slots),'rules_preserved':preserved,'cape':'Time-based masked material wind; no cloth simulation'},indent=2)+'\n')
unreal.log('HF_DOCTOR_IMPORTED '+mesh.get_path_name()+'; The Doctor; legacy Elijah ID retained')
