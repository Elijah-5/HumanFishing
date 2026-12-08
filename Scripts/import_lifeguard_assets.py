"""Import the lifeguard captain's whistle and create the tintable uniform material."""
import unreal
from pathlib import Path

project=Path(unreal.Paths.project_dir()).resolve()
path='/Game/HumanFishing/Lifeguard'
tools=unreal.AssetToolsHelpers.get_asset_tools();assets=unreal.EditorAssetLibrary;materials=unreal.MaterialEditingLibrary

file=project/'SourceArt/Audio/SW_LifeguardWhistle.wav'
assert file.is_file(),file
t=unreal.AssetImportTask();t.filename=str(file);t.destination_path=path;t.destination_name='SW_LifeguardWhistle'
t.automated=True;t.replace_existing=True;t.save=True
tools.import_asset_tasks([t]);assert unreal.load_asset(path+'/SW_LifeguardWhistle')
unreal.log('HF_LIFEGUARD_IMPORTED SW_LifeguardWhistle')

name='M_LifeguardCaptain'
if assets.does_asset_exist(path+'/'+name):assets.delete_asset(path+'/'+name)
material=tools.create_asset(name,path,unreal.Material,unreal.MaterialFactoryNew())
material.set_editor_property('used_with_skeletal_mesh',True)
tint=materials.create_material_expression(material,unreal.MaterialExpressionVectorParameter,-420,0)
tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(1,1,1,1))
materials.connect_material_property(tint,'',unreal.MaterialProperty.MP_BASE_COLOR)
rough=materials.create_material_expression(material,unreal.MaterialExpressionConstant,-420,220)
rough.set_editor_property('r',.72)
materials.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
materials.recompile_material(material);assets.save_loaded_asset(material)
unreal.log('HF_LIFEGUARD_IMPORTED '+name)
