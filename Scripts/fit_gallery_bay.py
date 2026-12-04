"""Raise the Meshy pendant above exhibits and add nondegenerate glass UVs."""
import bpy,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from gallery_asset_common import export_asset

root=Path(__file__).resolve().parents[1]
folder=root/'SourceArt/Gallery/Final/EmeraldShrine'
bpy.ops.wm.open_mainfile(filepath=str(folder/'EmeraldShrine_LowPoly_Textured.blend'))
body=bpy.data.objects['SM_Gallery_EmeraldShrine']
if not body.get('gallery_lamp_fit_v1'):
    changed=0
    for v in body.data.vertices:
        x,y,z=v.co
        if abs(x)<.24 and -.13<y<.34 and 2.05<z<2.9:
            v.co.x=x*.35;v.co.y=.1+(y-.1)*.35
            v.co.z=2.82+(z-2.3)*.35 if z<=2.48 else 2.883+(z-2.48)*(.017/.42)
            changed+=1
    assert 60<changed<180,changed
    body['gallery_lamp_fit_v1']=True
    print('HF_GALLERY_PENDANT_FIT '+str(changed),flush=True)
panes=[o for o in bpy.context.scene.objects if o.type=='MESH' and 'Glass' in o.name]
for obj in panes:
    uv=obj.data.uv_layers.active or obj.data.uv_layers.new(name='GlassUV')
    for loop in obj.data.loops:
        p=obj.data.vertices[loop.vertex_index].co
        uv.data[loop.index].uv=((p.y if 'Front' not in obj.name else p.x)/3+.5,p.z/4)
images=[i for i in bpy.data.images if i.name in ['T_EmeraldShrine_BaseColor','T_EmeraldShrine_ORM']]
export_asset(folder,'EmeraldShrine',[body]+panes,images)
