"""Read-only reference/animated mesh diagnosis plus reproducible cast-range patch."""
import unreal,json,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();out=project/'Saved/VisitorMotion';out.mkdir(parents=True,exist_ok=True)
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog');types=catalog.get_editor_property('types')
report={}
base=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman')
for name in ['BeachTourist','Worker','BusinessMan','Photographer','Elijah','RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']:
 p=types[name];mesh=p.get_editor_property('beach_mesh') or base
 record={'mesh':mesh.get_path_name(),'clips':{}}
 (out/(name+'-reference.txt')).write_text(unreal.HumanFishingEditorLibrary.describe_visitor_skeleton(mesh))
 for kind in ['idle_animation','struggle_animation','water_entry_animation','water_reel_animation','water_return_animation']:
  clip=p.get_editor_property(kind)
  record['clips'][kind]=clip.get_path_name() if clip else None
  if clip:(out/(name+'-'+kind+'.txt')).write_text(unreal.HumanFishingEditorLibrary.describe_visitor_pose(mesh,clip,.35))
 walk=unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman_Anim_CharacterArmature_Walk')
 for t in [.25,.65]:(out/(name+'-walk-'+str(t)+'.txt')).write_text(unreal.HumanFishingEditorLibrary.describe_visitor_pose(mesh,walk,t))
 report[name]=record
for path in ['/Game/HumanFishing/Fishing/BP_BeachHuman','/Game/HumanFishing/Fishing/ABP_BeachHuman']:
 bp=unreal.load_asset(path)
 if not bp:continue
 (out/(bp.get_name()+'.json')).write_text(unreal.HumanFishingEditorLibrary.describe_blueprint(bp))
 if bp.get_name()=='BP_BeachHuman':
  cdo=unreal.get_default_object(bp.generated_class());comp=cdo.get_component_by_class(unreal.SkeletalMeshComponent)
  report['component']={'location':str(comp.get_editor_property('relative_location')),'rotation':str(comp.get_editor_property('relative_rotation')),'scale':str(comp.get_editor_property('relative_scale3d'))}
(out/'report.json').write_text(json.dumps(report,indent=2))
unreal.log('HF_MOTION_INSPECTED '+str(out))
