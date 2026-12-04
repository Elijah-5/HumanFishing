"""Bake and inspect the supplied display bay before glass/inside corrections."""
import bpy,json,sys
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'Scripts'))
from gallery_asset_common import bake_pair,bounds,render_views
OUT=ROOT/'SourceArt/Gallery/Final/EmeraldShrine';REVIEW=ROOT/'Saved/Gallery/EmeraldShrine'
high,low,albedo,orm,counts=bake_pair('/private/tmp/hf-emerald-shrine/raw',OUT,'EmeraldShrine')
lo,hi=bounds(low);scale=3.8/(hi.z-lo.z);center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
for obj in [high,low]:
    for v in obj.data.vertices:v.co=(v.co-center)*scale
    obj.data.update()
bpy.data.objects.remove(high,do_unlink=True);bpy.data.orphans_purge(do_local_ids=True,do_linked_ids=True,do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(REVIEW/'baked-before-glass.blend'))
render_views(REVIEW,[low],'BeforeGlass')
(REVIEW/'bake-stats.json').write_text(json.dumps(counts,indent=2));print('HF_EMERALD_BAKED',flush=True)
