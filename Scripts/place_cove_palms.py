"""Dress Scenic Cove with four palm clusters along the back edge of the visitor roaming area."""
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
palm_class = unreal.EditorAssetLibrary.load_blueprint_class('/Game/Beach/BP_PalmCluster')
assert palm_class

# Ground-level props reach about 190 units from a cluster's centre; the leaning canopies overhang higher up.
footprint = 200.
# Centres sit between the cove's rear-to-shore lanes, behind the roaming area and in front of the pavilions.
# Yaws match the four clusters on the original shore.
spots = [((1060, -750), 90), ((1060, 80), -80), ((1060, 880), 100), ((1060, 1480), -5)]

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

for a in actors.get_all_level_actors():
    if a.get_actor_label().startswith('Cove_PalmCluster'):
        actors.destroy_actor(a)

ignored = ('BeachZone', 'Landscape', 'NAV_', 'RecastNavMesh', 'SkyDome', 'DistantSea', 'FishingWater', 'Headland', 'CliffGroup', 'Palm')
for index, ((x, y), yaw) in enumerate(spots):
    box = (x - footprint, x + footprint, y - footprint, y + footprint)
    assert minx <= box[0] and box[1] <= maxx and miny <= box[2] and box[3] <= maxy, 'Off the sand: %s' % ((x, y),)
    for zone in keep_clear:
        assert not overlaps(box, zone), 'Cluster at %s blocks visitor space %s' % ((x, y), zone)
    for a in actors.get_all_level_actors():
        label = a.get_actor_label()
        if any(part in label for part in ignored) or label.startswith('Cove_PalmCluster'):
            continue
        o, e = a.get_actor_bounds(False)
        # Only props standing on the sand can collide visually with the cluster's ground cover.
        if e.x > 3000 or e.y > 3000 or o.z - e.z > top + 80 or (e.x < 1 and e.y < 1):
            continue
        assert not overlaps(box, (o.x - e.x, o.x + e.x, o.y - e.y, o.y + e.y)), 'Cluster at %s overlaps %s' % ((x, y), label)
    palm = actors.spawn_actor_from_class(palm_class, unreal.Vector(x, y, top), unreal.Rotator(0, 0, yaw))
    # The Blueprint's meshes collide by default; like the clusters on the original shore, these are scenery only.
    # Each property edit reruns the construction script and recreates the components, so look every one up afresh.
    palm.set_actor_enable_collision(False)
    for name in [c.get_name() for c in palm.get_components_by_class(unreal.StaticMeshComponent)]:
        component = next(c for c in palm.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == name)
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component = next(c for c in palm.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == name)
        component.set_editor_property('can_ever_affect_navigation', False)
    for component in palm.get_components_by_class(unreal.StaticMeshComponent):
        assert component.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION, component.get_name()
        assert not component.get_editor_property('can_ever_affect_navigation'), component.get_name()
    palm.set_actor_label('Cove_PalmCluster%d' % index)
    palm.set_folder_path('Beach')
    unreal.log('HF_COVE_PALMS placed %s at (%d, %d) yaw %d' % (palm.get_actor_label(), x, y, yaw))

assert levels.save_current_level()
unreal.log('HF_COVE_PALMS saved %d clusters' % len(spots))
