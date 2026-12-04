"""Read actual scenery references, placements and lights across the four play maps."""
import json
from pathlib import Path
import unreal

project=Path(unreal.Paths.project_dir()).resolve()
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
out=project/'Saved/EnvironmentPolish';out.mkdir(parents=True,exist_ok=True)
def v(x):return [round(x.x,2),round(x.y,2),round(x.z,2)]
roots=['/Game/BeachProps','/Game/BeachSetB','/Game/Beach','/Game/HumanFishing/Ocean','/Game/HumanFishing/MoonlitRuins/Kenney',
       '/Game/HumanFishing/EnvironmentPolish','/Game/HumanFishing/Gallery']
inventory={};report={'maps':{},'meshes':inventory,'runtime_gallery':
    ['SM_Gallery_PearlShell','SM_Gallery_PearlGate','SM_Gallery_EmeraldShrine',
     'SM_Gallery_EmeraldGlass_Front','SM_Gallery_EmeraldGlass_Left','SM_Gallery_EmeraldGlass_Right','SM_GalleryConsole']}
for root in roots:
    for path in unreal.EditorAssetLibrary.list_assets(root,True,False):
        obj=unreal.load_asset(path)
        if isinstance(obj,unreal.StaticMesh):
            b=obj.get_bounds();inventory[obj.get_path_name()]={'extent':v(b.box_extent),'origin':v(b.origin),
                'materials':[str(s.material_slot_name) for s in obj.static_materials],'instances':[],'visible_instances':[]}
for name in ['L_ShorePrototype','L_ScenicCove','L_MoonlitRuins','L_DeepOcean']:
    assert levels.load_level('/Game/HumanFishing/Maps/'+name)
    rows=[]
    for a in actors.get_all_level_actors():
        o,e=a.get_actor_bounds(False)
        row={'label':a.get_actor_label(),'class':a.get_class().get_name(),'position':v(a.get_actor_location()),
             'bounds_origin':v(o),'bounds_extent':v(e),'meshes':[],'lights':[]}
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            mesh=c.get_editor_property('static_mesh')
            if mesh:
                path=mesh.get_path_name()
                row['meshes'].append({'name':c.get_name(),'mesh':path,'collision':c.get_collision_enabled().name,
                    'visible':c.is_visible(),'position':v(c.get_world_location())})
                if path in inventory:
                    inventory[path]['instances'].append(name+'/'+row['label'])
                    if c.is_visible():inventory[path]['visible_instances'].append(name+'/'+row['label'])
        for cls in [unreal.PointLightComponent,unreal.DirectionalLightComponent,unreal.SkyLightComponent]:
            for c in a.get_components_by_class(cls):
                light={'class':c.get_class().get_name(),'name':c.get_name(),'intensity':c.get_editor_property('intensity')}
                if isinstance(c,unreal.PointLightComponent):
                    light.update(radius=c.get_editor_property('attenuation_radius'),units=c.get_editor_property('intensity_units').name,
                                 shadows=c.get_editor_property('cast_shadows'))
                row['lights'].append(light)
        if row['meshes'] or row['lights'] or isinstance(a,(unreal.HumanFishingGallery,unreal.HumanFishingTravelZone,unreal.HumanFishingBeachCrowd,unreal.PostProcessVolume,unreal.ExponentialHeightFog)):
            rows.append(row)
    report['maps'][name]=rows
(out/'scene-inventory-current.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('HF_SCENE_INVENTORY '+json.dumps({'meshes':len(inventory),'placed_distinct':sum(bool(x['instances']) for x in inventory.values()),'visible_distinct':sum(bool(x['visible_instances']) for x in inventory.values()),
    'actors':{k:len(v) for k,v in report['maps'].items()}}))
