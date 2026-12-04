"""Conservative incremental cooked-resource bound for the Moon expansion."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
cooked=root/'Saved/Cooked/Mac/HumanFishing/Content/HumanFishing'
assert cooked.exists(),'Run the Mac cook/package first'
groups={name:[] for name in ['Moon region models, materials and portraits','Moon key icon','Three changed region maps','Catalog','Three coin-result clips']}
for file in cooked.rglob('*'):
 if not file.is_file():continue
 rel=file.relative_to(cooked).as_posix();stem=file.stem;group=None
 if rel.startswith('MoonlitRuins/'):group='Moon region models, materials and portraits'
 elif rel.startswith('UI/Theme/T_UI_MoonKey.'):group='Moon key icon'
 elif rel.startswith('Maps/') and any(stem.startswith(n) for n in ['L_DeepOcean','L_ScenicCove','L_MoonlitRuins']):group='Three changed region maps'
 elif rel.startswith('UI/Backpack/DA_HumanFishingCatalog.'):group='Catalog'
 elif rel.startswith('Audio/') and stem in ['SW_Purchase','SW_Sell','SW_UIUpgrade']:group='Three coin-result clips'
 if group:groups[group].append(dict(path=rel,bytes=file.stat().st_size))
assert all(groups.values()),'A required package group was not cooked'
total=sum(f['bytes'] for group in groups.values() for f in group)
result=dict(date='2026-12-03',method='Conservative upper bound: full sizes of changed maps/catalog/clips are counted, rather than subtracting their baseline sizes.',
 cooked_upper_bound_bytes=total,cooked_upper_bound_MiB=round(total/2**20,3),limit_MiB=20,
 current_Content_MiB=round(sum(f.stat().st_size for f in (root/'Content').rglob('*') if f.is_file())/2**20,3),
 groups={name:dict(bytes=sum(f['bytes'] for f in files),files=files) for name,files in groups.items()})
(root/'docs/moon-resource-budget.json').write_text(json.dumps(result,indent=2))
print(json.dumps({k:v for k,v in result.items() if k!='groups'},indent=2))
assert total<20*2**20,'Moon expansion exceeds the cooked-resource budget'
