"""Small shared halo, star and management podium; no substitute building art."""
import bpy,math,json
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'SourceArt/Gallery/Final/Fixtures';OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
def export(name,objects):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0];bpy.ops.object.join();obj=bpy.context.object;obj.name=name
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False)
    bpy.data.objects.remove(obj,do_unlink=True)
bpy.ops.mesh.primitive_torus_add(major_segments=32,minor_segments=4,major_radius=.75,minor_radius=.018)
export('SM_GalleryHalo',[bpy.context.object])
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=.045);bpy.context.object.scale=(.7,.7,1.8)
bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);export('SM_GallerySparkle',[bpy.context.object])
parts=[]
for radius1,radius2,depth,z in [(.46,.46,.10,.05),(.30,.38,.65,.425),(.50,.50,.12,.81)]:
    bpy.ops.mesh.primitive_cone_add(vertices=8,radius1=radius1,radius2=radius2,depth=depth,location=(0,0,z));parts.append(bpy.context.object)
bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=.16,location=(0,0,1.03));parts.append(bpy.context.object)
export('SM_GalleryConsole',parts)
# Refresh metrics from the saved scaled mesh, not cached bound_box values.
for name in ['PearlGate','EmeraldShrine','PearlShell']:
    folder=ROOT/'SourceArt/Gallery/Final'/name
    bpy.ops.wm.open_mainfile(filepath=str(folder/(name+'_LowPoly_Textured.blend')))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH' and o.name=='SM_Gallery_'+name)
    points=[mesh.matrix_world@v.co for v in mesh.data.vertices]
    dims=[max(p[i] for p in points)-min(p[i] for p in points) for i in range(3)]
    record=json.loads((folder/'manifest.json').read_text());record['dimensions_m']=dims
    (folder/'manifest.json').write_text(json.dumps(record,indent=2));print(name,dims)
print('HF_GALLERY_FIXTURES_READY',flush=True)
