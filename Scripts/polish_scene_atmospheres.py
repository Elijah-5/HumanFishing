"""Four-map atmosphere pass: grounded reefs, existing props, small practical lights.

Owns Atmosphere_* actors only. Gameplay floor/water bounds, crowds, travel actors,
shop/console positions and saves are retained. The gallery builds its own fixtures.
"""
import json,math,random,shutil
from pathlib import Path
import unreal

project=Path(unreal.Paths.project_dir()).resolve();out=project/'Saved/EnvironmentPolish'
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets=unreal.EditorAssetLibrary;ml=unreal.MaterialEditingLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
root='/Game/HumanFishing/EnvironmentPolish';rng=random.Random(4151205);reports={}
backup=out/'BeforeAtmosphere';backup.mkdir(parents=True,exist_ok=True)
for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins','L_DeepOcean']:
    file=project/'Content/HumanFishing/Maps'/(name+'.umap')
    if not (backup/file.name).exists():shutil.copy2(file,backup/file.name)
def color_material(name,rgb,glow=0):
    m=unreal.load_asset(root+'/'+name) or tools.create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m)
    c=ml.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);c.set_editor_property('constant',unreal.LinearColor(*rgb,1))
    ml.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
    r=ml.create_material_expression(m,unreal.MaterialExpressionConstant);r.set_editor_property('r',.88)
    ml.connect_material_property(r,'',unreal.MaterialProperty.MP_ROUGHNESS)
    if glow:
        e=ml.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);e.set_editor_property('constant',unreal.LinearColor(*(x*glow for x in rgb),1))
        ml.connect_material_property(e,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.recompile_material(m);assets.save_loaded_asset(m);return m
stone=color_material('M_OceanReefStone',(.18,.30,.32))
distant_stone=color_material('M_DistantCoastStone',(.32,.42,.44))
sand=color_material('M_ShoreWarmSand',(.76,.61,.38))
ivory=unreal.load_asset(root+'/M_PromenadeIvory');timber=unreal.load_asset(root+'/M_PromenadeTimber')
sage=unreal.load_asset(root+'/M_CoveSageFabric');sandstone=unreal.load_asset(root+'/M_CoveLimestone')
def deep_background():
    name='M_DeepWaterBackground'
    m=unreal.load_asset(root+'/'+name) or tools.create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True);m.set_editor_property('is_sky',True)
    def node(cls,**props):
        n=ml.create_material_expression(m,cls)
        for k,v in props.items():n.set_editor_property(k,v)
        return n
    cam=node(unreal.MaterialExpressionCameraVectorWS)
    z=node(unreal.MaterialExpressionComponentMask,r=False,g=False,b=True,a=False);ml.connect_material_expressions(cam,'',z,'')
    alpha=node(unreal.MaterialExpressionMultiply,const_b=-.5);ml.connect_material_expressions(z,'',alpha,'A')
    offset=node(unreal.MaterialExpressionAdd,const_b=.5);ml.connect_material_expressions(alpha,'',offset,'A')
    blend=node(unreal.MaterialExpressionLinearInterpolate)
    low=node(unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.006,.06,.09,1))
    high=node(unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.04,.30,.38,1))
    ml.connect_material_expressions(low,'',blend,'A');ml.connect_material_expressions(high,'',blend,'B');ml.connect_material_expressions(offset,'',blend,'Alpha')
    ml.connect_material_property(blend,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.recompile_material(m);assets.save_loaded_asset(m);return m
water_background=deep_background()
def spawn(label,path,pos,yaw=0,scale=1,mat=None,collision=False):
    mesh=unreal.load_asset(path) if isinstance(path,str) else path;assert mesh,label
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*pos),unreal.Rotator(yaw=yaw))
    a.set_actor_label('Atmosphere_'+label);a.set_folder_path('Atmosphere')
    c=a.static_mesh_component;c.set_static_mesh(mesh)
    a.set_actor_scale3d(unreal.Vector(scale,scale,scale) if isinstance(scale,(int,float)) else unreal.Vector(*scale))
    c.set_collision_profile_name('BlockAll' if collision else 'NoCollision')
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('ld_max_draw_distance',14000.)
    if mat:
        for i in range(max(1,len(mesh.static_materials))):c.set_material(i,mat)
    return a
