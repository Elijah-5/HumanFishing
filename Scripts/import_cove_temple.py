"""Import the CC0 Greek temple used on the Scenic Cove headland."""
import unreal
from pathlib import Path

project = Path(unreal.Paths.project_dir()).resolve()
path = '/Game/HumanFishing/EnvironmentPolish/GreekTemple'
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.EditorAssetLibrary
source = project / 'SourceArt/EnvironmentPolish/GreekTemple/low-poly-greek-temple.glb'
assert source.is_file(), source

if assets.does_directory_exist(path):
    assets.delete_directory(path)
task = unreal.AssetImportTask()
task.filename = str(source); task.destination_path = path
task.automated = True; task.replace_existing = True; task.save = True
tools.import_asset_tasks([task])

# The glTF importer names assets after the file's internal names; give them project names.
names = {'low-poly-greek-temple': 'SM_GreekTemple', 'low-poly-greek-temple_material_0': 'M_GreekTemple',
         'diffuse': 'T_GreekTemple_Diffuse', 'orm': 'T_GreekTemple_ORM', 'normal': 'T_GreekTemple_Normal'}
for imported in task.get_editor_property('imported_object_paths'):
    old = imported.split('.')[0]
    short = old.rsplit('/', 1)[1]
    assert short in names, 'Unexpected asset ' + imported
    assert assets.rename_asset(old, path + '/' + names[short]), 'Rename failed: ' + old
    unreal.log('HF_TEMPLE_IMPORTED ' + names[short])

mesh = unreal.load_asset(path + '/SM_GreekTemple')
assert mesh
mesh.set_editor_property('support_ray_tracing', False)
assets.save_directory(path)
b = mesh.get_bounds()
unreal.log('HF_TEMPLE_MESH extent=(%.1f,%.1f,%.1f) origin=(%.1f,%.1f,%.1f)' % (
    b.box_extent.x, b.box_extent.y, b.box_extent.z, b.origin.x, b.origin.y, b.origin.z))
