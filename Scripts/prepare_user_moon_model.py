"""Optimize the supplied Meshy Oracle and bind it to the existing game rig.

The raw download stays outside the project. No generated replacement geometry
is used: geometry, UVs and albedo come from the user's supplied FBX/texture.
"""
import bpy, bmesh, json, math, hashlib
from pathlib import Path
from mathutils import Vector, Matrix
from mathutils.kdtree import KDTree

ROOT=Path(__file__).resolve().parents[1]
SRC=Path('/private/tmp/hf-user-moon-model')
OUT=ROOT/'SourceArt/MoonlitRuins/Final';OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(ROOT/'SourceArt/OriginalImports/Assets/Humans/BeachCharacter.fbx'))
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
rig.animation_data_clear()
for b in rig.data.bones:b.name=b.name.replace('.','_')
for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
world=rig.matrix_world.copy();rig.parent=None;rig.matrix_world=world;rig.name='CharacterArmature' 
for o in list(bpy.context.scene.objects):
 if o!=rig:bpy.data.objects.remove(o,do_unlink=True)
rig.name='CharacterArmature'
bpy.context.view_layer.update()
rig.hide_render=True
bpy.ops.import_scene.fbx(filepath=str(next(SRC.glob('*.fbx'))))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');mesh.name='SK_TideOracle'
# Bake import transforms, center feet on the ground, preserve source proportions.
bpy.context.view_layer.objects.active=mesh;mesh.select_set(True)
world=mesh.matrix_world.copy();mesh.parent=None;mesh.matrix_world=world
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
lo=min(v.co.z for v in mesh.data.vertices);hi=max(v.co.z for v in mesh.data.vertices)
scale=1.87/(hi-lo)
for v in mesh.data.vertices:v.co=Vector((v.co.x*scale,v.co.y*scale,(v.co.z-lo)*scale))
original_triangles=sum(len(p.vertices)-2 for p in mesh.data.polygons)
mod=mesh.modifiers.new('Preserve silhouette and UVs','DECIMATE');mod.ratio=14000/original_triangles
mod.use_collapse_triangulate=True
bpy.ops.object.modifier_apply(modifier=mod.name)
mesh.data.calc_loop_triangles()
for image in bpy.data.images:
 if image.source=='FILE':
  image.filepath=str(next(SRC.glob('*.png')));image.reload()
  if max(image.size)>1024:image.scale(1024,1024)
  image.filepath_raw=str(OUT/'T_OracleAlbedo.png');image.file_format='PNG';image.save()
for material in mesh.data.materials:
 material.use_nodes=True
 shader=material.node_tree.nodes.get('Principled BSDF')
 shader.inputs['Roughness'].default_value=.84
 shader.inputs['Metallic'].default_value=0
 shader.inputs['Specular IOR Level'].default_value=.15

# Weight regions follow the supplied sculpture; shared animation axes are
# restored during UE import, preserving these model-specific joint positions.
targets={
 'UpperLeg_L':((.120,-.045,.95),(.225,-.015,.53)),
 'LowerLeg_L':((.225,-.015,.53),(.250,-.015,.12)),
 'Foot_L':((.250,-.015,.12),(.250,-.16,.055)),
 'UpperLeg_R':((-.120,-.045,.95),(-.145,-.015,.53)),
 'LowerLeg_R':((-.145,-.015,.53),(-.160,-.015,.12)),
 'Foot_R':((-.160,-.015,.12),(-.160,-.16,.055)),
}
def segment_distance(p,a,b):
 delta=b-a;t=max(0,min(1,(p-a).dot(delta)/max(delta.length_squared,1e-6)))
 return (p-(a+delta*t)).length

transforms={name:Matrix.Identity(4) for name in targets}
transforms.update({name:Matrix.Identity(4) for name in ['Hips','Chest','Neck','Head']})
segments={name:tuple(map(Vector,points)) for name,points in targets.items()}
segments.update({
 'Hips':(Vector((0,-.025,.80)),Vector((0,-.025,1.05))),
 'Chest':(Vector((0,-.025,1.08)),Vector((0,-.025,1.42))),
 'Neck':(Vector((0,-.025,1.43)),Vector((0,-.025,1.51))),
 'Head':(Vector((0,-.025,1.52)),Vector((0,-.025,1.80)))})
