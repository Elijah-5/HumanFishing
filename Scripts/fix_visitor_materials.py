"""Repair source-named slots created by UE reimport without rebuilding shaders."""
import unreal
for name in ['RelicSurveyor','MoonCurator','AstralNavigator','TideOracle']:
 mesh=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/Visitors/SK_'+name)
 material=unreal.load_asset('/Game/HumanFishing/MoonlitRuins/'+('M_OracleAlbedo' if name=='TideOracle' else 'M_VisitorPalette'))
 slots=list(mesh.get_editor_property('materials'))
 for slot in slots:slot.set_editor_property('material_interface',material)
 mesh.set_editor_property('materials',slots)
 assert slots and all(s.material_interface==material for s in mesh.get_editor_property('materials'))
 assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
 unreal.log('HF_MATERIALS_FIXED '+name+' '+str(len(slots))+' slots -> '+material.get_name())
