"""Bake the supplied entrance core and preserve its open swimming corridor."""
import bpy,sys,json,hashlib
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'Scripts'))
from gallery_asset_common import bake_pair,bounds,render_views,export_asset
OUT=ROOT/'SourceArt/Gallery/Final/PearlShell';REVIEW=ROOT/'Saved/Gallery/PearlShell';REVIEW.mkdir(parents=True,exist_ok=True)
SRC=Path('/private/tmp/hf-pearl-shell/raw')
high,low,albedo,orm,counts=bake_pair(SRC,OUT,'PearlShell')
lo,hi=bounds(low);mid=lo.z+(hi.z-lo.z)*.37
band=[v.co for v in low.data.vertices if abs(v.co.z-mid)<.08]
gap=min(p.x for p in band if p.x>0)-max(p.x for p in band if p.x<0);assert .5<gap<1.8
scale=3./gap;center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
for obj in [high,low]:
    for v in obj.data.vertices:v.co=(v.co-center)*scale
    obj.data.update()
bpy.data.objects.remove(high,do_unlink=True);bpy.data.orphans_purge(do_local_ids=True,do_linked_ids=True,do_recursive=True)
tree=BVHTree.FromPolygons([v.co for v in low.data.vertices],[list(p.vertices) for p in low.data.polygons])
lo,hi=bounds(low)
for z in [1.,1.7,2.4]:assert tree.ray_cast(Vector((0,lo.y-1,z)),Vector((0,1,0)),hi.y-lo.y+2)[0] is None
export_asset(OUT,'PearlShell',[low],[albedo,orm]);render_views(REVIEW,[low],'PearlShell-Processed')
(OUT/'manifest.json').write_text(json.dumps(dict(asset='SM_Gallery_PearlShell',date='2026-12-03',triangles=counts,dimensions_m=list(hi-lo),
    texture_size=1024,clear_width_m=3.,clear_passage_heights_m=[1.,1.7,2.4],
    source_sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in SRC.iterdir() if p.is_file()}),indent=2))
print('HF_PEARL_SHELL_READY',flush=True)
