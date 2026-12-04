"""Remove the baked window tint from interiors; add independent glass panels."""
import bpy,sys,json,hashlib
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'Scripts'))
from gallery_asset_common import bounds,render_views,export_asset
OUT=ROOT/'SourceArt/Gallery/Final/EmeraldShrine';REVIEW=ROOT/'Saved/Gallery/EmeraldShrine'
bpy.ops.wm.open_mainfile(filepath=str(REVIEW/'baked-before-glass.blend'))
bpy.context.preferences.filepaths.save_version=0
low=bpy.data.objects['SM_Gallery_EmeraldShrine'];mesh=low.data;mesh.calc_loop_triangles()
albedo=bpy.data.images['T_EmeraldShrine_BaseColor'];orm=bpy.data.images['T_EmeraldShrine_ORM']
for im in [albedo,orm]:im.filepath=str(OUT/(im.name+'.png'));im.reload()
width,height=albedo.size;uv=mesh.uv_layers.active.data
inside=bytearray(width*height);roof=bytearray(width*height)
def raster(tri,target):
    a,b,c=[Vector((uv[i].uv.x*(width-1),uv[i].uv.y*(height-1))) for i in tri.loops]
    ab=b-a;ac=c-a;det=ab.x*ac.y-ab.y*ac.x
    if abs(det)<1e-8:return
    for y in range(max(0,int(min(a.y,b.y,c.y))),min(height-1,int(max(a.y,b.y,c.y))+1)+1):
        for x in range(max(0,int(min(a.x,b.x,c.x))),min(width-1,int(max(a.x,b.x,c.x))+1)+1):
            p=Vector((x+.5-a.x,y+.5-a.y));u=(p.x*ac.y-p.y*ac.x)/det;v=(ab.x*p.y-ab.y*p.x)/det
            if u>=-.005 and v>=-.005 and u+v<=1.005:target[y*width+x]=1
for tri in mesh.loop_triangles:
    polygon=mesh.polygons[tri.polygon_index]
    center=sum((mesh.vertices[i].co for i in tri.vertices),Vector())/3
    raster(tri,inside if center.z<3.04 or polygon.normal.z<-.22 else roof)
# Extend correction into the bake's edge padding, excluding occupied roof UVs.
for step in range(12):
    expanded=bytearray(inside)
    for i in range(width+1,len(inside)-width-1):
        if not inside[i] and not roof[i] and (inside[i-1] or inside[i+1] or inside[i-width] or inside[i+width]):expanded[i]=1
    inside=expanded
pixels=list(albedo.pixels);changed=0
for index,selected in enumerate(inside):
    if not selected:continue
    i=index*4;r,g,b=pixels[i:i+3]
    if g>r+.014 and g>b*.98 and b>r*.65:
        # Remove the sea-green cast from diffuse color once, before glass tint.
        light=max(.64,min(.92,.2126*r+.7152*g+.0722*b))
        pixels[i:i+3]=[light,light*.965,light*.90];changed+=1
albedo.pixels.foreach_set(pixels);albedo.update();albedo.filepath_raw=str(OUT/'T_EmeraldShrine_BaseColor.png');albedo.file_format='PNG';albedo.save()
assert changed>5000,changed

glass=bpy.data.materials.new('M_Gallery_Glass_ClearSeafoam');glass.use_nodes=True
shader=glass.node_tree.nodes.get('Principled BSDF')
shader.inputs['Base Color'].default_value=(.94,.995,.98,1)
shader.inputs['Roughness'].default_value=.075
shader.inputs['IOR'].default_value=1.06
shader.inputs['Transmission Weight'].default_value=.98
shader.inputs['Alpha'].default_value=.16
glass.diffuse_color=(.94,.995,.98,.16);glass.surface_render_method='BLENDED'
glass.use_backface_culling=False
panels=[]
def panel(name,points):
    data=bpy.data.meshes.new(name);data.from_pydata(points,[],[list(range(len(points)))]);data.update()
    obj=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(obj);obj.data.materials.append(glass);panels.append(obj);return obj
front_y=-1.12;half_width=1.13
profile=[(-half_width,.43),(half_width,.43),(half_width,2.53),(.98,2.72),(.70,2.88),(0,2.99),(-.70,2.88),(-.98,2.72),(-half_width,2.53)]
panel('SM_Gallery_EmeraldGlass_Front',[(x,front_y,z) for x,z in profile])
for sign,name in [(-1,'Left'),(1,'Right')]:
    panel('SM_Gallery_EmeraldGlass_'+name,[(sign*1.36,y,z) for y,z in [(-1.07,.43),(1.05,.43),(1.05,2.77),(-1.07,2.77)]])

# Side panes stay separate so UE can use a lightweight two-sided glass material.
export_asset(OUT,'EmeraldShrine',[low]+panels,[albedo,orm])
render_views(REVIEW,[low]+panels,'CorrectedGlass')
for pane in panels:pane.hide_render=True
render_views(REVIEW,[low],'CorrectedNoGlass')
lo,hi=bounds(low)
manifest=dict(asset='SM_Gallery_EmeraldShrine',date='2026-12-03',source='User-supplied Meshy Emerald Shrine',
    triangles=dict(high=1256430,low=len(mesh.loop_triangles),glass=sum(len(p.data.polygons[0].vertices)-2 for p in panels)),
    vertices=len(mesh.vertices),dimensions_m=list(hi-lo),texture_size=1024,
    interior_correction=dict(changed_pixels=changed,method='UV triangle mask below roof and underside; neutral warm ivory replaces green filter; roof protected'),
    glass=dict(objects=[p.name for p in panels],independent=True,ior=1.06,alpha=.16,transmission=.98),
    source_sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in Path('/private/tmp/hf-emerald-shrine/raw').iterdir() if p.is_file()},
    status='Prepared standalone; UE materials and gallery placement pending remaining component')
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2));print('HF_EMERALD_GLASS_READY '+str(OUT),flush=True)
