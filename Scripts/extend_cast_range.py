"""Increase the shared aim/cast target range; preserve the existing ballistic solver."""
import unreal,json,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();backup=project/'Saved/VisitorMotion';backup.mkdir(parents=True,exist_ok=True)
source=project/'Content/HumanFishing/Fishing/BP_ShoreFishing.uasset'
if not (backup/source.name).exists():shutil.copy2(source,backup/source.name)
bp=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing')
assert unreal.HumanFishingEditorLibrary.extend_fishing_cast_range(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(bp,False)
graphs=json.loads(unreal.HumanFishingEditorLibrary.describe_blueprint(bp))
g=next(g for g in graphs if g['graph']=='UpdateAim')
for node,pin in [('K2Node_CallFunction_1011','A'),('K2Node_CallFunction_1014','B')]:
 n=next(n for n in g['nodes'] if n['name']==node)
 assert float(next(p for p in n['pins'] if p['name']==pin)['default'])==1800
unreal.log('HF_CAST_RANGE 1100 -> 1800 UE units; aim and launch share CastEnd')
