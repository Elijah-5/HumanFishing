"""Import the CC0 ruins and flowers dressing the Scenic Cove headland, one folder per source file."""
import unreal
from pathlib import Path

project = Path(unreal.Paths.project_dir()).resolve()
root = '/Game/HumanFishing/EnvironmentPolish'
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.EditorAssetLibrary
sources = [('GreekRuins', 'ionic-column', 'IonicColumn'),
           ('GreekRuins', 'broken-column-stump', 'BrokenColumn'),
           ('GreekRuins', 'fallen-column-segments', 'FallenColumns'),
           ('HillFlowers', 'daisies', 'Daisies')]

for folder, file, name in sources:
    source = project / 'SourceArt/EnvironmentPolish' / folder / (file + '.glb')
    assert source.is_file(), source
    path = '%s/%s/%s' % (root, folder, name)
    if assets.does_directory_exist(path):
        assets.delete_directory(path)
    task = unreal.AssetImportTask()
    task.filename = str(source); task.destination_path = path
    task.automated = True; task.replace_existing = True; task.save = True
    tools.import_asset_tasks([task])
    imported = [p.split('.')[0] for p in task.get_editor_property('imported_object_paths')]
    assert imported, 'Nothing imported from ' + file
    # The glTF importer names assets after the file's internal names; give them project names.
    counts = {}
    for old in imported:
        asset = unreal.load_asset(old)
        short = old.rsplit('/', 1)[1]
        prefix = 'SM' if isinstance(asset, unreal.StaticMesh) else 'M' if isinstance(asset, unreal.MaterialInterface) else 'T'
        counts[prefix] = counts.get(prefix, 0) + 1
        new = '%s_%s_%s' % (prefix, name, short) if prefix == 'T' else '%s_%s' % (prefix, name)
        if prefix != 'T' and counts[prefix] > 1:
            new += '_%d' % counts[prefix]
        assert assets.rename_asset(old, path + '/' + new), 'Rename failed: ' + old
        if isinstance(asset, unreal.StaticMesh):
            asset.set_editor_property('support_ray_tracing', False)
            b = asset.get_bounds()
            unreal.log('HF_HILL_MESH %s/%s extent=(%.1f,%.1f,%.1f) origin=(%.1f,%.1f,%.1f) tris=%d' % (
                path, new, b.box_extent.x, b.box_extent.y, b.box_extent.z, b.origin.x, b.origin.y, b.origin.z,
                asset.get_num_triangles(0)))
    assets.save_directory(path)
    unreal.log('HF_HILL_IMPORTED %s: %d assets' % (name, len(imported)))

# The daisies ship with saturated yellow heads that read dark olive on the headland; the placement script
# swaps in these pale tints instead.
path = root + '/HillFlowers/Daisies'
materials = unreal.MaterialEditingLibrary
parent = tools.create_asset('M_HillFlowerTint', path, unreal.Material, unreal.MaterialFactoryNew())
parent.set_editor_property('two_sided', True)
tint = materials.create_material_expression(parent, unreal.MaterialExpressionVectorParameter, -420, 0)
tint.set_editor_property('parameter_name', 'Tint')
materials.connect_material_property(tint, '', unreal.MaterialProperty.MP_BASE_COLOR)
rough = materials.create_material_expression(parent, unreal.MaterialExpressionConstant, -420, 220)
rough.set_editor_property('r', .85)
materials.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
materials.recompile_material(parent)
for name, colour in [('MI_Daisies_Head', (.95, .93, .86)), ('MI_Daisies_Stem', (.55, .68, .50))]:
    instance = tools.create_asset(name, path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    instance.set_editor_property('parent', parent)
    materials.set_material_instance_vector_parameter_value(instance, 'Tint', unreal.LinearColor(*colour, 1))
    materials.update_material_instance(instance)
assets.save_directory(path)
unreal.log('HF_HILL_IMPORTED pale daisy tints')
