"""Blender: four rig-compatible visitors, their exact-model portraits and moon props.

Run with Blender 4.5 LTS --background --python Scripts/create_moon_art.py.
The shared palette, rig and geometry are also used by the game; no painted proxies.
"""
import bpy,math,json
from pathlib import Path
from mathutils import Vector,Matrix
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'SourceArt/MoonlitRuins';OUT.mkdir(parents=True,exist_ok=True)
IMAGES=ROOT/'Saved/Validation/Images';IMAGES.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(ROOT/'Saved/MoonSources/VisitorBase.fbx'))
base_rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
base_rig.name='SourceCharacterRig'
base=next(o for o in bpy.context.scene.objects if o.type=='MESH')
base_rig.hide_render=True;base.hide_render=True
def material(name,color):
 m=bpy.data.materials.get(name) or bpy.data.materials.new(name)
 m.diffuse_color=(*color,1);m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*color,1);p.inputs['Roughness'].default_value=.82
 return m
navy=material('MoonNavy',(.025,.065,.13));gold=material('MoonGold',(.8,.49,.13))
cream=material('MoonIvory',(.75,.81,.74));brown=material('MoonLeather',(.16,.075,.035))
mint=material('MoonJade',(.08,.55,.47));stone=material('MoonStone',(.19,.28,.36))
dark=material('MoonIron',(.025,.045,.065));white=material('MoonHair',(.72,.78,.85))
variants=[('RelicSurveyor',(.045,.28,.45),(.08,.13,.19)),
 ('MoonCurator',(.25,.075,.38),(.09,.035,.16)),
 ('AstralNavigator',(.025,.085,.18),(.045,.065,.1)),
 ('TideOracle',(.23,.12,.40),(.10,.13,.24))]
rig=None;parts=[]
def finish(o,mat,bone=None):
 o.data.materials.clear();o.data.materials.append(mat)
 if bone:
  o.vertex_groups.new(name=bone).add(list(range(len(o.data.vertices))),1,'REPLACE')
  o.matrix_world=rig.matrix_world.copy()
  mod=o.modifiers.new('VisitorRig','ARMATURE');mod.object=rig;o.parent=rig
 parts.append(o);return o
def cube(name,loc,size,mat,bone=None):
 bpy.ops.mesh.primitive_cube_add(size=1,location=loc);o=bpy.context.object;o.name=name;o.dimensions=size
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if bone:
  bpy.ops.object.transform_apply(location=True,rotation=True,scale=False)
 return finish(o,mat,bone)
def cone(name,loc,r1,r2,depth,mat,bone=None,verts=10):
 bpy.ops.mesh.primitive_cone_add(vertices=verts,radius1=r1,radius2=r2,depth=depth,location=loc)
 o=bpy.context.object;o.name=name
 if bone:bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 return finish(o,mat,bone)
def beam(name,a,b,width,mat,bone=None):
 a,b=Vector(a),Vector(b);o=cube(name,(a+b)/2,(width,width,(b-a).length),mat)
 o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
 if bone:
  bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
  o.vertex_groups.new(name=bone).add(list(range(len(o.data.vertices))),1,'REPLACE')
  o.matrix_world=rig.matrix_world.copy();mod=o.modifiers.new('VisitorRig','ARMATURE');mod.object=rig;o.parent=rig
 return o
def cloth(name,rings,mat,bone):
 vs=[]
 for z,rx,ry in rings:
  for i in range(12):
   a=math.tau*i/12;vs.append((math.cos(a)*rx,math.sin(a)*ry-.035,z))
 fs=[]
 for j in range(len(rings)-1):
  for i in range(12):fs.append((j*12+i,j*12+(i+1)%12,(j+1)*12+(i+1)%12,(j+1)*12+i))
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],fs);mesh.update();o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o)
 return finish(o,mat,bone)
