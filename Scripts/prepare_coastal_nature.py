"""Select a small CC0 nature set and author a simple faceted coast water mesh."""
import bpy, json, zipfile, shutil, random
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'SourceArt/EnvironmentPolish/KenneyNature'; OUT.mkdir(parents=True,exist_ok=True)
names=['rock_largeA','rock_largeB','rock_largeC','tree_palmDetailedTall','tree_palmBend',
       'plant_bushDetailed','plant_flatTall','flower_purpleA','flower_purpleC']
with zipfile.ZipFile('/private/tmp/hf-kenney-nature-kit.zip') as z:
    for name in names:(OUT/(name+'.glb')).write_bytes(z.read('Models/GLTF format/'+name+'.glb'))
    (OUT/'License.txt').write_bytes(z.read('License.txt'))
bpy.ops.wm.read_factory_settings(use_empty=True)
records=[]
for i,name in enumerate(names):
    old=set(bpy.context.scene.objects); bpy.ops.import_scene.gltf(filepath=str(OUT/(name+'.glb')))
    group=[o for o in set(bpy.context.scene.objects)-old if o.type=='MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for obj in group:obj.select_set(True)
    bpy.context.view_layer.objects.active=group[0];bpy.ops.object.join()
    group=[bpy.context.object];group[0].name='SM_Nature_'+name
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,mesh_smooth_type='FACE')
    points=[o.matrix_world@v.co for o in group for v in o.data.vertices]
    lo=Vector(tuple(min(p[k] for p in points) for k in range(3))); hi=Vector(tuple(max(p[k] for p in points) for k in range(3)))
    factor=2.3/max(hi-lo); offset=Vector(((i%5-2)*3.0,(i//5)*3.4,0))
    for obj in group:
        matrix=obj.matrix_world.copy(); obj.parent=None; obj.matrix_world=matrix
        bpy.context.view_layer.objects.active=obj; bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True)
        bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
        for v in obj.data.vertices:v.co=(v.co-Vector(((lo.x+hi.x)*.5,(lo.y+hi.y)*.5,lo.z)))*factor+offset
    count=sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in group)
    records.append({'source':name,'triangles':count,'materials':[m.name for o in group for m in o.data.materials]})
scene=bpy.context.scene; scene.render.engine='CYCLES'; scene.cycles.samples=12; scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'; scene.render.threads=8
scene.render.resolution_x=1600;scene.render.resolution_y=950;scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new('NatureStudio');scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.22,.29,.32,1)
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.8
for pos,power,size in [((-3,-5,12),1800,10),((8,4,10),1200,9)]:
    d=bpy.data.lights.new('Softbox','AREA'); d.energy=power;d.size=size
    o=bpy.data.objects.new('Softbox',d);scene.collection.objects.link(o);o.location=pos;o.rotation_euler=(Vector((0,1,1))-o.location).to_track_quat('-Z','Y').to_euler()
d=bpy.data.cameras.new('Camera');d.type='ORTHO';d.ortho_scale=18
o=bpy.data.objects.new('Camera',d);scene.collection.objects.link(o);scene.camera=o
o.location=(4,-13,10);o.rotation_euler=(Vector((0,1.6,1))-o.location).to_track_quat('-Z','Y').to_euler()
scene.render.image_settings.file_format='PNG';scene.render.filepath=str(ROOT/'Saved/EnvironmentPolish/nature-source-review.png')
bpy.ops.render.render(write_still=True)
(OUT/'manifest.json').write_text(json.dumps({'author':'Kenney','license':'CC0-1.0','source_url':'https://opengameart.org/content/nature-kit','selected':records},indent=2)+'\n')
# A reusable 20 x 60 triangular grid. Runtime material uses its face colors;
# the game water trigger/bounds remain unchanged by this visual mesh.
bpy.ops.wm.read_factory_settings(use_empty=True);rng=random.Random(415)
verts=[];faces=[];colors=[]
for y in range(60):
    for x in range(20):
        points=[(x/20-.5,y/60-.5,0),((x+1)/20-.5,y/60-.5,0),
                ((x+1)/20-.5,(y+1)/60-.5,0),(x/20-.5,(y+1)/60-.5,0)]
        for tri in [(0,1,2),(0,2,3)]:
            start=len(verts);verts.extend(points[j] for j in tri);faces.append((start,start+1,start+2))
            tint=rng.uniform(.90,1.10);colors.append((.035*tint,.38*tint,.36*tint,1.))
