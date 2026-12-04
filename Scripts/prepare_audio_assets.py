#!/usr/bin/env python3
"""Download selected CC0 sources outside the repo; prepare only used WAV files.

The optional preparation dependencies are isolated under /private/tmp.
"""
from pathlib import Path
import argparse, hashlib, http.cookiejar, json, subprocess, sys, urllib.request, zipfile

ROOT=Path(__file__).resolve().parents[1]
CACHE=Path('/private/tmp/humanfishing-audio-sources')
SOURCES={
 'interface':('Kenney','https://kenney.nl/assets/interface-sounds','https://kenney.nl/media/pages/assets/interface-sounds/fa43c1dd4d-1677589452/kenney_interface-sounds.zip'),
 'scifi':('Kenney','https://kenney.nl/assets/sci-fi-sounds','https://kenney.nl/media/pages/assets/sci-fi-sounds/6b296f9ecf-1677589334/kenney_sci-fi-sounds.zip'),
 'water':('rubberduck','https://opengameart.org/content/40-cc0-water-splash-slime-sfx','https://opengameart.org/sites/default/files/water-splash-slime-sfx.zip'),
 'waves':('jasinski; submitted by qubodup','https://opengameart.org/node/11174','https://opengameart.org/sites/default/files/wave_01_cc0-18363__jasinski__alkaibeach.flac'),
 'impact':('Kenney','https://kenney.nl/assets/impact-sounds','https://kenney.nl/assets/impact-sounds/kenney_impact-sounds.zip'),
 'jingles':('Kenney','https://kenney.nl/assets/music-jingles','https://kenney.nl/assets/music-jingles/kenney_music-jingles.zip'),
 'casino':('Kenney','https://kenney.nl/assets/casino-audio','https://kenney.nl/assets/casino-audio/kenney_casino-audio.zip'),
}

def download(verbose=False):
    opener=urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
    opener.addheaders=[('User-Agent','Mozilla/5.0'),('Accept','*/*')]
    for key,(_,_,url) in SOURCES.items():
        folder=CACHE/key; folder.mkdir(parents=True,exist_ok=True)
        archive=folder/url.rsplit('/',1)[-1]
        if not archive.exists() or (archive.suffix=='.zip' and not zipfile.is_zipfile(archive)):
            if key in ('interface','scifi','impact','jingles','casino'):
                # Kenney's official free-download flow now issues signed links.
                page=opener.open(SOURCES[key][1],timeout=30).read().decode()
                import re
                identifier=re.search(r"data-download-id=['\"]([^'\"]+)",page).group(1)
                request=urllib.request.Request('https://kenney.nl/download-link/'+identifier,headers={'Referer':SOURCES[key][1],'Accept':'application/json'})
                signed=json.loads(opener.open(request,timeout=30).read())
                url=signed['url']
            request=urllib.request.Request(url,headers={'User-Agent':'HumanFishing course project / CC0 asset preparation'})
            with urllib.request.urlopen(request,timeout=90) as response: archive.write_bytes(response.read())
        if archive.suffix=='.zip':
            with zipfile.ZipFile(archive) as z:
                for member in z.infolist():
                    if not member.is_dir() and '..' not in Path(member.filename).parts:z.extract(member,folder)
        files=[p.name for p in folder.rglob('*') if p.suffix.lower() in ('.ogg','.wav','.flac')]
        print(key+': '+(', '.join(sorted(files)) if verbose and key in ('impact','jingles') else str(len(files))+' source files cached'),flush=True)

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--download-only',action='store_true');args=parser.parse_args()
    download(args.download_only)
    if args.download_only:return
    dependencies=Path('/private/tmp/humanfishing-audio-python');sys.path.insert(0,str(dependencies))
    try:import numpy as np;import soundfile as sf
    except ImportError:
        subprocess.run([sys.executable,'-m','pip','install','--target',str(dependencies),'numpy','soundfile'],check=True)
        import importlib;importlib.invalidate_caches()
        import numpy as np
        import soundfile as sf
    prepare(np,sf)

