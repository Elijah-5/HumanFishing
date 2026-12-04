"""Reopen the exported GLB, check embedded color/geometry and render it."""
import bpy,json,struct
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT=Path(__file__).resolve().parents[1];ASSET=ROOT/'SourceArt/Gallery/Final/PearlGate'
OUT=ROOT/'Saved/Gallery/PearlGate'
bpy.ops.wm.read_factory_settings(use_empty=True)
binary=(ASSET/'PearlGate_LowPoly_Textured.glb').read_bytes();chunk_size=struct.unpack_from('<I',binary,12)[0]
gltf=json.loads(binary[20:20+chunk_size]);assert gltf['images'] and all('bufferView' in image for image in gltf['images'])
bpy.ops.import_scene.gltf(filepath=str(ASSET/'PearlGate_LowPoly_Textured.glb'))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH'];assert len(meshes)==1
mesh=meshes[0];mesh.data.calc_loop_triangles();assert len(mesh.data.loop_triangles)==2310
images=[n.image for m in mesh.data.materials for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image]
assert images,'GLB must contain texture nodes'
for i in images:
    assert tuple(i.size)==(1024,1024)
    assert len(i.pixels)>0,'Embedded image must decode successfully'
points=[mesh.matrix_world@v.co for v in mesh.data.vertices]
lo=Vector(tuple(min(p[a] for p in points) for a in range(3)));hi=Vector(tuple(max(p[a] for p in points) for a in range(3)))
tree=BVHTree.FromPolygons(points,[list(p.vertices) for p in mesh.data.polygons])
for z in [1.,1.7,2.4]:assert tree.ray_cast(Vector((0,-3,z)),Vector((0,1,0)),6.)[0] is None
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.world=bpy.data.worlds.new('OceanStudio');scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.025,.06,.08,1)
scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.45
scene.render.resolution_x=1200;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.view_settings.view_transform='AgX'
def aim(obj,at):obj.rotation_euler=(Vector(at)-obj.location).to_track_quat('-Z','Y').to_euler()
height=hi.z-lo.z
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,lo.z-.035));floor=bpy.context.object
mat=bpy.data.materials.new('OceanStudioFloor');mat.diffuse_color=(.035,.10,.13,1);floor.data.materials.append(mat)
for pos,power,size in [((-3,-4,7),1000,5),((4,-1,4),700,4),((1,4,6),1200,3)]:
    bpy.ops.object.light_add(type='AREA',location=pos);lamp=bpy.context.object;lamp.data.energy=power;lamp.data.shape='DISK';lamp.data.size=size;aim(lamp,(0,0,height*.55))
bpy.ops.object.camera_add();cam=bpy.context.object;scene.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=height*1.5
for name,pos in [('front',(0,-9,height*.55)),('angle',(5,-9,height*.8)),('back',(0,9,height*.55))]:
    cam.location=pos;aim(cam,(0,0,height*.5));scene.render.filepath=str(OUT/('PearlGate-Exported-'+name+'.png'));bpy.ops.render.render(write_still=True)
(OUT/'export-validation.json').write_text(json.dumps(dict(result='PASS',triangles=2310,embedded_textures=[i.name for i in images],clear_passage_heights_m=[1.,1.7,2.4]),indent=2))
print('HF_PEARL_GATE_EXPORT_PASS',flush=True)