pose_transforms={}
for b in rig.pose.bones:
 parent_t=pose_transforms.get(b.parent.name,Matrix.Identity(4)) if b.parent else Matrix.Identity(4)
 t=transforms.get(b.name,parent_t);pose_transforms[b.name]=t
 rest=b.bone.matrix_local
 b.matrix_basis=rest.inverted()@parent_t.inverted()@t@rest
for name in segments:rig.data.bones[name].use_deform=True
bpy.context.view_layer.update()
source_basis={b.name:b.matrix_basis.copy() for b in rig.pose.bones}
# Respect the imported rig's inheritance settings by using its evaluated skin
# matrices rather than assuming every helper bone inherits transforms equally.
transforms={name:rig.pose.bones[name].matrix@rig.data.bones[name].matrix_local.inverted() for name in segments}
# Split the fused prop at face boundaries. A shared vertex cannot follow both
# the rigid staff and the moving sandal/cloth without stretching a triangle.
points=[v.co.copy() for v in mesh.data.vertices]
shaft_samples=[]
for band in range(4,18):
 pts=[p for p in points if band*.05<=p.z<(band+1)*.05 and p.x<0]
 if pts:
  edge=min(p.x for p in pts)
  if edge<-.29:
   seeds=[p for p in pts if p.x<edge+.025]
   shaft_samples.append(sum(seeds,Vector())/len(seeds))
assert len(shaft_samples)>=6
shaft_center=sum(shaft_samples,Vector())/len(shaft_samples)
variance=sum((p.z-shaft_center.z)**2 for p in shaft_samples)
shaft_slope=Vector((sum((p.z-shaft_center.z)*(p.x-shaft_center.x) for p in shaft_samples)/variance,
                    sum((p.z-shaft_center.z)*(p.y-shaft_center.y) for p in shaft_samples)/variance))
def on_staff(p):
 x,y,z=p;center=Vector((shaft_center.x,shaft_center.y))+shaft_slope*(z-shaft_center.z)
 return (-.01<z<.94 and Vector((x-center.x,y-center.y)).length<.085) or (.94<=z<1.45 and x<-.26) or (z>=1.45 and x<-.20)
# Grow from the crescent down the connected shaft. Nearby shoes must not be
# selected just because they occupy a similar X/Y position.
centers={p.index:sum((points[i] for i in p.vertices),Vector())/len(p.vertices) for p in mesh.data.polygons}
albedo=next(n.image for n in mesh.data.materials[0].node_tree.nodes if n.type=='TEX_IMAGE' and n.image)
image_pixels=tuple(albedo.pixels);image_width,image_height=albedo.size
image_uv=mesh.data.uv_layers.active.data
def wood_face(face):
 uv=sum((image_uv[i].uv for i in face.loop_indices),Vector((0,0)))/len(face.loop_indices)
 x=max(0,min(image_width-1,int(uv.x*image_width)));y=max(0,min(image_height-1,int(uv.y*image_height)))
 pixel=image_pixels[(y*image_width+x)*4:(y*image_width+x)*4+3]
 rgb=list(pixel) # Image.pixels contains the source buffer values, not shader-linear samples.
 return max(rgb)<.43 and max(rgb)-min(rgb)<.14
allowed={p.index for p in mesh.data.polygons if on_staff(centers[p.index]) and
         (centers[p.index].z<.94 or centers[p.index].z>1.40 or wood_face(p))}
edge_faces={}
for p in mesh.data.polygons:
 for edge in p.edge_keys:edge_faces.setdefault(tuple(sorted(edge)),[]).append(p.index)
adj={p.index:set() for p in mesh.data.polygons}
for linked in edge_faces.values():
 for i in linked:adj[i].update(linked)
selected={i for i in allowed if centers[i].z>1.5 and centers[i].x<-.25};queue=list(selected)
while queue:
 for j in adj[queue.pop()]:
  if j in allowed and j not in selected:selected.add(j);queue.append(j)
