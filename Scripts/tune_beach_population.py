"""Update population only; leave map layout, rarity and access rules intact."""
import json
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
settings={'L_ShorePrototype':(8,0,10.,16.),'L_ScenicCove':(12,8,7.,10.),'L_MoonlitRuins':(18,12,4.,7.)}
results=[]
for name,(cap,initial,low,high) in settings.items():
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    crowds=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.HumanFishingBeachCrowd)]
    assert len(crowds)==1,name
    crowd=crowds[0]
    # The original shore remains at its authored baseline. Only the expanded
    # beaches need new population values; avoid rewriting its map unnecessarily.
    values={'max_pedestrians':cap,'initial_visitors':initial,'spawn_interval_min':low,'spawn_interval_max':high}
    if name!='L_ShorePrototype':
        for key,value in values.items():crowd.set_editor_property(key,value)
        assert levels.save_current_level()
    for key,value in values.items():assert crowd.get_editor_property(key)==value,(name,key)
    results.append({'map':name,**values})
    unreal.log('HF_POPULATION_TUNED '+json.dumps(results[-1]))
out=Path(unreal.Paths.project_saved_dir())/'Validation/BeachPopulationTuned.json'
out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(results,indent=2))
