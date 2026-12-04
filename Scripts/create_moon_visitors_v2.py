"""Review-only second pass: distinct existing-style characters, exact-model portraits.

No Unreal assets or maps are modified. Outputs remain in SourceArt/MoonlitRuins/ReviewV2.
Uses the existing CC0 Quaternius Worker, Woman, Businessman and Farmer source meshes.
"""
import bpy,bmesh,math,json
from pathlib import Path
from mathutils import Vector,Matrix
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'SourceArt/MoonlitRuins/ReviewV2';OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
def mat(name,rgb):
 m=bpy.data.materials.get('HF2_'+name) or bpy.data.materials.new('HF2_'+name);m.diffuse_color=(*rgb,1);m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*rgb,1);p.inputs['Roughness'].default_value=.88
 p.inputs['Specular IOR Level'].default_value=.18
 return m
NAVY=mat('DeepOcean',(.027,.055,.083));BLUE=mat('SurveyBlue',(.055,.20,.32));BLUE_LIGHT=mat('CanvasBlue',(.13,.31,.40))
IVORY=mat('WarmLinen',(.76,.72,.60));SILVER=mat('MoonSilver',(.59,.69,.70));GOLD=mat('MutedBrass',(.51,.35,.12))
LEATHER=mat('SoftLeather',(.115,.075,.048));SOLE=mat('Sole',(.035,.045,.047));JADE=mat('Jade',(.045,.29,.25))
PLUM=mat('CuratorPlum',(.20,.072,.20));LILAC=mat('ShawlLilac',(.39,.27,.40));INK=mat('CharcoalHair',(.035,.030,.042))
PALE_HAIR=mat('AgedSilverHair',(.62,.65,.63));CORAL=mat('CoralThread',(.38,.10,.075));PAPER=mat('BookPages',(.69,.65,.52))
STEEL_HAIR=mat('SurveyorGreyHair',(.26,.29,.28))
SKINS=[mat('SurveyorSkin',(.46,.30,.19)),mat('CuratorSkin',(.53,.36,.25)),mat('NavigatorSkin',(.49,.33,.22)),mat('OracleSkin',(.32,.20,.13))]
rig=None;parts=[]
def finish(o,material,bone=None):
 o.data.materials.clear();o.data.materials.append(material)
 if bone:
  o.vertex_groups.new(name=bone).add(list(range(len(o.data.vertices))),1,'REPLACE')
  o.parent=rig;o.matrix_parent_inverse=Matrix.Identity(4);o.matrix_world=rig.matrix_world.copy()
  mod=o.modifiers.new('CharacterRig','ARMATURE');mod.object=rig
 parts.append(o);return o
def raw(name,vertices,faces,material,bone=None):
 data=bpy.data.meshes.new(name);data.from_pydata(vertices,[],faces);data.update()
 o=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(o);return finish(o,material,bone)
def box(name,center,size,material,bone=None,bevel=.0):
 bpy.ops.mesh.primitive_cube_add(size=1,location=center);o=bpy.context.object;o.name=name;o.dimensions=size
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if bevel:
  mod=o.modifiers.new('TailoredCorners','BEVEL');mod.width=bevel;mod.segments=1
  bpy.context.view_layer.objects.active=o;bpy.ops.object.modifier_apply(modifier=mod.name)
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 return finish(o,material,bone)
def cylinder(name,a,b,r,material,bone=None,vertices=10,r2=None):
 a,b=Vector(a),Vector(b);delta=b-a
 bpy.ops.mesh.primitive_cone_add(vertices=vertices,radius1=r,radius2=r if r2 is None else r2,depth=delta.length,location=(a+b)/2)
 o=bpy.context.object;o.name=name;o.rotation_euler=delta.to_track_quat('Z','Y').to_euler()
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);return finish(o,material,bone)
def ring(name,center,rx,rz,thickness,material,bone='Head',segments=12,start=0,end=math.tau):
 cx,cy,cz=center;vs=[]
 for y in [cy-.003,cy+.003]:
  for i in range(segments+1):
   a=start+(end-start)*i/segments
   vs.extend([(cx+math.cos(a)*rx,y,cz+math.sin(a)*rz),(cx+math.cos(a)*(rx-thickness),y,cz+math.sin(a)*(rz-thickness))])
 span=(segments+1)*2;fs=[]
 for i in range(segments):
  k=2*i;fs.extend([(k,k+2,k+3,k+1),(k+span+1,k+span+3,k+span+2,k+span),(k,k+span,k+span+2,k+2),(k+1,k+3,k+span+3,k+span+1)])
 fs.extend([(0,1,span+1,span),(2*segments,2*segments+span,2*segments+span+1,2*segments+1)])
 return raw(name,vs,fs,material,bone)
