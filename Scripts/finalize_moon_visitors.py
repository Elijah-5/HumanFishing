"""Canonical exports and same-model portraits for the three CC0 visitor derivatives."""
import bpy, math, shutil
from pathlib import Path
from mathutils import Vector, Matrix
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'SourceArt/MoonlitRuins/ReviewV2';OUT=ROOT/'SourceArt/MoonlitRuins/Final'
shutil.copy2(SRC/'T_MoonPaletteV2.png',OUT/'T_MoonPaletteV2.png')
for name in ['RelicSurveyor','MoonCurator','AstralNavigator']:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.fbx(filepath=str(SRC/('SK_'+name+'.fbx')))
 rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
 rig.animation_data_clear();world=rig.matrix_world.copy();rig.parent=None;rig.matrix_world=world;rig.name='CharacterArmature'
 for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
 for image in bpy.data.images:
  if image.source=='FILE':image.filepath=str(OUT/'T_MoonPaletteV2.png');image.colorspace_settings.name='Non-Color';image.reload()
 for o in list(bpy.context.scene.objects):
  if o not in [rig,mesh]:bpy.data.objects.remove(o,do_unlink=True)
 rig.name='CharacterArmature'
 bpy.ops.object.select_all(action='SELECT');bpy.context.view_layer.objects.active=rig
 bpy.ops.export_scene.fbx(filepath=str(OUT/('SK_'+name+'.fbx')),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y')
 scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
 scene.render.resolution_x=scene.render.resolution_y=512;scene.render.resolution_percentage=100
 scene.render.film_transparent=True;scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
 scene.world=bpy.data.worlds.new('Studio');scene.world.color=(.32,.32,.32);scene.view_settings.view_transform='Standard';scene.view_settings.look='None'
 for side,angle in [('L',math.radians(65)),('R',math.radians(-65))]:
  bone=rig.pose.bones['UpperArm_'+side];p=bone.head.copy();bone.matrix=Matrix.Translation(p)@Matrix.Rotation(angle,4,'Y')@Matrix.Translation(-p)@bone.matrix
 bpy.context.view_layer.update()
 for location,power,size in [((3,-4,6),380,4),((-4,-2,3),260,4),((0,4,4),260,4)]:
  bpy.ops.object.light_add(type='AREA',location=location);o=bpy.context.object;o.data.energy=power;o.data.size=size
  o.rotation_euler=(Vector((0,0,1))-o.location).to_track_quat('-Z','Y').to_euler()
 bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type='ORTHO';camera.data.ortho_scale=2.32;scene.camera=camera
 center=Vector((0,0,1.02));camera.location=center+Vector((1.8,-6,1.4));camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler()
 scene.render.filepath=str(OUT/('T_'+name+'.png'));bpy.ops.render.render(write_still=True)
 print('HF_FINAL_VISITOR',name,flush=True)
