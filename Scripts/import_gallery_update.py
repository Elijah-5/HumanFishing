"""Import selected Meshy derivatives and synchronize expanded fishing waters."""
import unreal,json,shutil
from pathlib import Path
project=Path(unreal.Paths.project_dir()).resolve();source=project/'SourceArt/Gallery/Final'
root='/Game/HumanFishing/Gallery';tools=unreal.AssetToolsHelpers.get_asset_tools();assets=unreal.EditorAssetLibrary;ml=unreal.MaterialEditingLibrary
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
backup=project/'Saved/Gallery/BeforeImport';backup.mkdir(parents=True,exist_ok=True)
for file in ['Content/HumanFishing/Fishing/BP_ShoreFishing.uasset','Content/HumanFishing/Maps/L_DeepOcean.umap','Content/HumanFishing/Maps/L_ScenicCove.umap','Content/HumanFishing/Maps/L_MoonlitRuins.umap']:
    dest=backup/Path(file).name
    if not dest.exists():shutil.copy2(project/file,dest)

def perform(file,path,name,options=None):
    # Force the synchronous legacy PNG factory. UE 5.2 Interchange can replace
    # an existing texture with a partially loaded package in a commandlet.
    if assets.does_asset_exist(path+'/'+name):assets.load_asset(path+'/'+name)
    task=unreal.AssetImportTask();task.filename=str(file);task.destination_path=path;task.destination_name=name
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=True
    if file.suffix.lower()=='.png':task.factory=unreal.TextureFactory()
    if options:task.options=options
    tools.import_asset_tasks([task]);result=unreal.load_asset(path+'/'+name);assert result,name;return result
def texture(file,name,mask=False):
    tex=perform(file,root,name);tex.set_editor_property('srgb',not mask)
    tex.set_editor_property('max_texture_size',1024)
    if mask:tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS)
    assets.save_loaded_asset(tex);return tex
def material(name):
    m=unreal.load_asset(root+'/'+name)
    if not m:m=tools.create_asset(name,root,unreal.Material,unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(m);return m
def node(m,kind,**props):
    n=ml.create_material_expression(m,kind)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def link(a,b,pin,output=''):
    assert ml.connect_material_expressions(a,output,b,pin),(str(a),str(b),pin,output)
def multiply(m,a,b,output=''):
    n=node(m,unreal.MaterialExpressionMultiply);link(a,n,'A',output);link(b,n,'B');return n
def constant(m,value):return node(m,unreal.MaterialExpressionConstant,r=value)
def color(m,value):return node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(*value,1))
def finish(m):ml.recompile_material(m);assets.save_loaded_asset(m);return m
materials={}
for name in ['PearlGate','EmeraldShrine','PearlShell']:
    folder=source/name
    albedo=texture(folder/('T_'+name+'_BaseColor.png'),'T_'+name+'_BaseColor')
    orm=texture(folder/('T_'+name+'_ORM.png'),'T_'+name+'_ORM',True)
    m=material('M_'+name)
    diffuse=node(m,unreal.MaterialExpressionTextureSample,texture=albedo)
    packed=node(m,unreal.MaterialExpressionTextureSample,texture=orm,sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    for sample,output,property in [(diffuse,'RGB',unreal.MaterialProperty.MP_BASE_COLOR),(packed,'G',unreal.MaterialProperty.MP_ROUGHNESS),(packed,'B',unreal.MaterialProperty.MP_METALLIC)]:ml.connect_material_property(sample,output,property)
    rarity=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='RarityColor',default_value=unreal.LinearColor(1,.68,.14,1))
    strength=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='RarityGlow',default_value=0.)
    glow=multiply(m,multiply(m,rarity,strength),packed)
    # Gold pixels, rather than white interior walls, carry the perimeter glow.
    ml.connect_material_expressions(packed,'B',glow,'B')
    ml.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);materials[name]=finish(m)