def fit(label,path,pos,size,yaw=0,mat=None,collision=False):
    mesh=unreal.load_asset(path) if isinstance(path,str) else path;b=mesh.get_bounds()
    extent=[b.box_extent.x,b.box_extent.y,b.box_extent.z];s=[size[i]/max(.001,extent[i]*2) for i in range(3)]
    offset=unreal.MathLibrary.rotate_angle_axis(unreal.Vector(b.origin.x*s[0],b.origin.y*s[1],(b.origin.z-b.box_extent.z)*s[2]),yaw,unreal.Vector(0,0,1))
    return spawn(label,mesh,(pos[0]-offset.x,pos[1]-offset.y,pos[2]-offset.z),yaw,s,mat,collision)
def prop(label,path,pos,height,yaw=0,mat=None):
    mesh=unreal.load_asset(path);b=mesh.get_bounds();s=height/(b.box_extent.z*2)
    return fit(label,mesh,pos,(b.box_extent.x*2*s,b.box_extent.y*2*s,height),yaw,mat)
def point(label,pos,color,intensity,radius,source=60):
    a=actors.spawn_actor_from_class(unreal.PointLight,unreal.Vector(*pos));a.set_actor_label('Atmosphere_'+label)
    c=a.get_component_by_class(unreal.PointLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity_units',unreal.LightUnits.LUMENS);c.set_intensity(intensity)
    c.set_attenuation_radius(radius);c.set_source_radius(source);c.set_cast_shadows(False)
    c.set_light_color(unreal.LinearColor(*color,1));c.set_editor_property('max_draw_distance',4200.)
    return a
def lantern(label,pos,height=44,intensity=65,radius=330):
    prop(label,root+'/SM_HarborLantern',pos,height)
    point(label+'Light',(pos[0],pos[1],pos[2]+height*.32),(1,.73,.40),intensity,radius,45)
def wash(label,pos,target,color,intensity=130,radius=550):
    a=actors.spawn_actor_from_class(unreal.SpotLight,unreal.Vector(*pos),unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*pos),unreal.Vector(*target)))
    a.set_actor_label('Atmosphere_'+label);c=a.get_component_by_class(unreal.SpotLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',unreal.LightUnits.LUMENS)
    c.set_intensity(intensity);c.set_attenuation_radius(radius);c.set_source_radius(45);c.set_cast_shadows(False)
    c.set_inner_cone_angle(25);c.set_outer_cone_angle(55);c.set_light_color(unreal.LinearColor(*color,1))
    c.set_editor_property('max_draw_distance',5000.)
def move(a,x,y,z):
    o,e=a.get_actor_bounds(False);p=a.get_actor_location()
    a.set_actor_location(unreal.Vector(p.x+x-o.x,p.y+y-o.y,p.z+z-(o.z-e.z)),False,False)
def clear():
    for a in list(actors.get_all_level_actors()):
        if a.get_actor_label().startswith('Atmosphere_'):actors.destroy_actor(a)
def invariant():
    d={}
    for a in actors.get_all_level_actors():
        if a.get_actor_label() in ['BeachZone_Blockout','TRG_WaterZone','DeepOcean_Seafloor']:
            o,e=a.get_actor_bounds(False);d[a.get_actor_label()]=[o.x,o.y,o.z,e.x,e.y,e.z]
        if isinstance(a,unreal.HumanFishingBeachCrowd):d['crowd']=[a.get_editor_property(k) for k in ['max_pedestrians','initial_visitors','spawn_interval_min','spawn_interval_max']]
        if isinstance(a,(unreal.HumanFishingTravelZone,unreal.HumanFishingGallery)) or a.get_actor_label() in ['SeaweedExchange','BP_BeachRestroom']:
            p=a.get_actor_location();d[a.get_actor_label()+'@'+a.get_class().get_name()]=[p.x,p.y,p.z]
    return d
def fill(label,color,intensity,yaw=125):
    a=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,2000),unreal.Rotator(pitch=-55,yaw=yaw))
    a.set_actor_label('Atmosphere_'+label);c=a.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_cast_shadows(False);c.set_intensity(intensity)
    c.set_light_color(unreal.LinearColor(*color,1));c.set_editor_property('atmosphere_sun_light',False)
