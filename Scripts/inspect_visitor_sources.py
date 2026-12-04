"""Blender-only source inspection; no source assets are modified."""
import bpy,json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ['BeachCharacter','Worker','Farmer','AnimatedWoman','BusinessMan']:
 bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
 bpy.ops.import_scene.fbx(filepath=str(root/'SourceArt/OriginalImports/Assets/Humans'/(name+'.fbx')))
 meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
 rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
 for o in meshes:
  if 'head' not in o.name.lower():continue
  transform=rig.matrix_world.inverted()@o.matrix_world
  ids={i for p in o.data.polygons if 'skin' in o.data.materials[p.material_index].name.lower() for i in p.vertices}
  points=[transform@o.data.vertices[i].co for i in ids]
  bands=[]
  for low in [1.45,1.50,1.55,1.60,1.65,1.70,1.75,1.80,1.85]:
   rows=[p for p in points if low<=p.z<low+.05]
   if rows:bands.append((low,round(min(p.y for p in rows),4),round(max(abs(p.x) for p in rows),4)))
  print('HF_FACE_BANDS',name,bands)
 print('HF_RIGS',name,[(o.name,[b.name for b in o.data.bones if any(t in b.name.lower() for t in ['wrist','head','upperarm','chest','hips'])]) for o in bpy.context.scene.objects if o.type=='ARMATURE'])
 print('HF_SOURCE',name,json.dumps([dict(name=o.name,vertices=len(o.data.vertices),size=list(o.dimensions),materials=[m.name for m in o.data.materials]) for o in meshes]))
