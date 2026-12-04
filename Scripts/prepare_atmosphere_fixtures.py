"""Blender: small shared harbor lantern, gallery roof glass and tiling caustic mask."""
import bpy, math, random, json
from pathlib import Path

root=Path(__file__).resolve().parents[1]
out=root/'SourceArt/EnvironmentPolish/Procedural';out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
brass=bpy.data.materials.new('FixtureBrass');brass.diffuse_color=(.39,.25,.09,1)
glow=bpy.data.materials.new('FixtureGlow');glow.diffuse_color=(1,.76,.39,1)
parts=[]
def box(name,pos,size,material):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos);o=bpy.context.object;o.name=name;o.dimensions=size
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(material);parts.append(o)
for x in [-.115,.115]:
    for y in [-.115,.115]:box('Corner',(x,y,.17),(.025,.025,.29),brass)
box('Base',(0,0,.015),(.28,.28,.03),brass)
box('Cap',(0,0,.33),(.28,.28,.035),brass)
box('Light',(0,0,.17),(.195,.195,.25),glow)
bpy.ops.mesh.primitive_cone_add(vertices=4,radius1=.22,radius2=.035,depth=.10,location=(0,0,.397),rotation=(0,0,math.pi/4))
o=bpy.context.object;o.data.materials.append(brass);parts.append(o)
box('Hanger',(0,0,.48),(.025,.025,.12),brass)
bpy.ops.object.select_all(action='DESELECT')
for o in parts:o.select_set(True)
bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();obj=bpy.context.object;obj.name='SM_HarborLantern'
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.export_scene.fbx(filepath=str(out/(obj.name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
obj.data.calc_loop_triangles();triangles=len(obj.data.loop_triangles)
bpy.ops.wm.read_factory_settings(use_empty=True)
vertices=[]
for x in [0,3.35]:
    for i in range(13):
        angle=math.pi*i/12
        vertices.append((x,1.7*math.cos(angle),3.2+.95*math.sin(angle)))
faces=[(i,i+1,i+14,i+13) for i in range(12)]
mesh=bpy.data.meshes.new('RoofGlass');mesh.from_pydata(vertices,[],faces);mesh.update()
o=bpy.data.objects.new('SM_GalleryRoofGlass',mesh);bpy.context.collection.objects.link(o);o.select_set(True);bpy.context.view_layer.objects.active=o
uv=mesh.uv_layers.new(name='RoofUV')
for loop in mesh.loops:
    co=mesh.vertices[loop.vertex_index].co;uv.data[loop.index].uv=(co.x/3.35,(co.y+1.7)/3.4)
bpy.ops.export_scene.fbx(filepath=str(out/(o.name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
# Periodic nearest-cell edge field. This compact mask is sampled by ordinary
# opaque floor materials, rather than spawning expensive caustic spotlights.
rng=random.Random(4151204);n=7;seeds=[(x+rng.uniform(.15,.85),y+rng.uniform(.15,.85)) for x in range(n) for y in range(n)]
image=bpy.data.images.new('T_CausticMask',width=256,height=256,alpha=False)
image.colorspace_settings.name='Non-Color';pixels=[]
for y in range(256):
    for x in range(256):
        px,py=x*n/256,y*n/256;first=second=100.
        for sx,sy in seeds:
            dx=abs(px-sx);dy=abs(py-sy);dx=min(dx,n-dx);dy=min(dy,n-dy);d=math.sqrt(dx*dx+dy*dy)
            if d<first:second,first=first,d
            elif d<second:second=d
        value=math.exp(-((second-first)/.045)**2)
        pixels.extend((value,value,value,1))
image.pixels.foreach_set(pixels);image.update();image.filepath_raw=str(out/'T_CausticMask.png');image.file_format='PNG';image.save()
(out/'atmosphere-fixtures.json').write_text(json.dumps({'lantern_triangles':triangles,'roof_glass_triangles':24,
    'caustic_mask_size':256,'source':'Project-authored procedural geometry/pattern','new_meshy_generations':0},indent=2)+'\n')
print('HF_ATMOSPHERE_FIXTURES_READY',triangles,flush=True)
