import unreal,json
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();report={}
for n in ['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']:
 m=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/Visitors/SK_'+n)
 report[n]={'materials':[str(x) for x in m.get_editor_property('materials')],'rotation':str(m.get_editor_property('asset_import_data').get_editor_property('import_rotation')),'content_type':str(m.get_editor_property('asset_import_data').get_editor_property('import_content_type'))}
mat=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/M_OracleAlbedo')
for key in ['expressions','base_color','blend_mode','material_domain']:
 try:report[key]=str(mat.get_editor_property(key))
 except Exception as e:report[key]=str(e)
types=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog').get_editor_property('types')
report['accessories']={n:[str(a) for a in types[n].get_editor_property('accessories')] for n in ['Elijah','TideOracle','AstralNavigator']}
report['textures']=[x.get_path_name() for x in unreal.MaterialEditingLibrary.get_used_textures(mat)]
report['dependencies']=[str(x) for x in unreal.EditorAssetLibrary.find_package_referencers_for_asset('/Game/HumanFishing/MoonlitRuins/T_OracleAlbedo')]
report['methods']=[x for x in dir(unreal.MaterialEditingLibrary) if 'texture' in x or 'expression' in x]
(project/'Saved/VisitorMotion/materials.json').write_text(json.dumps(report,indent=2));unreal.log('HF_VISITOR_MATERIALS '+json.dumps(report))

mesh=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/Visitors/SK_TideOracle')
task=unreal.AssetExportTask();task.object=mesh;task.filename=str(project/'Saved/VisitorMotion/RuntimeOracle.fbx');task.automated=True;task.prompt=False;task.replace_identical=True;task.exporter=unreal.SkeletalMeshExporterFBX();assert unreal.Exporter.run_asset_export_task(task)

mesh=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/Visitors/SK_TideOracle')
clip=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman_Anim_CharacterArmature_Walk')
unreal.log('HF_ACTUAL_WEIGHTS '+unreal.HumanFishingEditorLibrary.describe_visitor_pose(mesh,clip,.25))