# The generated source fuses the tip to the sandal at ground level. Include
# its boundary faces even if the texture seam interrupts shaft connectivity.
selected.update(i for i in allowed if centers[i].z<.94)
selected.update(p.index for p in mesh.data.polygons if centers[p.index].z<.12 and
                any(points[i].x<-.245 and points[i].z<.12 for i in p.vertices))
# Fill narrow holes in the shaft without crossing a single-edge contact
# into the hand or sandal. Every triangle of the prop must be rigid.
while True:
 fill={i for i,p in centers.items() if i not in selected and p.z<1.08 and on_staff(p) and len((adj[i]-{i}) & selected)>=2}
 if not fill:break
 selected.update(fill)
ground_remnants={i for i in selected if centers[i].z<.16 and not wood_face(mesh.data.polygons[i])}
faces=[p for p in mesh.data.polygons if p.index in selected and p.index not in ground_remnants]
assert len(faces)>100
ids=sorted({i for p in faces for i in p.vertices});mapping={old:new for new,old in enumerate(ids)}
data=bpy.data.meshes.new('Rigid staff geometry')
data.from_pydata([points[i] for i in ids],[],[[mapping[i] for i in p.vertices] for p in faces]);data.update()
for material in mesh.data.materials:data.materials.append(material)
uv=data.uv_layers.new(name='UVMap')
for new_face,old_face in zip(data.polygons,faces):
 new_face.material_index=old_face.material_index
 for new_loop,old_loop in zip(new_face.loop_indices,old_face.loop_indices):uv.data[new_loop].uv=mesh.data.uv_layers.active.data[old_loop].uv
staff=bpy.data.objects.new('TideOracle_RigidStaff',data);bpy.context.collection.objects.link(staff)
bm=bmesh.new();bm.from_mesh(mesh.data);bm.faces.ensure_lookup_table()
bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index in selected],context='FACES_ONLY')
bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
bm.to_mesh(mesh.data);bm.free();mesh.data.update()
# Meshy authored one sandal turned outward. Align each foot's long axis
# with the shared walk cycle, fading the correction into the lower shin.
for side in [-1,1]:
 foot_points=[v.co.copy() for v in mesh.data.vertices if v.co.x*side>.06 and v.co.z<.09]
 ankle_points=[v.co.copy() for v in mesh.data.vertices if v.co.x*side>.06 and .14<v.co.z<.20]
 assert foot_points and ankle_points
 ankle=sum(ankle_points,Vector())/len(ankle_points);mean=sum(foot_points,Vector())/len(foot_points)
 xx=sum((p.x-mean.x)**2 for p in foot_points);yy=sum((p.y-mean.y)**2 for p in foot_points);xy=sum((p.x-mean.x)*(p.y-mean.y) for p in foot_points)
 angle=.5*math.atan2(2*xy,xx-yy);axis=Vector((math.cos(angle),math.sin(angle)))
 if axis.dot(Vector((mean.x-ankle.x,mean.y-ankle.y)))<0:axis=-axis
 correction=(-math.pi/2-math.atan2(axis.y,axis.x)+math.pi)%(2*math.pi)-math.pi
 for v in mesh.data.vertices:
  if v.co.x*side<=.06 or v.co.z>=.28:continue
  t=max(0,min(1,(.28-v.co.z)/.18));t=t*t*(3-2*t)
  q=Matrix.Rotation(correction*t,4,'Z')@(v.co-ankle);v.co=ankle+q
 print('HF_FOOT_STANCE',side,math.degrees(correction),'degrees; ankle',list(ankle),flush=True)
