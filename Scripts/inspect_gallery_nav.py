"""Inspect the three expanded shoreline navigation lanes without saving."""
import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
for level in ['L_ScenicCove','L_MoonlitRuins']:
    levels.load_level('/Game/HumanFishing/Maps/'+level)
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for y in [-2400,0,2400]:
        for x in [600,900,1450]:
            route=unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(x,y,60),unreal.Vector(120,y,0))
            unreal.log('HF_NAV_LANE '+level+' '+str((x,y))+' valid='+str(route.is_valid() if route else None)+' partial='+str(route.is_partial() if route else None)+' points='+str(list(route.path_points) if route else []))
