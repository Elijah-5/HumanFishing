"""Read the three fishing Blueprint versions without replacing project assets."""
import unreal,json
from pathlib import Path

project=Path(unreal.Paths.project_dir()).resolve();out=project/'Saved/MergeAudit/net-790b2bf'
current=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing')
(out/'blueprint-ours.json').write_text(unreal.HumanFishingEditorLibrary.describe_blueprint(current))
for side,label in [('base','Base'),('theirs','Theirs')]:
    text=unreal.HumanFishingEditorLibrary.describe_blueprint_snapshot(str(out/side/'Content'),'HumanFishing/Fishing/BP_ShoreFishing',label)
    data=json.loads(text);assert data,(side,'Blueprint snapshot did not load')
    (out/('blueprint-'+side+'.json')).write_text(text)
unreal.log('HF_NET_BLUEPRINT_AUDIT_READY')
