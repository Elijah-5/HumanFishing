"""Read the actual population settings and authored visitors in each beach map."""
import json
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
report=[]
for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    people=[a.get_actor_label() for a in actors.get_all_level_actors() if isinstance(a,unreal.Character)]
    for a in actors.get_all_level_actors():
        if isinstance(a,unreal.HumanFishingBeachCrowd):
            data={'map':name,'placed_visitors':people,'max':a.get_editor_property('max_pedestrians'),
                  'initial':a.get_editor_property('initial_visitors'),'interval_min':a.get_editor_property('spawn_interval_min'),
                  'interval_max':a.get_editor_property('spawn_interval_max'),'region':str(a.get_editor_property('spawn_region'))}
            report.append(data)
            unreal.log('HF_BEACH_POPULATION '+json.dumps(data))
out=Path(unreal.Paths.project_saved_dir())/'Validation/BeachPopulation.json'
out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(report,indent=2))
