"""Import the title screen logo and background used by the save slot menu."""
import unreal
from pathlib import Path

project=Path(unreal.Paths.project_dir()).resolve()
path='/Game/HumanFishing/UI/Title'
tools=unreal.AssetToolsHelpers.get_asset_tools();assets=unreal.EditorAssetLibrary
for name,alpha in [('T_TitleLogo',True),('T_TitleBackground',False)]:
    file=project/'SourceArt/UI/Title'/(name+'.png')
    assert file.is_file(),file
    if assets.does_asset_exist(path+'/'+name):assets.load_asset(path+'/'+name)
    t=unreal.AssetImportTask();t.filename=str(file);t.destination_path=path;t.destination_name=name
    t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.replace_existing_settings=True;t.save=True
    tools.import_asset_tasks([t]);texture=unreal.load_asset(path+'/'+name);assert texture
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_DEFAULT)
    texture.set_editor_property('compression_no_alpha',not alpha)
    texture.set_editor_property('srgb',True)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream',True)
    assets.save_loaded_asset(texture)
    unreal.log('HF_TITLE_ART_IMPORTED '+name)