mesh=bpy.data.meshes.new('FacetedCoastWater');mesh.from_pydata(verts,[],faces);mesh.update()
obj=bpy.data.objects.new('SM_FacetedCoastWater',mesh);bpy.context.collection.objects.link(obj)
color=mesh.color_attributes.new(name='CoastColor',type='FLOAT_COLOR',domain='CORNER')
for face,c in zip(mesh.polygons,colors):
    for index in face.loop_indices:color.data[index].color=c
folder=ROOT/'SourceArt/EnvironmentPolish/Procedural';folder.mkdir(parents=True,exist_ok=True)
obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(folder/'SM_FacetedCoastWater.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',colors_type='LINEAR')
# A low boardwalk module: actual thin boards, not a flattened bundle of logs.
bpy.ops.wm.read_factory_settings(use_empty=True);parts=[]
for y in range(20):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,-2.0+y*.21,.27))
    plank=bpy.context.object;plank.dimensions=(4.4,.20,.06)
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    bevel=plank.modifiers.new('Tiny board edges','BEVEL');bevel.width=.008;bevel.segments=1
    bpy.context.view_layer.objects.active=plank;bpy.ops.object.modifier_apply(modifier=bevel.name);parts.append(plank)
for x in [-1.65,1.65]:
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,0,.12));beam=bpy.context.object;beam.dimensions=(.15,4.2,.24)
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);parts.append(beam)
bpy.ops.object.select_all(action='DESELECT')
for part in parts:part.select_set(True)
bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();deck=bpy.context.object;deck.name='SM_PromenadeDeck'
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
bpy.ops.mesh.primitive_cube_add(size=1,location=(0,0,.15));hull=bpy.context.object;hull.name='UCX_SM_PromenadeDeck_00';hull.dimensions=(4.4,4.2,.3)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.object.select_all(action='DESELECT');deck.select_set(True);hull.select_set(True);bpy.context.view_layer.objects.active=deck
bpy.ops.export_scene.fbx(filepath=str(folder/'SM_PromenadeDeck.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
# Flat court inlay, built from simple stone sectors and a crescent ribbon.
import math
bpy.ops.wm.read_factory_settings(use_empty=True);parts=[]
stone=bpy.data.materials.new('CourtIvory');stone.diffuse_color=(.46,.46,.59,1)
edge=bpy.data.materials.new('CourtRim');edge.diffuse_color=(.30,.34,.48,1)
gold=bpy.data.materials.new('CourtGold');gold.diffuse_color=(.66,.48,.19,1)
bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=1,depth=.02,location=(0,0,.01));base=bpy.context.object;base.data.materials.append(stone);parts.append(base)
for i in range(24):
    a,b=math.tau*i/24,math.tau*(i+1)/24
    vs=[(r*math.cos(t),r*math.sin(t),.022) for r,t in [(.86,a),(1,a),(1,b),(.86,b)]]
    mesh=bpy.data.meshes.new('Rim');mesh.from_pydata(vs,[],[(0,1,2,3)]);obj=bpy.data.objects.new('Rim',mesh);bpy.context.collection.objects.link(obj);obj.data.materials.append(edge if i%2 else stone);parts.append(obj)
vs=[]
for i in range(25):
    a=math.radians(55+250*i/24)
    vs.extend([(.5*math.cos(a),.5*math.sin(a),.025),(.34*math.cos(a)+.14,.34*math.sin(a),.025)])
fs=[(i*2,i*2+2,i*2+3,i*2+1) for i in range(24)]
mesh=bpy.data.meshes.new('MoonInlay');mesh.from_pydata(vs,[],fs);obj=bpy.data.objects.new('MoonInlay',mesh);bpy.context.collection.objects.link(obj);obj.data.materials.append(gold);parts.append(obj)
for i in range(8):
    a=math.tau*i/8
    bpy.ops.mesh.primitive_cube_add(size=1,location=(.75*math.cos(a),.75*math.sin(a),.025));obj=bpy.context.object
    obj.dimensions=(.045,.045,.006);obj.rotation_euler.z=math.pi/4;obj.data.materials.append(gold);parts.append(obj)
bpy.ops.object.select_all(action='DESELECT')
for obj in parts:obj.select_set(True)
bpy.context.view_layer.objects.active=base;bpy.ops.object.join();court=bpy.context.object;court.name='SM_MoonCourt'
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.export_scene.fbx(filepath=str(folder/'SM_MoonCourt.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
print('HF_COAST_NATURE_PREPARED '+json.dumps(records),flush=True)
