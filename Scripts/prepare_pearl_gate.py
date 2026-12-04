"""Bake the supplied textured Pearl Gate onto its matching low-poly mesh.

Source archives stay outside the repository. Run using Blender 4.5 background.
The final standalone asset is ready for UE integration when the other bays arrive.
"""
import bpy, json, math, hashlib
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT=Path(__file__).resolve().parents[1]
SRC=Path('/private/tmp/hf-pearl-gate/raw')
OUT=ROOT/'SourceArt/Gallery/Final/PearlGate';OUT.mkdir(parents=True,exist_ok=True)
REVIEW=ROOT/'Saved/Gallery/PearlGate';REVIEW.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0

def load(file,name):
    before=set(bpy.context.scene.objects)
    bpy.ops.import_scene.fbx(filepath=str(file))
    meshes=[o for o in set(bpy.context.scene.objects)-before if o.type=='MESH']
    assert len(meshes)==1,meshes
    obj=meshes[0];obj.name=name
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    obj.data.calc_loop_triangles()
    return obj

high=load(next(SRC.glob('*texture.fbx')),'PearlGate_SourceHigh')
low=load(SRC/'low-poly.fbx','SM_Gallery_PearlGate')
counts={name:len(obj.data.loop_triangles) for name,obj in [('high',high),('low',low)]}
assert low.data.uv_layers and counts['low']<5000

def image(path,linear=False):
    result=bpy.data.images.load(str(path),check_existing=True)
    result.colorspace_settings.name='Non-Color' if linear else 'sRGB'
    return result

base=next(p for p in SRC.glob('*texture.png'))
maps={'base':image(base),'roughness':image(next(SRC.glob('*roughness.png')),True),
      'metallic':image(next(SRC.glob('*metallic.png')),True)}
source_material=bpy.data.materials.new('PearlGate_BakeSource');source_material.use_nodes=True
nodes=source_material.node_tree.nodes;nodes.clear()
output=nodes.new('ShaderNodeOutputMaterial');emission=nodes.new('ShaderNodeEmission');texture=nodes.new('ShaderNodeTexImage')
source_material.node_tree.links.new(texture.outputs['Color'],emission.inputs['Color'])
source_material.node_tree.links.new(emission.outputs[0],output.inputs['Surface'])
high.data.materials.clear();high.data.materials.append(source_material)

target=bpy.data.materials.new('M_Gallery_PearlGate');target.use_nodes=True
low.data.materials.clear();low.data.materials.append(target)
target_node=target.node_tree.nodes.new('ShaderNodeTexImage')
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=1
scene.render.threads_mode='FIXED';scene.render.threads=8
scene.render.bake.use_selected_to_active=True;scene.render.bake.use_cage=False
scene.render.bake.cage_extrusion=.06;scene.render.bake.max_ray_distance=.12;scene.render.bake.margin=12
scene.render.bake.use_clear=True
bpy.ops.object.select_all(action='DESELECT');high.select_set(True);low.select_set(True);bpy.context.view_layer.objects.active=low

def bake(name,source,linear=False):
    result=bpy.data.images.new(name,width=1024,height=1024,alpha=False,float_buffer=False)
    result.colorspace_settings.name='Non-Color' if linear else 'sRGB'
    texture.image=source;target_node.image=result;target.node_tree.nodes.active=target_node
    for node in target.node_tree.nodes:node.select=node==target_node
    print('HF_PEARL_BAKE '+name,flush=True)
    bpy.ops.object.bake(type='EMIT')
    return result

albedo=bake('T_PearlGate_BaseColor',maps['base'])
rough=bake('PearlGate_Roughness_Temporary',maps['roughness'],True)
metal=bake('PearlGate_Metallic_Temporary',maps['metallic'],True)
orm=bpy.data.images.new('T_PearlGate_ORM',width=1024,height=1024,alpha=False)
orm.colorspace_settings.name='Non-Color'
rp=list(rough.pixels);mp=list(metal.pixels);pixels=[0.]*(1024*1024*4)
for i in range(0,len(pixels),4):
    # Flat AO avoids baking studio shadows. Soft matte ocean-game response.
    pixels[i:i+4]=[1.,max(.52,rp[i]),min(.45,mp[i]*.45),1.]
