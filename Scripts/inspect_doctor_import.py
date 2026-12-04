"""Report imported bone frames and the live visitor template without edits."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir())/'Saved/DoctorReview'
root.mkdir(parents=True,exist_ok=True)
for name,path in [('Doctor','/Game/HumanFishing/Fishing/Visitors/Doctor/SK_Doctor'),('Base','/Game/HumanFishing/Fishing/Art/SK_BeachHuman')]:
    mesh=unreal.load_asset(path)
    (root/(name+'-skeleton.txt')).write_text(unreal.HumanFishingEditorLibrary.describe_visitor_skeleton(mesh))
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/HumanFishing/Maps/L_MoonlitRuins')
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(a,unreal.HumanFishingBeachCrowd):
        c=unreal.get_default_object(a.get_editor_property('pedestrian_class'))
        m=c.get_component_by_class(unreal.SkeletalMeshComponent)
        unreal.log('HF_DOCTOR_TEMPLATE '+str(m.get_editor_property('relative_rotation'))+' '+str(m.get_editor_property('relative_scale3d')))
