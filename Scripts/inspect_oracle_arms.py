import bpy, statistics
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/MoonlitRuins/Final/TideOracle_Game.blend'))
body=bpy.data.objects['SK_TideOracle']
for side in [-1,1]:
 for lo,hi in [(1.,1.08),(1.08,1.16),(1.16,1.25),(1.25,1.34),(1.34,1.42)]:
  pts=[v.co for v in body.data.vertices if v.co.x*side>.23 and lo<v.co.z<hi]
  if pts:print('ARM',side,lo,hi,'median',[statistics.median(p[i] for p in pts) for i in range(3)],'x',[min(p.x for p in pts),max(p.x for p in pts)],'y',[min(p.y for p in pts),max(p.y for p in pts)],flush=True)
staff=bpy.data.objects['TideOracle_RigidStaff']
pts=[v.co for v in staff.data.vertices if 1.04<v.co.z<1.21]
print('STAFF_HAND',[[min(p[i] for p in pts),max(p[i] for p in pts)] for i in range(3)],flush=True)
