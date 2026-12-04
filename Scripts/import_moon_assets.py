"""Import only selected moon assets and register the four equal-weight visitors."""
import unreal,json,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/MoonlitRuins';final=source/'Final'
tools=unreal.AssetToolsHelpers.get_asset_tools();library=unreal.EditorAssetLibrary
root='/Game/HumanFishing/MoonlitRuins'
def perform(path,destination,name,options=None):
 t=unreal.AssetImportTask();t.filename=str(path);t.destination_path=destination;t.destination_name=name
 t.automated=True;t.replace_existing=True;t.save=True
 if path.suffix.lower()=='.png':t.factory=unreal.TextureFactory()
 if options:t.options=options
 tools.import_asset_tasks([t]);obj=unreal.load_asset(destination+'/'+name)
 if not obj and t.imported_object_paths:
  imported=unreal.load_asset(t.imported_object_paths[0])
  assert library.rename_asset(imported.get_path_name(),destination+'/'+name)
  obj=unreal.load_asset(destination+'/'+name)
 assert obj,'Import failed: '+name
 return obj
def texture(path,dest,name,ui=False):
 t=perform(path,dest,name)
 if ui:
  t.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
  t.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
  t.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
  t.set_editor_property('never_stream',True)
 library.save_loaded_asset(t);return t
