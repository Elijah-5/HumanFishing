"""Compose asymmetric scenery groups; foreground catch lanes stay clear."""
import unreal, json, math, random, shutil
from pathlib import Path

project = Path(unreal.Paths.project_dir()).resolve()
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets = unreal.EditorAssetLibrary
ml = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
root = '/Game/HumanFishing/EnvironmentPolish'
maps = '/Game/HumanFishing/Maps/'
out = project/'Saved/EnvironmentPolish'; out.mkdir(parents=True, exist_ok=True)
backup = out/'BeforeAssembly'; backup.mkdir(exist_ok=True)
for name in ['L_ScenicCove', 'L_MoonlitRuins', 'L_DeepOcean']:
    file = project/'Content/HumanFishing/Maps'/(name+'.umap')
    if not (backup/file.name).exists(): shutil.copy2(file, backup/file.name)
rng = random.Random(4151204)
reports = {}

def material(name, rgb, glow=0.):
    m = unreal.load_asset(root+'/'+name)
    if m: return m
    if not m: m = tools.create_asset(name, root, unreal.Material, unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m)
    c = ml.create_material_expression(m, unreal.MaterialExpressionConstant3Vector)
    c.set_editor_property('constant', unreal.LinearColor(*rgb, 1))
    ml.connect_material_property(c, '', unreal.MaterialProperty.MP_BASE_COLOR)
    r = ml.create_material_expression(m, unreal.MaterialExpressionConstant); r.set_editor_property('r', .85)
    ml.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
    if glow:
        g = ml.create_material_expression(m, unreal.MaterialExpressionConstant3Vector)
        g.set_editor_property('constant', unreal.LinearColor(*(x*glow for x in rgb), 1))
        ml.connect_material_property(g, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.recompile_material(m); assets.save_loaded_asset(m); return m

sand = material('M_CoveWarmSand', (.72,.59,.39))
moon_sand = material('M_MoonPaleSand', (.47,.44,.57))
limestone = material('M_CoveLimestone', (.60,.56,.46))
moon_stone = material('M_MoonCliffStone', (.23,.27,.39))
timber = material('M_PromenadeTimber', (.48,.29,.13))
ivory = material('M_PromenadeIvory', (.77,.70,.54))
sage = material('M_CoveSageFabric', (.22,.43,.35))
pathstone = material('M_MoonPaving', (.40,.40,.52))
waterfloor = material('M_CoveSeabed', (.15,.32,.30), .12)
gold = material('M_MoonInlay', (.61,.46,.22), .1)

def spawn(label, mesh, pos, yaw=0., scale=1., collision=False, mat=None):
    if isinstance(mesh, str): mesh = unreal.load_asset(mesh)
    assert mesh, label
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*pos), unreal.Rotator(yaw=yaw))
    a.set_actor_label('EnvPolish_'+label); a.set_folder_path('EnvironmentPolish')
    a.set_editor_property('tags', [unreal.Name('HF_EnvironmentPolish')])
    c = a.static_mesh_component; c.set_static_mesh(mesh)
    a.set_actor_scale3d(unreal.Vector(scale,scale,scale) if isinstance(scale,(float,int)) else unreal.Vector(*scale))
    c.set_collision_profile_name('BlockAll' if collision else 'NoCollision')
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION)
    if mat:
        for slot in range(max(1,len(mesh.static_materials))): c.set_material(slot, mat)
    c.set_editor_property('ld_max_draw_distance', 14000.)
    return a

def fitted(label, mesh, pos, size, yaw=0., collision=False, mat=None):
    if isinstance(mesh, str): mesh = unreal.load_asset(mesh)
    b = mesh.get_bounds()
    scale = [size[i]/max([b.box_extent.x,b.box_extent.y,b.box_extent.z][i]*2,.01) for i in range(3)]
    offset = unreal.MathLibrary.rotate_angle_axis(unreal.Vector(b.origin.x*scale[0],b.origin.y*scale[1],
        (b.origin.z-b.box_extent.z)*scale[2]), yaw, unreal.Vector(0,0,1))
    return spawn(label,mesh,tuple([pos[i]-[offset.x,offset.y,offset.z][i] for i in range(3)]),yaw,scale,collision,mat)