orm.pixels.foreach_set(pixels);orm.update()
for tex in [albedo,orm]:
    tex.filepath_raw=str(OUT/(tex.name+'.png'));tex.file_format='PNG';tex.save()

# Keep a flat-faced low-poly silhouette. Do not apply the high model's lumpy
# generated normal map; transfer just its color and broad surface properties.
target.node_tree.nodes.clear();n=target.node_tree.nodes;links=target.node_tree.links
shader=n.new('ShaderNodeBsdfPrincipled');output=n.new('ShaderNodeOutputMaterial');links.new(shader.outputs[0],output.inputs['Surface'])
sample=n.new('ShaderNodeTexImage');sample.image=albedo;links.new(sample.outputs['Color'],shader.inputs['Base Color'])
sample=n.new('ShaderNodeTexImage');sample.image=orm;split=n.new('ShaderNodeSeparateColor')
links.new(sample.outputs['Color'],split.inputs['Color']);links.new(split.outputs['Green'],shader.inputs['Roughness']);links.new(split.outputs['Blue'],shader.inputs['Metallic'])

# Metric dimensions, feet on ground, centered opening. The clear passage is
# measured and set to 3m; the authored frame proportions remain unchanged.
lo=Vector(tuple(min(v.co[i] for v in low.data.vertices) for i in range(3)))
hi=Vector(tuple(max(v.co[i] for v in low.data.vertices) for i in range(3)))
base_z=lo.z;center_x=(lo.x+hi.x)/2;center_y=(lo.y+hi.y)/2
# The center opening is measured at the middle of the two piers.
mid_z=base_z+(hi.z-base_z)*.37
band=[v.co for v in low.data.vertices if abs(v.co.z-mid_z)<.08]
left=max(p.x for p in band if p.x<center_x);right=min(p.x for p in band if p.x>center_x)
opening_width=right-left;assert .6<opening_width<1.7,opening_width
scale=3./opening_width
for obj in [high,low]:
    for v in obj.data.vertices:v.co=Vector(((v.co.x-center_x)*scale,(v.co.y-center_y)*scale,(v.co.z-base_z)*scale))
    obj.data.update()

# Explicit simple pillar and lintel collision meshes; no solid arch convex hull.
bounds_lo=Vector(tuple(min(v.co[i] for v in low.data.vertices) for i in range(3)))
bounds_hi=Vector(tuple(max(v.co[i] for v in low.data.vertices) for i in range(3)))
tree=BVHTree.FromPolygons([v.co for v in low.data.vertices],[list(p.vertices) for p in low.data.polygons])
clear=[]
for z in [1.,1.7,2.4]:
    hit,normal,index,distance=tree.ray_cast(Vector((0,-2,z)),Vector((0,1,0)),4.)
    clear.append(dict(height=z,clear=hit is None))
assert all(item['clear'] for item in clear),clear
depth=bounds_hi.y-bounds_lo.y
def collision(name,center,size):
    bpy.ops.mesh.primitive_cube_add(size=1,location=center);obj=bpy.context.object;obj.name=name;obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.hide_render=True;return obj
collision_meshes=[]
for sign,label in [(-1,'L'),(1,'R')]:
    outside=abs(bounds_lo.x if sign<0 else bounds_hi.x)
    collision_meshes.append(collision('UCX_SM_Gallery_PearlGate_'+label,(sign*(outside+1.5)/2,0,1.35),(outside-1.5,depth,2.7)))
collision_meshes.append(collision('UCX_SM_Gallery_PearlGate_Top',(0,0,bounds_hi.z-.25),(bounds_hi.x-bounds_lo.x,depth,.5)))

