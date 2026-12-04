"""Import the user-requested illustrated portraits, preserving footprint and aspect."""
import unreal,json
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/MoonlitRuins/PortraitsAI'
manifest=json.loads((source/'manifest.json').read_text());tools=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.EditorAssetLibrary
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog');types=catalog.get_editor_property('types')
records={}
for name,record in manifest['portraits'].items():
 task=unreal.AssetImportTask();task.filename=str(source/record['file']);task.destination_path='/Game/HumanFishing/MoonlitRuins/Portraits';task.destination_name='T_'+name
 task.automated=True;task.replace_existing=True;task.save=True;task.factory=unreal.TextureFactory();tools.import_asset_tasks([task])
 texture=unreal.load_asset(task.destination_path+'/'+task.destination_name)
 assert texture
 texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
 texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
 texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
 texture.set_editor_property('never_stream',True);texture.set_editor_property('max_texture_size',512)
 lib.save_loaded_asset(texture,False)
 profile=types[name];profile.set_editor_property('portrait',texture)
 size=profile.get_editor_property('size');assert [size.x,size.y]==record['footprint']
 types[name]=profile;records[name]=dict(source=record['file'],footprint=record['footprint'],runtime_long_edge_limit=512)
catalog.set_editor_property('types',types);lib.save_loaded_asset(catalog,False)
(project/'Saved/MoonPortraitImport.json').write_text(json.dumps(records,indent=2))
unreal.log('HF_MOON_PORTRAITS_READY '+json.dumps(records))