# Fit knee/ankle centers in both horizontal axes. The generated feet sit
# behind the template ankles, not just farther apart.
import statistics
body_uv=mesh.data.uv_layers.active.data;skin_vertices=set();cloth_vertices=set()
for face in mesh.data.polygons:
 uv=sum((body_uv[i].uv for i in face.loop_indices),Vector((0,0)))/len(face.loop_indices)
 x=max(0,min(image_width-1,int(uv.x*image_width)));y=max(0,min(image_height-1,int(uv.y*image_height)))
 r,g,b=image_pixels[(y*image_width+x)*4:(y*image_width+x)*4+3]
 if r>.25 and r-g>.055 and g-b>.035:skin_vertices.update(face.vertices)
 if min(r,g,b)>.40 and max(r,g,b)-min(r,g,b)<.14:cloth_vertices.update(face.vertices)
fitted={}
for side,label in [(-1,'R'),(1,'L')]:
 for joint,lo,hi in [('knee',.49,.57),('ankle',.14,.20)]:
  pts=[v.co.copy() for v in mesh.data.vertices if v.index in skin_vertices and v.co.x*side>.06 and lo<v.co.z<hi]
  assert len(pts)>5,(label,joint,len(pts))
  fitted[label,joint]=Vector((statistics.median(p.x for p in pts),statistics.median(p.y for p in pts),.533 if joint=='knee' else .02275))
arms={
 'R':(Vector((-.18,.04,1.37)),Vector((-.245,.09,1.115)),Vector((-.275,-.095,1.115))),
 'L':(Vector((.245,.045,1.37)),Vector((.395,.005,1.23)),Vector((.28,-.075,1.08)))}
bpy.context.view_layer.objects.active=rig;bpy.ops.object.mode_set(mode='EDIT')
for label,(shoulder,elbow,wrist) in arms.items():
 for name,head,tail in [('UpperArm_'+label,shoulder,elbow),('LowerArm_'+label,elbow,wrist)]:
  bone=rig.data.edit_bones[name];bone.head=head;bone.tail=tail
 bone=rig.data.edit_bones['Wrist_'+label];delta=wrist-bone.head
 for child in [b for b in rig.data.edit_bones if b==bone or bone in b.parent_recursive]:child.head+=delta;child.tail+=delta
for label in ['L','R']:
 for name,joint in [('LowerLeg_'+label,'knee'),('Foot_'+label,'ankle')]:
  bone=rig.data.edit_bones[name];target=fitted[label,joint];delta=Vector((target.x-bone.head.x,target.y-bone.head.y,0))
  moved=[b for b in rig.data.edit_bones if b==bone or (joint=='ankle' and bone in b.parent_recursive)]
  for b in moved:b.head+=delta;b.tail+=delta
bpy.ops.object.mode_set(mode='OBJECT');bpy.context.view_layer.update()
for label in ['L','R']:
 k=fitted[label,'knee'];a=fitted[label,'ankle'];hip=rig.data.bones['UpperLeg_'+label].head_local.copy()
 segments['UpperLeg_'+label]=(hip,k)
 segments['LowerLeg_'+label]=(k,Vector((a.x,a.y,.12)))
 segments['Foot_'+label]=(Vector((a.x,a.y,.12)),Vector((a.x,a.y-.16,.035)))
 print('HF_JOINT_FIT',label,'knee',list(k),'ankle',list(a),flush=True)
for label,(shoulder,elbow,wrist) in arms.items():
 segments['UpperArm_'+label]=(shoulder,elbow);segments['LowerArm_'+label]=(elbow,wrist)
 segments['Wrist_'+label]=(wrist,wrist+Vector((-.04 if label=='R' else -.07,-.055,0)))
