"""Stable per-cell prices, longer visits and click-QTE Field Guide tips."""
import unreal
catalog=unreal.load_asset('/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog')
types=catalog.get_editor_property('types')
prices={'BeachTourist':2,'AnimatedWoman':2,'Farmer':3,'Lifeguard':4,'Worker':5,'DeliveryRider':6,
        'RelicSurveyor':7,'BusinessMan':8,'SurfInstructor':9,'MoonCurator':10,'Diver':15,
        'Photographer':18,'AstralNavigator':20,'Elijah':100,'TideOracle':48}
stays=[(90,120),(80,105),(70,95),(60,85),(50,75),(45,60)]
for name,value in list(types.items()):
    key=str(name);assert key in prices,key
    value.set_editor_property('seaweed_per_cell_override',prices[key])
    rarity=int(value.get_editor_property('rarity').value)
    value.set_editor_property('stay_seconds_override',unreal.Vector2D(*stays[rarity]))
    value.set_editor_property('animated_oracle_arms',key in ['TideOracle','Elijah'])
    value.set_editor_property('animated_cape',key=='Elijah')
    tips='Scroll to reel. When a click window appears, quickly left-click the shown number of times. Reeling pauses automatically during the window.'
    if key=='Elijah':tips='Two stages. He warps to a safe distant spot on hook and at 50%. Pass burst clicks and four-beat rhythm trials. Each failed trial costs 45 line durability and retries. An upgraded line is strongly recommended.'
    elif key=='TideOracle':tips='Scroll during the rising tide. When the moon charges, left-click 6 times within 3 seconds. A missed window costs 20 line durability.'
    elif key=='Diver':tips='Scroll to pull the diver into the water and bring them into contact with your fish. Keep the route clear.'
    value.set_editor_property('capture_tips',tips);types[name]=value
catalog.set_editor_property('types',types)
assert unreal.EditorAssetLibrary.save_loaded_asset(catalog,False)
unreal.log('HF_VISITOR_BALANCE_READY '+str(len(types))+' fixed-price visitors')
