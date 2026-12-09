"""Place the restroom in Scenic Cove, in the gap between the first two pavilions, facing the sea."""
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
restroom_class = unreal.EditorAssetLibrary.load_blueprint_class('/Game/Beach/BP_BeachRestroom')
assert restroom_class
label = 'Cove_BeachRestroom'

def sand_top(level):
    for a in actors.get_all_level_actors():
        if isinstance(a, unreal.HumanFishingBeachCrowd):
            origin, extent = a.get_editor_property('beach').get_actor_bounds(False)
            return origin.z + extent.z
    raise RuntimeError('No beach crowd in ' + level)

# Keep the same height above the sand as the restroom on the original shore.
assert levels.load_level('/Game/HumanFishing/Maps/L_ShorePrototype')
shore = next(a for a in actors.get_all_level_actors() if a.get_class() == restroom_class)
height = shore.get_actor_location().z - sand_top('L_ShorePrototype')

assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')
for a in actors.get_all_level_actors():
    if a.get_actor_label() == label:
        actors.destroy_actor(a)
location = unreal.Vector(1450, -1600, sand_top('L_ScenicCove') + height)
# Yaw 90 points the door and exit marker at the water (-X), where visitors roam.
restroom = actors.spawn_actor_from_class(restroom_class, location, unreal.Rotator(0, 0, 90))
restroom.set_actor_label(label)
restroom.set_folder_path('Beach')

origin, extent = restroom.get_actor_bounds(True)
ignored = ('BeachZone', 'Landscape', 'NAV_', 'RecastNavMesh', 'SkyDome', 'DistantSea', 'FishingWater', label)
for a in actors.get_all_level_actors():
    if a == restroom or any(part in a.get_actor_label() for part in ignored):
        continue
    o, e = a.get_actor_bounds(True)
    if e.x > 3000 or e.y > 3000 or (e.x < 1 and e.y < 1):
        continue
    overlap = abs(o.x - origin.x) < e.x + extent.x and abs(o.y - origin.y) < e.y + extent.y and abs(o.z - origin.z) < e.z + extent.z
    assert not overlap, 'Restroom overlaps ' + a.get_actor_label()

assert unreal.HumanFishingEditorLibrary.rebuild_beach_navigation()
world = editor.get_editor_world()
exit_marker = next(c for c in restroom.get_components_by_class(unreal.ArrowComponent) if c.get_name() == 'exitpoint')
exit_point = exit_marker.get_world_location()
for start, end in [((exit_point.x, exit_point.y, 0), (500, -1200, 0)),
                   ((1080, -1700, 0), (80, -1700, 0)),
                   ((450, -2650, 0), (450, 2650, 0))]:
    path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, unreal.Vector(*start), unreal.Vector(*end))
    assert path and path.is_valid() and not path.is_partial(), 'Blocked route %s -> %s' % (start, end)
    unreal.log('HF_COVE_RESTROOM_PATH %s -> %s' % (start, end))

assert levels.save_current_level()
unreal.log('HF_COVE_RESTROOM placed at %s exit=%s bounds=%s' % (location, exit_point, extent))
