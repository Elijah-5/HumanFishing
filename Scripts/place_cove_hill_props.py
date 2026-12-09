"""Scatter ruins and pale daisies over the Scenic Cove headland.

The ruins stand at the front of CliffGroup01's flat top (Z 870), the highest forward ledge, so the whole colonnade
reads from the water above the pavilion roofs and palms. Daisies grow in loose white patches around the ruins and
in front of the temple.
"""
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
root = '/Game/HumanFishing/EnvironmentPolish'
meshes = {name: unreal.load_asset('%s/%s' % (root, path)) for name, path in [
    ('column', 'GreekRuins/IonicColumn/SM_IonicColumn'),
    ('stump', 'GreekRuins/BrokenColumn/SM_BrokenColumn'),
    ('fallen', 'GreekRuins/FallenColumns/SM_FallenColumns'),
    ('daisies', 'HillFlowers/Daisies/SM_Daisies')]}
assert all(meshes.values()), meshes
# Slot 0 holds the flower heads, slot 1 the stems.
daisy_tints = [unreal.load_asset('%s/HillFlowers/Daisies/%s' % (root, name)) for name in ('MI_Daisies_Head', 'MI_Daisies_Stem')]
assert all(daisy_tints), daisy_tints

# (mesh, x, y, yaw, scale). All four meshes have their pivot at the base.
props = [('column', 2420, -2120, 10, 1.6), ('column', 2420, -1980, 55, 1.6), ('stump', 2470, -1860, 30, 1.4),
         ('fallen', 2600, -1960, 80, 1.4),
         ('daisies', 2340, -2050, 0, .7), ('daisies', 2350, -1900, 140, .7), ('daisies', 2520, -2200, 70, .7),
         ('daisies', 2700, -1800, 200, .7), ('daisies', 2560, -1760, 110, .7), ('daisies', 2760, -2150, 30, .7),
         ('daisies', 2810, -90, 25, .7), ('daisies', 2810, 150, 200, .7)]

assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')
world = editor.get_editor_world()
for a in actors.get_all_level_actors():
    if a.get_actor_label().startswith('Cove_Hill_'):
        actors.destroy_actor(a)

# The decorative rock ships without collision; enable it only for the ground traces and restore it before saving.
visibility = unreal.CollisionChannel.ECC_VISIBILITY
rocks = [c for a in actors.get_all_level_actors() if 'CliffGroup' in a.get_actor_label()
         for c in a.get_components_by_class(unreal.StaticMeshComponent)]
original = [(c, c.get_collision_enabled(), c.get_collision_response_to_channel(visibility)) for c in rocks]
for c in rocks:
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
    c.set_collision_response_to_channel(visibility, unreal.CollisionResponseType.ECR_BLOCK)

def ground(x, y, ignore):
    hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 3000), unreal.Vector(x, y, -500),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ignore, unreal.DrawDebugTrace.NONE, True)
    hit = hit.to_tuple() if hit else (False,)
    assert hit[0], 'No ground at (%d, %d)' % (x, y)
    return hit[5].z

placed = []
for index, (kind, x, y, yaw, scale) in enumerate(props):
    z = ground(x, y, placed)
    prop = actors.spawn_actor_from_object(meshes[kind], unreal.Vector(x, y, z - 4), unreal.Rotator(0, 0, yaw))
    prop.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    prop.set_actor_label('Cove_Hill_%s%d' % (kind.capitalize(), index))
    prop.set_folder_path('EnvironmentPolish')
    component = prop.static_mesh_component
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    component.set_editor_property('can_ever_affect_navigation', False)
    if kind == 'daisies':
        for slot, material in enumerate(daisy_tints):
            component.set_material(slot, material)
    placed.append(prop)
    o, e = prop.get_actor_bounds(False)
    for dx in (-1, 1):
        for dy in (-1, 1):
            corner = ground(o.x + dx * e.x * .8, o.y + dy * e.y * .8, placed)
            assert abs(corner - z) < 25, '%s at (%d, %d) overhangs: corner %.0f vs %.0f' % (kind, x, y, corner, z)
    unreal.log('HF_HILL_PROP %s at (%d, %d, %.0f)' % (prop.get_actor_label(), x, y, z))

for c, enabled, response in original:
    c.set_collision_enabled(enabled)
    c.set_collision_response_to_channel(visibility, response)
assert levels.save_current_level()
unreal.log('HF_HILL_PROPS saved %d props' % len(props))
