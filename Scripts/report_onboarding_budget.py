"""Enforce the approved incremental tutorial/particle cooked-resource limits."""
import json
from pathlib import Path

root=Path(__file__).resolve().parents[1]
cooked=root/'Saved/Cooked/Mac/HumanFishing/Content/HumanFishing'
groups={k:[] for k in ['tutorials','particles']}
for f in sorted(cooked.rglob('*')):
    if not f.is_file():continue
    rel=f.relative_to(cooked).as_posix()
    group='tutorials' if rel.startswith('UI/Tutorial/') else 'particles' if rel.startswith('Gallery/Particles/') else None
    if group:groups[group].append(dict(path=rel,bytes=f.stat().st_size))
assert all(groups.values()),'Tutorial/particle resources were not cooked'
sizes={k:sum(f['bytes'] for f in v) for k,v in groups.items()}
gifs={f.name:f.stat().st_size for f in sorted((root/'docs/media').glob('tutorial-*.gif'))}
assert len(gifs)==3 and max(gifs.values())<=500*1024
assert sizes['tutorials']<=5*2**20,'Teaching atlases exceed 5 MiB cooked'
assert sum(sizes.values())<=8*2**20,'Incremental resources exceed 8 MiB cooked'
result=dict(date='2026-12-03',tutorial_limit_MiB=5,combined_limit_MiB=8,
    cooked_bytes=sizes,cooked_MiB={k:round(v/2**20,3) for k,v in sizes.items()},
    combined_MiB=round(sum(sizes.values())/2**20,3),gif_bytes=gifs,groups=groups)
(root/'docs/onboarding-resource-budget.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k!='groups'},indent=2))
