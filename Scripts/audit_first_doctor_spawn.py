"""Sample collection-assisted arrivals on serialized maps without touching saves."""
import json
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
report={'policy':'Moonlit Ruins only; all other catalog types caught; Elijah uncaught; exactly 30% while eligible','regions':{}}
for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    crowd=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.HumanFishingBeachCrowd))
    data=json.loads(unreal.HumanFishingEditorLibrary.audit_first_doctor_boost(crowd,50000))
    assert data.get('samples_per_case')==50000
    cases=data['cases'];ready=cases['ready'];p=ready['fractions']['Elijah']
    assert not cases['missing_other']['boost_condition'] and not cases['already_caught']['boost_condition']
    if name=='L_MoonlitRuins':
        assert ready['boost_condition'] and .29<p<.31,(name,p)
        for case in ['missing_other','already_caught']:
            q=cases[case]['fractions'];assert .005<q['Elijah']<.03 and abs(q['Elijah']-q['TideOracle'])<.005,(case,q)
    else:
        assert not ready['boost_condition'] and p<.10,(name,p)
    report['regions'][name]=data
out=Path(unreal.Paths.project_saved_dir())/'Validation/FirstDoctorSpawnAudit.json'
out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(report,indent=2)+'\n')
unreal.log('HF_FIRST_DOCTOR_AUDIT_PASS '+str(out))
