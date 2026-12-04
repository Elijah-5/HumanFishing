# Tide Oracle — model review

The current design direction is the [simplified concept](tide-oracle-simplified-design.md).
The model studies below belong to the previous, more detailed design.

The adult Tide Oracle is rebuilt against the approved illustration. This is a
source-art review asset; its anatomy rig still needs retargeting to the game's
visitor animation skeleton after visual approval. It has not replaced the
packaged game's character.

## References

The [approved illustration](../SourceArt/MoonlitRuins/Concepts/T_TideOracle_ConceptV1.png)
defines the identity, costume and palette. Separate orthographic references fix
the [front](../SourceArt/MoonlitRuins/Concepts/Oracle_Reference_Front.png),
[side](../SourceArt/MoonlitRuins/Concepts/Oracle_Reference_Side.png) and
[back](../SourceArt/MoonlitRuins/Concepts/Oracle_Reference_Back.png).

These references, the frontal face guide and the ivory cloth albedo were made
with the built-in image-generation tool. Each complete prompt is saved beside
its PNG in `SourceArt/MoonlitRuins/Concepts/`. They are reference artwork, not
Blender renders.

## Actual model

- [Editable Blender file](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_ModelV6.blend), with packed textures and an editable concept pose.
- [FBX model](../SourceArt/MoonlitRuins/ReviewV6/SK_TideOracle_V6.fbx), with skinning, a single-frame review pose and embedded textures.
- [Three-quarter render](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_V6_ThreeQuarter.png).
- [Face](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_V6_Face.png), [front](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_V6_Front.png), [side](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_V6_Side.png) and [back](../SourceArt/MoonlitRuins/ReviewV6/TideOracle_V6_Back.png) renders.

All `TideOracle_V6_*` images are native Blender renders from one frozen saved model at frame 1. `review-version.json` records the same model hash for every view. This fixed set replaces the intermediate previews that could update at different times during a render run.

The front face uses 384 triangles and a projected painted diffuse texture for
the approved almond eyes, brows and friendly smile. There are no separate
protruding eyeballs. The body receives the greater geometry budget, with
sculpted pectorals, shoulders, arms and thighs.

The 2048×2048 sRGB body map includes continuous white tide tattoos and soft
anatomy-aligned muscle highlights and shadows. Those painted tones emphasize
the lower pectoral crease, upper arms, obliques and quadriceps while keeping the
matte faceted skin style. They are evaluated in rest-space anatomy and stored
in UV space so they follow the skin when posed.

The costume uses opaque front/rear ivory panels, a continuous shoulder mantle,
layered rear cape, teal sash/cords, brass fasteners, leather wristguards and
fitted sandals. The crescent staff is attached to the posed hand. White body
marks and mantle embroidery use actual texture maps.

## Checks and reproduction

The small asset check validates finite geometry, skin weights, sRGB albedo
settings, packed texture availability and FBX round-trip triangle counts and
posed bounds. Results are saved to
[`validation.json`](../SourceArt/MoonlitRuins/ReviewV6/validation.json).
The model's source/geometry record is
[`model-audit.json`](../SourceArt/MoonlitRuins/ReviewV6/model-audit.json).

With Blender 4.5 LTS:

```sh
blender --background --python Scripts/create_oracle_approved_model.py
blender --background --python Scripts/validate_oracle_model.py
blender --background --python Scripts/render_oracle_review_v6.py
```

Selected anatomy inputs are MakeHuman core assets under CC0; the original
license, source commit and hashes are retained in
`SourceArt/MoonlitRuins/CC0-MakeHuman/`. See the
[third-party notice](THIRD_PARTY_ASSETS.md#tide-oracle-anatomy-source--3-december-2026).

V6 checks passed: 21,110 total triangles, 384 front-face triangles, 6,562 body triangles, no unweighted body vertices, packed sRGB color maps, and equal FBX triangle counts. Maximum posed-bounds difference after FBX reimport was 0.48 mm. The packed Blender source is 8.70 MiB; the embedded-texture FBX is 10.45 MiB. The model remains a visual-review asset; animation retargeting and in-game validation are pending.