palette=texture(source/'MoonPalette.png',root,'T_MoonPalette')
mat=unreal.load_asset(root+'/M_MoonPalette')
if not mat:
 mat=tools.create_asset('M_MoonPalette',root,unreal.Material,unreal.MaterialFactoryNew())
 node=unreal.MaterialEditingLibrary.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-300,0)
 node.set_editor_property('texture',palette);unreal.MaterialEditingLibrary.connect_material_property(node,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
 rough=unreal.MaterialEditingLibrary.create_material_expression(mat,unreal.MaterialExpressionConstant,-300,160);rough.set_editor_property('r',.82)
 unreal.MaterialEditingLibrary.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
 unreal.MaterialEditingLibrary.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
 unreal.MaterialEditingLibrary.recompile_material(mat);library.save_loaded_asset(mat)
manifest=json.loads((project/'Saved/MoonSources/manifest.json').read_text())
skeleton=unreal.load_asset(manifest['skeleton'])
def visitor_material(name,file,linear=False):
 tex=texture(final/file,root,name.replace('M_','T_'))
 tex.set_editor_property('srgb',not linear);library.save_loaded_asset(tex)
 material=unreal.load_asset(root+'/'+name)
 if not material:material=tools.create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
 unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
 sample=unreal.MaterialEditingLibrary.create_material_expression(material,unreal.MaterialExpressionTextureSample,-300,0);sample.set_editor_property('texture',tex)
 if linear:sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
 unreal.MaterialEditingLibrary.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
 rough=unreal.MaterialEditingLibrary.create_material_expression(material,unreal.MaterialExpressionConstant,-300,150);rough.set_editor_property('r',.84)
 unreal.MaterialEditingLibrary.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
 unreal.MaterialEditingLibrary.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
 unreal.MaterialEditingLibrary.recompile_material(material);library.save_loaded_asset(material);return material
v2mat=visitor_material('M_VisitorPalette','T_MoonPaletteV2.png',True)
oracle_mat=visitor_material('M_OracleAlbedo','T_OracleAlbedo.png')
names=['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']
meshes={};portraits={}
for name in names:
 opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
 opt.import_as_skeletal=True;opt.import_animations=False;opt.create_physics_asset=False;opt.import_materials=False;opt.import_textures=False;opt.skeleton=skeleton
 # Blender exports the mesh a quarter turn from the original UE visitor.
 # Rotate vertices into the original component space BEFORE binding its bones.
 opt.skeletal_mesh_import_data.force_front_x_axis=False
 opt.skeletal_mesh_import_data.import_rotation=unreal.Rotator(yaw=90.0)
 opt.skeletal_mesh_import_data.convert_scene_unit=True
 existing=unreal.load_asset(root+'/Visitors/SK_'+name)
 if existing:existing.get_editor_property('asset_import_data').set_editor_property('import_rotation',unreal.Rotator(yaw=90.0))
 mesh=perform(final/('SK_'+name+'.fbx'),root+'/Visitors','SK_'+name,opt)
 # Reimport may append a source-named slot. Bind every section's slot, not just slot 0.
 material=oracle_mat if name=='TideOracle' else v2mat
 slots=list(mesh.get_editor_property('materials'))
 for slot in slots:slot.set_editor_property('material_interface',material)
 mesh.set_editor_property('materials',slots)
 assert slots and all(slot.material_interface==material for slot in mesh.get_editor_property('materials'))
 assert unreal.HumanFishingEditorLibrary.rebind_visitor_reference_pose(mesh,unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman')),'Rig hierarchy mismatch: '+name
 library.save_loaded_asset(mesh);library.save_loaded_asset(skeleton,False);meshes[name]=mesh
 portraits[name]=texture(final/('T_'+name+'.png'),root+'/Portraits','T_'+name,True)
for file in sorted(source.glob('SM_*.fbx')):
 if file.stem=='SM_MoonKey':continue
 opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
 opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False
 opt.static_mesh_import_data.force_front_x_axis=False;opt.static_mesh_import_data.convert_scene_unit=True;opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=True
 mesh=perform(file,root+'/Props',file.stem,opt);mesh.set_material(0,mat);library.save_loaded_asset(mesh)
key_source=project/'SourceArt/UI/T_UI_MoonKey-illustrated.png'
texture(key_source,'/Game/HumanFishing/UI/Theme','T_UI_MoonKey',True)

# Import seven selected low-poly CC0 Castle Kit pieces, retaining their tiny palette.
pack=Path('/private/tmp/humanfishing-moon-sources/castle-kit')
archive=source/'Kenney';archive.mkdir(exist_ok=True)
selected=['tower-square-arch','wall-pillar','wall-half','bridge-straight','stairs-stone','tree-small','flag-banner-short']
for name in selected:
 file=pack/'Models/FBX format'/(name+'.fbx')
 opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
 opt.import_as_skeletal=False;opt.import_materials=True;opt.import_textures=True;opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.force_front_x_axis=True
 perform(file,root+'/Kenney','SM_'+name.replace('-','_'),opt);shutil.copy2(file,archive/file.name)
for file in (pack/'Models/FBX format/Textures').glob('*'):
 (archive/'Textures').mkdir(exist_ok=True);shutil.copy2(file,archive/'Textures'/file.name)
license=next(pack.rglob('License.txt'));shutil.copy2(license,archive/'License.txt')
(source/'LICENSE.txt').write_text('Surveyor, Curator and Navigator derivatives: Quaternius humans, CC0 1.0.\nSource: https://poly.pizza/m/DojKLcO34E\nTide Oracle: user-supplied Meshy_AI_low_poly_moon_warrior_20261203_texture.zip; no CC0 license is claimed.\nNew clothing, props, palette and exact-model portraits: created for Human Fishing.\nKenney Castle Kit: CC0 1.0, https://kenney.nl/assets/castle-kit\n')

catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog');types=catalog.get_editor_property('types')
props=['money_preference','interest_radius','interest_gain_multiplier','struggle','catch_finish','interest_decay_per_second','line_wear_per_second','walk_speed','rarity','stay_seconds_override','idle_animation','inspect_animation','struggle_animation','water_entry_animation','water_reel_animation','water_return_animation']
records=[('RelicSurveyor','Worker','Relic Surveyor',(2,2),'A patient surveyor mapping the old moon temple.','Steady pull; let the line relax when it tightens.'),
 ('MoonCurator','BusinessMan','Moon Curator',(2,3),'Keeps the tide-worn relics in a jade-lined case.','Watch the periodic surge. Stop scrolling to brace.'),
 ('AstralNavigator','Photographer','Astral Navigator',(3,2),'An explorer who navigates by a pocket star chart.','A brief visit and strong bursts. Flash Bait helps hold attention.'),
 ('TideOracle','Elijah','Tide Oracle',(3,3),'A guardian of the moon disk, following the rhythm of the tide.','Reel during the crescent; ease off at the warning and stop at the full moon.')]
for name,base,label,size,notes,tips in records:
 value=unreal.HumanFishingCatchType()
 for p in props:value.set_editor_property(p,types[base].get_editor_property(p))
 value.set_editor_property('display_name',label);value.set_editor_property('size',unreal.IntPoint(*size))
 value.set_editor_property('portrait',portraits[name]);value.set_editor_property('beach_mesh',meshes[name]);value.set_editor_property('accessories',[])
 value.set_editor_property('field_notes',notes+' Found only in Moonlit Ruins.');value.set_editor_property('capture_tips',tips)
 value.set_editor_property('spawn_regions',['MoonlitRuins']);value.set_editor_property('required_catches',0)
 value.set_editor_property('requires_hundred_dollar_bill',False);value.set_editor_property('unique_per_session',name=='TideOracle')
 if name in ['MoonCurator','AstralNavigator']:value.set_editor_property('struggle',unreal.HumanFishingStruggle.PULSE)
 if name=='TideOracle':
  value.set_editor_property('struggle',unreal.HumanFishingStruggle.MOON_TIDE)
 types[name]=value
catalog.set_editor_property('types',types);library.save_loaded_asset(catalog,False)
library.save_directory(root,only_if_is_dirty=True,recursive=True)
unreal.log('HF_MOON_ASSETS_READY '+str(len(types))+' visitors; uniform selection within rarity')
if (source/'PortraitsAI/manifest.json').exists():
 exec(compile((project/'Scripts/import_moon_portraits.py').read_text(),'import_moon_portraits.py','exec'))

exec(compile((project/'Scripts/update_visitor_balance.py').read_text(),'update_visitor_balance.py','exec'))
