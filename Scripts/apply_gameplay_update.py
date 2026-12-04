"""Import the illustrated key, balance data, fitted Oracle and semantic audio.

Widen only the northern interaction approach; preserve door hinges and scenery.
"""
import unreal, shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
backup=project/'Saved/GameplayUpdate/Before';backup.mkdir(parents=True,exist_ok=True)
for rel in ['Content/HumanFishing/Maps/L_DeepOcean.umap','Content/HumanFishing/UI/Backpack/DA_HumanFishingCatalog.uasset','Content/HumanFishing/UI/Theme/T_UI_MoonKey.uasset']:
    src=project/rel;dst=backup/src.name
    if src.exists() and not dst.exists():shutil.copy2(src,dst)
for name in ['fix_visitor_motion.py','update_visitor_balance.py','import_audio.py']:
    # Imported scripts use module globals; keep their temporary names isolated.
    exec(compile((project/'Scripts'/name).read_text(),name,'exec'),{'__name__':'__main__'})
task=unreal.AssetImportTask();task.filename=str(project/'SourceArt/UI/T_UI_MoonKey-illustrated.png')
task.destination_path='/Game/HumanFishing/UI/Theme';task.destination_name='T_UI_MoonKey'
task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False;task.factory=unreal.TextureFactory()
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture=unreal.load_asset('/Game/HumanFishing/UI/Theme/T_UI_MoonKey')
texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
texture.set_editor_property('never_stream',True);texture.set_editor_property('max_texture_size',512)
assert lib.save_loaded_asset(texture,False)
exec(compile((project/'Scripts/fix_moon_gate.py').read_text(),'fix_moon_gate.py','exec'),{'__name__':'__main__'})
# The runtime icon is now illustrated. Archive a legacy key mesh only if the
# registry confirms no other asset references it.
key='/Game/HumanFishing/MoonlitRuins/Props/SM_MoonKey'
if lib.does_asset_exist(key) and not lib.find_package_referencers_for_asset(key,False):
    raw=project/'Content/HumanFishing/MoonlitRuins/Props/SM_MoonKey.uasset'
    if raw.exists():shutil.copy2(raw,backup/raw.name)
    lib.delete_asset(key)
unreal.log('HF_GAMEPLAY_UPDATE_ASSETS_READY')
