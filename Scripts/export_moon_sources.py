"""Inspect the authored beach and export the existing CC0 visitor for derivatives."""
import unreal,json
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve()
out=project/'Saved/MoonSources';out.mkdir(parents=True,exist_ok=True)
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog')
types=catalog.get_editor_property('types')
base=types['BeachTourist'].get_editor_property('beach_mesh') or unreal.load_asset('/Game/HumanFishing/Fishing/Art/SK_BeachHuman')
task=unreal.AssetExportTask();task.object=base;task.filename=str(out/'VisitorBase.fbx')
task.automated=True;task.prompt=False;task.replace_identical=True
task.exporter=unreal.SkeletalMeshExporterFBX()
assert unreal.Exporter.run_asset_export_task(task)
data={'base_mesh':base.get_path_name(),'skeleton':base.get_editor_property('skeleton').get_path_name(),'maps':{}}
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for name in ['L_ScenicCove','L_DeepOcean']:
 levels.load_level('/Game/HumanFishing/Maps/'+name)
 rows=[]
 for a in actors.get_all_level_actors():
  loc=a.get_actor_location();origin,extent=a.get_actor_bounds(False)
  c=a.get_component_by_class(unreal.StaticMeshComponent)
  mesh=c.get_editor_property('static_mesh') if c else None
  rows.append(dict(label=a.get_actor_label(),kind=a.get_class().get_name(),loc=list(loc.to_tuple()),scale=list(a.get_actor_scale3d().to_tuple()),extent=list(extent.to_tuple()),mesh=mesh.get_path_name() if mesh else None))
 data['maps'][name]=rows
(out/'manifest.json').write_text(json.dumps(data,indent=2))
unreal.log('HF_MOON_SOURCES_READY '+json.dumps({k:data[k] for k in ['base_mesh','skeleton']}))