high.hide_render=True;high.hide_set(True)
bpy.ops.object.select_all(action='DESELECT');low.select_set(True)
for c in collision_meshes:c.select_set(True)
bpy.context.view_layer.objects.active=low
bpy.ops.export_scene.fbx(filepath=str(OUT/'SM_Gallery_PearlGate.fbx'),use_selection=True,object_types={'MESH'},
    axis_forward='-Y',axis_up='Z',global_scale=1.,apply_unit_scale=True,bake_anim=False,
    use_mesh_modifiers=True,add_leaf_bones=False,path_mode='COPY',embed_textures=False)
for c in collision_meshes:c.select_set(False);c.hide_set(True)
bpy.ops.export_scene.gltf(filepath=str(OUT/'PearlGate_LowPoly_Textured.glb'),export_format='GLB',use_selection=True,
    export_apply=True,export_materials='EXPORT')

# Keep the editable file lightweight: source high mesh stays in the cache.
bpy.data.objects.remove(high,do_unlink=True)
bpy.data.orphans_purge(do_local_ids=True,do_linked_ids=True,do_recursive=True)
for tex in [albedo,orm]:tex.filepath='//'+Path(tex.filepath_raw).name
scene.world=bpy.data.worlds.new('PearlGate_StudioWorld');scene.world.color=(.2,.2,.2)
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'PearlGate_LowPoly_Textured.blend'),relative_remap=False)

# Two clean studio views of the exact exported low geometry and baked material.
scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.world.color=(.2,.2,.2);scene.view_settings.view_transform='AgX'
scene.render.resolution_x=1200;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.film_transparent=False
def aim(obj,at):obj.rotation_euler=(Vector(at)-obj.location).to_track_quat('-Z','Y').to_euler()
height=bounds_hi.z
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.035));floor=bpy.context.object;floor.name='ReviewFloor'
mat=bpy.data.materials.new('Review_DeepBlue');mat.diffuse_color=(.035,.10,.13,1);floor.data.materials.append(mat)
for pos,power,size in [((-3,-4,7),1000,5),((4,-1,4),700,4),((1,4,6),1200,3)]:
    bpy.ops.object.light_add(type='AREA',location=pos);lamp=bpy.context.object;lamp.data.energy=power;lamp.data.shape='DISK';lamp.data.size=size;aim(lamp,(0,0,height*.55))
bpy.ops.object.camera_add();camera=bpy.context.object;scene.camera=camera;camera.data.type='ORTHO';camera.data.ortho_scale=height*1.5
for name,position in [('front',(0,-9,height*.55)),('angle',(5,-9,height*.8)),('back',(0,9,height*.55))]:
    camera.location=position;aim(camera,(0,0,height*.5));scene.render.filepath=str(REVIEW/('pearl-gate-'+name+'.png'));bpy.ops.render.render(write_still=True)

manifest=dict(asset='SM_Gallery_PearlGate',date='2026-12-03',source='User-supplied Meshy Pearl Gate',
    source_files=[dict(name=p.name,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in sorted(SRC.glob('*')) if p.is_file()],
    triangles=counts,vertices=len(low.data.vertices),uv='Original low-poly UV retained; selected-to-active emission bakes',
    texture_size=1024,orm='R=1 AO; G=max(.52, source roughness); B=source metallic*.45',
    dimensions_m=list(bounds_hi-bounds_lo),clear_width_m=3.,opening_rays=clear,
    collision='Two pillar boxes and high lintel; no convex hull across doorway',
    status='Prepared standalone; final scene integration waits for other Meshy components',
    output_bytes={p.name:p.stat().st_size for p in OUT.iterdir() if p.is_file() and p.suffix in ['.fbx','.glb','.png','.blend']})
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2));print('HF_PEARL_GATE_READY '+str(OUT),flush=True)
