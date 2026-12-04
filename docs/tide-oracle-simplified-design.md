# Tide Oracle — simplified design

Current stage: **simplified model review**. The new direction comprehensively
simplifies the character to fit the existing game's broad, matte low-poly forms.

![Simplified Tide Oracle concept](../SourceArt/MoonlitRuins/Concepts/T_TideOracle_SimplifiedConceptV1.png)

The clearly adult young Oracle retains brown skin, an athletic silhouette,
ivory ceremonial cloth, a teal sash, white tide marks and a crescent staff.

- Hair becomes a connected mass with a small number of broad swept sections.
- Facial features use simple eyes, a small nose and a friendly mouth line.
- Chest, shoulders and thighs read through a few large planes.
- One short mantle, straight front/rear panels and a plain sash define clothing.
- White marks use short cheek stripes and one tide curve per upper arm.
- The staff has a straight shaft and one solid crescent; sandals and wrist wraps
  use simple broad straps.

Future modeling follows complete three-dimensional forms. Inspect an untextured
head from front, side, rear and a turntable before refining its surface colors.
Use this simplified design's level of detail consistently across the whole model.

The concept was generated with the **built-in image-generation tool**, using the
earlier Oracle concept for identity and the existing Farmer portrait for style
and complexity. The full [prompt](../SourceArt/MoonlitRuins/Concepts/T_TideOracle_SimplifiedConceptV1.prompt.txt)
and [image metadata](../SourceArt/MoonlitRuins/Concepts/T_TideOracle_SimplifiedConceptV1.json)
are stored beside the image.

## Simplified model V1

The model uses a complete closed faceted head, an integrated small nose, simple
UV-painted facial marks and six solid hair chunks rooted in a fitted cap. The
character does not use the concept image as an extruded mesh or a face decal.
The crescent pin is fitted to the actual hair surface. Costume and staff retain
the simplified concept's broad shapes and plain materials.

- [Blender source, with packed textures](../SourceArt/MoonlitRuins/SimplifiedModelV1/TideOracle_SimpleV1.blend).
- [Skinned FBX](../SourceArt/MoonlitRuins/SimplifiedModelV1/SK_TideOracle_SimpleV1.fbx).
- [Full view](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_ThreeQuarter.png), [front](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_Front.png), [side](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_Side.png), [back](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_Back.png).
- [Head detail](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_Head.png), [head profile](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_HeadSide.png), [untextured head](../SourceArt/MoonlitRuins/SimplifiedModelV1/SimpleV1_ClayHead.png).

The complete character has **3,417 triangles**: 252 in the head and 226 in the
cap/six hair chunks. The packed Blender file is about 306 KiB. The body anatomy
is derived from the credited CC0 MakeHuman assets, reduced to 1,955 triangles.

All previews come from the same saved model and frame. The
[model record](../SourceArt/MoonlitRuins/SimplifiedModelV1/model-review.json)
stores their common model hash. The
[minimal check](../SourceArt/MoonlitRuins/SimplifiedModelV1/validation.json)
passed: finite geometry, no unweighted vertices, packed sRGB face/body maps,
matching FBX triangle counts and less than 1 mm posed-bounds difference after
FBX reimport. This source-art model has not yet replaced the in-game visitor.

Rebuild with Blender 4.5 LTS:

```sh
blender --background --python Scripts/build_simplified_oracle.py
blender --background --python Scripts/render_simple_oracle_head_side.py
blender --background --python Scripts/validate_simplified_oracle.py
```
