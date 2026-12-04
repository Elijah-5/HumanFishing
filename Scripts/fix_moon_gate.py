"""Repair the moon arch collision and keep one screen-space entry instruction."""
import unreal
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve()
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for name in ['L_DeepOcean','L_ShorePrototype','L_ScenicCove','L_MoonlitRuins']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    for a in list(actors.get_all_level_actors()):
        if isinstance(a,unreal.HumanFishingShark):actors.destroy_actor(a);continue
        if a.get_actor_label().startswith('MoonEntry_Collision'):actors.destroy_actor(a);continue
        if a.get_actor_label()=='MoonArt_NorthernMoonGate':
            # The imported convex hull filled the arch opening completely.
            a.set_actor_enable_collision(False)
            a.static_mesh_component.set_collision_profile_name('NoCollision')
            a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if a.get_actor_label()=='MoonArt_MoonRoute':actors.destroy_actor(a);continue
        if isinstance(a,unreal.HumanFishingTravelZone) and 'L_MoonlitRuins' in str(a.get_editor_property('destination_map')):
            a.travel_volume.set_box_extent(unreal.Vector(450,330,320),False)
        for text in a.get_components_by_class(unreal.TextRenderComponent):
            original=str(text.get_editor_property('text'));lines=original.splitlines()
            filtered=[line for line in lines if not any(s in line.lower() for s in ['press e','press [e]','e to ','[e]','e  enter','approach the reef'])]
            if filtered!=lines:text.set_text('\n'.join(filtered))
    if name=='L_DeepOcean':
        cube=unreal.load_asset('/Engine/BasicShapes/Cube')
        for label,location,size in [
            ('Left',(-450,2700,-700),(220,1120,1000)),
            ('Right',(450,2700,-700),(220,1120,1000)),
            ('Top',(0,2700,-290),(680,1120,180)),
            ('Bottom',(0,2700,-1240),(1120,1120,80))]:
            a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*location))
            a.set_actor_label('MoonEntry_Collision'+label);a.static_mesh_component.set_static_mesh(cube)
            a.set_actor_scale3d(unreal.Vector(*(v/100 for v in size)))
            a.static_mesh_component.set_collision_profile_name('BlockAll')
            a.static_mesh_component.set_visibility(False);a.set_actor_hidden_in_game(True)
    assert levels.save_current_level()
unreal.log('HF_MOON_GATE_REPAIRED')
