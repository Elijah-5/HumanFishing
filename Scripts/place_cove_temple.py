"""Turn the Scenic Cove lounge chairs to face the sea and crown the headland behind the promenade with a temple."""
import math
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
chair_mesh = unreal.load_asset('/Game/BeachProps/beach_chair')
temple_mesh = unreal.load_asset('/Game/HumanFishing/EnvironmentPolish/GreekTemple/SM_GreekTemple')
assert chair_mesh and temple_mesh
assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')

# beach_chair's backrest stands on its local -Y side, so a seated visitor looks along local +Y.
# Rotate about the bounds centre so the chair turns in place rather than swinging around its offset pivot.
for a in actors.get_all_level_actors():
    if not a.get_actor_label().startswith('EnvPolish_CoveLounge'):
        continue
    yaw = a.get_actor_rotation().yaw
    facing_x = math.cos(math.radians(yaw + 90))
    if facing_x < 0:
        continue
    before, _ = a.get_actor_bounds(False)
    a.set_actor_rotation(unreal.Rotator(0, 0, yaw + 180), False)
    after, _ = a.get_actor_bounds(False)
    a.set_actor_location(a.get_actor_location() + unreal.Vector(before.x - after.x, before.y - after.y, 0), False, False)
    unreal.log('HF_COVE_LOUNGE %s yaw %.0f -> %.0f' % (a.get_actor_label(), yaw, a.get_actor_rotation().yaw))

# The flat top of CliffGroup04 behind the promenade: about 7 m by 6 m at Z 729 (surveyed with traces).
label = 'Cove_HeadlandTemple'
for a in actors.get_all_level_actors():
    if a.get_actor_label() == label:
        actors.destroy_actor(a)
centre = (3170, 60)
plateau = 729.
long_side = 620.
bounds = temple_mesh.get_bounds()
scale = long_side / (bounds.box_extent.y * 2)
base = (bounds.origin.z - bounds.box_extent.z) * scale
# The mesh's long axis is local Y; yaw 90 lays it along X so the pediment faces the sea.
temple = actors.spawn_actor_from_object(temple_mesh, unreal.Vector(centre[0], centre[1], plateau - base - 10), unreal.Rotator(0, 0, 90))
temple.set_actor_scale3d(unreal.Vector(scale, scale, scale))
temple.set_actor_label(label)
temple.set_folder_path('EnvironmentPolish')
component = temple.static_mesh_component
component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
component.set_editor_property('can_ever_affect_navigation', False)
component.set_editor_property('cast_shadow', True)

# Every corner of the base must rest on the plateau rather than overhang the cliff.
world = editor.get_editor_world()
rocks = [c for a in actors.get_all_level_actors() if 'CliffGroup' in a.get_actor_label()
         for c in a.get_components_by_class(unreal.StaticMeshComponent)]
# The decorative rock ships without collision; enable it only for this check and restore it before saving.
visibility = unreal.CollisionChannel.ECC_VISIBILITY
original = [(c, c.get_collision_enabled(), c.get_collision_response_to_channel(visibility)) for c in rocks]
for c in rocks:
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
    c.set_collision_response_to_channel(visibility, unreal.CollisionResponseType.ECR_BLOCK)
o, e = temple.get_actor_bounds(False)
for dx in (-1, 1):
    for dy in (-1, 1):
        x, y = o.x + dx * (e.x - 20), o.y + dy * (e.y - 20)
        hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 3000), unreal.Vector(x, y, -500),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [temple], unreal.DrawDebugTrace.NONE, True)
        hit = hit.to_tuple() if hit else (False,)
        assert hit[0] and abs(hit[5].z - plateau) < 15, 'Temple corner (%d, %d) overhangs: %s' % (x, y, hit[5].z if hit[0] else None)
for c, enabled, response in original:
    c.set_collision_enabled(enabled)
    c.set_collision_response_to_channel(visibility, response)

assert levels.save_current_level()
unreal.log('HF_COVE_TEMPLE placed at (%d, %d, %.0f) scale %.2f size=(%.0f, %.0f, %.0f)' % (
    centre[0], centre[1], plateau, scale, e.x * 2, e.y * 2, e.z * 2))