def prop(label, path, pos, width=None, height=None, yaw=0., collision=False, mat=None):
    mesh = unreal.load_asset(path); assert mesh, path
    b = mesh.get_bounds(); h = b.box_extent.z*2
    factor = height/h if height else width/max(b.box_extent.x*2,b.box_extent.y*2)
    s = [factor]*3
    offset = unreal.MathLibrary.rotate_angle_axis(unreal.Vector(b.origin.x*factor,b.origin.y*factor,(b.origin.z-b.box_extent.z)*factor),yaw,unreal.Vector(0,0,1))
    return spawn(label,mesh,(pos[0]-offset.x,pos[1]-offset.y,pos[2]-offset.z),yaw,s,collision,mat)

def cube(label, pos, size, mat, collision=False):
    return fitted(label,'/Engine/BasicShapes/Cube',pos,size,collision=collision,mat=mat)

def lamp(label, x,y,z, moon=False):
    prop(label, '/Game/BeachProps/boardwalk_lamp', (x,y,z), height=135)
    a = actors.spawn_actor_from_class(unreal.PointLight,unreal.Vector(x,y,z+120))
    a.set_actor_label('EnvPolish_'+label+'Light'); a.set_folder_path('EnvironmentPolish')
    c = a.get_component_by_class(unreal.PointLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity_units',unreal.LightUnits.LUMENS);c.set_intensity(35 if moon else 18)
    c.set_attenuation_radius(300); c.set_source_radius(50); c.set_cast_shadows(False)
    c.set_light_color(unreal.LinearColor(1.,.78,.46,1))

def clear_old(moon):
    prefixes = ('MoonArt_TemplePillar','MoonArt_MoonStandard','MoonArt_BrokenWall','MoonArt_TempleSteps',
        'MoonArt_RaisedWalk','MoonArt_ShoreMoon','MoonArt_TempleName','MoonArt_TempleAmbientFill','MoonArt_MoonShoreFill','MoonArt_MoonDais') if moon else (
        'MoonArt_CoveUmbrella','MoonArt_CoveBench','MoonArt_CoveTree','MoonArt_CoveWalk','MoonArt_CoveBoat',
        'MoonArt_CoveSupply','MoonArt_CoveName')
    for a in list(actors.get_all_level_actors()):
        if a.get_actor_label().startswith(('EnvPolish_','MoonArt_Headland','MoonArt_RuinsTree')+prefixes): actors.destroy_actor(a)

def lights(moon):
    for a in actors.get_all_level_actors():
        if isinstance(a,unreal.DirectionalLight):
            a.set_actor_rotation(unreal.Rotator(pitch=-32 if moon else -35,yaw=-42 if moon else -65),False)
            c = a.get_component_by_class(unreal.DirectionalLightComponent)
            c.set_intensity(1.8 if moon else 3.8)
            c.set_light_color(unreal.LinearColor(*((.53,.64,1.,1) if moon else (1.,.89,.70,1))))
        if isinstance(a,unreal.SkyLight):
            c = a.get_component_by_class(unreal.SkyLightComponent)
            c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_intensity(1.3 if moon else .75)
            c.set_light_color(unreal.LinearColor(*((.44,.54,.87,1) if moon else (.85,.9,1.,1))))
            c.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
            c.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
        if isinstance(a,unreal.PostProcessVolume):
            s = a.get_editor_property('settings')
            for key,value in [('auto_exposure_min_brightness',1.),('auto_exposure_max_brightness',1.),('bloom_intensity',.1)]:
                s.set_editor_property('override_'+key,True); s.set_editor_property(key,value)
            a.set_editor_property('settings',s)

def nature(name):return root+'/Nature/SM_Nature_'+name

def backgrounds(moon,width,water):
    for a in actors.get_all_level_actors():
        if isinstance(a,unreal.SkyAtmosphere):a.get_component_by_class(unreal.SkyAtmosphereComponent).set_visibility(False)
    sky=spawn('SkyDome','/Engine/BasicShapes/Sphere',(0,0,0),scale=4000,mat=unreal.load_asset(root+('/M_MoonSky' if moon else '/M_CoveSky')))
    sky.static_mesh_component.set_editor_property('cast_shadow',False);sky.static_mesh_component.set_editor_property('ld_max_draw_distance',0.)
    sea=fitted('DistantSea','/Engine/BasicShapes/Plane',(-30000,0,-24),(60000,100000,.01),mat=unreal.load_asset(root+'/M_FarCoastWater'))
    sea.static_mesh_component.set_editor_property('ld_max_draw_distance',0.);sea.static_mesh_component.set_editor_property('cast_shadow',False)
    ground=moon_sand if moon else sand
    cube('RearLandscape',(width+10000,0,-211),(20000,16000,200),ground)
    for y in [-4500,4500]:cube('SideLandscape'+str(y),(width*.5,y,-211),(width,3000,200),ground)
    # One broad shadowless fill replaces isolated light pools and black faces.
    fill=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,2000),unreal.Rotator(pitch=-55,yaw=130))
    fill.set_actor_label('EnvPolish_SoftSkyFill');c=fill.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_cast_shadows(False)
    c.set_editor_property('atmosphere_sun_light',False);c.set_intensity(.75 if moon else .65)
    c.set_light_color(unreal.LinearColor(*((.4,.53,1.,1) if moon else (.9,.92,1.,1))))
    if moon:
        orb=spawn('DistantMoon','/Engine/BasicShapes/Sphere',(6000,6500,3000),scale=7,mat=unreal.load_asset(root+'/M_MoonDisc'))
        orb.static_mesh_component.set_editor_property('cast_shadow',False);orb.static_mesh_component.set_editor_property('ld_max_draw_distance',0.)
    # Unequal overlapping shoulders, rather than three equal posts at each end.
    for side, specs in [(-1,[(-120,3560,920,980,250),(700,3710,1450,1300,420),(width+50,3540,1100,1000,600)]),
                         (1,[(80,3650,1050,1100,220),(width*.64,3810,1400,1350,500),(width+250,3590,1300,1100,780)])]:
        for i,(x,y,sx,sy,h) in enumerate(specs):
            headland=fitted('EndHeadland'+str(side)+str(i),nature('rock_large'+['A','C','B'][i]),
                (x,side*y,-60),(sx,sy,h),yaw=23+i*47+side*16,mat=moon_stone if moon else limestone)
            o,e=headland.get_actor_bounds(False)
            inset=abs(o.y)-e.y
            if inset<3020:
                p=headland.get_actor_location()
                headland.set_actor_location(unreal.Vector(p.x,p.y+side*(3020-inset),p.z),False,False)

