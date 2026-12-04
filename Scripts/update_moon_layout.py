"""Idempotent authored Cove expansion, Moonlit Ruins beach and northern moon gate."""
import unreal,json,math,random,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);library=unreal.EditorAssetLibrary
root='/Game/HumanFishing/MoonlitRuins';maps='/Game/HumanFishing/Maps/';rng=random.Random(41512)
manifest=json.loads((project/'Saved/OceanAssets.json').read_text())
backup=project/'Saved/MoonLayoutBackups';backup.mkdir(exist_ok=True)
for name in ['L_ScenicCove','L_DeepOcean']:
 src=project/'Content/HumanFishing/Maps'/(name+'.umap')
 if not (backup/src.name).exists():shutil.copy2(src,backup/src.name)
if not library.does_asset_exist(maps+'L_MoonlitRuins'):
 assert levels.new_level_from_template(maps+'L_MoonlitRuins',maps+'L_ScenicCove')

def prop(label,path,pos,length,yaw=0,height=None,collision=False):
 mesh=unreal.load_asset(path);assert mesh,path
 a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*pos),unreal.Rotator(yaw=yaw));a.set_actor_label('MoonArt_'+label)
 c=a.static_mesh_component;c.set_static_mesh(mesh);b=mesh.get_bounds()
 scale=length/max(b.box_extent.x*2,b.box_extent.y*2)
 s=unreal.Vector(scale,scale,scale if height is None else height/(b.box_extent.z*2))
 a.set_actor_scale3d(s)
 offset=unreal.MathLibrary.rotate_angle_axis(unreal.Vector(b.origin.x*s.x,b.origin.y*s.y,(b.origin.z-b.box_extent.z)*s.z),yaw,unreal.Vector(0,0,1))
 a.set_actor_location(unreal.Vector(*pos)-offset,False,False)
 c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION)
 c.set_can_ever_affect_navigation(collision) if hasattr(c,'set_can_ever_affect_navigation') else None
 return a
def own(name):return root+'/Props/SM_'+name
def castle(name):return root+'/Kenney/SM_'+name.replace('-','_')
def reef(label,x,y,z=-590,length=330):
 prop(label,manifest['props']['rocks-a'],(x,y,z),length,rng.randrange(360),length*.55,True)
 for i in range(3):
  variants=manifest['corals'][str(1+i%6)]
  prop(label+'Coral'+str(i),variants[0],(x+(i-1)*70,y+60,z+70),95+i*20,rng.randrange(360))
def sign(label,text,pos,size=30,yaw=180):
 a=actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(*pos),unreal.Rotator(yaw=yaw));a.set_actor_label('MoonArt_'+label)
 c=a.get_component_by_class(unreal.TextRenderComponent);c.set_text(text);c.set_world_size(size);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
 c.set_text_render_color(unreal.Color(170,228,220,255));return a
def light(label,pos,color,power=700,radius=1600):
 a=actors.spawn_actor_from_class(unreal.PointLight,unreal.Vector(*pos));a.set_actor_label('MoonArt_'+label)
 c=a.get_component_by_class(unreal.PointLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE)
 c.set_editor_property('intensity_units',unreal.LightUnits.LUMENS);c.set_intensity(power);c.set_attenuation_radius(radius)
 c.set_source_radius(130);c.set_cast_shadows(False);c.set_light_color(unreal.LinearColor(*color,1));return a
def travel(label,destination,pos,extent,arrival='',key=None,yaw=0):
 a=actors.spawn_actor_from_class(unreal.HumanFishingTravelZone,unreal.Vector(*pos),unreal.Rotator(yaw=yaw));a.set_actor_label('MoonEntry_'+label.replace(' ','_'))
 a.set_editor_property('destination_map',unreal.load_asset(maps+destination));a.set_editor_property('destination_label',label);a.set_editor_property('arrival_tag',arrival)
 a.set_editor_property('required_key',key or unreal.HumanFishingTravelKey.NONE);a.travel_volume.set_box_extent(unreal.Vector(*extent),False);return a
