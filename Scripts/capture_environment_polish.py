"""Capture the actual assembled UE maps, without saving presentation cameras."""
import unreal, time
from pathlib import Path

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
output = Path(unreal.Paths.project_saved_dir()).resolve()/'EnvironmentPolish/Captures'
output.mkdir(parents=True,exist_ok=True)
views = [
    ('L_ScenicCove','CoveOverview',(-2700,-3800,1500),(1250,0,120),72),
    ('L_ScenicCove','CovePromenade',(-500,-1500,380),(1420,250,150),72),
    ('L_MoonlitRuins','RuinsOverview',(-1700,-3600,1300),(2500,0,120),72),
    ('L_MoonlitRuins','RuinsArcade',(800,-2200,280),(2760,-700,160),68),
    ('L_DeepOcean','MoonGateway',(0,1350,-650),(0,2700,-880),68)]
state = {'index':0,'task':None,'camera':None,'map':None,'next':0.,'start':time.time(),'busy':False}

def setup():
    state['busy']=True
    name,label,position,target,fov = views[state['index']]
    changed = name!=state['map']
    if changed:
        assert levels.load_level('/Game/HumanFishing/Maps/'+name); state['map']=name
        state['camera']=actors.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(*position))
        # Runtime signs billboard in Tick. Hide their unticked editor copies in
        # architecture captures; no presentation camera or visibility is saved.
        for a in actors.get_all_level_actors():
            if isinstance(a,unreal.HumanFishingTravelZone):
                for c in a.get_components_by_class(unreal.TextRenderComponent):c.set_visibility(False)
    camera=state['camera']; rotation=unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*position),unreal.Vector(*target))
    camera.set_actor_location_and_rotation(unreal.Vector(*position),rotation,False,False)
    camera.camera_component.set_field_of_view(fov)
    unreal.EditorLevelLibrary.set_level_viewport_camera_info(unreal.Vector(*position),rotation)
    state['next']=time.time()+(18 if changed else 4)
    state['busy']=False

def tick(dt):
    try:
        if state['busy'] or time.time()<state['next']: return
        if time.time()-state['start']>600: raise RuntimeError('Environment capture timeout')
        if state['task']:
            if not state['task'].is_task_done(): return
            state['task']=None; state['index']+=1
            if state['index']==len(views):
                unreal.unregister_slate_post_tick_callback(handle)
                unreal.log('HF_ENVIRONMENT_CAPTURES_COMPLETE'); unreal.SystemLibrary.quit_editor(); return
            setup(); return
        name,label,_,_,_=views[state['index']]
        state['busy']=True
        state['task']=unreal.AutomationLibrary.take_high_res_screenshot(1280,720,str(output/(label+'.png')),camera=state['camera'])
        state['busy']=False; state['next']=time.time()+2
        unreal.log('HF_ENVIRONMENT_CAPTURE '+label)
    except Exception:
        import traceback; unreal.log_error(traceback.format_exc())
        unreal.unregister_slate_post_tick_callback(handle); unreal.SystemLibrary.quit_editor()
setup()
handle=unreal.register_slate_post_tick_callback(tick)