def crescent(name,loc,r,mat,bone=None):
 # A solid faceted crescent ribbon, not a billboard or intersecting spheres.
 vs=[];n=18
 for depth in [-r*.1,r*.1]:
  for i in range(n+1):
   a=math.radians(55+250*i/n)
   vs.extend([(loc[0]+r*math.cos(a),loc[1]+depth,loc[2]+r*math.sin(a)),
              (loc[0]+r*.65*math.cos(a)+r*.25,loc[1]+depth,loc[2]+r*.65*math.sin(a))])
 fs=[];span=(n+1)*2
 for i in range(n):
  k=i*2;fs.extend([(k,k+2,k+3,k+1),(k+span+1,k+span+3,k+span+2,k+span),
    (k,k+span,k+span+2,k+2),(k+1,k+3,k+span+3,k+span+1)])
 fs.extend([(0,1,span+1,span),(2*n,2*n+span,2*n+span+1,2*n+1)])
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],fs);mesh.update();o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o)
 return finish(o,mat,bone)
def join_parts(name):
 bpy.ops.object.select_all(action='DESELECT')
 for o in parts:o.select_set(True)
 bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();o=bpy.context.object;o.name=name;return o

characters=[];budgets={}
for index,(name,coat_color,pant_color) in enumerate(variants):
 rig=base_rig.copy();rig.data=base_rig.data.copy();bpy.context.collection.objects.link(rig);rig.name=name+'Rig';rig.hide_render=False
 world=rig.matrix_world.copy();rig.parent=None;rig.matrix_world=world
 body=base.copy();body.data=base.data.copy();bpy.context.collection.objects.link(body);body.hide_render=False;body.parent=rig;body.matrix_world=base.matrix_world.copy()
 for mod in body.modifiers:
  if mod.type=='ARMATURE':mod.object=rig
 body.data.materials.clear()
 for original in base.data.materials:body.data.materials.append(original.copy())
 coat=material(name+'Coat',coat_color);pants=material(name+'Trousers',pant_color)
 body.data.materials.append(coat);coat_index=len(body.data.materials)-1
 body.data.materials.append(pants);pants_index=len(body.data.materials)-1
 body.data.materials.append(white);hair_index=len(body.data.materials)-1
 # Recolor body clothing while retaining the original authored face, hands and silhouette.
 matrix=rig.matrix_world.inverted()@body.matrix_world
 for polygon in body.data.polygons:
  p=matrix@polygon.center
  if p.z<.95:polygon.material_index=pants_index
  elif p.z<1.48 and abs(p.x)<.27:polygon.material_index=coat_index
  if index==3 and (p.z>1.78 or (p.z>1.70 and p.y>0)):polygon.material_index=hair_index
 parts=[body]
 cloth(name+'Tunic',[(.93,.19,.125),(1.08,.175,.13),(1.38,.255,.15),(1.45,.235,.14)],coat,'Chest')
 cube('Belt',(0,-.04,.96),(.39,.27,.065),brown,'Hips');cube('Buckle',(0,-.185,.97),(.08,.025,.07),gold,'Hips')
 for side,label in [(1,'L'),(-1,'R')]:
  beam('Sleeve'+label,(side*.17,-.05,1.43),(side*.38,-.05,1.43),.17,coat,'UpperArm_'+label)
  cube('Boot'+label,(side*.12,-.08,.10),(.15,.25,.19),brown,'Foot_'+label)
 # Buttons and lapels are actual attached geometry and remain visible in game.
 for z in [1.12,1.24,1.36]:cube('Clasp',(0,-.195,z),(.035,.025,.035),gold,'Chest')
 if index==0:
  cone('SurveyHatBrim',(0,-.04,1.84),.235,.235,.022,brown,'Head',12)
  cone('SurveyHatCrown',(0,-.04,1.9),.15,.12,.12,coat,'Head',10)
  cube('FieldPack',(0,.13,1.25),(.29,.14,.32),brown,'Chest')
  cube('Tools',(.24,-.01,1.02),(.13,.17,.16),brown,'Hips')
  beam('SurveyRod',(.63,-.09,1.1),(.63,-.09,1.95),.025,gold,'Wrist_L')
  cube('SurveyFlag',(.7,-.09,1.9),(.16,.025,.1),cream,'Wrist_L')
 elif index==1:
  cloth('CuratorMantle',[(1.16,.26,.17),(1.37,.29,.19),(1.48,.21,.15)],navy,'Chest')
  for i in range(5):
   a=math.pi*(i/4);cone('ShellCrown',(.13*math.cos(a),-.04,1.83+.07*math.sin(a)),.04,0,.11,cream,'Head',6)
  cube('RelicCase',(-.66,-.08,1.42),(.20,.13,.24),gold,'Wrist_R')
  cube('CaseJade',(-.66,-.155,1.42),(.12,.025,.14),mint,'Wrist_R')
 elif index==2:
  cone('NavigatorHatBrim',(0,-.04,1.85),.28,.28,.025,navy,'Head',8)
  cone('NavigatorHat',(0,-.04,1.94),.19,.16,.17,navy,'Head',8)
  cone('HatBand',(0,-.04,1.88),.195,.195,.035,gold,'Head',8)
  for side in [-1,1]:cube('Epaulette',(side*.235,-.04,1.47),(.16,.18,.06),gold,'Chest')
  dial=cone('StarChart',(.65,-.08,1.45),.16,.16,.025,gold,'Wrist_L',12)
  # Compass face is jade, surrounded by its gold rim.
  cone('StarChartFace',(.65,-.08,1.47),.125,.125,.025,mint,'Wrist_L',8)
  beam('Spyglass',(-.65,-.06,1.28),(-.65,-.06,1.6),.065,gold,'Wrist_R')
 else:
  for m in body.data.materials:
   if 'Hair' in m.name:m.diffuse_color=white.diffuse_color;m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=white.diffuse_color
  cloth('OracleTabard',[(.53,.25,.16),(.95,.19,.15)],navy,'Hips')
  cloth('OracleCollar',[(1.35,.28,.19),(1.5,.22,.16)],gold,'Chest')
  crescent('MoonCrown',(0,-.075,1.96),.18,gold,'Head')
  beam('MoonStaff',(.65,-.08,.65),(.65,-.08,2.08),.035,gold,'Wrist_L')
  crescent('StaffCrescent',(.65,-.08,2.17),.15,cream,'Wrist_L')
  for side in [-1,1]:beam('JadePendant',(side*.12,-.205,1.43),(side*.05,-.22,1.22),.035,mint,'Chest')
 # Compensate hand props for the relaxed arm pose; rods and books remain upright.
 for part in parts[1:]:
  for side,angle in [('L',math.radians(-65)),('R',math.radians(65))]:
   if part.vertex_groups.get('Wrist_'+side):
    pivot=rig.data.bones['Wrist_'+side].head_local
    transform=Matrix.Translation(pivot)@Matrix.Rotation(angle,4,'Y')@Matrix.Translation(-pivot)
    for vertex in part.data.vertices:vertex.co=transform@vertex.co
 mesh=join_parts('SK_'+name);characters.append((name,rig,mesh));rig.hide_render=True;mesh.hide_render=True

