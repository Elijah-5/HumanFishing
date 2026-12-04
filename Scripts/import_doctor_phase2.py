"""Import the second outfit and activate the two-stage encounter on the stable ID."""
from pathlib import Path
import unreal,json
project=Path(unreal.Paths.project_dir()).resolve()
# Reuse the first outfit's reviewed material construction. Only texture inputs
# and destination change; the unused torso layer references the existing map.
code=(project/'Scripts/import_doctor_model.py').read_text().split('base_mesh=unreal.load_asset(')[0]
code=code.replace("source=project/'SourceArt/Elijah/DoctorGame'","source=project/'SourceArt/Elijah/PhaseTwo/Game'")
code=code.replace("root='/Game/HumanFishing/Fishing/Visitors/Doctor'","root='/Game/HumanFishing/Fishing/Visitors/Doctor/PhaseTwo'")
code=code.replace('Saved/DoctorReview/BeforeImport','Saved/DoctorPhase2Review/BeforeImport')
code=code.replace("    texture=perform('T_Doctor'+name+'.png','T_Doctor'+name)","    if name=='TorsoPaint':continue\n    texture=perform('T_Doctor'+name+'.png','T_Doctor'+name)")
code=code.replace("torso=sample('TorsoPaint',torso_uv)","torso=vector((.018,.014,.025))")
code=code.replace("connect(torso,'RGB',torso_mix,'B')","connect(torso,'',torso_mix,'B')")
exec(compile(code,'doctor_phase2_shared_material','exec'),globals())
base=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman');skeleton=base.get_editor_property('skeleton')
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
options.import_as_skeletal=True;options.import_animations=False;options.create_physics_asset=False;options.import_materials=False;options.import_textures=False;options.skeleton=skeleton
data=options.skeletal_mesh_import_data;data.force_front_x_axis=False;data.convert_scene_unit=True;data.import_rotation=unreal.Rotator(yaw=0)
data.normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS;data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
existing=unreal.load_asset(root+'/SK_DoctorPhaseTwo')
if existing:existing.get_editor_property('asset_import_data').set_editor_property('import_rotation',unreal.Rotator(yaw=0))
mesh=perform('SK_DoctorPhaseTwo.fbx','SK_DoctorPhaseTwo',options)
slots=list(mesh.get_editor_property('materials'))
for slot in slots:slot.set_editor_property('material_interface',material)
mesh.set_editor_property('materials',slots)
assert unreal.HumanFishingEditorLibrary.rebind_visitor_reference_pose(mesh,base)
assets.save_loaded_asset(mesh,False);assets.save_loaded_asset(skeleton,False)
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog');types=catalog.get_editor_property('types');entry=types['Elijah']
entry.set_editor_property('phase_two_mesh',mesh);entry.set_editor_property('phase_two_portrait',textures['Portrait'])
entry.set_editor_property('seaweed_per_cell_override',100)
entry.set_editor_property('capture_tips','Two stages. He warps to a safe distant spot on hook and at 50%. Pass burst clicks and four-beat rhythm trials. Each failed trial costs 45 line durability and retries. An upgraded line is strongly recommended.')
types['Elijah']=entry;catalog.set_editor_property('types',types);assets.save_loaded_asset(catalog,False)
size=entry.get_editor_property('size');assert (size.x,size.y)==(3,3)
assert entry.get_editor_property('rarity').name=='RED'
report={'legacy_id':'Elijah','display_name':str(entry.get_editor_property('display_name')),'phase_two_mesh':mesh.get_path_name(),'value':900,'footprint':[3,3],'failure_cost':45,'save_version':12}
(project/'Saved/DoctorPhase2Review/import-report.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('HF_DOCTOR_PHASE2_IMPORTED '+json.dumps(report))
