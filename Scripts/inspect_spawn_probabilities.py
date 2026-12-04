"""Read the serialized catalog and region flags used by the live rarity picker."""
import json
from pathlib import Path
import unreal

catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog')
report={'types':{},'regions':{}}
for key,p in catalog.get_editor_property('types').items():
    rarity=p.get_editor_property('rarity')
    report['types'][str(key)]={
        'name':str(p.get_editor_property('display_name')),'rarity':rarity.name,'rarity_index':rarity.value,
        'required_catches':p.get_editor_property('required_catches'),
        'regions':[str(x) for x in p.get_editor_property('spawn_regions')],
        'unique':p.get_editor_property('unique_per_session'),
        'stay_override':str(p.get_editor_property('stay_seconds_override')),
        'mesh':p.get_editor_property('beach_mesh').get_path_name() if p.get_editor_property('beach_mesh') else None}
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    c=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.HumanFishingBeachCrowd))
    report['regions'][name]={
        'region':str(c.get_editor_property('spawn_region')),
        'ignore_requirements':c.get_editor_property('ignore_catch_requirements'),
        'allow_recapture':c.get_editor_property('allow_unique_visitor_recapture'),
        'weights':{r.name:v for r,v in c.get_editor_property('spawn_weight_overrides').items()},
        'max':c.get_editor_property('max_pedestrians'),
        'interval':[c.get_editor_property('spawn_interval_min'),c.get_editor_property('spawn_interval_max')]}
    if name=='L_MoonlitRuins':
        sample=json.loads(unreal.HumanFishingEditorLibrary.audit_beach_spawn_picker(c,200000))
        assert sample.get('samples')==200000,'Native picker audit did not run'
        e=sample['types']['Elijah'];o=sample['types']['TideOracle']
        assert e['eligible_new'] and e['eligible_after_capture'] and not e['eligible_while_present']
        assert o['eligible_new'] and e['count']>0 and o['count']>0
        report['native_picker']=sample
out=Path(unreal.Paths.project_saved_dir())/'Validation/SpawnProbabilityAudit.json'
out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(report,indent=2))
unreal.log('HF_SPAWN_PROBABILITY_AUDIT '+json.dumps(report))
