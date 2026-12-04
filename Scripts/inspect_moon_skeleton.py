import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();out=[]
for path in ['/Game/HumanFishing/Fishing/Art/SK_BeachHuman']+['/Game/HumanFishing/MoonlitRuins/Visitors/SK_'+n for n in ['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']]:
 mesh=unreal.load_asset(path);text=unreal.HumanFishingEditorLibrary.describe_visitor_skeleton(mesh)
 out.append(path+'\n'+text);unreal.log('HF_SKELETON '+path+'\n'+'\n'.join(text.splitlines()[:5]))
(root/'Saved/MoonSources/skeletons.txt').write_text('\n\n'.join(out))
