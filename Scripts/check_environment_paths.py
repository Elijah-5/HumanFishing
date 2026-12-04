"""Focused in-engine checks of coastline continuity after decorative assembly."""
import json
from pathlib import Path
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
report = []
for name,width in [('L_ShorePrototype',1800),('L_ScenicCove',1800),('L_MoonlitRuins',3600)]:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    world = editor.get_editor_world()
    pairs = []
    shore=name=='L_ShorePrototype'
    for y in ([-1250,-850,-400,0,400,850,1250] if shore else [-2500,-1700,-800,0,800,1700,2500]):
        pairs.append(((width*(.45 if shore else .60),y,0),(80,y,0)))
        pairs.append(((width*(.30 if shore else .45),y,0),(80,0,0)))
    end=1300 if shore else 2650
    pairs.append(((width*.25,-end,0),(width*.25,end,0)))
    if shore:
        for y in [-1385,1385]:
            pairs.append(((1098,y,0),(80,y,0)))
            pairs.append(((1098,y,0),(540,0,0)))
    for start,end in pairs:
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world,unreal.Vector(*start),unreal.Vector(*end))
        item = {'map':name,'start':start,'end':end,'valid':bool(path and path.is_valid()),
                'partial':bool(path and path.is_partial()),'points':len(path.path_points) if path else 0}
        report.append(item)
        assert item['valid'] and not item['partial'] and item['points']>=2, item
        unreal.log('HF_COAST_PATH_PASS '+name+' '+str(start)+' -> '+str(end))
out = Path(unreal.Paths.project_saved_dir())/'EnvironmentPolish'
(out/'path-checks.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('HF_ENVIRONMENT_PATH_CHECKS_PASS '+str(len(report)))
