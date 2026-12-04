"""Capture both real registered visitors through the restroom spawn API.

This forces the two IDs for a visual identity check, separate from the unmodified
natural-arrival audit. A transient one-type catalog is restored immediately;
no asset/map is saved. Everything uses an isolated runtime profile.
"""
import json,os,time,traceback
from pathlib import Path
import unreal

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
out=Path(unreal.Paths.project_saved_dir()).resolve()/'Validation/LegendaryAudit'
out.mkdir(parents=True,exist_ok=True)
state={'phase':'start','next':0.,'busy':False,'start':time.time()}
kinds=os.environ.get('HF_IDENTITY_TYPES','Elijah,TideOracle').split(',')
assert 1<len(kinds)<=3
title='-and-'.join(kinds)

def finish(error=None):
    if error:unreal.log_error(error)
    unreal.unregister_slate_post_tick_callback(handle)
    if levels.is_in_play_in_editor():levels.editor_request_end_play()
    unreal.SystemLibrary.quit_editor()

def tick(dt):
    if state['busy'] or time.time()<state['next']:return
    state['busy']=True
    try:
        if time.time()-state['start']>150:raise RuntimeError('Identity capture timeout')
        if state['phase']=='start':
            assert levels.load_level('/Game/HumanFishing/Maps/L_MoonlitRuins')
            camera=actors.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(400,0,175))
            camera.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(camera.get_actor_location(),unreal.Vector(1000,0,105)),False)
            camera.camera_component.set_field_of_view(65)
            state['camera']=camera;levels.editor_play_simulate();state.update(phase='spawn',next=time.time()+3.);return
        if state['phase']=='spawn':
            world=editor.get_game_world()
            if not world:return
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            crowds=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.HumanFishingBeachCrowd)
            fish=unreal.GameplayStatics.get_player_pawn(world,0)
            if not pc or not fish or not crowds:return
            crowd=crowds[0];catalog=crowd.get_editor_property('catalog')
            types=catalog.get_editor_property('types')
            found={}
            for index,kind in enumerate(kinds):
                y=(index-(len(kinds)-1)*.5)*(330 if len(kinds)==2 else 260)
                people=unreal.GameplayStatics.get_all_actors_of_class(world,crowd.get_editor_property('pedestrian_class'))
                pawn=next((p for p in people if str(crowd.get_catch_type(p))==kind),None)
                if not pawn:
                    preview=unreal.HumanFishingCatalog()
                    preview.set_editor_property('types',{kind:types[kind]})
                    crowd.set_editor_property('catalog',preview)
                    try:pawn=crowd.spawn_restroom_visitor(unreal.Vector(1000,y,0),unreal.Rotator(yaw=180))
                    finally:crowd.set_editor_property('catalog',catalog)
                assert pawn, 'Registered visitor spawn failed: '+kind
                if pawn.get_controller():pawn.get_controller().stop_movement()
                pawn.get_component_by_class(unreal.CharacterMovementComponent).disable_movement()
                pawn.set_actor_location_and_rotation(unreal.Vector(1000,y,80.15),unreal.Rotator(yaw=180),False,False)
                found[kind]={'registered_id':str(crowd.get_catch_type(pawn)),
                    'mesh':pawn.get_component_by_class(unreal.SkeletalMeshComponent).get_editor_property('skeletal_mesh_asset').get_path_name(),
                    'actor':pawn.get_path_name(),'position':str(pawn.get_actor_location())}
            assert len({item['mesh'] for item in found.values()})==len(kinds)
            for pawn in unreal.GameplayStatics.get_all_actors_of_class(world,crowd.get_editor_property('pedestrian_class')):
                if pawn.get_path_name() not in {item['actor'] for item in found.values()}:pawn.set_actor_hidden_in_game(True)
            crowd.set_actor_tick_enabled(False);fish.set_actor_hidden_in_game(True)
            (out/(title+'.json')).write_text(json.dumps({'method':'Actual SIE registered visitors; forced IDs via transient one-type catalog and restroom API, not a random-odds test','left_to_right':kinds,'visitors':found},indent=2)+'\n')
            state.update(phase='capture',next=time.time()+3.);return
        if state['phase']=='capture':
            state['task']=unreal.AutomationLibrary.take_high_res_screenshot(1280,720,str(out/(title+'.png')),camera=state['camera'])
            state.update(phase='waiting',next=time.time()+1.);return
        if state['phase']=='waiting' and state['task'].is_task_done():
            unreal.log('HF_LEGENDARY_IDENTITY_CAPTURE_PASS');finish()
    except Exception:finish(traceback.format_exc())
    finally:state['busy']=False

handle=unreal.register_slate_post_tick_callback(tick)
