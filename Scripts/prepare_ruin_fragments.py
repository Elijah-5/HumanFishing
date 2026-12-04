"""Blender: derive two damaged silhouettes from the supplied, UV-mapped arch."""
from pathlib import Path
import json
import bpy
import bmesh

root = Path(__file__).resolve().parents[1]
folder = root/'SourceArt/EnvironmentPolish/Procedural'
records = []
for name, cuts in [
    ('MoonBrokenBay', [((.25, 0, 3.05), (1, 0, .22))]),
    ('MoonColumnStump', [((-.84, 0, 0), (1, 0, 0)), ((0, 0, 2.3), (.2, .1, 1))])]:
    bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/EnvironmentPolish/Final/MoonColonnade/MoonColonnade.blend'))
    obj = bpy.data.objects['SM_MoonColonnade']
    for other in list(bpy.context.scene.objects):
        if other != obj: bpy.data.objects.remove(other, do_unlink=True)
    obj.name = 'SM_'+name
    cut = bpy.data.materials.new('M_MoonCutStone'); cut.diffuse_color = (.5, .47, .52, 1)
    obj.data.materials.append(cut)
    bm = bmesh.new(); bm.from_mesh(obj.data)
    for location, normal in cuts:
        result = bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
            plane_co=location, plane_no=normal, clear_outer=True, clear_inner=False, dist=.00001)
        edges = [item for item in result['geom_cut'] if isinstance(item, bmesh.types.BMEdge) and item.is_boundary]
        if edges:
            for face in bmesh.ops.holes_fill(bm, edges=edges, sides=0)['faces']: face.material_index = 1
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(obj.data); bm.free(); obj.data.update()
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(folder/(obj.name+'.fbx')), use_selection=True,
        axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='FACE')
    obj.data.calc_loop_triangles()
    records.append({'name':name, 'triangles':len(obj.data.loop_triangles), 'source':'MoonColonnade',
        'original_uvs_preserved':True, 'new_textures':False, 'collision':False})
(folder/'ruin-fragments.json').write_text(json.dumps(records,indent=2)+'\n')
print('HF_RUIN_FRAGMENTS_PREPARED '+json.dumps(records), flush=True)
