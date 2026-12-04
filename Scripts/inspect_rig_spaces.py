import bpy,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];report={}
for key,path in [('source',ROOT/'SourceArt/OriginalImports/Assets/Humans/BeachCharacter.fbx'),('canonical',ROOT/'Saved/MoonSources/VisitorBase.fbx'),('final',ROOT/'SourceArt/MoonlitRuins/Final/SK_TideOracle.fbx')]:
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=str(path));r=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
 report[key]=dict(world=[list(row) for row in r.matrix_world],bones={b.name:dict(head=list(b.head_local),matrix=[list(row) for row in b.matrix_local]) for b in r.data.bones if b.name.replace('.','_') in ['Root','Hips','Chest','Head','UpperArm_L','UpperLeg_L']})
(ROOT/'Saved/MoonSources/rig-spaces.json').write_text(json.dumps(report,indent=2));print('HF_RIG_SPACES',json.dumps(report),flush=True)
for key,path in [('ue_original',ROOT/'Saved/MoonSources/VisitorBase.fbx'),('ue_oracle',ROOT/'Saved/VisitorMotion/RuntimeOracle.fbx')]:
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=str(path))
 r=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
 for wanted in ['UpperLeg_L','LowerLeg_L','Foot_L','UpperLeg_R','Foot_R']:
  b=next(b for b in r.data.bones if b.name.replace('.','_')==wanted)
  values=[]
  for m in meshes:
   g=next((g for g in m.vertex_groups if g.name.replace('.','_')==wanted),None)
   if not g:continue
   for v in m.data.vertices:
    w=sum(x.weight for x in v.groups if x.group==g.index)
    if w>0:values.append((m.matrix_world@v.co,w))
  total=sum(w for _,w in values)
  center=sum((p*w for p,w in values),__import__('mathutils').Vector())/total if total else None
  print('HF_BONE_BIND',key,wanted,'joint',list(r.matrix_world@b.head_local),'skin',list(center) if center else None,flush=True)
