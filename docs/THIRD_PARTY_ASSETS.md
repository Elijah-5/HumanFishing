# Third-party asset credits

Only the models used in the game are imported. Reimport sources live in
`SourceArt/Ocean`, outside cooked `Content`. Full downloaded packs stay outside
the repository. Existing visitor and player-fish credits remain in the README.

| Author / pack | Selected assets | License | Source |
| --- | --- | --- | --- |
| Quaternius — Animated Fish Pack | Shark, Fish1, Fish3 and their Swim animations | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Author's pack](https://quaternius.com/packs/animatedfish.html), [Shark](https://poly.pizza/m/sZR8AMLMz5) |
| Kenney — Pirate Kit 2.1 | Ship wreck, rowboat, barrel, crate, chest, three rocks, sandy rocks, grass plant, wooden structure/platform/roof | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Author's distribution](https://opengameart.org/content/pirate-kit) |
| MiniPoly — Coral Reef Set | Tube coral color variants | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Model](https://poly.pizza/m/74GL45Fvdh) |
| MiniPoly — Coral Reef Set3 | Branching coral variants | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | [Model](https://poly.pizza/m/UyswwdHFiL) |
| MiniPoly — Coral Reef Set5 | Reef coral variants | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | [Model](https://poly.pizza/m/AKpeJtOxNO) |
| MiniPoly — Coral Reef Set4 | Reef coral variants | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | [Model](https://poly.pizza/m/1mE2eYsGFD) |
| MiniPoly — Coral Reef Set2 | Reef coral variants | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | [Model](https://poly.pizza/m/HdrPoAyuCJ) |
| MiniPoly — Coral Reef Set6 | Reef coral variants | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | [Model](https://poly.pizza/m/hOBkCGKjlo) |

MiniPoly's [Coral Reef Kit](https://poly.pizza/bundle/Coral-Reef-Kit-ghN8EmbYa6)
combines CC0 and attribution-licensed models; do not label the entire kit CC0.
The author palette textures are retained. Changes in this project: UE unit and
axis conversion, placement and scaling, matte material settings, and removing
emission. Swimming models use the author's supplied animation, played at a speed
appropriate to movement. No endorsement by the authors is implied.

The shark derivative adds a `Jaw` bone, a separated mouth seam, dark palate
surfaces and small low-poly eyes. The original source remains unchanged;
`Shark_Jaw.blend` and `Shark_Jaw.fbx` are the editable/exported derivative.
`Scripts/rig_shark_jaw.py` reproduces it with Blender 4.5 LTS. Its supplied swim
cycle is retained and a native animation graph layers jaw rotation on top.

Kenney Pirate Kit supplies the rocks as well as wreck and trading props, replacing
the proposed Nature Kit import so that another whole pack is unnecessary. The
gameplay floor and invisible collision boundaries remain simple primitives;
the visible underwater landmarks and reef decoration use the authored models.

The attribution notice is also staged beside the game as
`Content/HumanFishing/Credits/THIRD_PARTY_ASSETS.txt` via the packaging settings.

## Sound effects — added 2 December 2026

| Author / pack | Selected material | License | Source |
| --- | --- | --- | --- |
| Kenney — Interface Sounds | UI, trading and fishing cue samples | CC0 1.0 | [Pack](https://kenney.nl/assets/interface-sounds) |
| Kenney — Sci-fi Sounds | Jellyfish launches, electric impacts and low nova layer | CC0 1.0 | [Pack](https://kenney.nl/assets/sci-fi-sounds) |
| rubberduck — 40 Water / Splash / Slime SFX | Splashes, bubbles, water loops and wet impact layer | CC0 1.0 | [Pack](https://opengameart.org/content/40-cc0-water-splash-slime-sfx) |
| jasinski, submitted by qubodup — Beach Ocean Waves | `wave_01_cc0-18363__jasinski__alkaibeach.flac` | CC0 1.0 | [Recording](https://opengameart.org/node/11174) |
| Kenney — Impact Sounds | `footstep_snow_000`, `impactSoft_medium_000`, mixed into a light granular sand landing | CC0 1.0 | [Pack](https://kenney.nl/assets/impact-sounds) |
| Kenney — Music Jingles | Archived inputs for earlier gold/red cues; current celebrations use original procedural C-major synthesis | CC0 1.0 | [Pack](https://kenney.nl/assets/music-jingles) |

Changes: selection, trimming, resampling, pitch changes, filtering, layering,
normalization and loop splices. No endorsement by the original authors is implied.
See [audio notes](audio.md) and `SourceArt/Audio/manifest.json` for per-output recipes,
original file names and hashes. Selected original inputs and notices are retained;
whole downloaded packs are excluded from the repository.

## Moonlit Ruins — 3 December 2026

- **Kenney Castle Kit 2.0**, CC0 1.0: seven selected gate, pillar, wall,
  bridge, stair, tree and banner models. [Author's pack](https://kenney.nl/assets/castle-kit).
  Selected FBX inputs, palette and license are retained under
  `SourceArt/MoonlitRuins/Kenney`; complete downloads stay outside the project.
- **Kenney Casino Audio**, CC0 1.0: selected chip collision sound, filtered and
  layered into purchase, sale and upgrade cues.
  [Author's pack](https://kenney.nl/assets/casino-audio).
- **Quaternius humans**, CC0 1.0: existing Worker, AnimatedWoman and BusinessMan
  meshes/rigs form the Surveyor, Curator and Navigator derivatives. Added field
  equipment, shawl/skirt and naval coat/cap distinguish their silhouettes.
- **User-supplied Meshy moon warrior**: Tide Oracle uses
  `Meshy_AI_low_poly_moon_warrior_20261203_texture.zip`, supplied on 3 December.
  No CC0 license is claimed. Changes: UV-preserving reduction to 13,973 triangles,
  1024px albedo, fitted limb skinning, wrist-bound rigid staff and upper-limb IK.
  Source hash and processing details are in `Final/model-manifest.json`.

Final-model reference renders are produced with Blender. The shipped portraits
were subsequently illustrated with the built-in image-generation tool, at the
user's request, using the final models and existing game portraits as references.
Prompts, selected outputs and provenance are in `SourceArt/MoonlitRuins/PortraitsAI`.
Original gate props and scene layout were created for Human Fishing. The moon
key illustration was generated with the built-in image tool from the Cove key
style reference; its source image and full prompt are in `SourceArt/UI`. New
ascending victory phrases and QTE/arrival cues are project-generated procedural
chime synthesis; the external audio samples retain their CC0 notices.

## Archived Tide Oracle anatomy studies

Earlier, superseded Tide Oracle studies used selected official MakeHuman core assets:
`base.obj`, adult male / maximum-muscle shape targets, the default anatomical rig
and its skin weights. These core assets are **CC0 1.0**, separately from the
MakeHuman application source-code license. See the author's [asset license](https://www.makehumancommunity.org/about/license.html)
and the [official repository license](https://github.com/makehumancommunity/makehuman/blob/master/LICENSE.md).
Only the selected inputs are retained in `SourceArt/MoonlitRuins/CC0-MakeHuman/`
(approximately 3.9 MiB), with the original license notice. They are outside cooked
game content.
They are not used by the final supplied-Meshy Oracle or its portrait.

Changes: adult muscular shape blending, simplified faceted body topology,
replacement of the original head with a sparse anime-style head, original white
tide tattoo UV texture, original ivory ceremonial clothing and props, fitted
sandals, and a posed hand grip. The original anatomy does not supply the final
face, costume or character design. The approved concept and orthographic art
were generated with the built-in image-generation tool from the user's visual
direction. Prompts are stored next to the images under
`SourceArt/MoonlitRuins/Concepts/`. Actual model renders are rendered by Blender;
they are named `Oracle_ActualModel_*` to distinguish them from reference artwork.

## Pearl Conservatory — 3 December 2026

The approved gallery concept, orthographic sheets and shop icon were created
with the built-in image-generation tool. Exact prompts and source references
are retained in `SourceArt/Gallery/Concepts` and `SourceArt/UI/gallery-prompt.json`.
The user supplied Meshy Pearl Gate, Emerald Shrine and Pearl Shell Arch textured
high-poly archives plus matching low-poly FBX files. No CC0 license is claimed.
Full downloads remain outside the repository.

Changes: albedo and surface-property baking onto the original low-poly UVs;
1024px textures; metric scaling; separate simple collision; warm matte materials.
The bay's baked green window tint was removed from interior surfaces before
adding three independent clear glass panes. The low-poly topology is retained;
the hanging pearl is reduced and raised to clear the displayed person's face
and torso. Glass panes receive planar UVs. Small halo, sparkle and management-podium meshes are project
authored. Final derivatives and source hashes are in `SourceArt/Gallery/Final`.

## Contextual tutorial media and gallery particles — 3 December 2026

The three teaching movies are project gameplay recordings, sampled and composed
with macOS ImageIO/CoreGraphics. Their manifests and opaque atlases are in
`SourceArt/UI/Tutorial`; no third-party footage or external artwork is included.
The gallery recording adds a cursor ring from the recorded pointer coordinates.
README versions are GIFs; runtime versions are compressed texture atlases.

The eleven Niagara systems adapt Unreal Engine's built-in Fountain and
SimpleSpriteBurst templates. They ship as compiled UE effects under the same
engine terms as the project. The star-sprite material, orbit/color/count settings,
crown placement, lighting rig and deposit bloom are project-authored. No new
downloaded model, particle texture pack, audio sample or license dependency was
added for this update. Existing Meshy building/character source terms are unchanged.

## Coastal environment assembly — 4 December 2026

The user supplied Garden Pavilion, Azure Keystone Arch and Moonlit Archway
textured FBX archives. Original low-poly topology and UVs are preserved:
3,926 / 2,350 / 1,902 triangles (8,178 combined). No CC0 claim is made for these
Meshy models. Changes: metric scale and ground-centred pivots, 1K albedo/packed
surface maps, matte shading without high-frequency normal maps, and independent
post/header collision hulls. Final derivatives and source archive hashes are in
`SourceArt/EnvironmentPolish/Final`; original ZIPs remain in Downloads.

Kenney Nature Kit 2.1, CC0 1.0: nine selected models (three rocks, two palms,
two plants and two purple flowers), 1,063 source triangles combined. License:
[author's pack](https://kenney.nl/assets/nature-kit),
[author's distribution](https://opengameart.org/content/nature-kit).
Selected original glTF, binary FBX conversions and license are retained under
`SourceArt/EnvironmentPolish/KenneyNature`; the full download stays outside the
repository. Flat palette materials are explicitly bound in UE; foliage is
two-sided. The faceted water grid, plank deck, crescent court inlay and simple
sky/water shaders are project-authored. Existing credited props are reused.

The composition revision derives a damaged bay (1,434 triangles) and a column
stump (718 triangles) from the supplied Azure Keystone Arch. Original surface UVs
are retained; new fracture caps use a shared matte stone material. These add no
textures or new Meshy generation, and inherit the supplied model's provenance.
Sources and measured counts are in `SourceArt/EnvironmentPolish/Procedural`.

The five-scene atmosphere pass reuses existing credited BeachSetB beach
furnishings, Pirate Kit market/wreck/rocks, Castle Kit pillars/stairs/arch and
the existing coral set. Their provenance is unchanged. No additional Meshy job
or downloaded pack is required by this pass.

Project-authored additions: a shared low-poly harbor lantern (108 triangles),
one repeatable glass-roof section (24 triangles), a seamless 256-pixel procedural
caustic mask, and compact floor/background materials. The lantern has separate
matte brass and warm emissive surfaces. Glass reuses the existing gallery
material. Scripts, source FBX/PNG and measured manifest are retained in
`SourceArt/EnvironmentPolish/Procedural/atmosphere-fixtures.json`; they are not
third-party CC0 downloads. Gallery foundations and trim use basic engine shapes.

## The Doctor character — 4 December 2026

The user supplied Meshy Valedictorian Vigilante segmented and textured archives.
No CC0 license is claimed. The textured archive's original 4,934-triangle mesh,
base-color and normal maps form the game asset. The million-triangle segmented
version is used only as a part-label guide. Full source archives remain outside
Content. The final derivative, material maps and rig audit are retained under
`SourceArt/Elijah/DoctorGame`.

The face and torso paint layers were edited with the built-in image-generation
tool, projected across seams and blended onto the unchanged source mesh.
Prompts and the surface audit are retained in
`SourceArt/Elijah/DoctorMaterialReview/ProjectedV2`; final paint maps and the
editable model are in `SourceArt/Elijah/DoctorGame`. The portrait is rendered from
the final model. Rig fitting, held-prop weights and masked cape wind are
project-authored; animations reuse the existing credited visitor skeleton and
clips. No cloth simulation or external animation pack is added.

### Doctor second outfit

User-supplied `Meshy_AI_Midnight_Hero_20261204_texture-2.zip`, 20,557,220 bytes,
SHA-256 `568265c0b5df04179780b0013f9f48c2a86110ce3f1f574014183437b54bf0ed`.
The original 4,932-triangle mesh and UV atlas are retained without additional
decimation. The source archive remains outside the repository. No CC0 license
is claimed for this Meshy content.

Project derivatives retain a 2K base-color map, 1K normal map, 1K projected face
paint and 512px illustrated portrait. The built-in image-generation tool made
the user-directed concept and face edits; source images, revisions and prompts
are in `SourceArt/Elijah/PhaseTwo/Concepts`. Shared-rig fitting, cape masks and
materials are project-authored. The transition reuses the existing credited
gallery gold particle effect; no new VFX pack, music pack or cloth system is added.

## Scenic Cove headland — 8 December 2026

| Author / pack | Selected assets | License | Source |
| --- | --- | --- | --- |
| Mint — Low Poly Greek Temple | Hilltop temple behind the northern promenade | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Model](https://mint.gg/free-3d-models/low-poly-greek-temple) |
| Grab3D — Cozy Ancient Ruins Kit | Ionic Column, Broken Column Stump, Fallen Column Segments | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Kit](https://grab3d.com/kits/cozy-ancient-ruins/) |
| Quaternius — Flowers | Daisy cluster | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) | [Model](https://poly.pizza/m/4JgnDpC3SK) |

Source GLBs, licenses and SHA-256 hashes are kept under
`SourceArt/EnvironmentPolish/GreekTemple`, `GreekRuins` and `HillFlowers`. Meshes
are imported unchanged apart from uniform scale. The daisies' yellow heads and
stems are replaced in the level by two pale tints of a project-authored material.
The beach palm clusters reuse the existing `BP_PalmCluster`.
