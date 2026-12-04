"""Blender: normalize supplied low-poly structures, UVs intact, with open UCX hulls."""
import bpy, json, hashlib
from pathlib import Path
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
SPECS = [('CovePavilion', '/private/tmp/hf-pavilion-source', 3.6, True),
         ('MoonColonnade', '/private/tmp/hf-colonnade-source', 3.6, False),
         ('MoonGateway', '/private/tmp/hf-gateway-source', 5.4, False)]
for name, directory, height, pavilion in SPECS:
    directory = Path(directory); info = json.loads((directory / 'inspection.json').read_text())
    source = Path(info['source']); out = ROOT / 'SourceArt/EnvironmentPolish/Final' / name
    out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.import_scene.fbx(filepath=str(source))
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']; assert len(meshes) == 1
    obj = meshes[0]; obj.name = 'SM_' + name
    bpy.context.view_layer.objects.active = obj; obj.select_set(True)
    matrix = obj.matrix_world.copy(); obj.parent = None; obj.matrix_world = matrix
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    lo = Vector(tuple(min(v.co[k] for v in obj.data.vertices) for k in range(3)))
    hi = Vector(tuple(max(v.co[k] for v in obj.data.vertices) for k in range(3)))
    center = (lo + hi) * .5; factor = height / (hi.z - lo.z)
    for v in obj.data.vertices:
        v.co = Vector(((v.co.x - center.x) * factor, (v.co.y - center.y) * factor, (v.co.z - lo.z) * factor))
    obj.data.calc_loop_triangles(); count = len(obj.data.loop_triangles)
    assert count == info['meshes'][0]['triangles'] and count < 5000
    assert obj.data.uv_layers.active
    def load(suffix, linear=False):
        image = bpy.data.images.load(str(next(source.parent.glob('*' + suffix + '.png'))), check_existing=False)
        image.colorspace_settings.name = 'Non-Color' if linear else 'sRGB'
        image.scale(1024, 1024)
        return image
    albedo = load('texture'); albedo.name = 'T_' + name + '_BaseColor'
    rough = load('roughness', True); metal = load('metallic', True)
    rp = list(rough.pixels); mp = list(metal.pixels)
    orm = bpy.data.images.new('T_' + name + '_ORM', width=1024, height=1024, alpha=False)
    orm.colorspace_settings.name = 'Non-Color'
    data = [0.] * (1024 * 1024 * 4)
    for i in range(0, len(data), 4):
        data[i:i+4] = [1., max(.68, rp[i]), min(.2, mp[i] * .2), 1.]
    orm.pixels.foreach_set(data); orm.update()
    for image in [albedo, orm]:
        image.filepath_raw = str(out / (image.name + '.png')); image.file_format = 'PNG'; image.save()
    mat = bpy.data.materials.new('M_' + name); mat.use_nodes = True
    nodes = mat.node_tree.nodes; links = mat.node_tree.links; nodes.clear()
    shader = nodes.new('ShaderNodeBsdfPrincipled'); output = nodes.new('ShaderNodeOutputMaterial')
    links.new(shader.outputs[0], output.inputs['Surface'])
    tex = nodes.new('ShaderNodeTexImage'); tex.image = albedo; links.new(tex.outputs['Color'], shader.inputs['Base Color'])
    tex = nodes.new('ShaderNodeTexImage'); tex.image = orm; split = nodes.new('ShaderNodeSeparateColor')
    links.new(tex.outputs['Color'], split.inputs['Color']); links.new(split.outputs['Green'], shader.inputs['Roughness'])
    links.new(split.outputs['Blue'], shader.inputs['Metallic']); shader.inputs['Specular IOR Level'].default_value = .25
    obj.data.materials.clear(); obj.data.materials.append(mat)
    for face in obj.data.polygons: face.material_index = 0
    hulls = []; hull_info = []
    points = [v.co.copy() for v in obj.data.vertices]
    def box(lower, upper):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(lower+upper)*.5)
        hull = bpy.context.object; hull.name = 'UCX_' + obj.name + '_%02d' % len(hulls)
        hull.dimensions = upper-lower; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        hull.hide_render = True; hulls.append(hull)
        hull_info.append({'name': hull.name, 'min': list(lower), 'max': list(upper)})
    # Independent post hulls. Never use one convex hull around an arch opening.
    for sx in [-1, 1]:
        for sy in ([-1, 1] if pavilion else [0]):
            samples = [p for p in points if p.z < height*.32 and p.x*sx > .1 and (sy == 0 or p.y*sy > .1)]
            lower = Vector((min(p.x for p in samples), min(p.y for p in samples), 0.))
            upper = Vector((max(p.x for p in samples), max(p.y for p in samples), height*(.73 if pavilion else .76)))
            box(lower, upper)
    low = Vector(tuple(min(p[k] for p in points) for k in range(3)))
    high = Vector(tuple(max(p[k] for p in points) for k in range(3)))
    box(Vector((low.x, low.y, height*.86)), high)
    bpy.ops.object.select_all(action='DESELECT')
    for item in [obj]+hulls: item.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(out/(obj.name+'.fbx')), use_selection=True,
        object_types={'MESH'}, axis_forward='-Y', axis_up='Z', apply_unit_scale=True,
        bake_anim=False, path_mode='RELATIVE', embed_textures=False, mesh_smooth_type='FACE')
    for hull in hulls: hull.select_set(False)
    bpy.ops.export_scene.gltf(filepath=str(out/(name+'.glb')), export_format='GLB', use_selection=True, export_apply=True)
    for image in [albedo, orm]: image.filepath = '//' + Path(image.filepath_raw).name
    for other in list(bpy.context.scene.objects):
        if other not in [obj]+hulls: bpy.data.objects.remove(other, do_unlink=True)
    bpy.data.orphans_purge(do_local_ids=True, do_linked_ids=True, do_recursive=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')), relative_remap=False)
    report = {'name': name, 'source_archive': info['archive'], 'source_sha256': info['archive_sha256'],
        'triangles': count, 'dimensions_m': list(high-low), 'textures': [1024,1024],
        'uv_preserved': True, 'normal_map_used': False, 'roughness_min': .68,
        'metallic_max': .2, 'collision_hulls': hull_info,
        'license': 'User-supplied Meshy model; no CC0 claim',
        'files': {p.name: p.stat().st_size for p in out.iterdir() if p.is_file() and p.suffix != '.json'}}
    (out/'manifest.json').write_text(json.dumps(report, indent=2)+'\n')
    print('HF_HERO_PREPARED ' + json.dumps(report), flush=True)
