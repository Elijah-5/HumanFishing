"""Observe real PIE visitors for a full stay/exit cycle; never save map changes.

Run with --render --async-task and an isolated --user-dir. Natural rarity,
arrival, duration and AI rules are retained; only simulation time is accelerated.
"""
import json, math, time, traceback
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
output=Path(unreal.Paths.project_saved_dir()).resolve()/'EnvironmentPolish'
output.mkdir(parents=True,exist_ok=True)
maps=[('L_ShorePrototype',1800,3000,8),('L_ScenicCove',1800,6000,12),('L_MoonlitRuins',3600,6000,18)]
state={'index':0,'phase':'load','next':0.,'wall_start':time.time(),'busy':False,'reports':[],
       'world':None,'start':0.,'tracks':{},'seen':set(),'gone':[],'peak':0,'opening':None,
       'last_sample':-1.,'last_progress':-1.,'stalls':{},'overlaps':{},'screens':set(),'capture':None}

def distance(a,b): return math.hypot(a[0]-b[0],a[1]-b[1])
def vector(v): return [round(v.x,2),round(v.y,2),round(v.z,2)]

def finish(error=None):
    report={'status':'FAIL' if error else 'PASS','error':error,'simulation':'Real PIE AI at 4x time; 180 game seconds per beach',
            'maps':state['reports']}
    (output/'crowd-route-runtime.json').write_text(json.dumps(report,indent=2)+'\n')
    summary={'status':report['status'],'error':error,'maps':[
        {k:v for k,v in row.items() if k not in ['visitor_tracks','departures']} for row in state['reports']]}
    unreal.log('HF_CROWD_ROUTE_RESULT '+json.dumps(summary))
    unreal.unregister_slate_post_tick_callback(handle)
    if levels.is_in_play_in_editor(): levels.editor_request_end_play()
    unreal.SystemLibrary.quit_editor()

def begin():
    name,width,length,cap=maps[state['index']]
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    position=unreal.Vector(-1500,-length*.55,1100 if length==6000 else 900)
    target=unreal.Vector(width*.65,0,120)
    unreal.EditorLevelLibrary.set_level_viewport_camera_info(position,unreal.MathLibrary.find_look_at_rotation(position,target))
    state.update(phase='starting',next=time.time()+2.,world=None,tracks={},seen=set(),gone=[],peak=0,opening=None,
                 last_sample=-1.,last_progress=-1.,stalls={},overlaps={},screens=set(),capture=None)
    levels.editor_play_simulate()

def sample(world,crowd,now):
    name,width,length,cap=maps[state['index']]
    pawns=unreal.GameplayStatics.get_all_actors_of_class(world,crowd.get_editor_property('pedestrian_class'))
    live=set(); state['peak']=max(state['peak'],len(pawns));assert len(pawns)<=cap,(name,'population cap',len(pawns))
    if now>=5 and state['opening'] is None:state['opening']=len(pawns)
    scenery=[]
    for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.StaticMeshActor):
        label=a.get_actor_label()
        if not label.startswith('EnvPolish_') or label in ['EnvPolish_SkyDome','EnvPolish_DistantSea']:continue
        o,e=a.get_actor_bounds(False)
        if e.z*2>=80:scenery.append((label,o,e))
    for p in pawns:
        key=p.get_path_name();live.add(key)
        point=vector(p.get_actor_location());ai=p.get_controller()
        status=ai.get_move_status().name if isinstance(ai,unreal.AIController) else 'NO_AI'
        track=state['tracks'].get(key)
        if track is None:
            track={'type':str(crowd.get_catch_type(p)),'first_time':round(now,2),'first':point,'last':point,
                   'last_time':round(now,2),'distance':0.,'moving_samples':0,'idle_samples':0,
                   'anchor':point,'anchor_at':now,'max_moving_stall':0.,'south':False,'north':False,'samples':[]}
            state['tracks'][key]=track;state['seen'].add(key)
        track['distance']+=distance(point,track['last'])
        track['last']=point;track['last_time']=round(now,2)
        track['north'] |= point[1]>length*.5-250
        track['south'] |= point[1]<-length*.5+250
        track['moving_samples' if status=='MOVING' else 'idle_samples']+=1
        goal=None
        if isinstance(ai,unreal.AIController):
            points=unreal.AIHelperLibrary.get_current_path_points(ai)
            if points:goal=vector(points[-1])
        # A completed AI path is cleared before the crowd removes the pawn.
        # Retain its final goal across that legitimate short idle interval.
        if goal is not None:track['last_goal']=goal
        track['last_status']=status
        if status!='MOVING' or goal is None or distance(point,goal)<125 or distance(point,track['anchor'])>30:
            track['anchor']=point;track['anchor_at']=now
        else:
            stall=now-track['anchor_at'];track['max_moving_stall']=max(track['max_moving_stall'],stall)
            if stall>=8:state['stalls'][key]={'type':track['type'],'position':point,'goal':goal,'seconds':round(stall,2)}
        # Conservative capsule-versus-scenery bounds test, including nonblocking
        # meshes: overlap candidates must be reviewed rather than hidden by NavMesh.
        cap_component=p.get_component_by_class(unreal.CapsuleComponent)
        radius=cap_component.get_scaled_capsule_radius();half=cap_component.get_scaled_capsule_half_height()
        for label,o,e in scenery:
            if abs(point[0]-o.x)<e.x+radius and abs(point[1]-o.y)<e.y+radius and abs(point[2]-o.z)<e.z+half:
                state['overlaps'][key+'|'+label]={'type':track['type'],'scenery':label,'position':point,
                    'scenery_origin':vector(o),'scenery_extent':vector(e),'time':round(now,2)}
        if not track['samples'] or now-track['samples'][-1]['time']>=3:
            track['samples'].append({'time':round(now,2),'position':point,'status':status})
    for key in state['seen']-live:
        if not any(item['actor']==key for item in state['gone']):
            track=state['tracks'][key]
            # Last observation precedes arrival by up to one sample interval.
            # Require both the final route goal and the last sampled position
            # to approach the same side exit, allowing capsule/arrival radius.
            goal=track.get('last_goal')
            near_exit=bool(goal and abs(goal[1])>=length*.5-250 and
                abs(track['last'][1])>=length*.5-400 and goal[1]*track['last'][1]>0)
            state['gone'].append({'actor':key,'type':track['type'],'last':track['last'],'goal':goal,
                'age':round(now-track['first_time'],2),'near_exit':near_exit})
    if now-state['last_progress']>=30:
        state['last_progress']=now
        unreal.log('HF_CROWD_ROUTE_PROGRESS '+name+' '+json.dumps({'elapsed':round(now,1),'live':len(live),
            'observed':len(state['seen']),'exited':len(state['gone']),'moving_stalls':len(state['stalls']),
            'scenery_overlap_candidates':len(state['overlaps'])}))