groups={name:mesh.vertex_groups.new(name=name) for name in segments}
original_positions=[v.co.copy() for v in mesh.data.vertices]
weights=[]
for v in mesh.data.vertices:
 p=v.co.copy();x,y,z=p
 if z>1.49:values=[('Head',1.)]
 elif z>1.43 and abs(x)<.12:values=[('Neck',.35),('Head',.65)]
 elif z>1.20 and v.index in cloth_vertices:values=[('Chest',1.)]
 elif z>.96 and abs(x)>.18:
  label='L' if x>0 else 'R';candidates=['Chest','UpperArm_'+label,'LowerArm_'+label,'Wrist_'+label]
  ranked=sorted((segment_distance(p,*segments[n]),n) for n in candidates)
  best=ranked[0][0];close=[(n,math.exp(-((d-best)/.045)**2)) for d,n in ranked[:3] if d-best<.075]
  total=sum(w for _,w in close);values=[(n,w/total) for n,w in close]
 elif z<.96 and v.index in cloth_vertices:values=[('Hips',1.)] # hanging cloth, no cloth simulation
 else:
  candidates=['Hips','Chest']
  if z<1.02:
   side='L' if x>0 else 'R';candidates+=['UpperLeg_'+side,'LowerLeg_'+side,'Foot_'+side]
  if z>1.38:candidates+=['Neck']
  ranked=sorted((segment_distance(p,*segments[n]),n) for n in candidates)
  best=ranked[0][0];close=[(n,math.exp(-((d-best)/.055)**2)) for d,n in ranked[:3] if d-best<.09]
  total=sum(w for _,w in close);values=[(n,w/total) for n,w in close]
 if z<.48:
  # The stock rig has root-parented heel/toe controls. Keep this sculpt's
  # sandals rigid to each shin instead of stretching them between IK controls.
  label='L' if x>0 else 'R';shin='LowerLeg_'+label
  t=max(0,min(1,(.48-z)/.10));mixed={name:w*(1-t) for name,w in values}
  mixed[shin]=mixed.get(shin,0)+t
  norm=sum(mixed.values());values=[(name,w/norm) for name,w in mixed.items() if w>1e-5]
 v.co=p
 weights.append(dict(values))
# Blend garment/body and hip/knee boundaries across neighboring vertices.
# Hard color classifications alone would make adjacent triangles pull apart.
neighbors=[set() for _ in mesh.data.vertices]
for edge in mesh.data.edges:
 a,b=edge.vertices;neighbors[a].add(b);neighbors[b].add(a)
for _ in range(10):
 smoothed=[]
 for v,current in zip(mesh.data.vertices,weights):
  if not (.38<v.co.z<1.25) or not neighbors[v.index]:smoothed.append(current);continue
  mixed={name:w*.35 for name,w in current.items()}
  for other in neighbors[v.index]:
   for name,w in weights[other].items():mixed[name]=mixed.get(name,0)+w*.65/len(neighbors[v.index])
  total=sum(mixed.values());smoothed.append({name:w/total for name,w in mixed.items() if w>1e-5})
 weights=smoothed
prop_tree=KDTree(len(staff.data.vertices))
for v in staff.data.vertices:prop_tree.insert(v.co,v.index)
prop_tree.balance()
grip_boundary={v.index for v in mesh.data.vertices if .94<v.co.z<1.45 and prop_tree.find(v.co)[2]<.00002}
grip_boundary.update(i for boundary in list(grip_boundary) for i in neighbors[boundary] if .94<mesh.data.vertices[i].co.z<1.45)
for v,values in zip(mesh.data.vertices,weights):
 # A few source triangles at the fused grip remain in the body section.
 # Every shaft/grip vertex must share the prop's wrist transform, including
 # triangles crossing a texture seam, to keep the staff continuous.
 p=v.co;center=Vector((shaft_center.x,shaft_center.y))+shaft_slope*(p.z-shaft_center.z)
 on_shaft=.94<p.z<1.45 and Vector((p.x-center.x,p.y-center.y)).length<.055
 in_hand=p.x<-.235 and -.255<p.y<-.055 and 1.015<p.z<1.225
 if on_shaft or in_hand or v.index in grip_boundary:values={'Wrist_R':1.}
 for name,weight in values.items():
  if name not in groups:groups[name]=mesh.vertex_groups.new(name=name)
  groups[name].add([v.index],weight,'REPLACE')