# Deliberately modeled reusable props; all use the same flat palette as the visitors.
rig=None;props=[]
parts=[]
for i in range(8):cube('DoorPlank',(0,.2+i*.4,2.7),(.18,.38,5.4),navy)
for z in [.35,2.7,5.05]:cube('DoorBrace',(-.12,1.6,z),(.12,3.2,.14),gold)
for y in [.12,3.08]:cube('DoorEdge',(-.12,y,2.7),(.12,.12,5.4),gold)
door=join_parts('SM_MoonDoor');props.append(door)
parts=[];crescent('GateCrescent',(0,0,0),1.05,gold);props.append(join_parts('SM_MoonCrest'))
parts=[];cone('MoonDais',(0,0,.12),2.2,2.2,.24,stone,None,16);cone('MoonInset',(0,0,.26),1.85,1.85,.05,navy,None,16)
for i in range(8):
 a=math.tau*i/8;cube('DaisRay',(math.cos(a)*1.55,math.sin(a)*1.55,.3),(.13,.13,.035),gold)
props.append(join_parts('SM_MoonDais'))
parts=[]
beam('UmbrellaPost',(0,0,0),(0,0,2.4),.065,brown)
for i in range(8):
 a=math.tau*i/8;b=math.tau*(i+1)/8
 vs=[(0,0,2.6),(math.cos(a)*1.25,math.sin(a)*1.25,2.05),(math.cos(b)*1.25,math.sin(b)*1.25,2.05)]
 data=bpy.data.meshes.new('Canopy');data.from_pydata(vs,[],[(0,1,2)]);o=bpy.data.objects.new('Canopy',data);bpy.context.collection.objects.link(o);finish(o,mint if i%2 else cream)
props.append(join_parts('SM_CoveUmbrella'))
parts=[]
for y in [-.28,0,.28]:cube('BenchPlank',(0,y,.48),(1.7,.21,.09),brown)
for x in [-.65,.65]:cube('BenchLeg',(x,0,.24),(.12,.65,.48),stone)
props.append(join_parts('SM_CoveBench'))

