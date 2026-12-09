"""Rebuild Scenic Cove's static navmesh after scenery edits, then save.

Run with run_editor_python.py --async-task. Tiles are rebuilt by the editor's navigation tick, so the task
marks the whole bounds dirty, waits until generation settles, checks key points and only then saves.
"""
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')
world = editor.get_editor_world()
# Moving actors from Python skips the editor's move notifications, so dirty the whole beach instead by toggling
# the sand's navigation flag through a property edit, which re-registers it and its full bounds.
sand = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == 'BeachZone_Blockout').static_mesh_component
assert sand.get_editor_property('can_ever_affect_navigation')
sand.set_editor_property('can_ever_affect_navigation', False)
sand.set_editor_property('can_ever_affect_navigation', True)

# The roaming area's back edge beside each palm cluster, its centre, the restroom exit and the freed bay 05 footprint.
probes = [(820, -400), (820, 400), (820, 1250), (1080, 1700), (500, 0), (1240, -1600), (1725, 2013)]
state = {'ticks': 0, 'settled': 0}

def finish(handle, ok, message):
    unreal.unregister_slate_post_tick_callback(handle)
    (unreal.log if ok else unreal.log_error)(message)
    unreal.SystemLibrary.quit_editor()

def tick(delta):
    state['ticks'] += 1
    building = unreal.NavigationSystemV1.is_navigation_being_built(world)
    state['settled'] = 0 if building else state['settled'] + 1
    if state['ticks'] < 60 or state['settled'] < 30:
        if state['ticks'] > 3000:
            finish(handle, False, 'HF_COVE_NAV timed out waiting for navigation')
        return
    holes = [p for p in probes if unreal.NavigationSystemV1.project_point_to_navigation(
        world, unreal.Vector(p[0], p[1], 0), None, None, unreal.Vector(10, 10, 200)) is None]
    if holes:
        finish(handle, False, 'HF_COVE_NAV holes remain at %s' % holes)
        return
    levels.save_current_level()
    finish(handle, True, 'HF_COVE_NAV rebuilt after %d ticks; all %d probes on the navmesh' % (state['ticks'], len(probes)))

handle = unreal.register_slate_post_tick_callback(tick)