def snapshot_invariants():
    data = {}
    for a in actors.get_all_level_actors():
        label = a.get_actor_label()
        if label in ['BeachZone_Blockout','TRG_WaterZone']:
            o,e = a.get_actor_bounds(False); data[label] = [o.x,o.y,o.z,e.x,e.y,e.z]
        if isinstance(a,unreal.HumanFishingBeachCrowd):
            data['crowd'] = [a.get_editor_property(k) for k in ['max_pedestrians','initial_visitors','spawn_interval_min','spawn_interval_max']]
    return data

for name,moon in [('L_ScenicCove',False),('L_MoonlitRuins',True)]:
    assert levels.load_level(maps+name)
    invariant = snapshot_invariants(); clear_old(moon); lights(moon)
    backgrounds(moon,3600 if moon else 1800,2000 if moon else 1300)
    for a in actors.get_all_level_actors():
        label = a.get_actor_label()
        if label=='BeachZone_Blockout': a.static_mesh_component.set_material(0,moon_sand if moon else sand)
        if label=='WaterZone_Blockout': a.static_mesh_component.set_material(0,waterfloor)
        if label=='VIS_WaterSurface':
            a.static_mesh_component.set_static_mesh(unreal.load_asset(root+'/SM_FacetedCoastWater'))
            a.static_mesh_component.set_material(0,unreal.load_asset(root+'/M_FacetedCoastWater'))
            a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            a.static_mesh_component.set_editor_property('cast_shadow',False)
        if moon and label.startswith('MoonArt_MoonDais'):
            a.set_actor_location(unreal.Vector(2750,0,-13),False,False)
            a.set_actor_scale3d(unreal.Vector(2.1,2.1,.16))
            a.set_actor_enable_collision(False)
    if not moon:
        # Arrival shelter, one short connected promenade, then an elevated hero
        # pavilion. Repetition belongs inside a group; groups differ in depth,
        # height, span and orientation, with two generous uncovered intervals.
        bays=[(1530,-2230,20,.88,-78),
              (1590,-930,70,.95,-90),(1590,-525,70,.95,-90),(1590,-120,70,.95,-90),
              (1820,1310,115,1.02,-76),(1970,1850,150,1.28,-76)]
        for i,(x,y,z,s,yaw) in enumerate(bays):
            angle=yaw+90
            fitted('CoveDeck%02d'%i,root+'/SM_PromenadeDeck',(x,y,z-30),(440*s,430*s,30),yaw=angle,collision=True,mat=timber)
            for post,(dx,dy) in enumerate([(-155,-170),(-155,170),(155,-170),(155,170)]):
                offset=unreal.MathLibrary.rotate_angle_axis(unreal.Vector(dx*s,dy*s,0),angle,unreal.Vector(0,0,1))
                cube('CoveDeckPost%02d_%d'%(i,post),(x+offset.x,y+offset.y,-10),(17*s,17*s,z+10),timber)
            spawn('CovePavilion%02d'%i,root+'/SM_CovePavilion',(x,y,z),yaw=yaw,scale=s)
            prop('CoveSeat%02d'%i,'/Game/BeachProps/beach_bench',(x+20,y,z),width=155*s,yaw=yaw)
            if i in [0,1,3,5]:
                prop('CoveShortRail%02d'%i,'/Game/BeachProps/boardwalk_railing',(x+155*s,y,z),width=370*s,yaw=yaw,mat=ivory)
        # Stairs reach only the rear platforms, entirely behind the visitor lane.
        for group,(x,y,height) in enumerate([(1590,-1080,70),(1970,1940,150)]):
            front=x-(209 if group==0 else 282)
            for step in range(3):
                h=height*(step+1)/3
                cube('CoveStair%d_%d'%(group,step),(front-125+50*step,y,-10),(100,230,h+10),ivory,True)
        # Open lounge between buildings gives the roofs room to read.
        for i,(x,y,yaw) in enumerate([(1390,490,-78),(1590,790,-100)]):
            umbrella=prop('CoveParasol%d'%i,'/Game/BeachProps/beach_umbrella',(x,y,-10),height=255,yaw=yaw)
            for slot,entry in enumerate(umbrella.static_mesh_component.static_mesh.static_materials):
                umbrella.static_mesh_component.set_material(slot,sage if 'coral' in str(entry.material_slot_name) else ivory)
            for j in range(2):
                chair=prop('CoveLounge%d_%d'%(i,j),'/Game/BeachProps/beach_chair',(x-65,y-75+j*140,-10),width=105,yaw=yaw)
                for slot,entry in enumerate(chair.static_mesh_component.static_mesh.static_materials):
                    chair.static_mesh_component.set_material(slot,sage if 'teal' in str(entry.material_slot_name) else ivory)
        for i,(x,y,z) in enumerate([(1250,-2480,-10),(1270,-1120,-10),(1320,220,-10),(1520,1110,-10),(1660,2190,-10)]):
            lamp('CovePearlLamp%d'%i,x,y,z)
        for i,(x,y,h,yaw) in enumerate([(1900,-2490,540,20),(2020,-1600,620,120),(2150,-580,500,40),
                                       (1780,410,570,175),(2260,1090,660,250),(2570,2100,610,65)]):
            prop('CovePalm%02d'%i,nature('tree_palmDetailedTall' if i%2 else 'tree_palmBend'),(x,y,-10),height=h,yaw=yaw)
        cliff_specs=[(2330,-2600,1050,1200,500,15),(2810,-2100,1500,1900,910,57),
            (3580,-1420,2000,2050,1200,115),(2440,-820,970,1060,470,150),
            (3150,60,1500,1500,770,72),(2720,1050,1100,1030,510,20),
            (3500,1740,1900,1950,1000,135),(2730,2590,1200,950,570,185)]
        for i,(x,y,sx,sy,h,yaw) in enumerate(cliff_specs):
            fitted('CoveCliffGroup%02d'%i,nature('rock_large'+['A','C','B'][i%3]),(x,y,-40),(sx,sy,h),yaw=yaw,mat=limestone)
        for group,(x,y) in enumerate([(1750,-2460),(1930,-1560),(2080,-40),(1740,820),(2450,2380)]):
            for j,(dx,dy,h) in enumerate([(0,0,100),(90,65,68),(-45,110,82)]):
                prop('CovePlant%d_%d'%(group,j),nature('plant_bushDetailed'),(x+dx,y+dy,-10),height=h,yaw=rng.randrange(360))
                fitted('CoveFootRock%d_%d'%(group,j),nature('rock_large'+['A','C','B'][j]),
                    (x+dx-40,y+dy-55,-22),(150+h,125+h,55+h*.35),yaw=rng.randrange(360),mat=limestone)
        prop('CoveRowboat','/Game/HumanFishing/Ocean/Kenney/SM_boat_row_small',(-220,2650,-35),width=310,yaw=-25)
        prop('CoveSupply','/Game/HumanFishing/Ocean/Kenney/SM_barrel',(1690,-2380,20),height=75)
    else:
        # Open-seaward crescent court. Unequal diagonal wings surround it;
        # broken fragments replace complete repeated bays at the loose ends.
        fitted('MoonCourtPlinth','/Engine/BasicShapes/Cylinder',(2910,100,-10),(1300,1300,24),mat=pathstone)
        fitted('MoonCourt',root+'/SM_MoonCourt',(2910,100,14),(1250,1250,4))
        bays=[(2700,-1280,-10,.98,118),(2860,-1580,-10,.98,118),
              (2910,1120,-10,1.02,62),(3070,1430,35,1.02,62),
              (3900,-260,135,1.08,90),(3900,105,135,1.08,90)]
        for i,(x,y,z,s,yaw) in enumerate(bays):
            spawn('MoonArcade%02d'%i,root+'/SM_MoonColonnade',(x,y,z),yaw=yaw,scale=s)
            fitted('MoonPaving%02d'%i,'/Engine/BasicShapes/Cube',(x+65,y,z-14),(410*s,330*s,14),yaw=yaw-90,mat=pathstone)
            if i==3:
                fitted('MoonWingFoundation','/Engine/BasicShapes/Cube',(x+65,y,-10),(410*s,330*s,z+10),yaw=yaw-90,mat=pathstone)
        fragments=[('MoonBrokenBay',3190,-2090,0,335,68),('MoonColumnStump',2580,-900,0,215,60),
            ('MoonBrokenBay',3290,1850,0,300,125),('MoonColumnStump',2630,1580,0,165,105),
            ('MoonColumnStump',3590,2160,0,245,35)]
        for i,(mesh,x,y,z,h,yaw) in enumerate(fragments):
            prop('MoonFragment%02d'%i,root+'/SM_'+mesh,(x,y,z),height=h,yaw=yaw)
        cube('MoonRearTerrace',(3990,-80,-10),(960,1160,145),pathstone)
        for i in range(3):cube('MoonCourtStair%d'%i,(3260+i*100,-80,-10),(115,480,48*(i+1)),pathstone)
        # Loose paving is flat and cannot obstruct the front catch/roam lane.
        for i,(x,y,s,yaw) in enumerate([(2370,20,160,8),(2550,100,200,-12),(2660,-40,150,15),
            (3130,-1030,190,-22),(3260,990,160,12),(3480,550,210,-10)]):
            fitted('MoonLoosePaving%02d'%i,'/Engine/BasicShapes/Cube',(x,y,-10),(s,s*.7,8),yaw=yaw,mat=pathstone)
        for i,(x,y) in enumerate([(2390,-1030),(2380,800),(3380,-640),(3450,680),(3640,1850)]):
            lamp('MoonGardenLamp%d'%i,x,y,-10,True)
        gardens=[(2460,-1780),(3100,-2320),(2510,-820),(3350,-750),(2590,1580),(3410,1920),(3830,1150)]
        for group,(x,y) in enumerate(gardens):
            prop('MoonGardenPlant%d'%group,nature('plant_bushDetailed'),(x+90,y+85,-10),height=80+20*(group%3),yaw=group*47)
            for j in range(4 if group%2 else 6):
                angle=j*2.4+group*.7; radius=45+28*j
                prop('MoonFlowers%d_%d'%(group,j),nature('flower_purpleA' if j%2 else 'flower_purpleC'),
                    (x+math.cos(angle)*radius,y+math.sin(angle)*radius,-10),height=45+(j%3)*13,yaw=j*65+group*15)
            for j in range(2):
                fitted('MoonRubble%d_%d'%(group,j),nature('rock_large'+('B' if j else 'C')),
                    (x+130+j*95,y-80+j*120,-18),(200+j*80,155+j*80,100+j*45),yaw=35+j*70+group*15,mat=moon_stone)
        for i,(x,y,h,yaw) in enumerate([(3470,-2480,510,30),(3990,1800,590,150),(4320,2430,430,210)]):
            prop('MoonPalm%d'%i,nature('tree_palmBend'),(x,y,-10),height=h,yaw=yaw)
        # Tallest mass belongs behind one side, with a lower shoulder opposite.
        # Ruin silhouettes on those shelves create a readable third depth layer.
        cliff_specs=[(3980,-2470,1100,1120,440,25),(4510,-1480,1700,1700,1020,72),
            (5600,-680,2100,2300,1510,130),(5050,1190,1600,1740,840,190),
            (4260,2210,1400,1210,500,43),(3650,2660,820,840,280,135)]
        for i,(x,y,sx,sy,h,yaw) in enumerate(cliff_specs):
            fitted('MoonTerracedCliff%02d'%i,nature('rock_large'+['C','A','B'][i%3]),(x,y,-40),(sx,sy,h),yaw=yaw,mat=moon_stone)
        for i,(x,y,z,s,yaw) in enumerate([(4510,-1470,980,1.,80),(5610,-750,1470,.85,100)]):
            spawn('MoonHillArch%d'%i,root+'/SM_MoonColonnade',(x,y,z),yaw=yaw,scale=s)
            prop('MoonHillStump%d'%i,root+'/SM_MoonColumnStump',(x+30,y+420,z),height=190,yaw=yaw)
        for i,(x,y,yaw) in enumerate([(3590,-2200,65),(3660,1670,118),(4340,890,10)]):
            prop('MoonLowWall%02d'%i,'/Game/HumanFishing/MoonlitRuins/Kenney/SM_wall_half',(x,y,-10),height=130,yaw=yaw,mat=moon_stone)
        spawn('MoonReturnGateway',root+'/SM_MoonGateway',(-1820,0,-610),yaw=-90,scale=1.35)
    assert snapshot_invariants()==invariant, 'Gameplay bounds/crowd settings changed'
    # Foreground architecture may not introduce solid obstacles into the native
    # spawn/roam corridor (SidePoint extends to 61 percent of beach depth).
    corridor_end = 2196 if moon else 1098
    violations = []
    visual_overlaps = []
    for a in actors.get_all_level_actors():
        if not a.get_actor_label().startswith('EnvPolish_'): continue
        c = a.get_component_by_class(unreal.StaticMeshComponent)
        if c and a.get_actor_label().startswith(tuple('EnvPolish_'+p for p in ['CovePavilion','CoveStair','CoveParasol','CoveLounge','MoonArcade','MoonFragment','MoonHillArch'])):
            o,e=a.get_actor_bounds(False)
            if o.x-e.x<corridor_end+45 and o.x+e.x>0 and o.y-e.y<2910 and o.y+e.y>-2910:
                visual_overlaps.append(a.get_actor_label())
        if not c or c.get_collision_enabled()==unreal.CollisionEnabled.NO_COLLISION: continue
        o,e = a.get_actor_bounds(False)
        if o.x-e.x < corridor_end+45 and o.x+e.x > 0 and abs(o.y)<2700:
            violations.append(a.get_actor_label())
    assert not violations, violations
    assert not visual_overlaps, visual_overlaps
    assert unreal.HumanFishingEditorLibrary.rebuild_beach_navigation()
    assert levels.save_current_level()
    reports[name] = {'unchanged_gameplay_bounds_and_crowd':invariant,'new_foreground_obstacles':violations,
                     'tall_architecture_overlapping_visitor_corridor':visual_overlaps,
                     'decorative_arches_collision':'disabled','actors':len(actors.get_all_level_actors())}
    unreal.log('HF_COAST_ASSEMBLED '+name+' '+json.dumps(reports[name]))

