"""Import only the selected CC0 audio and wire the existing fishing tick observer."""
from pathlib import Path
import json,unreal

root=Path(unreal.Paths.project_dir()).resolve();folder='/Game/HumanFishing/Audio'
tools=unreal.AssetToolsHelpers.get_asset_tools();manifest=json.loads((root/'SourceArt/Audio/manifest.json').read_text())
waves={}
for record in manifest['sounds']:
    name=record['name'];task=unreal.AssetImportTask()
    task.filename=str(root/'SourceArt/Audio'/(name+'.wav'));task.destination_path=folder+'/Waves'
    task.destination_name=name;task.automated=True;task.replace_existing=True;task.save=True
    tools.import_asset_tasks([task]);sound=unreal.load_asset(task.destination_path+'/'+name)
    assert isinstance(sound,unreal.SoundWave),name
    sound.set_editor_property('looping',record['loop'])
    sound.set_editor_property('compression_quality',60)
    if record['loop']:sound.set_editor_property('virtualization_mode',unreal.VirtualizationMode.PLAY_WHEN_SILENT)
    unreal.EditorAssetLibrary.save_loaded_asset(sound);waves[name]=sound

# Enum, WAVs, gain, minimum interval, spatial, UI, ambience.
entries=[
 ('BAIT_SWITCH',['SW_BaitSwitch'],.45,.12,False,False,False),
 ('CAST',['SW_Cast'],.5,.2,False,False,False),
 ('SPLASH',['SW_SplashA','SW_SplashB'],.7,.2,True,False,False),
 ('HOOK_READY',['SW_HookReady'],.65,.5,False,False,False),
 ('HOOK',['SW_Hook'],.7,.2,False,False,False),
 ('REEL',['SW_Reel'],.35,0,False,False,False),
 ('TENSION',['SW_Tension'],.65,.6,False,False,False),
 ('LOW_LINE',['SW_Tension'],.75,2.,False,False,False),
 ('LINE_BREAK',['SW_LineBreak'],.7,.5,False,False,False),
 ('RETRIEVE',['SW_Retrieve'],.45,.2,False,False,False),
 ('CATCH',['SW_Catch'],.7,.3,False,False,False),
 ('OPEN',['SW_Open'],.34,.08,False,True,False),
 ('CLOSE',['SW_Close'],.34,.08,False,True,False),
 ('SELECT',['SW_Select'],.55,.04,False,True,False),
 ('PURCHASE',['SW_Purchase'],.6,.15,False,True,False),
 ('SELL',['SW_Sell'],.65,.15,False,True,False),
 ('DENIED',['SW_Denied'],.4,.4,False,True,False),
 ('JELLY_FIRE',['SW_JellyFire'],.6,.15,False,False,False),
 ('VIOLET_FIRE',['SW_VioletFire'],.7,.15,False,False,False),
 ('JELLY_HIT',['SW_JellyHit'],.8,.1,True,False,False),
 ('VIOLET_HIT',['SW_VioletHit'],.9,.1,True,False,False),
 ('FIZZLE',['SW_Fizzle'],.45,.1,True,False,False),
 ('SHARK_ALERT',['SW_SharkAlert'],.65,5.,False,False,False),
 ('HURT',['SW_Hurt'],.7,.3,False,False,False),
 ('RESPAWN',['SW_Respawn'],.6,.5,False,False,False),
 ('WATER_ENTER',['SW_SplashA'],.55,.5,False,False,False),
 ('WATER_EXIT',['SW_WaterExit'],.5,.5,False,False,False),
 ('SPRINT',['SW_Sprint'],.3,0,False,False,False),
 ('LOCKED',['SW_Denied'],.4,.75,False,True,False),
 ('TRAVEL',['SW_Travel'],.6,.5,False,False,False),
 ('BEACH_AMBIENCE',['SW_Beach'],.5,0,False,False,True),
 ('UNDERWATER_AMBIENCE',['SW_Underwater'],.45,0,False,False,True),
 ('UI_INCREMENT',['SW_UIIncrement'],.5,.04,False,True,False),
 ('UI_DECREMENT',['SW_UIDecrement'],.5,.04,False,True,False),
 ('UI_EXPAND',['SW_UIExpand'],.5,.04,False,True,False),
 ('UI_COLLAPSE',['SW_UICollapse'],.5,.04,False,True,False),
 ('UI_CONFIRM',['SW_UIConfirm'],.55,.04,False,True,False),
 ('UI_UPGRADE',['SW_UIUpgrade'],.6,.04,False,True,False),
 ('UI_CANCEL',['SW_UICancel'],.5,.04,False,True,False),
 ('UI_DANGER',['SW_UIDanger'],.5,.04,False,True,False),
 ('BAIT_LAND_SAND',['SW_BaitLandSand'],.55,.15,True,False,False),
 ('CATCH_WHITE',['SW_CatchWhite'],.55,0,False,False,False),
 ('CATCH_GREEN',['SW_CatchGreen'],.6,0,False,False,False),
 ('CATCH_BLUE',['SW_CatchBlue'],.62,0,False,False,False),
 ('CATCH_PURPLE',['SW_CatchPurple'],.62,0,False,False,False),
 ('CATCH_GOLD',['SW_CatchGold'],.55,0,False,False,False),
 ('CATCH_RED',['SW_CatchRed'],.55,0,False,False,False),
 ('QTE_START',['SW_QTEStart'],.75,0,False,False,False),
 ('QTE_CLICK',['SW_QTEClick'],.55,.045,False,False,False),
 ('QTE_SUCCESS',['SW_QTESuccess'],.65,0,False,False,False),
 ('QTE_FAIL',['SW_QTEFail'],.6,0,False,False,False),
 ('SHARK_ARRIVAL',['SW_SharkArrival'],.55,2.,False,False,False),
]
sounds={}
for name,files,gain,interval,spatial,ui,ambience in entries:
    entry=unreal.HumanFishingSoundEntry()
    for key,value in dict(variants=[waves[f] for f in files],gain=gain,min_interval=interval,spatial=spatial,ui=ui,ambience=ambience).items():
        entry.set_editor_property(key,value)
    sounds[getattr(unreal.HumanFishingSFX,name)]=entry
asset=unreal.load_asset(folder+'/DA_AudioCatalog')
if not asset:
    factory=unreal.DataAssetFactory();factory.set_editor_property('data_asset_class',unreal.HumanFishingAudioCatalog)
    asset=tools.create_asset('DA_AudioCatalog',folder,unreal.HumanFishingAudioCatalog,factory)
asset.set_editor_property('sounds',sounds);unreal.EditorAssetLibrary.save_loaded_asset(asset)
blueprint=unreal.load_asset('/Game/HumanFishing/Fishing/BP_ShoreFishing')
description=unreal.HumanFishingEditorLibrary.describe_blueprint(blueprint)
Path('/private/tmp/humanfishing-fishing-graphs.json').write_text(description)
assert unreal.HumanFishingEditorLibrary.patch_fishing_audio(blueprint),'Fishing audio hook patch failed'
unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
for graph in json.loads(description):
    for node in graph['nodes']:
        if node['title']=='Set Phase':
            phase=next((pin['default'] for pin in node['pins'] if pin['name']=='Phase'),'?')
            unreal.log('HF_AUDIO_PHASE '+graph['graph']+' '+phase)
unreal.log('HF_AUDIO_READY '+str(len(sounds))+' events; '+str(len(waves))+' WAV assets')
