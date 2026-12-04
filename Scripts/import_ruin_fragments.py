"""Import the two arch derivatives; share the existing arch material/textures."""
from pathlib import Path
import json
import unreal

project=Path(unreal.Paths.project_dir()).resolve()
folder=project/'SourceArt/EnvironmentPolish/Procedural'
root='/Game/HumanFishing/EnvironmentPolish'
tools=unreal.AssetToolsHelpers.get_asset_tools()
assets=unreal.EditorAssetLibrary
ml=unreal.MaterialEditingLibrary
cut=unreal.load_asset(root+'/M_MoonCutStone')
if not cut:
    cut=tools.create_asset('M_MoonCutStone',root,unreal.Material,unreal.MaterialFactoryNew())
    color=ml.create_material_expression(cut,unreal.MaterialExpressionConstant3Vector)
    color.set_editor_property('constant',unreal.LinearColor(.5,.47,.52,1))
    ml.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
    rough=ml.create_material_expression(cut,unreal.MaterialExpressionConstant);rough.set_editor_property('r',.9)
    ml.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    ml.recompile_material(cut);assets.save_loaded_asset(cut)
for record in json.loads((folder/'ruin-fragments.json').read_text()):
    name='SM_'+record['name']
    options=unreal.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    options.import_as_skeletal=False;options.import_materials=False;options.import_textures=False
    data=options.static_mesh_import_data
    data.combine_meshes=True;data.auto_generate_collision=False;data.convert_scene_unit=True
    data.generate_lightmap_u_vs=False
    task=unreal.AssetImportTask();task.filename=str(folder/(name+'.fbx'))
    task.destination_path=root;task.destination_name=name;task.options=options
    task.automated=True;task.replace_existing=True;task.save=True
    tools.import_asset_tasks([task])
    mesh=unreal.load_asset(root+'/'+name);assert mesh
    for i,slot in enumerate(mesh.static_materials):
        mesh.set_material(i,cut if 'Cut' in str(slot.material_slot_name) else unreal.load_asset(root+'/M_MoonColonnade'))
    mesh.set_editor_property('support_ray_tracing',False)
    mesh.set_editor_property('generate_mesh_distance_field',False)
    assets.save_loaded_asset(mesh)
    unreal.log('HF_RUIN_FRAGMENT_IMPORTED '+name)