# Replace only the northern Ruins frame. Keep the existing route, key and Arrival.
assert levels.load_level(maps+'L_DeepOcean')
travel = None
for a in list(actors.get_all_level_actors()):
    label = a.get_actor_label()
    if label.startswith(('EnvPolish_', 'MoonEntry_Collision')) or label in ['MoonArt_NorthernMoonGate','MoonArt_NorthernMoonCrest']:
        actors.destroy_actor(a); continue
    if isinstance(a,unreal.HumanFishingTravelZone) and 'L_MoonlitRuins' in str(a.get_editor_property('destination_map')): travel = a
assert travel
frame = spawn('DeepMoonGateway',root+'/SM_MoonGateway',(0,2700,-1230),yaw=180,scale=1.5,collision=True)
travel.set_actor_location(unreal.Vector(0,2650,-950),False,False)
travel.travel_volume.set_box_extent(unreal.Vector(280,170,260),False)
for c,y in [(travel.door_left,-175),(travel.door_right,175)]:
    c.set_relative_location(unreal.Vector(0,y,-280),False,False)
    c.set_relative_scale3d(unreal.Vector(.55,.55,.91))
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
# Verify the frame itself has a real open central passage; ignore animated leaves.
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
traces = []
for x in [-90,0,90]:
    hit = unreal.SystemLibrary.line_trace_single(world,unreal.Vector(x,2450,-950),unreal.Vector(x,2940,-950),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[travel],unreal.DrawDebugTrace.NONE)
    assert hit is None, 'New moon frame blocks its central opening: '+str(hit)
    traces.append({'x':x,'clear':True})
assert levels.save_current_level()
reports['L_DeepOcean'] = {'gateway_passage_traces':traces,'arrival_and_key_preserved':True}
assets.save_directory(root,only_if_is_dirty=True,recursive=True)
(out/'assembly.json').write_text(json.dumps(reports,indent=2)+'\n')
exec(compile((project/'Scripts/check_environment_paths.py').read_text(),'check_environment_paths.py','exec'),{'__name__':'__main__'})
unreal.log('HF_ENVIRONMENT_ASSEMBLY_COMPLETE')