def prepare(np,sf):
    rate=44100; output=ROOT/'SourceArt/Audio';output.mkdir(parents=True,exist_ok=True)
    provenance={}; selected={}
    def read(pack,name,pitch=1.,seconds=None):
        path=next((CACHE/pack).rglob(name));data,hz=sf.read(path,always_2d=True,dtype='float32')
        data=data.mean(axis=1)
        # Linear resampling is sufficient for short stylized effects; output is PCM16.
        positions=np.arange(0,len(data),hz/rate*pitch)
        data=np.interp(positions,np.arange(len(data)),data).astype('float32')
        if seconds:data=data[:int(seconds*rate)]
        provenance.setdefault(pack,{})[name]=hashlib.sha256(path.read_bytes()).hexdigest()
        selected[(pack,name)]=path
        return data
    def fade(data,seconds=.012):
        n=min(int(seconds*rate),len(data)//2)
        if n:data=data.copy();data[:n]*=np.linspace(0,1,n);data[-n:]*=np.linspace(1,0,n)
        return data
    def mix(*layers):
        out=np.zeros(max(len(data) for data,gain,delay in layers)+int(max(delay for _,_,delay in layers)*rate),dtype='float32')
        for data,gain,delay in layers:
            start=int(delay*rate);out[start:start+len(data)]+=data*gain
        return out
    def loop(data):
        # Overlap the end onto the beginning and rotate the splice to make a periodic loop.
        n=min(int(.15*rate),len(data)//8);a=np.linspace(0,1,n)
        return np.concatenate([data[-n:]*(1-a)+data[:n]*a,data[n:-n]])
    def lowpass(data,cutoff):
        spectrum=np.fft.rfft(data);frequency=np.fft.rfftfreq(len(data),1/rate)
        spectrum*=1/(1+(frequency/cutoff)**4)
        return np.fft.irfft(spectrum,n=len(data)).astype('float32')
    specs={
        'SW_BaitSwitch':('interface','switch_003.ogg',1.,.4),
        'SW_Cast':('interface','scratch_003.ogg',.8,.6),
        'SW_SplashA':('water','splash_03.ogg',1.,1.2),
        'SW_SplashB':('water','splash_05.ogg',1.,1.2),
        'SW_HookReady':('interface','glass_001.ogg',1.2,.7),
        'SW_Hook':('interface','pluck_001.ogg',.85,.5),
        'SW_Tension':('interface','scratch_005.ogg',1.2,.5),
        'SW_LineBreak':('interface','pluck_002.ogg',.65,.7),
        'SW_Retrieve':('water','bubble_02.ogg',1.,.6),
        'SW_Catch':('interface','confirmation_002.ogg',1.,1.),
        'SW_Fizzle':('water','bubble_03.ogg',.8,.7),
        'SW_SharkAlert':('interface','bong_001.ogg',.65,1.2),
        'SW_Hurt':('water','slime_04.ogg',.75,.8),
        'SW_Respawn':('interface','maximize_001.ogg',.8,1.),
        'SW_WaterExit':('water','splash_12.ogg',1.1,1.),
        'SW_Travel':('scifi','forceField_002.ogg',.85,1.2),
    }
    records=[]
    def write(name,data,looping=False,stereo=False,peak_level=.65):
        data=loop(data) if looping else fade(data)
        peak=max(float(np.max(np.abs(data))),.001);data=data/peak*peak_level
        if stereo:data=np.column_stack([data,data])
        sf.write(output/(name+'.wav'),data,rate,subtype='PCM_16')
        records.append(dict(name=name,duration=round(len(data)/rate,3),loop=looping,channels=2 if stereo else 1,peak=peak_level))
    for name,(pack,file,pitch,duration) in specs.items():write(name,read(pack,file,pitch,duration))
    click=read('interface','click_004.ogg',.8,.07)
    reel=mix(*[(click,.7,i*.075) for i in range(8)])
    # A regularly spaced ratchet is already periodic; avoid a seam fade removing a tick.
    reel=np.pad(reel,(0,max(0,int(.6*rate)-len(reel))))[:int(.6*rate)]
    write('SW_Reel',reel,True)
    water=read('water','loop_water_02.ogg',.9,10)
    bubbles=read('water','loop_bubbles_02.ogg',.8,10)
    write('SW_Sprint',lowpass(water[:int(2*rate)],1800),True)
    under=lowpass(mix((water,.55,0),(bubbles,.18,0)),900)
    write('SW_Underwater',under,True,True)
    write('SW_Beach',read('waves','wave_01_cc0-18363__jasinski__alkaibeach.flac',1.,12),True,True)
    fire=read('scifi','laserSmall_002.ogg',.8,.65)
    pop=read('water','bubble_01.ogg',.9,.6)
    write('SW_JellyFire',mix((fire,.45,0),(pop,.7,0)))
    write('SW_VioletFire',mix((read('scifi','laserLarge_002.ogg',.7,.8),.45,0),(pop,.6,.03)))
    impact=read('scifi','explosionCrunch_000.ogg',1.,1.1)
    splash=read('water','splash_03.ogg',.8,1.2)
    write('SW_JellyHit',mix((impact,.35,0),(splash,.65,0)))
    write('SW_VioletHit',mix((impact,.55,0),(read('scifi','lowFrequency_explosion_000.ogg',.8,1.5),.55,0),(splash,.6,.04)))
    def note(pitch=1.,duration=.09):return lowpass(read('interface','glass_001.ogg',pitch,duration),2500)
    def phrase(pitches,spacing=.07,duration=.12):
        return mix(*[(note(p,duration),1.,i*spacing) for i,p in enumerate(pitches)])
    pop=lowpass(read('water','bubble_02.ogg',1.1,.09),2500)
    wood=lowpass(read('interface','pluck_001.ogg',.8,.15),2500)
    write('SW_Open',lowpass(mix((pop,.25,0),(wood,.25,.025)),2500),peak_level=.35)
    write('SW_Close',lowpass(mix((pop,.25,0),(note(.75,.12),.12,.02)),2500),peak_level=.35)
    write('SW_Select',pop,peak_level=.30)
    write('SW_UIIncrement',note(1.1,.055),peak_level=.28)
    write('SW_UIDecrement',note(.9,.055),peak_level=.28)
    write('SW_UIExpand',mix((pop,.5,0),(note(1.25,.07),.2,.025)),peak_level=.30)
    write('SW_UICollapse',mix((pop,.5,0),(note(.8,.07),.2,.025)),peak_level=.30)
    write('SW_UIConfirm',phrase([1.,1.26],.065,.12),peak_level=.38)
    coin=lowpass(read('casino','chips-collide-1.ogg',1.25,.24),3400)
    write('SW_UIUpgrade',mix((coin,.65,0),(phrase([1.,1.26,1.5],.07,.15),.45,.04)),peak_level=.42)
    write('SW_UICancel',note(.8,.09),peak_level=.30)
    write('SW_UIDanger',lowpass(mix((wood,.6,0),(note(.65,.12),.25,.025)),2000),peak_level=.35)
    write('SW_Purchase',mix((coin,.7,0),(phrase([1.26,1.],.07,.13),.35,.025)),peak_level=.38)
    write('SW_Sell',mix((coin,.7,0),(phrase([1.25,1.5],.07,.12),.4,.03)),peak_level=.38)
    write('SW_Denied',phrase([.9,.75],.075,.12),peak_level=.32)
    write('SW_BaitLandSand',lowpass(mix((read('impact','footstep_snow_000.ogg',1.1,.25),.25,0),
        (read('impact','impactSoft_medium_000.ogg',.9,.22),.18,0)),3400),peak_level=.45)
    write('SW_CatchWhite',phrase([1.],duration=.15),peak_level=.35)
    write('SW_CatchGreen',phrase([1.,1.26],.10,.15),peak_level=.35)
    write('SW_CatchBlue',phrase([1.,1.26,1.5],.14,.17),peak_level=.38)
    write('SW_CatchPurple',phrase([1.,1.26,1.5,2.],.20,.2),peak_level=.40)
    def chime(midi,duration=.3):
        t=np.arange(int(duration*rate))/rate;frequency=440.*2**((midi-69)/12)
        wave=(np.sin(2*np.pi*frequency*t)+.23*np.sin(2*np.pi*frequency*2*t)+.08*np.sin(2*np.pi*frequency*3*t))
        envelope=(1-np.exp(-t*140))*np.exp(-t*4/max(duration,.1))
        return fade((wave*envelope).astype('float32'),.015)
    def victory(red=False):
        notes=[72,76,79,84,86,88,91] if red else [72,76,79,84]
        times=[0,.23,.46,.75,1.,1.25,1.6] if red else [0,.23,.46,.75]
        layers=[(chime(n,.45),.65,t) for n,t in zip(notes,times)]
        ending=2.1 if red else 1.2;length=1.9 if red else .9
        layers.extend((chime(n,length),.35,ending) for n in ([72,76,79,84] if red else [72,76,79]))
        return mix(*layers)
    write('SW_CatchGold',victory(),peak_level=.45)
    write('SW_CatchRed',victory(True),peak_level=.48)
    write('SW_QTEStart',mix((chime(79,.24),.6,0),(chime(84,.28),.65,.13)),peak_level=.45)
    write('SW_QTEClick',chime(84,.075),peak_level=.24)
    write('SW_QTESuccess',mix(*[(chime(n,.22),.55,i*.085) for i,n in enumerate([72,76,79])]),peak_level=.40)
    write('SW_QTEFail',mix((chime(60,.2),.5,0),(chime(57,.24),.45,.15)),peak_level=.33)
    write('SW_SharkArrival',mix((chime(67,.35),.4,0),(chime(72,.35),.4,.25)),peak_level=.32)
    # Archive just the chosen reimport inputs, with their original names and license files.
    originals=output/'Originals'
    for (pack,name),path in selected.items():
        dest=originals/pack/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(path.read_bytes())
    keep={originals/pack/name for pack,name in selected}
    for old in originals.rglob('*'):
        if old.is_file() and old.suffix.lower() in ('.ogg','.flac','.wav') and old not in keep:old.unlink()
    licenses=output/'Licenses';licenses.mkdir(exist_ok=True)
    for pack,(author,page,_) in SOURCES.items():
        (licenses/(pack+'.txt')).write_text(f'{author}\n{page}\nLicense: CC0 1.0\nhttps://creativecommons.org/publicdomain/zero/1.0/\n')
        for original in (CACHE/pack).glob('License.txt'):
            (licenses/(pack+'-original.txt')).write_bytes(original.read_bytes())
    recipes={name:dict(inputs=[dict(pack=pack,file=file,pitch=pitch)],processing='trim, resample to 44.1 kHz, edge fades, peak -3.7 dBFS')
             for name,(pack,file,pitch,_) in specs.items()}
    composite={
        'SW_Reel':([('interface','click_004.ogg')],'8 ratchet ticks, 75ms spacing, crossfaded loop'),
        'SW_Sprint':([('water','loop_water_02.ogg')],'0.9x pitch, 1800Hz lowpass, loop'),
        'SW_Underwater':([('water','loop_water_02.ogg'),('water','loop_bubbles_02.ogg')],'0.9x/0.8x pitch, water+bubbles mix, 900Hz lowpass, loop'),
        'SW_Beach':([('waves','wave_01_cc0-18363__jasinski__alkaibeach.flac')],'trim, crossfaded loop, dual mono ambience'),
        'SW_JellyFire':([('scifi','laserSmall_002.ogg'),('water','bubble_01.ogg')],'0.8x/0.9x pitch, wet/electric mix'),
        'SW_VioletFire':([('scifi','laserLarge_002.ogg'),('water','bubble_01.ogg')],'0.7x/0.9x pitch, layered bubble delay 30ms'),
        'SW_JellyHit':([('scifi','explosionCrunch_000.ogg'),('water','splash_03.ogg')],'electric impact/water mix'),
        'SW_VioletHit':([('scifi','explosionCrunch_000.ogg'),('scifi','lowFrequency_explosion_000.ogg'),('water','splash_03.ogg')],'three-layer nova with 40ms splash delay and 1.5s low tail'),
    }
    for name,(files,processing) in composite.items():recipes[name]=dict(inputs=[dict(pack=p,file=f) for p,f in files],processing=processing)
    for name in ['SW_Open','SW_Close','SW_Select','SW_Purchase','SW_Sell','SW_Denied',
                 'SW_UIIncrement','SW_UIDecrement','SW_UIExpand','SW_UICollapse','SW_UIConfirm','SW_UIUpgrade','SW_UICancel','SW_UIDanger',
                 'SW_CatchWhite','SW_CatchGreen','SW_CatchBlue','SW_CatchPurple']:
        inputs=[]
        if name in ['SW_Open','SW_Close','SW_Select','SW_UIExpand','SW_UICollapse']:inputs.append(dict(pack='water',file='bubble_02.ogg'))
        if name in ['SW_Purchase','SW_Sell','SW_UIUpgrade']:inputs.append(dict(pack='casino',file='chips-collide-1.ogg'))
        if name not in ['SW_Open','SW_Select']:inputs.append(dict(pack='interface',file='glass_001.ogg'))
        if name in ['SW_Open','SW_UIDanger']:inputs.append(dict(pack='interface',file='pluck_001.ogg'))
        recipes[name]=dict(inputs=inputs,processing='pitched CC0 samples, 2.5kHz lowpass (danger 2kHz), short fades and reduced peaks; per-action melody')
    recipes['SW_BaitLandSand']=dict(inputs=[dict(pack='impact',file=f) for f in ['footstep_snow_000.ogg','impactSoft_medium_000.ogg']],processing='light granular/soft-ground mix, 3.4kHz lowpass, trimmed tail')
    for name in ['SW_CatchGold','SW_CatchRed','SW_QTEStart','SW_QTEClick','SW_QTESuccess','SW_QTEFail','SW_SharkArrival']:
        recipes[name]=dict(inputs=[],processing='Original procedural chimes; rising C-major victory phrases / semantic QTE and distant-arrival cues; short edge fades and soft peaks',license='Project-generated synthesis')
    for record in records:record.update(recipes[record['name']])
    result=dict(sample_rate=rate,license='CC0-1.0 external samples; project-generated synthesis',sources={key:dict(author=value[0],url=value[1],files=provenance.get(key,{})) for key,value in SOURCES.items()},sounds=records)
    (output/'manifest.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Prepared',len(records),'sounds;',round(sum(p.stat().st_size for p in output.glob('*.wav'))/1048576,2),'MiB PCM',flush=True)

if __name__=='__main__':main()
