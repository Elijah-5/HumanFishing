"""Import only the three prepared structures and their compact matte materials."""
import json
from pathlib import Path
import unreal

project = Path(unreal.Paths.project_dir()).resolve()
source = project / 'SourceArt/EnvironmentPolish/Final'
root = '/Game/HumanFishing/EnvironmentPolish'
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.EditorAssetLibrary
ml = unreal.MaterialEditingLibrary
meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
report = {}

def perform(file, name, options=None):
    task = unreal.AssetImportTask(); task.filename = str(file)
    task.destination_path = root; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.replace_existing_settings = True; task.save = True
    if file.suffix == '.png': task.factory = unreal.TextureFactory()
    if options: task.options = options
    tools.import_asset_tasks([task])
    asset = unreal.load_asset(root + '/' + name); assert asset, name
    return asset

for name in ['CovePavilion', 'MoonColonnade', 'MoonGateway']:
    folder = source / name
    info = json.loads((folder/'manifest.json').read_text())
    textures = []
    for suffix in ['BaseColor', 'ORM']:
        tex = perform(folder/('T_'+name+'_'+suffix+'.png'), 'T_'+name+'_'+suffix)
        tex.set_editor_property('srgb', suffix == 'BaseColor')
        tex.set_editor_property('max_texture_size', 1024)
        if suffix == 'ORM': tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
        assets.save_loaded_asset(tex); textures.append(tex)
    material = unreal.load_asset(root+'/M_'+name)
    if not material: material = tools.create_asset('M_'+name, root, unreal.Material, unreal.MaterialFactoryNew())
    ml.delete_all_material_expressions(material)
    albedo = ml.create_material_expression(material, unreal.MaterialExpressionTextureSample)
    albedo.set_editor_property('texture', textures[0])
    packed = ml.create_material_expression(material, unreal.MaterialExpressionTextureSample)
    packed.set_editor_property('texture', textures[1]); packed.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    for node, channel, prop in [(albedo,'RGB',unreal.MaterialProperty.MP_BASE_COLOR),
                               (packed,'G',unreal.MaterialProperty.MP_ROUGHNESS),
                               (packed,'B',unreal.MaterialProperty.MP_METALLIC)]:
        assert ml.connect_material_property(node, channel, prop)
    specular = ml.create_material_expression(material, unreal.MaterialExpressionConstant)
    specular.set_editor_property('r', .25)
    ml.connect_material_property(specular, '', unreal.MaterialProperty.MP_SPECULAR)
    ml.recompile_material(material); assets.save_loaded_asset(material)
    options = unreal.FbxImportUI(); options.automated_import_should_detect_type = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.import_as_skeletal = False; options.import_materials = False; options.import_textures = False
    data = options.static_mesh_import_data
    data.combine_meshes = True; data.auto_generate_collision = False
    data.one_convex_hull_per_ucx = True; data.convert_scene_unit = True
    data.generate_lightmap_u_vs = False
    mesh = perform(folder/('SM_'+name+'.fbx'), 'SM_'+name, options)
    mesh.set_material(0, material)
    mesh.set_editor_property('support_ray_tracing', False)
    mesh.set_editor_property('generate_mesh_distance_field', False)
    mesh.set_editor_property('allow_cpu_access', False)
    hull_count = meshes.get_convex_collision_count(mesh)
    assert hull_count == len(info['collision_hulls']), (name, hull_count)
    assets.save_loaded_asset(mesh)
    b = mesh.get_bounds()
    report[name] = {'triangles': info['triangles'], 'hulls': hull_count,
        'origin': [b.origin.x,b.origin.y,b.origin.z],
        'extent': [b.box_extent.x,b.box_extent.y,b.box_extent.z],
        'material': material.get_path_name()}
    unreal.log('HF_HERO_IMPORTED '+name+' '+json.dumps(report[name]))
out = project/'Saved/EnvironmentPolish'; out.mkdir(parents=True, exist_ok=True)
(out/'hero-import.json').write_text(json.dumps(report, indent=2)+'\n')
assets.save_directory(root, only_if_is_dirty=True, recursive=True)
unreal.log('HF_ENVIRONMENT_HERO_IMPORT_COMPLETE')