def cloth_arc(name,rings,material,bone='Hips',start=0,end=math.tau,n=14):
 vs=[]
 for z,rx,ry in rings:
  for i in range(n+1):
   a=start+(end-start)*i/n;vs.append((math.cos(a)*rx,math.sin(a)*ry-.035,z))
 fs=[]
 for j in range(len(rings)-1):
  for i in range(n):k=j*(n+1)+i;fs.append((k,k+1,k+n+2,k+n+1))
 return raw(name,vs,fs,material,bone)
def shell(name,center,size,material,bone='Chest'):
 x,y,z=center;vs=[(x,y,z-size*.55)]+[(x+math.cos(math.pi*i/6)*size,y-.014*math.sin(math.pi*i/6),z+math.sin(math.pi*i/6)*size*.8) for i in range(7)]
 return raw(name,vs,[(0,i+1,i+2) for i in range(6)],material,bone)
def join(objects,name):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 bpy.context.view_layer.objects.active=objects[0];bpy.ops.object.join();o=bpy.context.object;o.name=name;return o
def delete_material_faces(o,predicate):
 names=[m.name for m in o.data.materials];bm=bmesh.new();bm.from_mesh(o.data)
 faces=[f for f in bm.faces if predicate(names[f.material_index],f.calc_center_median())]
 bmesh.ops.delete(bm,geom=faces,context='FACES');bm.to_mesh(o.data);bm.free();o.data.update()
def tint(o,role,skin):
 mapping=[]
 for original in o.data.materials:
  name=original.name.lower()
  if 'skin' in name:target=skin
  elif 'eyebrow' in name:target=STEEL_HAIR if role==3 else INK
  elif 'eye' in name:target=INK
  elif any(x in name for x in ['hair','moustache']):target=STEEL_HAIR if role==0 else PALE_HAIR if role==3 else INK
  elif role==0:
   target=BLUE_LIGHT if 'yellow' in name and 'head' in o.name.lower() else BLUE if any(x in name for x in ['vest','brown2','yellow']) else NAVY if 'brown' in name else LEATHER if 'feet' in o.name.lower() else IVORY
  elif role==1:target=PLUM if any(x in name for x in ['white','orange']) else LEATHER
  elif role==2:target=NAVY if 'suit' in name else GOLD if 'tie' in name else IVORY if 'white' in name else LEATHER
  else:target=NAVY if 'lightblue' in name else IVORY if 'beige' in name or 'body' in o.name.lower() else PALE_HAIR if 'red' in name else LEATHER
  if 'feet' in o.name.lower() and 'skin' not in name:target=SOLE if 'black' in name or 'grey' in name else LEATHER
  mapping.append(target)
 for i,m in enumerate(mapping):o.data.materials[i]=m

definitions=[
 dict(id='RelicSurveyor',source='Worker',scale=.91,label='RELIC SURVEYOR',silhouette='Short, stocky, square jaw and grey moustache; field helmet and compact pack'),
 dict(id='MoonCurator',source='AnimatedWoman',scale=.96,label='MOON CURATOR',silhouette='Oval face, bob haircut, soft hips; asymmetric shawl and A-line skirt'),
 dict(id='AstralNavigator',source='BusinessMan',scale=1.055,label='ASTRAL NAVIGATOR',silhouette='Tall and lean, long angular face; peaked cap and split naval coat'),
 dict(id='TideOracle',source='Farmer',scale=1.10,label='TIDE ORACLE',silhouette='Tall elder, angular cheeks and long silver beard; crescent circlet, ivory mantle and layered robe')]
