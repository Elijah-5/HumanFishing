"""Observe real Moonlit Ruins arrivals and their rendered model assignments.

Run with --render --async-task --user-dir /private/tmp/hf-legendary-audit.
No forced arrivals, eligibility changes, saved map edits or player profile writes.
"""
import json, time, traceback
from collections import Counter
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
out=Path(unreal.Paths.project_saved_dir()).resolve()/'Validation/LegendaryAudit'
out.mkdir(parents=True,exist_ok=True)
state={'phase':'start','busy':False,'wall_start':time.time(),'world':None,'start':0.,
       'last_sample':-1.,'last_report':-1.,'tracks':{},'counts':Counter()}

def vec(v):return [round(v.x,3),round(v.y,3),round(v.z,3)]
def report(status):
    data={'status':status,'method':'Real SIE natural crowd at 8x time; no forced people or modified odds',
          'game_seconds':round(state.get('now',0),2),'counts':dict(state['counts']),
          'types':state.get('types',{}),'flags':state.get('flags',{}),
          'visitors':state['tracks']}
    (out/'natural-arrivals.json').write_text(json.dumps(data,indent=2)+'\n')

def finish(error=None):
    report('ERROR: '+error if error else 'COMPLETE')
    unreal.log('HF_LEGENDARY_LIVE_RESULT '+json.dumps({'error':error,'counts':dict(state['counts'])}))
    unreal.unregister_slate_post_tick_callback(handle)
    if levels.is_in_play_in_editor():levels.editor_request_end_play()
    unreal.SystemLibrary.quit_editor()

def tick(dt):
    if state['busy']:return
    state['busy']=True
    try:
        if time.time()-state['wall_start']>420:raise RuntimeError('Legendary audit timeout')
        if state['phase']=='start':
            assert levels.load_level('/Game/HumanFishing/Maps/L_MoonlitRuins')
            levels.editor_play_simulate();state['phase']='starting';return
        if state['phase']=='starting':
            world=editor.get_game_world()
            if not world:return
            crowds=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.HumanFishingBeachCrowd)
            if not crowds:return
            crowd=crowds[0];state.update(world=world,crowd=crowd,start=unreal.GameplayStatics.get_time_seconds(world),phase='running')
            state['flags']={p:str(crowd.get_editor_property(p)) for p in ['spawn_region','ignore_catch_requirements','allow_unique_visitor_recapture','max_pedestrians','spawn_interval_min','spawn_interval_max']}
            types=crowd.get_editor_property('catalog').get_editor_property('types');state['types']={}
            for key in ['Elijah','TideOracle']:
                profile=types[key];mesh=profile.get_editor_property('beach_mesh')
                state['types'][key]={'mesh':mesh.get_path_name(),'portrait':profile.get_editor_property('portrait').get_path_name(),
                    'accessories':[p.get_editor_property('mesh').get_path_name() for p in profile.get_editor_property('accessories')],
                    'local_bounds':str(mesh.get_bounds())}
            unreal.GameplayStatics.set_global_time_dilation(world,8.);return
        world=state['world'];crowd=state['crowd'];now=unreal.GameplayStatics.get_time_seconds(world)-state['start'];state['now']=now
        if now-state['last_sample']<.35:return
        state['last_sample']=now
        for pawn in unreal.GameplayStatics.get_all_actors_of_class(world,crowd.get_editor_property('pedestrian_class')):
            key=pawn.get_path_name();position=vec(pawn.get_actor_location());kind=str(crowd.get_catch_type(pawn))
            if key not in state['tracks']:
                body=pawn.get_component_by_class(unreal.SkeletalMeshComponent);mesh=body.get_editor_property('skeletal_mesh_asset')
                center,extent=pawn.get_actor_bounds(False)
                item={'type':kind,'first_time':round(now,2),'first':position,'last':position,'mesh':mesh.get_path_name() if mesh else None,
                    'body_visible':body.is_visible(),'body_scale':vec(body.get_world_scale()),'bounds_origin':vec(center),'bounds_extent':vec(extent),
                    'props':[c.get_editor_property('static_mesh').get_path_name() for c in pawn.get_components_by_class(unreal.StaticMeshComponent) if c.get_editor_property('static_mesh')]}
                state['tracks'][key]=item;state['counts'][kind]+=1
                if kind in ['Elijah','TideOracle']:unreal.log('HF_LEGENDARY_LIVE_ARRIVAL '+json.dumps(item))
            state['tracks'][key]['last']=position
        if now-state['last_report']>=60:
            state['last_report']=now;report('RUNNING');unreal.log('HF_LEGENDARY_LIVE_PROGRESS '+str(round(now,1))+' '+json.dumps(dict(state['counts'])))
        if now>=1800:finish()
    except Exception:
        error=traceback.format_exc();unreal.log_error(error);finish(error)
    finally:state['busy']=False

handle=unreal.register_slate_post_tick_callback(tick)
