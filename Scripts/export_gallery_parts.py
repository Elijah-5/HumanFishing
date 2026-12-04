"""Export each display glass pane independently for explicit UE materials."""
import bpy
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'SourceArt/Gallery/Final/EmeraldShrine'
bpy.ops.wm.open_mainfile(filepath=str(OUT/'EmeraldShrine_LowPoly_Textured.blend'))
for obj in [o for o in bpy.context.scene.objects if o.type=='MESH']:
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(OUT/(obj.name+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,path_mode='RELATIVE',embed_textures=False)
print('HF_GALLERY_PARTS_EXPORTED',flush=True)