glass=material('M_GalleryGlass');glass.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);glass.set_editor_property('two_sided',True)
ml.connect_material_property(color(glass,(.94,.995,.98)),'',unreal.MaterialProperty.MP_BASE_COLOR)
ml.connect_material_property(constant(glass,.08),'',unreal.MaterialProperty.MP_ROUGHNESS)
fresnel=node(glass,unreal.MaterialExpressionFresnel,exponent=3.,base_reflect_fraction=.02)
edge=multiply(glass,fresnel,constant(glass,.2));alpha=node(glass,unreal.MaterialExpressionAdd);link(edge,alpha,'A');link(constant(glass,.025),alpha,'B')
ml.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
ml.connect_material_property(multiply(glass,color(glass,(.09,.14,.13)),fresnel),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
ml.connect_material_property(constant(glass,1.),'',unreal.MaterialProperty.MP_REFRACTION);finish(glass)

fx=material('M_GalleryFX');fx.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
tint=node(fx,unreal.MaterialExpressionVectorParameter,parameter_name='RarityColor',default_value=unreal.LinearColor(1,.68,.14,1))
strength=node(fx,unreal.MaterialExpressionScalarParameter,parameter_name='RarityGlow',default_value=1.)
time=node(fx,unreal.MaterialExpressionTime);wave=node(fx,unreal.MaterialExpressionSine);link(time,wave,'')
pulse=node(fx,unreal.MaterialExpressionAdd);link(multiply(fx,wave,constant(fx,.22)),pulse,'A');link(constant(fx,.8),pulse,'B')
ml.connect_material_property(multiply(fx,multiply(fx,tint,strength),multiply(fx,pulse,constant(fx,4.))),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);finish(fx)
console=material('M_GalleryConsole');ml.connect_material_property(color(console,(.82,.75,.59)),'',unreal.MaterialProperty.MP_BASE_COLOR);ml.connect_material_property(constant(console,.75),'',unreal.MaterialProperty.MP_ROUGHNESS);finish(console)

report={}
for folder in ['PearlGate','PearlShell','EmeraldShrine','Fixtures']:
    for file in sorted((source/folder).glob('SM_*.fbx')):
        options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
        options.import_as_skeletal=False;options.import_materials=False;options.import_textures=False
        options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.auto_generate_collision=False;options.static_mesh_import_data.convert_scene_unit=True
        mesh=perform(file,root,file.stem,options)
        mat=glass if 'Glass' in file.stem else console if 'Console' in file.stem else fx if folder=='Fixtures' else materials[folder]
        for slot in range(max(1,len(mesh.static_materials))):mesh.set_material(slot,mat)
        assets.save_loaded_asset(mesh)
        report[file.stem]=str(mesh.get_bounds())

icon=perform(project/'SourceArt/UI/T_UI_Gallery.png','/Game/HumanFishing/UI/Theme','T_UI_Gallery')
icon.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI);icon.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS);icon.set_editor_property('never_stream',True);icon.set_editor_property('max_texture_size',512);assets.save_loaded_asset(icon)
bp=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing');assert unreal.HumanFishingEditorLibrary.patch_fishing_scroll(bp);assets.save_loaded_asset(bp)
(project/'Saved/Gallery/scroll-blueprint.txt').write_text(unreal.HumanFishingEditorLibrary.describe_blueprint(bp))

for level in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+level)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label()=='TRG_WaterZone':
            actor.set_editor_property('tags',list(set(list(actor.tags)+[unreal.Name('FishingWater')])));report[level]=str(actor.get_component_by_class(unreal.BoxComponent).get_scaled_box_extent())
        if level=='L_MoonlitRuins' and actor.get_actor_label().startswith('MoonArt_RuinsTree'):
            # The generated tree hull created isolated walkable foliage over
            # the outer fishing lane. Keep it in the rear scenic garden.
            p=actor.get_actor_location();actor.set_actor_location(unreal.Vector(3150,2600 if p.y>0 else -2600,p.z),False,False)
    if level=='L_MoonlitRuins':assert unreal.HumanFishingEditorLibrary.rebuild_beach_navigation()
    levels.save_current_level()

assert levels.load_level('/Game/HumanFishing/Maps/L_DeepOcean')
for actor in list(actors.get_all_level_actors()):
    if isinstance(actor,unreal.HumanFishingGallery):actors.destroy_actor(actor)
    elif actor.get_actor_label().startswith(('OceanArt_Reef','OceanArt_Coral','OceanArt_SeaGrass')):
        origin,extent=actor.get_actor_bounds(False)
        # Reserve the southeastern footprint, retaining the northern moon gate.
        if abs(origin.x-1500)<650+extent.x and -3200-extent.y<origin.y<-400+extent.y and origin.z<-900:
            if actor.get_components_by_class(unreal.PointLightComponent):continue
            actors.destroy_actor(actor)
for actor in actors.get_all_level_actors():
    origin,extent=actor.get_actor_bounds(False)
    if 400<origin.x<3000 and -3200<origin.y<300 and extent.z>150:
        unreal.log('HF_GALLERY_NEIGHBOR '+actor.get_actor_label()+' '+str(origin)+' '+str(extent))
gallery=actors.spawn_actor_from_class(unreal.HumanFishingGallery,unreal.Vector(1500,-650,-1780),unreal.Rotator(yaw=-90))
gallery.set_actor_label('Pearl_Conservatory');levels.save_current_level()
assets.save_directory(root,only_if_is_dirty=True,recursive=True)
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog')
for profile in catalog.types.values():
    if not profile.beach_mesh:continue
    for slot in profile.beach_mesh.materials:
        mat=slot.material_interface
        while isinstance(mat,unreal.MaterialInstanceConstant):mat=mat.parent
        if isinstance(mat,unreal.Material) and not mat.get_editor_property('used_with_skeletal_mesh'):
            ml.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH);ml.recompile_material(mat);assets.save_loaded_asset(mat)
(project/'Saved/Gallery/ue-import.json').write_text(json.dumps(report,indent=2))
unreal.log('HF_GALLERY_IMPORTED')