staff_ids=list(range(len(staff.data.vertices)))
staff_group=staff.vertex_groups.new(name='Wrist_R');staff_group.add(staff_ids,1.,'REPLACE')
staff.parent=rig;staff.matrix_parent_inverse=Matrix.Identity(4);staff.matrix_world=rig.matrix_world.copy()
staff_modifier=staff.modifiers.new('Rigid staff follows animated right wrist','ARMATURE');staff_modifier.object=rig
assert all(len(v.groups)==1 and v.groups[0].weight==1 for v in staff.data.vertices)
print('HF_RIGID_STAFF',len(staff_ids),'vertices in a separate rigid mesh;',len(staff.data.polygons),'faces; no shared body vertices',flush=True)
mesh.parent=rig;mesh.matrix_parent_inverse=Matrix.Identity(4);mesh.matrix_world=rig.matrix_world.copy()
mod=mesh.modifiers.new('Existing human animation rig','ARMATURE');mod.object=rig
for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
bpy.context.view_layer.update()
bpy.ops.object.select_all(action='DESELECT');mesh.select_set(True);staff.select_set(True);rig.select_set(True);bpy.context.view_layer.objects.active=rig
bpy.ops.export_scene.fbx(filepath=str(OUT/'SK_TideOracle.fbx'),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y')

# Portrait is the actual optimized mesh in its supplied sculpture pose, with
# precisely the same orthographic setup as the other final model portraits.
for b in rig.pose.bones:
 b.matrix_basis=source_basis[b.name]
bpy.context.view_layer.update()
evaluated=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
reconstruction_error=max((v.co-p).length for v,p in zip(evaluated.data.vertices,original_positions))
assert reconstruction_error<.001,('Source-pose skin reconstruction error',reconstruction_error)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=scene.render.resolution_y=512;scene.render.resolution_percentage=100
scene.render.film_transparent=True;scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
scene.world=bpy.data.worlds.new('Studio');scene.world.color=(.32,.32,.32)
scene.view_settings.view_transform='Standard';scene.view_settings.look='None'
for location,power,size in [((3,-4,6),380,4),((-4,-2,3),260,4),((0,4,4),260,4)]:
 bpy.ops.object.light_add(type='AREA',location=location);o=bpy.context.object;o.data.energy=power;o.data.shape='DISK';o.data.size=size
 o.rotation_euler=(Vector((0,0,1))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type='ORTHO';camera.data.ortho_scale=2.32;scene.camera=camera
def render(name,offset=(1.8,-6,1.4)):
 center=Vector((0,0,1.02));camera.location=center+Vector(offset);camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler()
 scene.render.filepath=str(OUT/name);bpy.ops.render.render(write_still=True)
render('T_TideOracle.png');render('Oracle_BoundSide.png',(5,-3.5,1.4))
# Temporary mask render: every pink face belongs to the independent prop.
original_materials=list(staff.data.materials)
mask=bpy.data.materials.new('Staff weight inspection');mask.use_nodes=True
mask.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(1,.02,.35,1)
staff.data.materials.clear();staff.data.materials.append(mask)
render('Oracle_StaffWeightMask.png')
staff.data.materials.clear()
for material in original_materials:staff.data.materials.append(material)
# One reference-pose preview makes animation binding defects visible.
for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
bpy.context.view_layer.update();render('Oracle_RigRest.png')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'TideOracle_Game.blend'),compress=True)
report=dict(source_archive='Meshy_AI_low_poly_moon_warrior_20261203_texture.zip',
 source_sha256=hashlib.sha256(next(SRC.glob('*.fbx')).read_bytes()).hexdigest(),source_triangles=original_triangles,
 triangles=sum(len(p.vertices)-2 for o in [mesh,staff] for p in o.data.polygons),vertices=len(mesh.data.vertices)+len(staff.data.vertices),texture=1024,rig='Existing CharacterArmature',source_pose_error_m=reconstruction_error,
 rigid_staff_vertices=len(staff_ids),rigid_staff_triangles=len(staff.data.polygons),removed_ground_remnant_triangles=len(ground_remnants),note='User-supplied Meshy model; UV-preserving decimation and source albedo. Fitted shoulder/elbow/wrist joints and animated upper limbs. Independent rigid staff follows Wrist_R. No cloth simulation.')
(OUT/'model-manifest.json').write_text(json.dumps(report,indent=2));print('HF_USER_MODEL_READY',json.dumps(report),flush=True)
