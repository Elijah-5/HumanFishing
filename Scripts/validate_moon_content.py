"""Read-only authored-region, catalog and shared-skeleton acceptance checks."""
import unreal,json
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();results={}
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman')
types=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog').get_editor_property('types')
descriptions={}
for name in ['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']:
 p=types[name];mesh=p.get_editor_property('beach_mesh');portrait=p.get_editor_property('portrait')
 assert mesh.get_editor_property('skeleton')==base.get_editor_property('skeleton'),name+' incompatible skeleton'
 assert list(map(str,p.get_editor_property('spawn_regions')))==['MoonlitRuins']
 assert not p.get_editor_property('requires_hundred_dollar_bill')
 assert p.get_editor_property('required_catches')==0
 descriptions[name]=unreal.HumanFishingEditorLibrary.describe_visitor_skeleton(mesh)
 reference=unreal.HumanFishingEditorLibrary.describe_visitor_skeleton(base).splitlines()
 actual=descriptions[name].splitlines();assert len(actual)==len(reference)
 for original,rebound in zip(reference,actual):
  a=original.split(' ',3);b=rebound.split(' ',3);assert a[:3]==b[:3],name+' hierarchy mismatch'
  for x,y in zip(a[3].split('|')[1:],b[3].split('|')[1:]):
   assert all(abs(float(i)-float(j))<.001 for i,j in zip(x.split(','),y.split(','))),name+' animation-axis mismatch'
 results[name]=dict(mesh=mesh.get_path_name(),portrait=portrait.get_path_name(),regions=['MoonlitRuins'])
for name,weights,cap in [('L_ScenicCove',[280,170,200,180,155,15],12),('L_MoonlitRuins',[100,120,230,280,240,30],18)]:
 assert levels.load_level('/Game/HumanFishing/Maps/'+name)
 crowd=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.HumanFishingBeachCrowd))
 table=crowd.get_editor_property('spawn_weight_overrides')
 ordered=[unreal.HumanFishingRarity.WHITE,unreal.HumanFishingRarity.GREEN,unreal.HumanFishingRarity.BLUE,unreal.HumanFishingRarity.PURPLE,unreal.HumanFishingRarity.GOLD,unreal.HumanFishingRarity.RED]
 assert [table[r] for r in ordered]==weights
 assert crowd.get_editor_property('max_pedestrians')==cap
 results[name]=dict(weights=weights,cap=cap)
(project/'Saved/MoonSources/final-skeletons.txt').write_text('\n\n'.join(n+'\n'+s for n,s in descriptions.items()))
(project/'Saved/MoonContentValidation.json').write_text(json.dumps(results,indent=2))
exec(compile((project/'Scripts/audit_assets.py').read_text(),'audit_assets.py','exec'))
assert not json.loads((project/'Saved/AssetAudit.json').read_text())['missing']
unreal.log('HF_MOON_CONTENT_PASS '+json.dumps(results))