characters=[];report={}
for role,d in enumerate(definitions):
 before=set(bpy.data.objects)
 bpy.ops.import_scene.fbx(filepath=str(ROOT/'SourceArt/OriginalImports/Assets/Humans'/(d['source']+'.fbx')))
 imported=[o for o in bpy.data.objects if o not in before]
 rig=next(o for o in imported if o.type=='ARMATURE');rig.name=d['id']+'Rig';rig.animation_data_clear()
 # Match Unreal's existing sanitization of Quaternius' .L/.R bone names.
 for bone in rig.data.bones:bone.name=bone.name.replace('.','_')
 for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
 bpy.context.scene.frame_set(0);bpy.context.view_layer.update()
 meshes=[o for o in imported if o.type=='MESH'];parts=[]
 for o in meshes:
  for group in o.vertex_groups:group.name=group.name.replace('.','_')
  if o.animation_data:o.animation_data_clear()
  transform=rig.matrix_world.inverted()@o.matrix_world
  for v in o.data.vertices:v.co=transform@v.co
  world=rig.matrix_world.copy();o.parent=rig;o.matrix_parent_inverse=Matrix.Identity(4);o.matrix_world=world
  if role==3 and 'head' in o.name.lower():delete_material_faces(o,lambda name,p:'Beige' in name or ('Red' in name and p.z>1.78))
  # Morph actual face and body geometry, keeping all skin weights and the established rig.
  for v in o.data.vertices:
   p=v.co
   if 'head' in o.name.lower():
    if role==0:
     p.x*=1.12
     if 1.52<p.z<1.65:p.x*=1.10;p.y-=.004
     if 1.55<p.z<1.62:p.z=1.62+(p.z-1.62)*.75
     if p.y<-.16 and 1.64<p.z<1.72:p.y+=(-.16-p.y)*.35
    elif role==1:
     p.x*=1.025
     if p.z<1.66:p.x*=.96
    elif role==2:
     p.x*=.89
     p.z=1.68+(p.z-1.68)*1.04
     if p.y<-.16 and 1.64<p.z<1.72:p.y-=.012
    else:
     if p.z<1.66:p.x*=.84
     elif p.z<1.77:p.x*=1.10
     if p.y<-.10 and 1.66<p.z<1.75:p.y-=.012
   elif 'body' in o.name.lower() and abs(p.x)<.30:
    p.x*=1.15 if role==0 else 1.02 if role==1 else .93 if role==2 else 1.03
    if role==0 and 1.0<p.z<1.3:p.y=(p.y+.035)*1.18-.035
   elif any(s in o.name.lower() for s in ['leg','pant']):
    if role==0:p.x*=1.08
    elif role==1:p.x*=1.07
    elif role==2:p.x*=.95
  o.data.update();tint(o,role,SKINS[role]);parts.append(o)
 # Never add ankle cubes: the source characters already have authored feet and footwear.
 if role==0:
  box('FieldPack',(0,.16,1.22),(.285,.18,.32),LEATHER,'Chest',.025)
  cylinder('RolledMap',(-.17,.18,1.42),(.17,.18,1.42),.038,PAPER,'Chest',10)
  box('ToolPouch',(.22,-.035,.99),(.11,.12,.15),LEATHER,'Hips',.015)
  # A small slate board carried close to the hip, rather than a flag-sized prop.
  board=box('SurveySlate',(-.20,-.18,.97),(.15,.025,.20),BLUE_LIGHT,'Hips',.012)
  for z in [.93,.97,1.01]:box('SlateRule',(-.20,-.196,z),(.10,.003,.006),IVORY,'Hips')
 elif role==1:
  cloth_arc('CuratorSkirt',[(1.01,.19,.14),(.76,.255,.18),(.34,.35,.23)],PLUM)
  # One draped shoulder and a tapering diagonal hem distinguish the outline.
  raw('AsymmetricShawl',[(-.08,-.18,1.445),(-.27,-.15,1.43),(-.34,-.12,1.29),(-.28,-.16,1.14),(-.14,-.185,1.18),(-.22,-.215,1.30),
      (-.08,.13,1.445),(-.27,.15,1.43),(-.32,.17,1.24),(-.16,.18,1.13)],
      [(5,0,1),(5,1,2),(5,2,3),(5,3,4),(5,4,0),(0,6,7,1),(7,6,9,8),(1,7,8,2)],LILAC,'Chest')
  shell('ShellBrooch',(-.16,-.166,1.40),.04,IVORY)
  book=box('RelicBook',(.22,-.12,.91),(.15,.065,.205),LEATHER,'Hips',.012)
  box('BookPages',(.22,-.159,.91),(.125,.012,.175),PAPER,'Hips',.006)
  box('BookStrap',(.22,-.169,.91),(.025,.008,.205),JADE,'Hips')
  for z,radius in [(1.66,.033),(1.60,.030),(1.55,.024)]:
   cylinder('SideBraid',(-.115,-.035,z-.03),(-.115,-.035,z+.03),radius,INK,'Head',7,radius*.7)
 elif role==2:
  # Long open coat: a curved back and two pointed front tails, not a tube.
  cloth_arc('NavigatorCoatBack',[(1.02,.20,.145),(.79,.23,.17),(.43,.29,.19)],NAVY,start=0,end=math.pi,n=10)
  for side in [-1,1]:
   raw('CoatFront',[(side*.04,-.16,1.03),(side*.20,-.13,1.03),(side*.30,-.15,.48),(side*.10,-.18,.42)],[(0,1,2),(0,2,3)],NAVY,'Hips')
   cylinder('GoldSleeveBraid',(side*.213,-.05,1.432),(side*.237,-.05,1.432),.083,GOLD,'UpperArm_'+('L' if side>0 else 'R'),10)
  cylinder('PeakedCapCrown',(0,-.035,1.83),(0,-.035,1.92),.145,NAVY,'Head',10,.125)
  cylinder('CapBand',(0,-.035,1.825),(0,-.035,1.85),.148,GOLD,'Head',10)
  # Shallow visor in front of the face; no oversized top-hat brim.
  raw('CapVisor',[(-.15,-.10,1.834),(-.12,-.22,1.825),(.12,-.22,1.825),(.15,-.10,1.834)],[(0,1,2,3)],SOLE,'Head')
  shell('CapBadge',(0,-.176,1.88),.025,IVORY,'Head')
  cylinder('Spyglass',(.62,-.08,1.31),(.62,-.08,1.55),.025,LEATHER,'Wrist_L',10,.033)
  for z in [1.32,1.43,1.54]:cylinder('SpyglassRim',(.62,-.08,z-.012),(.62,-.08,z+.012),.034,GOLD,'Wrist_L',10)
  ring('PocketCompass',(-.13,-.18,1.06),.038,.038,.009,GOLD,'Chest',12)
 else:
  # Elder silhouette: anchored crescent circlet, silver beard and an ivory split robe.
  raw('OracleBeard',[(-.082,-.185,1.67),(-.027,-.205,1.63),(0,-.212,1.605),(.027,-.205,1.63),(.082,-.185,1.67),
      (.070,-.212,1.53),(.025,-.225,1.39),(0,-.235,1.365),(-.025,-.225,1.39),(-.070,-.212,1.53),(0,-.246,1.50)],
      [(10,i,(i+1)%10) for i in range(10)],PALE_HAIR,'Head')
  for side in [-1,1]:
   raw('OracleMoustache',[(side*.004,-.211,1.655),(side*.046,-.203,1.648),(side*.067,-.198,1.617),(side*.012,-.215,1.63)],[(0,1,2,3)],SILVER,'Head')
  for side in [-1,1]:
   raw('BeardLock',[(side*.045,-.232,1.59),(side*.070,-.212,1.60),(side*.032,-.235,1.40)],[(0,1,2)],SILVER,'Head')
  # The crescent follows the temples and opens upward; its scale is tied to head width.
  ring('CrescentCirclet',(0,.025,1.86),.15,.17,.025,SILVER,'Head',18,math.radians(145),math.radians(395))
  raw('ForeheadJade',[(0,-.174,1.81),(.021,-.179,1.78),(0,-.184,1.75),(-.021,-.179,1.78)],[(0,1,2),(0,2,3)],JADE,'Head')
  # Layered shoulders with sloping edges, opening around the neck and beard.
  cloth_arc('OracleTunic',[(.99,.205,.16),(1.16,.205,.16),(1.38,.255,.17),(1.45,.23,.15)],NAVY,'Chest')
  cloth_arc('IvoryMantle',[(1.50,.15,.13),(1.34,.31,.20),(.78,.33,.22)],IVORY,'Chest',start=-.1,end=math.pi+.1,n=14)
  for side in [-1,1]:
   raw('CeremonialStole',[(side*.09,-.205,1.44),(side*.16,-.195,1.42),(side*.155,-.216,1.015),(side*.085,-.216,1.015)],[(0,1,2,3)],IVORY,'Chest')
  cloth_arc('OracleRobeBack',[(1.04,.20,.15),(.72,.245,.18),(.16,.32,.22)],IVORY,start=0,end=math.pi,n=12)
  for side in [-1,1]:
   raw('RobeFront',[(side*.025,-.17,1.01),(side*.20,-.13,1.02),(side*.29,-.14,.18),(side*.07,-.20,.12)],[(0,1,2),(0,2,3)],IVORY,'Hips')
   raw('JadeRobeBorder',[(side*.035,-.178,.99),(side*.065,-.178,.99),(side*.105,-.207,.16),(side*.073,-.207,.13)],[(0,1,2,3)],JADE,'Hips')
  box('Sash',(0,-.04,1.015),(.39,.27,.055),JADE,'Hips',.012)
  shell('TideSeal',(0,-.196,1.025),.035,GOLD,'Hips')
  for side in [-1,1]:box('CoralSeam',(side*.19,-.144,1.34),(.012,.008,.11),CORAL,'Chest')
  cylinder('OracleStaff',(.64,-.08,.22),(.64,-.08,1.94),.016,LEATHER,'Wrist_L',10)
  ring('StaffMoon',(.64,-.08,1.97),.085,.10,.018,SILVER,'Wrist_L',14,math.radians(145),math.radians(395))
  raw('StaffJade',[(.64,-.10,2.00),(.667,-.10,1.96),(.64,-.10,1.92),(.613,-.10,1.96)],[(0,1,2),(0,2,3)],JADE,'Wrist_L')
  for z in [.24,1.22,1.87]:cylinder('StaffBinding',(.64,-.08,z-.012),(.64,-.08,z+.012),.022,GOLD,'Wrist_L',8)
 # Hand props are authored upright for the portrait's relaxed 65-degree arm pose.
 for o in parts:
  for side,angle in [('L',math.radians(-65)),('R',math.radians(65))]:
   if o.vertex_groups.get('Wrist_'+side) and o not in meshes:
    p=rig.data.bones['Wrist_'+side].head_local;t=Matrix.Translation(p)@Matrix.Rotation(angle,4,'Y')@Matrix.Translation(-p)
    for v in o.data.vertices:v.co=t@v.co
 mesh=join(parts,'SK_'+d['id']);mesh.hide_render=True;rig.hide_render=True
 characters.append((d,rig,mesh))
 report[d['id']]=dict(source=d['source'],visual_scale=d['scale'],silhouette=d['silhouette'],original_footwear=True)

