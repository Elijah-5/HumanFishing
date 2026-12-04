"""Apply the audited Net graph delta, preserving local fishing/audio nodes.

Requires the ancestor/incoming snapshots exported under Saved/MergeAudit.
Never saves the Blueprint when the graph merge or compilation fails.
"""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
audit=root/'Saved/MergeAudit/net-790b2bf'
lib=unreal.HumanFishingEditorLibrary
bp=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing')
before=json.loads(lib.describe_blueprint(bp))
for side,label in [('base','Base'),('theirs','Theirs')]:
    lib.describe_blueprint_snapshot(str(audit/side/'Content'),'HumanFishing/Fishing/BP_ShoreFishing',label)
base=unreal.load_asset('/HFMergeBase/HumanFishing/Fishing/BP_ShoreFishing')
incoming=unreal.load_asset('/HFMergeTheirs/HumanFishing/Fishing/BP_ShoreFishing')
result=lib.merge_fishing_blueprint_delta(bp,base,incoming)
unreal.log('HF_NET_MERGE '+result)
assert result.startswith('OK:'),result
after=json.loads(lib.describe_blueprint(bp))
graphs={g['graph']:g for g in after}
# Keep local range, audio observation and native touchpad handling.
aim=graphs['UpdateAim']
assert any(p['default']=='1800.000000' or p['default']=='1800.0' or p['default']=='1800' for n in aim['nodes'] for p in n['pins'])
assert any('Update Fishing Audio' in n['title'] for n in graphs['EventGraph']['nodes'])
for n in graphs['EventGraph']['nodes']:
    if n['title'] in ('Mouse Wheel Up','Mouse Wheel Down','Retriggerable Delay'):
        assert all(not p['links'] for p in n['pins'] if p['type']=='exec' and p['direction']=='out'),n
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog')
types_before=[str(t) for t in catalog.get_editor_property('types')]
for prop,path in {
    'net_mesh':'/Game/HumanFishing/Fishing/Net/SM_NetOpen',
    'closed_net_mesh':'/Game/HumanFishing/Fishing/Net/SM_NetClosed',
    'net_portrait':'/Game/HumanFishing/UI/Theme/T_UI_Net',
}.items():
    asset=unreal.load_asset(path);assert asset,path
    catalog.set_editor_property(prop,asset)
assert types_before==[str(t) for t in catalog.get_editor_property('types')]
assert unreal.EditorAssetLibrary.save_loaded_asset(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(catalog)
(audit/'blueprint-merged.json').write_text(json.dumps(after,indent=2))
(audit/'binary-resolution.txt').write_text(result+'\nCatalog: retained all local character definitions; added only the three Net asset references.\n')
unreal.log('HF_NET_BINARY_MERGE_PASS')