def end_map(now):
    name,width,length,cap=maps[state['index']]
    tracks=state['tracks']
    unmoved=[k for k,t in tracks.items() if t['last_time']-t['first_time']>=12 and t['distance']<100]
    report={'map':name,'game_seconds':round(now,1),'opening':state['opening'],'peak':state['peak'],'cap':cap,
        'unique_visitors':len(tracks),'natural_departures':len(state['gone']),
        'all_departures_near_exit':all(t['near_exit'] for t in state['gone']),
        'unmoved_visitors':unmoved,'moving_stalls':state['stalls'],'scenery_overlap_candidates':list(state['overlaps'].values()),
        'north_seen':sum(t['north'] for t in tracks.values()),'south_seen':sum(t['south'] for t in tracks.values()),
        'visitor_tracks':tracks,'departures':state['gone']}
    state['reports'].append(report)
    report['failures']=[message for valid,message in [
        (not unmoved,'visitors never moved'),(not state['stalls'],'persistent moving stalls'),
        (not state['overlaps'],'scenery bounds overlap needs inspection'),
        (state['gone'] and report['all_departures_near_exit'],'natural departures must finish at a side exit'),
        (report['north_seen'] and report['south_seen'],'both beach ends must be observed')]
        if not valid]
    levels.editor_request_end_play();state['phase']='stopping';state['next']=time.time()+1.

def tick(dt):
    if state['busy'] or time.time()<state['next']:return
    state['busy']=True
    try:
        if time.time()-state['wall_start']>480:raise RuntimeError('Crowd route inspection timed out')
        if state['phase']=='load':begin()
        elif state['phase']=='starting':
            world=editor.get_game_world()
            if not world:return
            crowds=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.HumanFishingBeachCrowd)
            if not crowds:return
            state['world']=world;state['crowd']=crowds[0];state['start']=unreal.GameplayStatics.get_time_seconds(world)
            unreal.GameplayStatics.set_global_time_dilation(world,4.)
            state['phase']='running'
        elif state['phase']=='running':
            world=state['world'];unreal.GameplayStatics.set_game_paused(world,False)
            now=unreal.GameplayStatics.get_time_seconds(world)-state['start']
            if now-state['last_sample']>=.5:
                sample(world,state['crowd'],now);state['last_sample']=now
            for at in [35,160]:
                if now>=at and at not in state['screens']:
                    if state['capture'] and not state['capture'].is_task_done():break
                    file=output/(maps[state['index']][0]+'_crowd_'+str(at)+'.png')
                    # Freeze simulation during the GPU readback so a screenshot
                    # hitch cannot skip movement observations or perturb physics.
                    unreal.GameplayStatics.set_game_paused(world,True)
                    state['capture']=unreal.AutomationLibrary.take_high_res_screenshot(1280,720,str(file))
                    state['screens'].add(at);state['phase']='capturing';return
            if now>=180 and (not state['capture'] or state['capture'].is_task_done()):end_map(now)
        elif state['phase']=='capturing':
            if state['capture'].is_task_done():
                unreal.GameplayStatics.set_game_paused(state['world'],False);state['phase']='running'
        elif state['phase']=='stopping':
            if levels.is_in_play_in_editor():return
            state['index']+=1
            if state['index']==len(maps):
                errors=[r['map']+': '+', '.join(r['failures']) for r in state['reports'] if r['failures']]
                if errors:unreal.log_error('; '.join(errors))
                finish('; '.join(errors) if errors else None);return
            state['phase']='load'
    except Exception:
        error=traceback.format_exc();unreal.log_error(error);finish(error)
    finally:state['busy']=False

handle=unreal.register_slate_post_tick_callback(tick)