# A single explicitly linear color atlas gives the same color in Blender and Unreal.
colors=[]
for d,rig,mesh in characters:
 for material in mesh.data.materials:
  c=tuple(round(v,6) for v in material.diffuse_color[:3])
  if c not in colors:colors.append(c)
assert len(colors)<=64
atlas=bpy.data.images.new('MoonPaletteV2',width=256,height=256,alpha=False);atlas.colorspace_settings.name='Non-Color'
pixels=[]
for y in range(256):
 for x in range(256):pixels.extend((*colors[min((y//32)*8+x//32,len(colors)-1)],1))
atlas.pixels=pixels;atlas.filepath_raw=str(OUT/'T_MoonPaletteV2.png');atlas.file_format='PNG';atlas.save()
palette=mat('MoonPaletteV2',(1,1,1));node=palette.node_tree.nodes.new('ShaderNodeTexImage');node.image=atlas;node.interpolation='Closest'
palette.node_tree.links.new(node.outputs['Color'],palette.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
for d,rig,mesh in characters:
 while mesh.data.uv_layers:mesh.data.uv_layers.remove(mesh.data.uv_layers[0])
 uv=mesh.data.uv_layers.new(name='PaletteUV');uv.active_render=True
 assignments={}
 for polygon in mesh.data.polygons:
  material=mesh.data.materials[polygon.material_index];c=tuple(round(v,6) for v in material.diffuse_color[:3]);index=colors.index(c)
  assignments[material.name]=assignments.get(material.name,0)+1
  for loop in polygon.loop_indices:uv.data[loop].uv=((index%8+.5)/8,(index//8+.5)/8)
  polygon.material_index=0
 mesh.data.materials.clear();mesh.data.materials.append(palette)
 report[d['id']]['material_face_counts']=assignments
 report[d['id']]['triangles']=sum(len(p.vertices)-2 for p in mesh.data.polygons)
 # Export the canonical rig; visual size is an explicit instance scale, also used below.
 bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);mesh.select_set(True);bpy.context.view_layer.objects.active=rig
 old=rig.name;rig.name='CharacterArmature'
 bpy.ops.export_scene.fbx(filepath=str(OUT/(mesh.name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y',path_mode='COPY')
 rig.name=old

scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=32;scene.cycles.use_denoising=True
scene.render.resolution_x=1024;scene.render.resolution_y=1024;scene.render.resolution_percentage=100
scene.render.film_transparent=True;scene.world.color=(.32,.32,.32);scene.view_settings.view_transform='Standard';scene.view_settings.look='Medium High Contrast' if False else 'None'
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type='ORTHO';scene.camera=camera
for location,power,size in [((3,-4,6),380,4),((-4,-2,3),260,4),((0,4,4),260,4)]:
 bpy.ops.object.light_add(type='AREA',location=location);o=bpy.context.object;o.data.energy=power;o.data.shape='DISK';o.data.size=size
 o.rotation_euler=(Vector((0,0,1))-o.location).to_track_quat('-Z','Y').to_euler()
def camera_at(center,offset,scale):
 camera.location=Vector(center)+Vector(offset);camera.rotation_euler=(Vector(center)-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.ortho_scale=scale
def render(name):scene.render.filepath=str(OUT/(name+'.png'));bpy.ops.render.render(write_still=True)
for d,rig,mesh in characters:
 for _,r,m in characters:r.hide_render=True;m.hide_render=True
 rig.hide_render=False;mesh.hide_render=False
 for side,angle in [('L',math.radians(65)),('R',math.radians(-65))]:
  bone=rig.pose.bones['UpperArm_'+side];p=bone.head.copy();bone.matrix=Matrix.Translation(p)@Matrix.Rotation(angle,4,'Y')@Matrix.Translation(-p)@bone.matrix
 bpy.context.view_layer.update()
 camera_at((0,0,1.02),(1.8,-6,1.4),2.32);render('T_'+d['id'])
 camera_at((0,-.02,1.69),(1.4,-6,.7),.59);render('Face_'+d['id'])
 # A side view makes accessory depth and attachment inspectable.
 camera_at((0,0,1.02),(5,-3.5,1.4),2.32);render('Side_'+d['id'])
 rig.hide_render=True;mesh.hide_render=True
# Review lineup uses one shared camera and explicit intended in-game size differences.
scene.render.resolution_x=2400;scene.render.resolution_y=1200
for i,(d,rig,mesh) in enumerate(characters):
 rig.hide_render=False;mesh.hide_render=False
 # Preserve existing source root transforms while translating each entire character.
 rig.location.x+=(i-1.5)*1.28;rig.scale*=d['scale']
camera_at((0,0,1.07),(0,-8,1.25),5.45);render('MoonVisitors_V2_Lineup')
# Animation clips are already supplied by the game; omit orphaned source actions and backups.
for collection in [bpy.data.actions,bpy.data.meshes,bpy.data.armatures,bpy.data.materials,bpy.data.images]:
 for item in list(collection):
  if item.users==0:collection.remove(item)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'MoonVisitors_V2.blend'))
(OUT/'review-manifest.json').write_text(json.dumps(dict(revision=2,atlas_color_space='linear; Unreal texture sRGB must be false',characters=report),indent=2))
print('HF_MOON_V2_READY',json.dumps({k:v['triangles'] for k,v in report.items()}))
