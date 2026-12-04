#!/usr/bin/env python3
"""UE 5.2 automation and cook checks. Reports stay under Saved/Validation."""
import argparse, os, subprocess, shutil
from pathlib import Path

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('check',choices=['tests','blueprints','cook','standalone','smoke'])
    parser.add_argument('--filter',default='HumanFishing',help='Automation test name or prefix (tests only).')
    parser.add_argument('--packaged',action='store_true',help='Use the cooked Mac app for a short visual check.')
    parser.add_argument('--width',type=int,default=1280)
    parser.add_argument('--height',type=int,default=720)
    parser.add_argument('--fullscreen',action='store_true',help='Check the packaged/native fullscreen viewport.')
    parser.add_argument('--readme-capture',action='store_true',help='Capture real gameplay frames during the short smoke fixture.')
    parser.add_argument('--audio',action='store_true',help='Enable audio output and audio lifecycle assertions during smoke.')
    parser.add_argument('--moon',action='store_true',help='Run the short Moonlit Ruins / expanded Cove fixture.')
    parser.add_argument('--drag',action='store_true',help='Real Slate drag sale/discard checks with an isolated profile.')
    parser.add_argument('--line',action='store_true',help='Short line-tier, shop and save/continue validation.')
    parser.add_argument('--gallery',action='store_true',help='Focused gallery storage, expanded shore and touchpad-input smoke.')
    parser.add_argument('--onboarding',action='store_true',help='Contextual tutorial, real teaching capture and successful/failed shark-arrival checks.')
    parser.add_argument('--net',action='store_true',help='Merged Net deployment, two-person capture and touchpad regression.')
    parser.add_argument('--population',action='store_true',help='Observe real arrivals on Shore, Cove and Ruins with an isolated profile.')
    parser.add_argument('--environment',action='store_true',help='Inspect gallery foundations, clear aisle and lighting at 0/1/12 berths.')
    parser.add_argument('--doctor',action='store_true',help='Doctor model, cape/held-prop animation and legacy catch save/continue check.')
    parser.add_argument('--doctor-encounter',action='store_true',help='Two-stage Doctor, real line budget, Net promotion and saved outfits.')
    parser.add_argument('--doctor-review',action='store_true',help='Capture actual second-outfit front/side/back/face views before packaging.')
    parser.add_argument('--doctor-motion',action='store_true',help='Only review second-outfit motion and joint invariants; skip encounter/economy tests.')
    parser.add_argument('--update',action='store_true',help='Focused entrance, persistent shark, mouse-QTE and audio smoke.')
    parser.add_argument('--motion',action='store_true',help='Short cast-distance and visitor animation review.')
    parser.add_argument('--record-motion',action='store_true',help="Record the Oracle animation clips in close-up.")
    args=parser.parse_args()
    if args.doctor_motion:
        if args.doctor_review:parser.error('--doctor-motion cannot be combined with --doctor-review')
        args.doctor_review=True
    if args.doctor_review and (args.check!='smoke' or any([args.doctor_encounter,args.doctor,args.environment,args.net,args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding,args.population])):parser.error('--doctor-review requires smoke without another fixture')
    if args.doctor_encounter and (args.check!='smoke' or any([args.doctor,args.environment,args.net,args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding,args.population])):parser.error('--doctor-encounter requires smoke without another fixture')
    if args.doctor and (args.check!='smoke' or any([args.environment,args.net,args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding,args.population])):parser.error('--doctor requires smoke without another fixture')
    if args.environment and (args.check!='smoke' or any([args.net,args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding,args.population])):parser.error('--environment requires smoke without another fixture')
    if args.population and (args.check!='smoke' or any([args.net,args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding])):parser.error('--population requires smoke without another fixture')
    if args.net and (args.check!='smoke' or any([args.gallery,args.update,args.moon,args.drag,args.line,args.motion,args.onboarding])):parser.error('--net requires smoke without another fixture')
    if args.onboarding and (args.check!='smoke' or args.gallery or args.update or args.moon or args.drag or args.line or args.motion):parser.error('--onboarding requires smoke without another fixture')
    if args.gallery and (args.check!='smoke' or args.moon or args.drag or args.line or args.motion or args.update):parser.error('--gallery requires smoke without other fixtures')
    if args.update and (args.check!='smoke' or args.moon or args.drag or args.line or args.motion):parser.error('--update requires smoke without other fixtures')
    if args.record_motion and not args.motion:parser.error('--record-motion requires --motion')
    if args.motion and (args.check!='smoke' or args.moon or args.drag or args.line):parser.error('--motion requires smoke without other fixtures')
    if args.packaged and args.check not in ('standalone','smoke'):parser.error('--packaged requires smoke or standalone')
    if args.readme_capture and args.check!='smoke':parser.error('--readme-capture requires smoke')
    if args.audio and args.check!='smoke':parser.error('--audio requires smoke')
    if args.moon and args.check!='smoke':parser.error('--moon requires smoke')
    if args.drag and (args.check!='smoke' or args.moon):parser.error('--drag requires smoke without --moon')
    if args.line and (args.check!='smoke' or args.moon or args.drag):parser.error('--line requires smoke without --moon/--drag')
    project=Path(__file__).resolve().parents[1]
    engine=Path(os.environ.get('UE_ROOT','/Users/Shared/Epic Games/UE_5.2'))/'Engine'
    output=project/'Saved/Validation';output.mkdir(parents=True,exist_ok=True)
    log=output/((args.check if args.check!='tests' or args.filter=='HumanFishing' else 'tests-'+args.filter.replace('.','-'))+'.log')
    result_name='SmokeResult.txt' if args.check=='smoke' else 'StandaloneResult.txt'
    if args.check in ('standalone','smoke'):
        if args.doctor or args.doctor_encounter or args.doctor_review:
            for frames in [output/'Images/DoctorFrames',Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/Images/DoctorFrames')]:
                if frames.exists():shutil.rmtree(frames)
        for old in [output/result_name,Path('/private/tmp/humanfishing-validation-profile/Saved/Validation')/result_name]:
            old.unlink(missing_ok=True)
    command=[str(engine/'Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor'),str(project/'HumanFishing.uproject'),
             '-unattended','-nop4','-nosplash','-nosound','-NullRHI','-abslog='+str(log)]
    if args.packaged:
        command[0]=str(project/'Build/Mac-Walkthrough/HumanFishing.app/Contents/MacOS/HumanFishing')
        command.remove(str(project/'HumanFishing.uproject'))
    if args.check in ('standalone','smoke'):
        command.remove('-NullRHI')
        if args.audio:command.remove('-nosound');command+=['-HFAudio']
        command+=['/Game/HumanFishing/Maps/L_SaveMenu','-game','-RenderOffscreen','-Fullscreen' if args.fullscreen else '-Windowed','-ForceRes','-ResX='+str(args.width),'-ResY='+str(args.height),
                  '-HFValidation','-UserDir=/private/tmp/humanfishing-validation-profile','-ExecCmds=hf.validate']
        if args.check=='smoke':
            command.remove('/Game/HumanFishing/Maps/L_SaveMenu')
            command+=['/Game/HumanFishing/Maps/L_DeepOcean','-HFQuickSmoke']
        if args.readme_capture:
            frames=Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/ReadmeFrames')
            if frames.exists():shutil.rmtree(frames)
            command+=['-HFReadmeCapture']
        if args.onboarding:command+=['-HFOnboardingSmoke','-HFTutorialSmoke']
        if args.net:command+=['-HFNetSmoke']
        if args.population:command+=['-HFPopulationSmoke']
        if args.environment:command+=['-HFEnvironmentArt']
        if args.doctor:command+=['-HFDoctorSmoke']
        if args.doctor_encounter:command+=['-HFDoctorEncounterSmoke']
        if args.doctor_review:command+=['-HFDoctorMotion' if args.doctor_motion else '-HFDoctorReview']
        if args.onboarding or args.gallery:
            for clip in (['Cast'] if args.onboarding else ['Gallery']):
                frames=Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/TutorialFrames')/clip
                if frames.exists():shutil.rmtree(frames)
        if args.gallery:
            command+=['-HFGallerySmoke']
            if args.width<=1920:
                for frames in [output/'ReadmeFrames/pearl-conservatory',Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/ReadmeFrames/pearl-conservatory')]:
                    if frames.exists():shutil.rmtree(frames)
        if args.update:
            for frames in [output/'ReadmeFrames/click-qte',Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/ReadmeFrames/click-qte')]:
                if frames.exists():shutil.rmtree(frames)
            command+=['-HFGameplayUpdate']
        if args.moon:command+=['-HFMoonSmoke']
        if args.drag:command+=['-HFDragSmoke']
        if args.line:command+=['-HFLineSmoke']
        if args.motion:command+=['-HFMotionSmoke']
        if args.record_motion:
            frames=Path('/private/tmp/humanfishing-validation-profile/Saved/Validation/OracleMotionFrames')
            if frames.exists():shutil.rmtree(frames)
            prior=output/'OracleMotionFrames'
            if prior.exists():shutil.rmtree(prior)
            command+=['-HFRecordMotion']
    elif args.check=='tests':
        command+=['-ExecCmds=Automation RunTests '+args.filter,'-TestExit=Automation Test Queue Empty',
                  '-ReportExportPath='+str(output/('Automation' if args.filter=='HumanFishing' else 'FocusedAutomation'))]
    elif args.check=='blueprints':
        command+=['-run=CompileAllBlueprints','-ProjectOnly']
    else:
        command+=['-run=Cook','-TargetPlatform=Mac','-unversioned','-UTF8Output',
                  '-Map=/Game/HumanFishing/Maps/L_SaveMenu+/Game/HumanFishing/Maps/L_ShorePrototype+/Game/HumanFishing/Maps/L_DeepOcean+/Game/HumanFishing/Maps/L_ScenicCove+/Game/HumanFishing/Maps/L_MoonlitRuins']
    print('Validation log:',log,flush=True)
    result=subprocess.run(command,stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
    lines=log.read_text(errors='replace').splitlines()
    for line in lines:
        if any(s in line for s in ['Error:','Test Completed','Test Succeeded','Test Failed','Summary','Total Test','Warning/Error Summary','Success -','Failure -','Blueprints will be compiled','HF_STANDALONE','HF_CAPTURE']):
            print(line)
    if args.check=='tests':
        completed=[line for line in lines if 'Test Completed.' in line and ('Path={'+args.filter) in line]
        failed=[line for line in completed if 'Result={Success}' not in line]
        print(f'Project automation: {len(completed)-len(failed)}/{len(completed)} passed',flush=True)
        if not completed or failed:raise SystemExit(1)
    if args.check in ('standalone','smoke'):
        profile=Path('/private/tmp/humanfishing-validation-profile/Saved/Validation')
        if args.readme_capture and (output/'ReadmeFrames').exists():
            shutil.rmtree(output/'ReadmeFrames')
        if profile.exists():shutil.copytree(profile,output,dirs_exist_ok=True)
        result_file=output/result_name
        if not result_file.exists() or result_file.read_text()!='PASS':raise SystemExit(1)
    raise SystemExit(result.returncode)

if __name__=='__main__':main()
