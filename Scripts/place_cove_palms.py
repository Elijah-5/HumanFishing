"""Dress Scenic Cove with four palm clusters along the back edge of the visitor roaming area.

Only the three palm trunks in each cluster collide; rocks, flowers and ground cover are walk-through scenery.
"""
import math
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
palm_class = unreal.EditorAssetLibrary.load_blueprint_class('/Game/Beach/BP_PalmCluster')
assert palm_class

# Ground-level props reach at most 182 units from a cluster's centre; the leaning canopies overhang higher up.
footprint = 190.
# At unit scale SM_PalmLeaning's trunk meets the ground 249 units behind its pivot, leaning along local +X.
trunk_back = 249.
trunk_radius = 40.
# Centres sit between the rear-to-shore lanes that check_environment_paths.py starts at X 1080.
lane_starts = [(1080., y) for y in (-2500, -1700, -800, 0, 800, 1700, 2500)]
spots = [(1050, -400), (1050, 400), (1050, 1250), (1050, 2100)]
# The three trees fan out about 120 degrees apart, so every heading is tried and the one that clears everything
# while keeping the frontmost trunk base furthest from the roaming area wins.
yaws = range(0, 360, 5)

assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')
crowd = next(a for a in actors.get_all_level_actors() if isinstance(a, unreal.HumanFishingBeachCrowd))
origin, extent = crowd.get_editor_property('beach').get_actor_bounds(False)
minx, maxx, miny, maxy, top = origin.x - extent.x, origin.x + extent.x, origin.y - extent.y, origin.y + extent.y, origin.z + extent.z
sx, sy = maxx - minx, maxy - miny
# Mirrors AHumanFishingBeachCrowd::GetBeachLayout, with a margin for a visitor's capsule.
margin = 40.
roaming = (minx + sx * .12 - margin, minx + sx * .45 + margin, miny + sy * .22 - margin, maxy - sy * .22 + margin)
keep_clear = [roaming,
              (minx, minx + sx * .61 + margin, maxy - 115 - 300, maxy),    # north entry lane
              (minx, minx + sx * .61 + margin, miny, miny + 115 + 300)]    # south entry lane
restroom = next((a for a in actors.get_all_level_actors() if a.get_actor_label() == 'Cove_BeachRestroom'), None)
if restroom:
    door = next(c for c in restroom.get_components_by_class(unreal.ArrowComponent) if c.get_name() == 'exitpoint').get_world_location()
    keep_clear.append((roaming[1] - margin, door.x + margin, door.y - 80 - margin, door.y + 80 + margin))

def overlaps(a, b):
    return a[0] < b[1] and b[0] < a[1] and a[2] < b[3] and b[2] < a[3]

def solid(component):
    return component.get_name().startswith('tree')

def trunk_bases(palm):
    bases = []
    for c in palm.get_components_by_class(unreal.StaticMeshComponent):
        if solid(c):
            p, heading, back = c.get_world_location(), math.radians(c.get_world_rotation().yaw), trunk_back * c.get_world_scale().x
            bases.append((p.x - back * math.cos(heading), p.y - back * math.sin(heading)))
    return bases

for a in actors.get_all_level_actors():
    if a.get_actor_label().startswith('Cove_PalmCluster'):
        actors.destroy_actor(a)
ignored = ('BeachZone', 'Landscape', 'NAV_', 'RecastNavMesh', 'SkyDome', 'DistantSea', 'FishingWater', 'Headland', 'CliffGroup', 'Palm')
props = []
for a in actors.get_all_level_actors():
    label = a.get_actor_label()
    if any(part in label for part in ignored) or label.startswith('Cove_PalmCluster'):
        continue
    o, e = a.get_actor_bounds(False)
    # Only props standing on the sand can collide with the cluster's ground cover or trunks.
    if e.x > 3000 or e.y > 3000 or o.z - e.z > top + 80 or (e.x < 1 and e.y < 1):
        continue
    props.append((label, (o.x - e.x, o.x + e.x, o.y - e.y, o.y + e.y)))

def problems(boxes):
    found = []
    for box in boxes:
        if not (minx <= box[0] and box[1] <= maxx and miny <= box[2] and box[3] <= maxy):
            found.append('off the sand')
        found += ['blocks visitor space %s' % (zone,) for zone in keep_clear if overlaps(box, zone)]
        found += ['overlaps ' + label for label, other in props if overlaps(box, other)]
    return found

for index, (x, y) in enumerate(spots):
    ground = (x - footprint, x + footprint, y - footprint, y + footprint)
    assert not problems([ground]), 'Cluster at %s: %s' % ((x, y), problems([ground]))
    fits = []
    for yaw in yaws:
        palm = actors.spawn_actor_from_class(palm_class, unreal.Vector(x, y, top), unreal.Rotator(0, 0, yaw))
        bases = trunk_bases(palm)
        actors.destroy_actor(palm)
        issues = problems([(bx - trunk_radius, bx + trunk_radius, by - trunk_radius, by + trunk_radius) for bx, by in bases])
        issues += ['trunk near lane start %s' % (s,) for s in lane_starts for bx, by in bases if math.hypot(bx - s[0], by - s[1]) < 90]
        if not issues:
            fits.append((min(bx for bx, by in bases), yaw))
    assert fits, 'No heading fits the cluster at %s' % ((x, y),)
    palm = actors.spawn_actor_from_class(palm_class, unreal.Vector(x, y, top), unreal.Rotator(0, 0, max(fits)[1]))
    # Each property edit reruns the construction script and recreates the components, so look every one up afresh.
    for name in [c.get_name() for c in palm.get_components_by_class(unreal.StaticMeshComponent) if not solid(c)]:
        component = next(c for c in palm.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == name)
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component = next(c for c in palm.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == name)
        component.set_editor_property('can_ever_affect_navigation', False)
    assert palm.get_actor_enable_collision()
    for component in palm.get_components_by_class(unreal.StaticMeshComponent):
        collides = component.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION
        assert collides == solid(component), component.get_name()
        assert component.get_editor_property('can_ever_affect_navigation') == solid(component), component.get_name()
    palm.set_actor_label('Cove_PalmCluster%d' % index)
    palm.set_folder_path('Beach')
    unreal.log('HF_COVE_PALMS placed %s at (%d, %d) yaw %d; trunk bases %s' % (
        palm.get_actor_label(), x, y, palm.get_actor_rotation().yaw, [(round(bx), round(by)) for bx, by in trunk_bases(palm)]))

assert levels.save_current_level()
unreal.log('HF_COVE_PALMS saved %d clusters' % len(spots))