# Bake flat colors to one shared tiny atlas, avoiding a material slot per clothing piece.
all_meshes=[x[2] for x in characters]+props
colors=[]
for o in all_meshes:
 for m in o.data.materials:
  c=tuple(round(v,5) for v in m.diffuse_color[:3])
  if c not in colors:colors.append(c)
assert len(colors)<=64
image=bpy.data.images.new('MoonPalette',width=256,height=256,alpha=False)
pixels=[]
for y in range(256):
 for x in range(256):
  index=(y//32)*8+x//32;pixels.extend((*colors[min(index,len(colors)-1)],1))
image.pixels=pixels;image.filepath_raw=str(OUT/'MoonPalette.png');image.file_format='PNG';image.save()
palette=material('M_MoonPalette',(1,1,1));nodes=palette.node_tree.nodes;tex=nodes.new('ShaderNodeTexImage');tex.image=image;tex.interpolation='Closest'
palette.node_tree.links.new(tex.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color']);nodes.active=tex
for o in all_meshes:
 while o.data.uv_layers:o.data.uv_layers.remove(o.data.uv_layers[0])
 uv=o.data.uv_layers.new(name='MoonPaletteUV');o.data.uv_layers.active=uv;uv.active_render=True
 for polygon in o.data.polygons:
  c=tuple(round(v,5) for v in o.data.materials[polygon.material_index].diffuse_color[:3]);idx=colors.index(c)
  for li in polygon.loop_indices:uv.data[li].uv=((idx%8+.5)/8,(idx//8+.5)/8)
  polygon.material_index=0
 o.data.materials.clear();o.data.materials.append(palette)

def export(name,objects):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.hide_set(False);o.select_set(True)
 bpy.context.view_layer.objects.active=objects[0]
 armature=next((o for o in objects if o.type=='ARMATURE'),None)
 old_name=armature.name if armature else None
 if armature:armature.name='CharacterArmature' # Preserve the original game's authored root, without Blender's .001 suffix.
 bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},
  add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y',path_mode='COPY',embed_textures=False)
 if armature:armature.name=old_name
 budgets[name]=sum(len(o.data.loop_triangles) if o.data.loop_triangles else sum(len(p.vertices)-2 for p in o.data.polygons) for o in objects if o.type=='MESH')
for name,rig,mesh in characters:export('SK_'+name,[rig,mesh])
for o in props:
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 export(o.name,[o])

scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100
scene.render.film_transparent=True;scene.world.color=(.24,.29,.34);scene.view_settings.view_transform='Standard'
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type='ORTHO';scene.camera=camera
for loc,power,size in [((3,-4,6),420,4),((-3,-1,3),200,3),((0,4,4),330,3)]:
 bpy.ops.object.light_add(type='AREA',location=loc);light=bpy.context.object;light.data.energy=power;light.data.shape='DISK';light.data.size=size
 light.rotation_euler=(Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
def render(name,center,scale):
 camera.location=Vector(center)+Vector((2.8,-6,2.0));camera.rotation_euler=(Vector(center)-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.ortho_scale=scale
 scene.render.filepath=str(OUT/(name+'.png'));bpy.ops.render.render(write_still=True)
for name,rig,mesh in characters:
 for o in all_meshes:o.hide_render=True
 rig.hide_render=False;mesh.hide_render=False
 for side,angle in [('L',math.radians(65)),('R',math.radians(-65))]:
  bone=rig.pose.bones['UpperArm_'+side];p=bone.head.copy();bone.matrix=Matrix.Translation(p)@Matrix.Rotation(angle,4,'Y')@Matrix.Translation(-p)@bone.matrix
 bpy.context.view_layer.update()
 render('T_'+name,(0,0,1.1),2.55)
 rig.hide_render=True
for o in all_meshes:o.hide_render=True
# The illustrated moon key is generated separately from the Cove key reference.
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'MoonVisitors.blend'))
(OUT/'mesh-budget.json').write_text(json.dumps({'triangles':budgets,'palette_colors':len(colors),'portrait_source':'Exact exported game mesh, same palette and accessories'},indent=2))
print('HF_MOON_ART_READY',json.dumps(budgets))
