"""Reimport only the four visitor meshes, preserving materials and portraits.

Blender FBX geometry was -90 degrees around Z from the original game meshes.
Matching just the reference skeleton leaves vertices outside their bone frames.
Apply +90 yaw at import, then use the original bone-local and retarget bases.
"""
import unreal,json,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/MoonlitRuins/Final'
backup=project/'Saved/VisitorMotion/BeforeAxisFix';backup.mkdir(parents=True,exist_ok=True)
base=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman');skeleton=base.get_editor_property('skeleton')
for name in ['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']:
 path='/Game/HumanFishing/MoonlitRuins/Visitors/SK_'+name
 old=unreal.load_asset(path)
 # UE's reimport factory reads the existing asset's import data, not task.options.
 old.get_editor_property('asset_import_data').set_editor_property('import_rotation',unreal.Rotator(yaw=90.0))
 raw=project/'Content/HumanFishing/MoonlitRuins/Visitors'/('SK_'+name+'.uasset')
 if not (backup/raw.name).exists():shutil.copy2(raw,backup/raw.name)
 opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
 opt.import_as_skeletal=True;opt.import_animations=False;opt.create_physics_asset=False;opt.import_materials=False;opt.import_textures=False;opt.skeleton=skeleton
 data=opt.skeletal_mesh_import_data
 data.force_front_x_axis=False;data.convert_scene_unit=True;data.import_rotation=unreal.Rotator(yaw=90.0)
 task=unreal.AssetImportTask();task.filename=str(source/('SK_'+name+'.fbx'));task.destination_path=path.rsplit('/',1)[0];task.destination_name='SK_'+name
 task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.options=opt;task.save=False
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);mesh=unreal.load_asset(path)
 material=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/'+('M_OracleAlbedo' if name=='TideOracle' else 'M_VisitorPalette'))
 slots=list(mesh.get_editor_property('materials'))
 for slot in slots:slot.set_editor_property('material_interface',material)
 mesh.set_editor_property('materials',slots)
 assert slots and all(slot.material_interface==material for slot in mesh.get_editor_property('materials'))
 assert unreal.HumanFishingEditorLibrary.rebind_visitor_reference_pose(mesh,base),name
 assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
 unreal.EditorAssetLibrary.save_loaded_asset(skeleton,False)
 unreal.log('HF_MOTION_FIXED '+name)
exec(compile((project/'Scripts/inspect_visitor_motion.py').read_text(),'inspect_visitor_motion.py','exec'))