def floor_material(moon=False):
 name='M_MoonSand' if moon else 'M_CoveSand';path=root+'/'+name
 mat=unreal.load_asset(path)
 if not mat:
  mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
 unreal.MaterialEditingLibrary.delete_all_material_expressions(mat)
 color=unreal.MaterialEditingLibrary.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector,-300,0)
 color.set_editor_property('constant',unreal.LinearColor(*((.32,.39,.48,1) if moon else (.66,.52,.30,1))))
 unreal.MaterialEditingLibrary.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
 rough=unreal.MaterialEditingLibrary.create_material_expression(mat,unreal.MaterialExpressionConstant,-300,130);rough.set_editor_property('r',.9)
 unreal.MaterialEditingLibrary.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);unreal.MaterialEditingLibrary.recompile_material(mat);library.save_loaded_asset(mat)
 return mat

for name in ['L_ScenicCove','L_MoonlitRuins']:
 levels.load_level(maps+name);moon=name=='L_MoonlitRuins';width=3600 if moon else 1800;water=2000 if moon else 1300
 for a in list(actors.get_all_level_actors()):
  label=a.get_actor_label()
  if label.startswith(('MoonArt_','MoonEntry_','OceanArt_')) or label in ['ScenicCove_Welcome','BaseZone_Blockout','ShoreMarker_Blockout']:
   actors.destroy_actor(a);continue
  if moon and isinstance(a,unreal.Character):actors.destroy_actor(a);continue
  if isinstance(a,unreal.HumanFishingTravelZone):actors.destroy_actor(a);continue
  if label=='BeachZone_Blockout':
   a.set_actor_location(unreal.Vector(width/2,0,-45),False,False);a.set_actor_scale3d(unreal.Vector(width/100,60,.7));a.static_mesh_component.set_material(0,floor_material(moon))
  if label=='WaterZone_Blockout':
   a.set_actor_location(unreal.Vector(-water/2,0,-635),False,False);a.set_actor_scale3d(unreal.Vector(water/100,60,.7))
  if label=='VIS_WaterSurface':
   a.set_actor_location(unreal.Vector(-water/2,0,-12),False,False);a.set_actor_scale3d(unreal.Vector(water/100,60,1))
  if label=='TRG_WaterZone':
   a.set_actor_location(unreal.Vector(-water/2,0,-302),False,False);a.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(water/2,3000,298),False)
  if label=='COL_WaterBoundary_West':
   a.set_actor_location(unreal.Vector(-water-10,0,-205),False,False);a.set_actor_scale3d(unreal.Vector(.1,30.2,4.05))
  if label in ['COL_WaterBoundary_North','COL_WaterBoundary_South']:
   a.set_actor_location(unreal.Vector(-water/2,3010 if label.endswith('North') else -3010,-205),False,False);a.set_actor_scale3d(unreal.Vector(water/200,.1,4.05))
  if label=='COL_WaterBoundary_BelowShore':a.set_actor_scale3d(unreal.Vector(.1,30.2,2.655))
  if isinstance(a,unreal.NavMeshBoundsVolume):
   a.set_actor_location(unreal.Vector(width/2,0,42),False,False);a.set_actor_scale3d(unreal.Vector(width/200,30,1.75))
  if isinstance(a,unreal.PlayerStart):a.set_actor_location(unreal.Vector(-600,0,-150),False,False)
  if isinstance(a,unreal.HumanFishingBeachCrowd):
   a.set_editor_property('spawn_region','MoonlitRuins' if moon else 'ScenicCove');a.set_editor_property('ignore_catch_requirements',moon)
   a.set_editor_property('allow_unique_visitor_recapture',moon);a.set_editor_property('max_pedestrians',18 if moon else 12)
   a.set_editor_property('initial_visitors',12 if moon else 8);a.set_editor_property('spawn_interval_min',4 if moon else 7);a.set_editor_property('spawn_interval_max',7 if moon else 10)
   weights=[100,120,230,280,240,30] if moon else [280,170,200,180,155,15]
   a.set_editor_property('spawn_weight_overrides',{rarity:weights[i] for i,rarity in enumerate([unreal.HumanFishingRarity.WHITE,unreal.HumanFishingRarity.GREEN,unreal.HumanFishingRarity.BLUE,unreal.HumanFishingRarity.PURPLE,unreal.HumanFishingRarity.GOLD,unreal.HumanFishingRarity.RED])})
  if isinstance(a,unreal.DirectionalLight):
   a.set_actor_rotation(unreal.Rotator(pitch=-28 if moon else -48,yaw=-35),False)
   c=a.get_component_by_class(unreal.DirectionalLightComponent);c.set_intensity(2.1 if moon else 4.5)
   c.set_light_color(unreal.LinearColor(*((.64,.72,1,1) if moon else (1,.91,.73,1))))
  if isinstance(a,unreal.SkyLight):
   c=a.get_component_by_class(unreal.SkyLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE)
   c.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);c.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
   c.set_intensity(1.7 if moon else 1.1);c.set_light_color(unreal.LinearColor(*((.55,.65,.85,1) if moon else (.74,.85,1,1))))
  if isinstance(a,unreal.PostProcessVolume):
   s=a.get_editor_property('settings');s.set_editor_property('auto_exposure_min_brightness',1.);s.set_editor_property('auto_exposure_max_brightness',1.)
   s.set_editor_property('bloom_intensity',.12 if moon else .08);a.set_editor_property('settings',s)
 # Entry is centered in a visible reef pocket, away from spawn; no whole-map trigger.
 travel('Deep Ocean','L_DeepOcean',(-water+180,0,-300),(160,300,260),'MoonlitRuins' if moon else 'ScenicCove')
 for y in [-440,440]:reef('ReturnReef',-water+220,y,-600,460)
 sign('ReturnSign','DEEP OCEAN  [E]',(-water+350,0,-100),27,0)
 # Underwater shelves hide the rectangular ground edge and mark three fishing sites.
 for y in [-2400,-1600,-800,800,1600,2400]:reef('FringeReef',-water+120,y,-600,330)
 for y in [-2900,2900]:
  for x in [80,600,1200,width-250]:
   prop('Headland',manifest['props']['rocks-sand-a'],(x,y,-30),520,rng.randrange(360),350,True)
  prop('BoundaryCoral',manifest['corals']['4'][0],(-120,y,-340),230,0)
 if moon:
  # The fishing edge remains open; architecture sits behind the visitor route.
  prop('MoonDais',own('MoonDais'),(2150,0,-10),900,0)
  for y in [-1600,1600]:prop('RaisedWalk',castle('bridge-straight'),(2300,y,-5),950,90,90,True)
  for i,y in enumerate([-2350,-1800,-1000,-500,500,1000,1800,2350]):
   prop('TemplePillar',castle('wall-pillar'),(1800+(i%2)*680,y,-10),200,0,430+(i%3)*120,True)
   if i%2==0:prop('MoonStandard',castle('flag-banner-short'),(1800,y,330),190,90)
  for y in [-2300,-1800,1800,2300]:prop('BrokenWall',castle('wall-half'),(2900,y,-10),550,90,310,True)
  for y in [-900,900]:prop('TempleSteps',castle('stairs-stone'),(2100,y,-10),440,0,140,True)
  for y in [-2500,2500]:prop('RuinsTree',castle('tree-small'),(1300,y,-10),550,0,650,True)
  for y in [-1700,0,1700]:
   light('MoonShoreFill',(-100,y,340),(.46,.59,1),1800,2200)
   prop('ShoreMoon',own('MoonCrest'),(1250,y,150),110,90)
  sign('TempleName','MOONLIT RUINS',(1700,0,310),34,180)
  light('TempleAmbientFill',(1800,0,850),(.52,.55,.85),1800,4500)
 else:
  # Warm seaside furnishings with clear sand between each group.
  for y in [-2100,-850,850,2100]:
   prop('CoveUmbrella',own('CoveUmbrella'),(1220,y,-10),370,15)
   prop('CoveBench',own('CoveBench'),(1090,y-150,-10),230,90)
   prop('CoveTree',castle('tree-small'),(1610,y+200,-10),400,0,530,True)
  for y in [-2050,2050]:
   prop('CoveWalk',manifest['props']['structure-platform'],(1450,y,-5),650,90,70,True)
  prop('CoveBoat',manifest['props']['boat-row-small'],(1100,2550,-10),450,-20)
  prop('CoveSupply',manifest['props']['barrel'],(1480,2310,-10),100,10)
  sign('CoveName','SCENIC COVE',(1550,0,210),30,180)
 # Navigation is regenerated after both floor and blocking landmarks are final.
 assert unreal.HumanFishingEditorLibrary.rebuild_beach_navigation(),'Navigation build failed: '+name
 levels.save_current_level();unreal.log('HF_MOON_LAYOUT '+name+' beach='+str(width)+'x6000')

