import unreal,json
from pathlib import Path
report={}
for path in ['/Game/HumanFishing/Fishing/Art/SK_BeachHuman','/Game/HumanFishing/MoonlitRuins/Visitors/SK_TideOracle']:
 mesh=unreal.load_asset(path);data=mesh.get_editor_property('asset_import_data');record={}
 for prop in ['convert_scene','convert_scene_unit','force_front_x_axis','import_rotation','import_translation','import_uniform_scale','preserve_local_transform','use_t0_as_ref_pose','update_skeleton_reference_pose']:
  try:record[prop]=str(data.get_editor_property(prop))
  except Exception:pass
 report[path]=record
unreal.log('HF_IMPORT_SETTINGS '+json.dumps(report))
