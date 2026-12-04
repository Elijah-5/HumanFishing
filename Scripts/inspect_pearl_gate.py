"""Read-only Blender diagnostics for the supplied Meshy Pearl Gate pair."""
import bpy, json, argparse, sys
from pathlib import Path
from mathutils import Vector

ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('--source',default='/private/tmp/hf-pearl-gate/raw');parser.add_argument('--name',default='PearlGate')
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
SRC=Path(args.source)
OUT=ROOT/'Saved/Gallery'/args.name;OUT.mkdir(parents=True,exist_ok=True)
report={}
for name,file in [('high',next(SRC.glob('*texture.fbx'))),('low',SRC/'low-poly.fbx')]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(file))
    records=[]
    for obj in bpy.context.scene.objects:
        if obj.type!='MESH':continue
        mesh=obj.data;mesh.calc_loop_triangles()
        points=[obj.matrix_world@Vector(p) for p in obj.bound_box]
        lo=[min(p[i] for p in points) for i in range(3)];hi=[max(p[i] for p in points) for i in range(3)]
        records.append(dict(name=obj.name,vertices=len(mesh.vertices),triangles=len(mesh.loop_triangles),
          bounds=[lo,hi],uvs=[dict(name=u.name,min=[min(x.uv[i] for x in u.data) for i in range(2)],max=[max(x.uv[i] for x in u.data) for i in range(2)]) for u in mesh.uv_layers],
          materials=[dict(name=m.name,nodes=[dict(type=n.type,image=n.image.filepath if n.type=='TEX_IMAGE' and n.image else None) for n in m.node_tree.nodes] if m.use_nodes else []) for m in mesh.materials if m]))
    report[name]=dict(file=str(file),objects=records,images=[dict(name=i.name,path=i.filepath,size=list(i.size)) for i in bpy.data.images])
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(name+'-source.blend')))
(OUT/'inspection.json').write_text(json.dumps(report,indent=2))
print('HF_PEARL_GATE_INSPECTED '+str(OUT/'inspection.json'),flush=True)
