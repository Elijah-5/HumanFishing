"""Align the near/far water color spaces without changing gameplay bounds."""
from pathlib import Path
import unreal
project=Path(unreal.Paths.project_dir()).resolve();root='/Game/HumanFishing/EnvironmentPolish'
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False
options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
options.import_as_skeletal=False;options.import_materials=False;options.import_textures=False
data=options.static_mesh_import_data;data.combine_meshes=True;data.auto_generate_collision=False
data.generate_lightmap_u_vs=False;data.convert_scene_unit=True;data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
task=unreal.AssetImportTask();task.filename=str(project/'SourceArt/EnvironmentPolish/Procedural/SM_FacetedCoastWater.fbx')
task.destination_path=root;task.destination_name='SM_FacetedCoastWater';task.automated=True
task.replace_existing=True;task.replace_existing_settings=True;task.save=True;task.options=options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=unreal.load_asset(root+'/SM_FacetedCoastWater');assert mesh
mesh.set_editor_property('support_ray_tracing',False);mesh.set_editor_property('generate_mesh_distance_field',False)
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
m=unreal.load_asset(root+'/M_FarCoastWater');assert m
ml=unreal.MaterialEditingLibrary;ml.delete_all_material_expressions(m)
node=ml.create_material_expression(m,unreal.MaterialExpressionConstant3Vector)
node.set_editor_property('constant',unreal.LinearColor(.033,.361,.342,1))
assert ml.connect_material_property(node,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
ml.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('HF_COAST_WATER_COLOR_FIXED linear vertex colors, matched distant mean')
