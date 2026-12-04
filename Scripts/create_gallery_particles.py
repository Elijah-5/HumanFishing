"""Author only the selected conservatory Niagara systems, with an audit dump."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
path='/Game/HumanFishing/Gallery/Particles'
assets=unreal.EditorAssetLibrary;ml=unreal.MaterialEditingLibrary
m=unreal.load_asset(path+'/M_GalleryParticle')
if not m:m=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_GalleryParticle',path,unreal.Material,unreal.MaterialFactoryNew())
ml.delete_all_material_expressions(m)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
ml.set_material_usage(m,unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES)
def node(kind,**props):
    n=ml.create_material_expression(m,kind)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def link(a,b,pin,out=''):assert ml.connect_material_expressions(a,out,b,pin)
def scalar(x):return node(unreal.MaterialExpressionConstant,r=x)
def mul(a,b):
    n=node(unreal.MaterialExpressionMultiply);link(a,n,'A');link(b,n,'B');return n
uv=node(unreal.MaterialExpressionTextureCoordinate)
center=node(unreal.MaterialExpressionConstant2Vector,r=.5,g=.5)
distance=node(unreal.MaterialExpressionDistance);link(uv,distance,'A');link(center,distance,'B')
radial=node(unreal.MaterialExpressionOneMinus);link(mul(distance,scalar(2)),radial,'')
clamp=node(unreal.MaterialExpressionClamp);link(radial,clamp,'')
soft=node(unreal.MaterialExpressionPower,const_exponent=2.5);link(clamp,soft,'Base')
delta=node(unreal.MaterialExpressionSubtract);link(uv,delta,'A');link(center,delta,'B')
absolute=node(unreal.MaterialExpressionAbs);link(delta,absolute,'')
rx=node(unreal.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False);link(absolute,rx,'')
ry=node(unreal.MaterialExpressionComponentMask,r=False,g=True,b=False,a=False);link(absolute,ry,'')
sumxy=node(unreal.MaterialExpressionAdd);link(rx,sumxy,'A');link(ry,sumxy,'B')
distance_star=node(unreal.MaterialExpressionAdd);link(mul(mul(rx,ry),scalar(24)),distance_star,'A');link(mul(sumxy,scalar(1.2)),distance_star,'B')
inverse=node(unreal.MaterialExpressionOneMinus);link(distance_star,inverse,'')
star_clamp=node(unreal.MaterialExpressionClamp);link(inverse,star_clamp,'')
star=node(unreal.MaterialExpressionPower,const_exponent=3.);link(star_clamp,star,'Base')
shape=node(unreal.MaterialExpressionMax);link(mul(soft,scalar(.35)),shape,'A');link(star,shape,'B')
particle=node(unreal.MaterialExpressionParticleColor)
ml.connect_material_property(mul(particle,scalar(2.4)),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
opacity=mul(shape,particle);link(particle,opacity,'B','A')
ml.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
ml.recompile_material(m);assets.save_loaded_asset(m)
report=unreal.HumanFishingEditorLibrary.create_gallery_particles()
assert not report.startswith('ERROR'),report
(root/'Saved/Gallery/particle-authoring.txt').write_text(report)
unreal.log('HF_GALLERY_PARTICLES_AUTHORED')