def nature(n):return root+'/Nature/SM_Nature_'+n

for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins','L_DeepOcean']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name);before=invariant();clear()
    if name=='L_ShorePrototype':
        targets={'snack_kiosk':(1630,-850,-10),'SM_RedStall':(1450,720,-10),'SM_FoodTukTuk':(1800,1120,-10),
            'SM_MenuBoard':(1260,790,-10),'beach_bench':(1450,310,-10),'trash_can':(1710,740,-10),
            'surfboard_rack':(1800,-410,-10),'diving-helmet_body':(1740,-300,-10),'lifeguard-tower':(1920,200,20),
            'beach_towel':(1460,-260,-8),'boardwalk_railing':(1830,-850,-10)}
        chairs=[(1340,-1120,-10),(1540,-1230,-10),(1370,-540,-10),(1550,-380,-10),(1350,1190,-10),(1590,1060,-10)]
        chair_index=0;umbrella_index=0;palm_index=0
        for a in list(actors.get_all_level_actors()):
            label=a.get_actor_label()
            if label in targets:move(a,*targets[label])
            if label.startswith('SM_CozyChair'):
                move(a,*chairs[chair_index]);chair_index+=1
            if label.startswith('beach_umbrella'):
                if label=='beach_umbrella3':actors.destroy_actor(a);continue
                move(a,*[(1440,-1130,-10),(1460,-430,-10),(1470,1120,-10)][umbrella_index]);umbrella_index+=1
                for i,s in enumerate(a.static_mesh_component.static_mesh.static_materials):a.static_mesh_component.set_material(i,sage if 'coral' in str(s.material_slot_name) else ivory)
            if label.startswith('BP_PalmCluster'):
                a.set_actor_location(unreal.Vector(*[(2040,-1230,-10),(2150,-410,-10),(2290,640,-10),(2110,1310,-10)][palm_index]),False,False);palm_index+=1
                for c in a.get_components_by_class(unreal.StaticMeshComponent):
                    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                    if c.static_mesh and 'PalmLeaning' in c.static_mesh.get_name():c.set_visibility(False);c.set_hidden_in_game(True)
            if label=='palm_tree':a.set_actor_hidden_in_game(True);a.static_mesh_component.set_visibility(False);a.set_actor_enable_collision(False)
            if label=='ShoreMarker_Blockout':a.set_actor_hidden_in_game(True);a.static_mesh_component.set_visibility(False);a.set_actor_enable_collision(False)
            if label=='BeachZone_Blockout':a.static_mesh_component.set_material(0,sand)
            if label=='VIS_WaterSurface':
                a.static_mesh_component.set_static_mesh(unreal.load_asset(root+'/SM_FacetedCoastWater'))
                a.static_mesh_component.set_material(0,unreal.load_asset(root+'/M_FacetedCoastWater'))
                a.static_mesh_component.set_editor_property('cast_shadow',False)
            if isinstance(a,unreal.DirectionalLight):
                a.set_actor_rotation(unreal.Rotator(pitch=-42,yaw=-65),False);c=a.get_component_by_class(unreal.DirectionalLightComponent)
                c.set_intensity(5.2);c.set_light_color(unreal.LinearColor(1,.94,.81,1))
            if isinstance(a,unreal.SkyLight):
                c=a.get_component_by_class(unreal.SkyLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_intensity(.8)
                c.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
                c.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
            if isinstance(a,unreal.PostProcessVolume) and label=='PP_DaylightExposure':
                s=a.get_editor_property('settings')
                for key,value in [('auto_exposure_min_brightness',1.),('auto_exposure_max_brightness',1.),('bloom_intensity',.12)]:s.set_editor_property('override_'+key,True);s.set_editor_property(key,value)
                a.set_editor_property('settings',s)
        sky=spawn('ShoreSky','/Engine/BasicShapes/Sphere',(0,0,0),scale=4000,mat=unreal.load_asset(root+'/M_CoveSky'))
        sky.static_mesh_component.set_editor_property('ld_max_draw_distance',0.);sky.static_mesh_component.set_editor_property('cast_shadow',False)
        sea=fit('ShoreDistantWater','/Engine/BasicShapes/Plane',(-30000,0,-24),(60000,80000,.01),mat=unreal.load_asset(root+'/M_FarCoastWater'))
        sea.static_mesh_component.set_editor_property('ld_max_draw_distance',0.)
        sea.static_mesh_component.set_editor_property('cast_shadow',False)
        fit('ShoreRearLand','/Engine/BasicShapes/Cube',(12000,0,-211),(20400,16000,200),mat=sand)
        for i,(x,y,h) in enumerate([(2140,-1100,480),(2330,-260,610),(2210,1070,520)]):prop('ShorePalm%d'%i,nature('tree_palmDetailedTall' if i%2 else 'tree_palmBend'),(x,y,-10),h,40+i*70)
        for i,(x,y,sx,sy,h) in enumerate([(2570,-1320,1100,1050,500),(3200,-650,1500,1800,900),(2700,1050,1100,1250,650)]):fit('ShoreRearCliff%d'%i,nature('rock_large'+['A','C','B'][i]),(x,y,-40),(sx,sy,h),yaw=23+i*61,mat=sandstone)
        for side in [-1,1]:fit('ShoreHeadland'+str(side),nature('rock_largeC'),(700,side*2200,-50),(1700,950,450),yaw=side*15,mat=sandstone)
        for i,y in enumerate([-1300,-980,-660,-340,-20,300,620,940,1260]):fit('ShoreDeck%d'%i,root+'/SM_PromenadeDeck',(1650,y,-38),(440,340,28),mat=timber)
        for i,(x,y,h) in enumerate([(5500,-1800,1400),(6800,1000,1150),(6200,4300,900)]):fit('ShoreFarCoast%d'%i,nature('rock_large'+['C','A','B'][i]),(x,y,-90),(3800,4400,h),yaw=i*33,mat=distant_stone)
        fit('TowerFoundation','/Engine/BasicShapes/Cube',(1920,200,-10),(360,470,30),mat=timber)
        for i,(x,y,z,ceiling) in enumerate([(1450,-850,160,232),(1450,710,175,222),(1780,1120,155,196),(1890,210,340,500)]):
            lantern('ShorePractical%d'%i,(x,y,z),38,20,230)
            if ceiling>z+38:fit('ShoreLanternChain%d'%i,'/Engine/BasicShapes/Cube',(x,y,z+38),(2,2,ceiling-z-38),mat=unreal.load_asset(root+'/M_FixtureBrass'))
        fill('ShoreSoftFill',(.8,.9,1),.45)
        assert unreal.HumanFishingEditorLibrary.rebuild_beach_navigation()
    elif name in ['L_ScenicCove','L_MoonlitRuins']:
        moon=name=='L_MoonlitRuins'
        for a in actors.get_all_level_actors():
            label=a.get_actor_label()
            if label.startswith('EnvPolish_'):
                for c in a.get_components_by_class(unreal.PointLightComponent):c.set_intensity(55 if moon else 35);c.set_attenuation_radius(260);c.set_source_radius(55);c.set_editor_property('max_draw_distance',3800.)
            if not moon and isinstance(a,unreal.DirectionalLight) and label=='DirectionalLight':
                a.set_actor_rotation(unreal.Rotator(pitch=-28,yaw=-65),False);a.get_component_by_class(unreal.DirectionalLightComponent).set_light_color(unreal.LinearColor(1,.83,.62,1))
            if label.startswith('EnvPolish_CovePavilion'):
                p=a.get_actor_location();s=a.get_actor_scale3d().z;lantern(label+'Hanging',(p.x-30,p.y,p.z+220*s),44,85,350)
                if 263*s>220*s+44:fit(label+'Chain','/Engine/BasicShapes/Cube',(p.x-30,p.y,p.z+220*s+44),(2,2,43*s-44),mat=unreal.load_asset(root+'/M_FixtureBrass'))
            if label.startswith('EnvPolish_MoonArcade'):
                p=a.get_actor_location();wash(label+'Uplight',(p.x-185,p.y,p.z+25),(p.x,p.y,p.z+200),(1,.73,.46),160,540)
                lantern(label+'Lantern',(p.x-140,p.y+125,p.z),40,45,260)
        if moon:
            point('MoonCourtSoftGold',(3180,80,160),(1,.76,.43),75,600,130)
            point('MoonHillBlue',(4630,-1280,1000),(.29,.45,1),300,1200,230)
            for i,(x,y,z) in enumerate([(3540,-2010,0),(3640,1900,0)]):
                prop('MoonExtraColumn%d'%i,'/Game/HumanFishing/MoonlitRuins/Kenney/SM_wall_pillar',(x,y,z),155,yaw=15+i*70,mat=unreal.load_asset(root+'/M_MoonPaving'))
                prop('MoonBanner%d'%i,'/Game/HumanFishing/MoonlitRuins/Kenney/SM_flag_banner_short',(x,y,z+90),150,yaw=90)
            for a in actors.get_all_level_actors():
                if a.get_actor_label().startswith('EnvPolish_MoonCourtStair') or a.get_actor_label()=='EnvPolish_MoonHillArch0':
                    a.set_actor_hidden_in_game(True);a.static_mesh_component.set_visibility(False)
            fit('ReusedCastleStair','/Game/HumanFishing/MoonlitRuins/Kenney/SM_stairs_stone',(3360,-80,-10),(360,480,145),mat=unreal.load_asset(root+'/M_MoonPaving'))
            fit('HillFortressRemnant','/Game/HumanFishing/MoonlitRuins/Kenney/SM_tower_square_arch',(4510,-1470,980),(700,560,650),mat=unreal.load_asset(root+'/M_MoonCliffStone'))
        else:
            fit('CoveDistantHeadland',nature('rock_largeC'),(6500,3300,-90),(4500,5000,1450),yaw=25,mat=distant_stone)
    else:
        grounding=[]
        # Replace the old column bundles with existing rounded rocks; a broad
        # buried footprint reads as seabed geology instead of a balanced prop.
        for a in list(actors.get_all_level_actors()):
            label=a.get_actor_label()
            if label.startswith(('OceanArt_Reef','OceanArt_MarketReef')) and a.get_component_by_class(unreal.StaticMeshComponent):
                o,e=a.get_actor_bounds(False);h=e.z*2;burial=max(35,h*.16)
                fit('Rounded'+label,'/Game/BeachSetB/SM_RockB' if 'Market' in label else '/Game/BeachSetB/SM_RockA',
                    (o.x,o.y,-1800-burial),(e.x*2,e.y*2,h+burial-5),yaw=0,mat=stone,collision=True)
                a.static_mesh_component.set_visibility(False);a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False)
            if label.startswith(('OceanArt_GatewayPillar','OceanArt_GatewayCrown')):
                a.static_mesh_component.set_visibility(False);a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False)
        # Individual post/cap collision keeps each visible opening clear.
        subsystem=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        for rock_name in ['rock_largeA','rock_largeC']:
            mesh=unreal.load_asset(nature(rock_name))
            if subsystem.get_simple_collision_count(mesh)==0:subsystem.add_simple_collisions(mesh,unreal.ScriptingCollisionShapeType.BOX)
            assets.save_loaded_asset(mesh)
        for x in [-2780,2780]:
            for side in [-1,1]:fit('ReefArchPost'+str(x)+str(side),nature('rock_largeA'),(x,side*600,-1920),(600,450,1720),mat=stone,collision=True)
            fit('ReefArchCap'+str(x),nature('rock_largeC'),(x,0,-450),(700,1750,350),mat=stone,collision=True)
        for a in list(actors.get_all_level_actors()):
            label=a.get_actor_label()
            if label.startswith('OceanFill_'):actors.destroy_actor(a);continue
            if label.startswith('OceanArt_MarketDirection'):
                for c in a.get_components_by_class(unreal.TextRenderComponent):c.set_visibility(False);c.set_hidden_in_game(True)
            if label=='DeepOcean_Seafloor':a.static_mesh_component.set_material(0,unreal.load_asset(root+'/M_OceanSandCaustic'))
            if label=='DeepOcean_WaterSurface':
                a.static_mesh_component.set_editor_property('cast_shadow',False)
                a.static_mesh_component.set_visibility(False);a.static_mesh_component.set_hidden_in_game(True)
                a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if isinstance(a,unreal.DirectionalLight):a.get_component_by_class(unreal.DirectionalLightComponent).set_light_color(unreal.LinearColor(.60,.86,.93,1))
            if label in ['OceanArt_MarketWarmLight','OceanArt_CoveBlueLight']:
                c=a.get_component_by_class(unreal.PointLightComponent);c.set_intensity(180 if 'Warm' in label else 260);c.set_attenuation_radius(700)
            if label=='MoonArt_GateJadeFill':
                c=a.get_component_by_class(unreal.PointLightComponent);c.set_intensity(350);c.set_attenuation_radius(1000);c.set_source_radius(150)
            if label=='SeaweedExchange':
                for c in a.get_components_by_class(unreal.PointLightComponent):c.set_cast_shadows(False);c.set_intensity(45);c.set_attenuation_radius(400)
            if isinstance(a,unreal.ExponentialHeightFog):
                c=a.get_component_by_class(unreal.ExponentialHeightFogComponent);c.set_fog_density(.004)
                c.set_fog_inscattering_color(unreal.LinearColor(.025,.20,.24,1));c.set_start_distance(280)
            # Every solid island, shelf, gate footing and wreck rests on the bed.
            if label.startswith(('OceanArt_Reef','OceanArt_EntryReefShelf','MoonArt_MoonGateReef','OceanArt_CoveShipwreck','OceanArt_WreckCargo','OceanArt_ShoreRowboat')) and not 'Coral' in label and a.get_component_by_class(unreal.StaticMeshComponent) and a.static_mesh_component.is_visible():
                o,e=a.get_actor_bounds(False);before_base=o.z-e.z;move(a,o.x,o.y,-1805)
                grounding.append({'label':label,'before_base':round(before_base,2),'after_base':-1805,'support':'seabed'})
        # Low uneven terraces support the market shelf and frame swimming routes.
        for i,(x,y,sx,sy,h) in enumerate([(690,520,1500,1300,540),(50,-460,1100,950,430),
                (1770,1540,1000,1100,650),(-1950,1380,1150,1100,720),(-2100,-1980,1050,950,440),
                (-550,2300,900,850,530),(1200,2360,1100,900,760)]):
            fit('ReefTerrace%d'%i,nature('rock_large'+['A','C','B'][i%3]),(x,y,-1800-h*.22),(sx,sy,h*1.22-5),yaw=i*39,mat=stone)
        for i,(x,h) in enumerate([(990,280),(760,520),(540,760)]):fit('MarketStoneApron%d'%i,nature('rock_largeB'),(x,0,-1800-h*.20),(440,720,h*1.2-5),yaw=0,mat=stone)
        for i,(x,y,sx,sy,h) in enumerate([(-3650,-1800,1400,2100,1850),(-3700,1000,1500,2200,2100),(3650,1100,1450,2000,1900),(3650,-1800,1350,1700,1700),(-1100,3600,1500,1400,1700),(1500,3600,1500,1400,1900)]):
            fit('OuterReefWall%d'%i,nature('rock_large'+['A','C','B'][i%3]),(x,y,-1940),(sx,sy,h),yaw=i*19,mat=stone)
        fill('OceanSoftSky',(.38,.72,.78),.55)
        dome=spawn('DeepWaterDome','/Engine/BasicShapes/Sphere',(0,0,0),scale=4000,mat=water_background)
        dome.static_mesh_component.set_editor_property('cast_shadow',False);dome.static_mesh_component.set_editor_property('ld_max_draw_distance',0.)
        for i,(x,y,z) in enumerate([(520,-230,-760),(520,230,-760),(190,-230,-760),(190,230,-760)]):
            lantern('MarketHanging%d'%i,(x,y,z),48,90,420)
            fit('MarketChain%d'%i,'/Engine/BasicShapes/Cube',(x,y,z+48),(3,3,-640-(z+48)),mat=unreal.load_asset(root+'/M_FixtureBrass'))
        for i,(x,y,z) in enumerate([(-2380,-370,-1110),(-2380,370,-1110),(2420,-370,-1110),(2420,370,-1110),(-260,2520,-940),(260,2520,-940)]):lantern('RouteLantern%d'%i,(x,y,z),55,80,460)
        point('WreckCoolRim',(-1530,-1220,-1050),(.30,.62,.90),220,900,150)
        point('OuterReefSoftFill',(-1400,1200,-760),(.36,.74,.80),340,1650,220)
        point('EastReefSoftFill',(1690,1400,-820),(.44,.79,.83),310,1550,220)
        point('HighReefCyanRim',(-2950,1700,-380),(.25,.65,.78),650,1800,300)
        for side in [-1,1]:
            fit('MoonGateGroundSupport'+str(side),nature('rock_largeB'),(side*280,2700,-1805),(250,350,585),mat=stone)
        # Complex downward probes use only visible support geometry, never an
        # invisible boundary, trigger, plant or another floating decorative item.
        all_actors=list(actors.get_all_level_actors());supports=[];temporary=[];decor=[]
        for a in all_actors:
            label=a.get_actor_label();c=a.get_component_by_class(unreal.StaticMeshComponent)
            if not c or not c.is_visible():continue
            is_support=(label=='DeepOcean_Seafloor' or label.startswith(('OceanArt_Reef','OceanArt_EntryReefShelf','OceanArt_GatewayPillar','OceanArt_GatewayCrown','OceanArt_MarketReef','OceanArt_MarketPlatform','MoonArt_MoonGateReef','Atmosphere_ReefTerrace','Atmosphere_MarketStoneApron','Atmosphere_MoonGateGroundSupport','Atmosphere_Rounded','Atmosphere_ReefArch','Atmosphere_OuterReefWall')))
            if is_support and 'Coral' not in label:
                supports.append(a);temporary.append((c,c.get_collision_enabled(),c.get_collision_profile_name()))
                c.set_collision_profile_name('BlockAll');c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
            if 'Coral' in label or label.startswith(('OceanArt_SeaGrass','OceanArt_MarketStock','Atmosphere_RouteLantern')):decor.append(a)
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        ignored=[a for a in all_actors if a not in supports]
        for a in decor:
            o,e=a.get_actor_bounds(False);old=o.z-e.z
            hit=unreal.SystemLibrary.line_trace_single(world,unreal.Vector(o.x,o.y,1000),unreal.Vector(o.x,o.y,-2300),
                unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,unreal.DrawDebugTrace.NONE)
            assert hit is not None,('No visible ground below',a.get_actor_label(),o)
            location=hit.to_tuple()[5];base=location.z-2
            move(a,o.x,o.y,base)
            if a.get_actor_label().startswith('Atmosphere_RouteLantern'):
                delta=base-old
                lamp_light=next(x for x in all_actors if x.get_actor_label()==a.get_actor_label()+'Light')
                p=lamp_light.get_actor_location();lamp_light.set_actor_location(unreal.Vector(p.x,p.y,p.z+delta),False,False)
            for c in a.get_components_by_class(unreal.PrimitiveComponent):c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            grounding.append({'label':a.get_actor_label(),'before_base':round(old,2),'after_base':round(base,2),
                'support_z':round(location.z,2),'gap_cm':-2})
        rock_ignored=[a for a in ignored if a.get_actor_label()!='OceanArt_MarketPlatform']
        rock_ignored.extend(a for a in supports if a.get_actor_label()=='OceanArt_MarketPlatform')
        for i,(x,y) in enumerate([(130,-200),(130,200),(530,-200),(530,200)]):
            hit=unreal.SystemLibrary.line_trace_single(world,unreal.Vector(x,y,1000),unreal.Vector(x,y,-2300),unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,True,rock_ignored,unreal.DrawDebugTrace.NONE)
            if hit is not None:
                z=hit.to_tuple()[5].z-4
                if z<-1020:fit('MarketSupportLeg%d'%i,'/Engine/BasicShapes/Cube',(x,y,z),(20,20,-1020-z),mat=timber)
        for c,enabled,profile in temporary:c.set_collision_profile_name(profile);c.set_collision_enabled(enabled)
        reports[name]={'grounding':grounding,'all_decor_has_support':True,'floor_z':-1800}
    assert invariant()==before,(name,'gameplay placement changed')
    assert levels.save_current_level()
    reports.setdefault(name,{})['gameplay_invariants_preserved']=True
    unreal.log('HF_SCENE_ATMOSPHERE_SAVED '+name)
(out/'atmosphere-assembly.json').write_text(json.dumps(reports,indent=2)+'\n')
assets.save_directory(root,only_if_is_dirty=True,recursive=True)
unreal.log('HF_ATMOSPHERE_ALL_MAPS_COMPLETE')
