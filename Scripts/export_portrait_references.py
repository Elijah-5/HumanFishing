"""Export existing character art as style references, without changing assets."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()/'SourceArt/MoonlitRuins/PortraitsAI';root.mkdir(parents=True,exist_ok=True)
for name in ['Farmer','Elijah','BusinessMan','BeachTourist']:
 texture=unreal.load_asset('/Game/HumanFishing/UI/Backpack/Art/T_'+name)
 t=unreal.AssetExportTask();t.object=texture;t.filename=str(root/('Style_'+name+'.png'));t.automated=True;t.prompt=False;t.replace_identical=True;t.exporter=unreal.TextureExporterPNG()
 assert unreal.Exporter.run_asset_export_task(t)
unreal.log('HF_PORTRAIT_REFERENCES_READY '+str(root))
