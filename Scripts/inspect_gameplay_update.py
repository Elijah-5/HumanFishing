"""Read-only input graph, catalog and ocean collision inspection."""
import unreal, json
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();out=project/'Saved/GameplayUpdate';out.mkdir(parents=True,exist_ok=True)
bp=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing')
(out/'fishing-graph.json').write_text(unreal.HumanFishingEditorLibrary.describe_blueprint(bp))
types=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog').get_editor_property('types')
(out/'types.json').write_text(json.dumps({str(n):dict(name=str(t.display_name),size=str(t.size),stay=str(t.stay_seconds_override),rarity=str(t.rarity)) for n,t in types.items()},indent=2))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/HumanFishing/Maps/L_DeepOcean')
records=[]
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    label=a.get_actor_label()
    if not a.get_components_by_class(unreal.TextRenderComponent) and not any(s in label for s in ['Boundary','Moon','Gate','Travel','ENTRY','Shark']):continue
    r=dict(label=label,name=a.get_name(),location=str(a.get_actor_location()),rotation=str(a.get_actor_rotation()),bounds=str(a.get_actor_bounds(False)),components=[])
    for c in a.get_components_by_class(unreal.SceneComponent):
        d=dict(name=c.get_name(),cls=c.get_class().get_name(),location=str(c.get_world_location()))
        if isinstance(c,unreal.PrimitiveComponent):d.update(collision=str(c.get_collision_enabled()))
        if isinstance(c,unreal.BoxComponent):d['extent']=str(c.get_scaled_box_extent())
        if isinstance(c,unreal.TextRenderComponent):d['text']=str(c.get_editor_property('text'))
        if isinstance(c,unreal.StaticMeshComponent):d['mesh']=str(c.get_editor_property('static_mesh'))
        r['components'].append(d)
    records.append(r)
(out/'ocean-collision.json').write_text(json.dumps(records,indent=2))
unreal.log('HF_GAMEPLAY_INSPECTED '+str(out))
