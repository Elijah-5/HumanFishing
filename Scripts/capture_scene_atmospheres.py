"""Actual fixed-camera evidence for all outdoor concepts, including low reef views."""
from pathlib import Path
import os
import unreal
project=Path(unreal.Paths.project_dir()).resolve()
source=(project/'Scripts/capture_environment_polish.py').read_text()
start=source.index('views = [');end=source.index("state = ",start)
views=[
 ('L_ShorePrototype','ShoreOverview',(-1500,-1650,900),(1170,0,120),72),
 ('L_ShorePrototype','ShorePromenade',(-350,-950,260),(1620,200,180),72),
 ('L_ScenicCove','CoveOverview',(-2700,-3800,1500),(1250,0,120),72),
 ('L_ScenicCove','CovePromenade',(-500,-1500,380),(1420,250,150),72),
 ('L_MoonlitRuins','RuinsOverview',(-1700,-3600,1300),(2500,0,120),72),
 ('L_MoonlitRuins','RuinsArcade',(800,-2200,280),(2760,-700,160),68),
 ('L_DeepOcean','DeepOverview',(2300,-2400,-380),(0,250,-1270),80),
 ('L_DeepOcean','DeepMarket',(1450,-800,-620),(350,0,-1050),72),
 ('L_DeepOcean','DeepReefSide',(1300,-1200,-1600),(2050,450,-1470),72),
 ('L_DeepOcean','DeepWreck',(400,-2350,-1100),(-1250,-1120,-1550),72),
 ('L_DeepOcean','MoonGateway',(0,1350,-650),(0,2700,-880),68)]
view_filter=os.environ.get('HF_ART_VIEW')
if view_filter:
    views=[v for v in views if v[1]==view_filter]
    assert views, 'Unknown HF_ART_VIEW: '+view_filter
source=source[:start]+'views = '+repr(views)+'\n'+source[end:]
source=source.replace("/'EnvironmentPolish/Captures'","/'EnvironmentPolish/AtmosphereCaptures'")
exec(compile(source,str(project/'Scripts/capture_environment_polish.py'),'exec'),globals())
