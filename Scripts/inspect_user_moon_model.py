import bpy,json
from pathlib import Path
from mathutils import Vector
SOURCE=Path('/private/tmp/hf-user-moon-model')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(next(SOURCE.glob('*.fbx'))))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH'];armatures=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
records=[];all_points=[]
for o in meshes:
 o.data.calc_loop_triangles();points=[o.matrix_world@v.co for v in o.data.vertices];all_points+=points
 records.append(dict(name=o.name,vertices=len(o.data.vertices),triangles=len(o.data.loop_triangles),groups=len(o.vertex_groups),materials=[m.name for m in o.data.materials],bounds=[[min(p[k] for p in points) for k in range(3)],[max(p[k] for p in points) for k in range(3)]]))
data=dict(meshes=records,armatures=[dict(name=o.name,bones=[b.name for b in o.data.bones]) for o in armatures],actions=[a.name for a in bpy.data.actions])
(SOURCE/'inspection.json').write_text(json.dumps(data,indent=2));print('HF_USER_MODEL',json.dumps(data),flush=True)
for img in bpy.data.images:
 if img.source=='FILE' and not Path(bpy.path.abspath(img.filepath)).exists():img.filepath=str(next(SOURCE.glob('*.png')));img.reload()
lo=Vector(tuple(min(v[k] for v in all_points) for k in range(3)));hi=Vector(tuple(max(v[k] for v in all_points) for k in range(3)));center=(lo+hi)/2;size=max(hi-lo)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=16;scene.cycles.use_denoising=True
scene.render.resolution_x=scene.render.resolution_y=1100;scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Studio');scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.27,.28,.30,1);scene.world.node_tree.nodes['Background'].inputs[1].default_value=.6
for pos,power in [((-2,-3,4),500),((3,-1,2),240)]:
 d=bpy.data.lights.new('Softbox','AREA');d.energy=power*size*size;d.size=size*3;o=bpy.data.objects.new('Softbox',d);scene.collection.objects.link(o);o.location=center+Vector(pos)*size;o.rotation_euler=(center-o.location).to_track_quat('-Z','Y').to_euler()
d=bpy.data.cameras.new('Camera');d.type='ORTHO';d.ortho_scale=size*1.18;o=bpy.data.objects.new('Camera',d);scene.collection.objects.link(o);scene.camera=o
o.location=center+Vector((1.5,-6,1.4))*size;o.rotation_euler=(center-o.location).to_track_quat('-Z','Y').to_euler()
scene.view_settings.view_transform='Standard';scene.render.filepath=str(SOURCE/'Preview.png');bpy.ops.render.render(write_still=True)
print('HF_USER_MODEL_INSPECTED',flush=True)