levels.load_level(maps+'L_DeepOcean')
for a in list(actors.get_all_level_actors()):
 label=a.get_actor_label()
 if label.startswith(('MoonArt_','MoonEntry_')):actors.destroy_actor(a);continue
 if isinstance(a,unreal.HumanFishingTravelZone):
  dest=str(a.get_editor_property('destination_map'))
  if 'L_ScenicCove' in dest:a.set_editor_property('required_key',unreal.HumanFishingTravelKey.COVE)
 # Clear the northern swimming approach without deleting the authored reef.
 if label.startswith(('OceanArt_Reef03','OceanArt_Coral03_','OceanArt_SeaGrass03_')):
  old=a.get_actor_location()
  if old.x<900:a.set_actor_location(old+unreal.Vector(1000,220,0),False,False)
gate=travel('Moonlit Ruins','L_MoonlitRuins',(0,2650,-850),(280,400,400),key=unreal.HumanFishingTravelKey.MOONLIT_RUINS,yaw=90)
door=unreal.load_asset(own('MoonDoor'))
for component,y in [(gate.door_left,-320),(gate.door_right,320)]:
 component.set_static_mesh(door);component.set_relative_location(unreal.Vector(0,y,-300),False,False)
 # The exported leaf is 3.2 metres wide and 5.4 metres high, with its hinge at the origin.
 component.set_relative_scale3d(unreal.Vector(1,1,1))
