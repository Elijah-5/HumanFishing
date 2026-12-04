"""Read-only capsule clearance and visible-ceiling check after reef dressing."""
import json
from pathlib import Path
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HumanFishing/Maps/L_DeepOcean')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
# The keyed leaves intentionally block until opened; inspect the fixed frame.
ignored = [a for a in actors if isinstance(a, unreal.HumanFishingTravelZone)]
results = []
for route in ['east', 'west', 'north']:
    for offset in [-90, 0, 90]:
        if route == 'north':
            start, end = (offset, 2300, -950), (offset, 2940, -950)
        else:
            sign = 1 if route == 'east' else -1
            start, end = (sign*2180, offset, -950), (sign*2940, offset, -950)
        hit = unreal.SystemLibrary.capsule_trace_single(
            world, unreal.Vector(*start), unreal.Vector(*end), 40, 75,
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignored,
            unreal.DrawDebugTrace.NONE)
        item = {'route': route, 'start': start, 'end': end,
                'radius': 40, 'half_height': 75, 'clear': hit is None}
        results.append(item)
        assert item['clear'], ('Fixed reef/gateway blocks passage', item, str(hit))
surface = next(a for a in actors if a.get_actor_label() == 'DeepOcean_WaterSurface')
component = surface.get_component_by_class(unreal.StaticMeshComponent)
assert not component.is_visible()
assert component.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
assert any(a.get_actor_label() == 'Atmosphere_DeepWaterDome' for a in actors)
out = Path(unreal.Paths.project_saved_dir())/'EnvironmentPolish/deep-passage-checks.json'
out.write_text(json.dumps({'passages': results, 'visible_water_ceiling': False,
                           'fixed_frame_only': True}, indent=2)+'\n')
unreal.log('HF_DEEP_PASSAGES_PASS 9 capsule sweeps; no visible water ceiling')
