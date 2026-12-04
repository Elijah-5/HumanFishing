"""Shared offline baking/export helpers for the user-supplied gallery meshes."""
import bpy
from pathlib import Path
from mathutils import Vector

def bake_pair(source,output,name):
    source=Path(source);output=Path(output);output.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.context.preferences.filepaths.save_version=0
    def load(path,label):
        old=set(bpy.context.scene.objects);bpy.ops.import_scene.fbx(filepath=str(path))
        objects=[o for o in set(bpy.context.scene.objects)-old if o.type=='MESH'];assert len(objects)==1
        obj=objects[0];obj.name=label;bpy.ops.object.select_all(action='DESELECT');obj.select_set(True)
        bpy.context.view_layer.objects.active=obj;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
        obj.data.calc_loop_triangles();return obj
    high=load(next(source.glob('*texture.fbx')),name+'_SourceHigh');low=load(source/'low-poly.fbx','SM_Gallery_'+name)
    counts=dict(high=len(high.data.loop_triangles),low=len(low.data.loop_triangles));assert low.data.uv_layers
    def image(path,linear=False):
        im=bpy.data.images.load(str(path));im.colorspace_settings.name='Non-Color' if linear else 'sRGB';return im
    inputs=[image(next(source.glob('*texture.png'))),image(next(source.glob('*roughness.png')),True),image(next(source.glob('*metallic.png')),True)]
    material=bpy.data.materials.new(name+'_BakeSource');material.use_nodes=True;n=material.node_tree.nodes;n.clear();links=material.node_tree.links
    texture=n.new('ShaderNodeTexImage');emission=n.new('ShaderNodeEmission');out=n.new('ShaderNodeOutputMaterial')
    links.new(texture.outputs['Color'],emission.inputs['Color']);links.new(emission.outputs[0],out.inputs['Surface'])
    high.data.materials.clear();high.data.materials.append(material)
    target=bpy.data.materials.new('M_Gallery_'+name);target.use_nodes=True;low.data.materials.clear();low.data.materials.append(target)
    target_image=target.node_tree.nodes.new('ShaderNodeTexImage');target.node_tree.nodes.active=target_image
    scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=1
    scene.render.threads_mode='FIXED';scene.render.threads=8
    scene.render.bake.use_selected_to_active=True;scene.render.bake.cage_extrusion=.06;scene.render.bake.max_ray_distance=.12;scene.render.bake.margin=12
    bpy.ops.object.select_all(action='DESELECT');high.select_set(True);low.select_set(True);bpy.context.view_layer.objects.active=low
    baked=[]
    for index,(source_image,suffix) in enumerate(zip(inputs,['BaseColor','Roughness_Temporary','Metallic_Temporary'])):
        im=bpy.data.images.new('T_'+name+'_'+suffix,width=1024,height=1024,alpha=False)
        im.colorspace_settings.name='sRGB' if index==0 else 'Non-Color';texture.image=source_image;target_image.image=im
        print('HF_GALLERY_BAKE '+im.name,flush=True);bpy.ops.object.bake(type='EMIT');baked.append(im)
    albedo,rough,metal=baked;rp=list(rough.pixels);mp=list(metal.pixels)
    orm=bpy.data.images.new('T_'+name+'_ORM',width=1024,height=1024,alpha=False);orm.colorspace_settings.name='Non-Color'
    pixels=[0.]*(1024*1024*4)
    for i in range(0,len(pixels),4):pixels[i:i+4]=[1.,max(.52,rp[i]),min(.45,mp[i]*.45),1.]
    orm.pixels.foreach_set(pixels);orm.update()
    for im in [albedo,orm]:im.filepath_raw=str(output/(im.name+'.png'));im.file_format='PNG';im.save()
    target.node_tree.nodes.clear();n=target.node_tree.nodes;links=target.node_tree.links
    shader=n.new('ShaderNodeBsdfPrincipled');out=n.new('ShaderNodeOutputMaterial');links.new(shader.outputs[0],out.inputs['Surface'])
    tex=n.new('ShaderNodeTexImage');tex.image=albedo;links.new(tex.outputs['Color'],shader.inputs['Base Color'])
    tex=n.new('ShaderNodeTexImage');tex.image=orm;split=n.new('ShaderNodeSeparateColor');links.new(tex.outputs['Color'],split.inputs['Color'])
    links.new(split.outputs['Green'],shader.inputs['Roughness']);links.new(split.outputs['Blue'],shader.inputs['Metallic'])
    high.hide_render=True;high.hide_set(True)
    return high,low,albedo,orm,counts

def bounds(obj):
    points=[obj.matrix_world@v.co for v in obj.data.vertices] if obj.type=='MESH' else [obj.matrix_world@Vector(p) for p in obj.bound_box]
    return Vector(tuple(min(p[a] for p in points) for a in range(3))),Vector(tuple(max(p[a] for p in points) for a in range(3)))

def render_views(directory,objects,prefix,glass=None):
    directory=Path(directory);directory.mkdir(parents=True,exist_ok=True)
    scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=24;scene.cycles.use_denoising=True
    scene.world=bpy.data.worlds.new('GalleryStudio');scene.world.use_nodes=True
    scene.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.025,.06,.08,1)
    scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.45
    scene.render.resolution_x=1200;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.view_settings.view_transform='AgX'
    lo,hi=bounds(objects[0]);height=hi.z-lo.z
    def aim(obj,at):obj.rotation_euler=(Vector(at)-obj.location).to_track_quat('-Z','Y').to_euler()
    temporary=[]
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,lo.z-.035));floor=bpy.context.object;temporary.append(floor)
    material=bpy.data.materials.new('StudioFloor');material.diffuse_color=(.035,.10,.13,1);floor.data.materials.append(material)
    for pos,power,size in [((-3,-4,7),1000,5),((4,-1,4),700,4),((1,4,6),1200,3)]:
        bpy.ops.object.light_add(type='AREA',location=pos);lamp=bpy.context.object;temporary.append(lamp);lamp.data.energy=power;lamp.data.shape='DISK';lamp.data.size=size;aim(lamp,(0,0,height*.55))
    bpy.ops.object.camera_add();cam=bpy.context.object;temporary.append(cam);scene.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=height*1.6
    for name,pos in [('front',(0,-9,height*.55)),('angle',(5,-9,height*.8)),('back',(0,9,height*.55))]:
        cam.location=pos;aim(cam,(0,0,height*.5));scene.render.filepath=str(directory/(prefix+'-'+name+'.png'));bpy.ops.render.render(write_still=True)
    for obj in temporary:bpy.data.objects.remove(obj,do_unlink=True)

def export_asset(output,name,objects,images):
    output=Path(output)
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    for obj in objects:
        bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
        bpy.ops.export_scene.fbx(filepath=str(output/(obj.name+'.fbx')),use_selection=True,object_types={'MESH'},
            axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,path_mode='RELATIVE',embed_textures=False,mesh_smooth_type='FACE')
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.export_scene.gltf(filepath=str(output/(name+'_LowPoly_Textured.glb')),export_format='GLB',use_selection=True,export_apply=True)
    for obj in list(bpy.context.scene.objects):
        if obj not in objects:bpy.data.objects.remove(obj,do_unlink=True)
    bpy.data.orphans_purge(do_local_ids=True,do_linked_ids=True,do_recursive=True)
    for image in images:image.filepath='//'+Path(image.filepath_raw).name
    bpy.ops.wm.save_as_mainfile(filepath=str(output/(name+'_LowPoly_Textured.blend')),relative_remap=False)