prop('NorthernMoonGate',castle('tower-square-arch'),(0,2700,-1200),1120,0,1000,False)
prop('NorthernMoonCrest',own('MoonCrest'),(0,2670,-100),220,0)
for x in [-630,630]:
 reef('MoonGateReef',x,2650,-1650,650)
 light('GateJadeFill',(x,2450,-650),(.5,.42,1),1100,1800)
for y in [1800,2150]:prop('RouteMoon',own('MoonCrest'),(-300,y,-1280),100,0)
start=actors.spawn_actor_from_class(unreal.PlayerStart,unreal.Vector(0,2050,-850),unreal.Rotator(yaw=-90))
start.set_actor_label('MoonEntry_ReturnStart');start.set_editor_property('player_start_tag','MoonlitRuins')
sign('MoonRoute','MOONLIT RUINS\nNorthern moon gate',(0,1700,-450),32,90)
levels.save_current_level();library.save_directory(root,only_if_is_dirty=True,recursive=True)
unreal.log('HF_MOON_LAYOUT_COMPLETE')
exec(compile((project/'Scripts/fix_moon_gate.py').read_text(),'fix_moon_gate.py','exec'),{'__name__':'__main__'})
exec(compile((project/'Scripts/validate_moon_content.py').read_text(),'validate_moon_content.py','exec'))
