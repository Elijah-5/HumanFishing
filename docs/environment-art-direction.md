# Environment polish: modular art direction

Status: supplied-model assembly and a five-scene atmosphere/grounding pass are
implemented. Concept illustrations describe the target; actual UE captures
document the result. See `environment-assembly-validation.md` for the visual
comparison, verification and remaining fidelity limits. Existing gameplay
water/beach bounds, visitor populations and player saves are retained.

## Shared rules

The first playable assembly now uses the supplied Pavilion / Keystone Arch /
Moonlit Archway, with 3,926 / 2,350 / 1,902 triangles and original UVs preserved.
Six pavilion bays form an arrival shelter, a short three-bay promenade and a
larger elevated pavilion group. Open lounges separate their unequal spans;
depth, platform heights and roof orientation establish a focal point instead of
an equal-spacing row. Two angled arcade wings and a raised rear terrace frame
the Ruins court. Broken bays and column stumps share the supplied arch's UVs and
material, while two hillside ruins form a third depth layer. Cliffs and planting
overlap in unequal clusters rather than lining the boundary. The gateway is shared by the Ruins return
pocket and Deep Ocean's northern entrance. Nine CC0 Nature Kit pieces replace
crude palms and pillar-like rocks. Thin plank decks, a flat crescent inlay and
faceted water/gradient skies use simple project-authored geometry/shaders.

Native entry positions extend to X = 10.98 m / 21.96 m in Cove / Ruins; the new
buildings sit farther inland. Decorative supports/arches have collision off.
Cove's low deck hulls sit behind that corridor and do not enclose the roof.
The interactive underwater frame uses separate post/header hulls; leaves retain
the existing key/open animation. Gameplay water/beach bounds, populations,
rarity weights, keys, Arrival destinations and player saves are preserved.

Broad shadowless fill and low-lumen lamp accents replace black faces and strong
point-light pools. Water uses subtle animated color modulation without moving
the gameplay water surface. Renderer features remain unchanged.

`assemble_environment_polish.py` is repeatable and checks map/crowd invariants.
`check_environment_paths.py` passes 49 complete, non-partial paths across all
three coasts. `check_deep_passages.py` checks the fixed reef/gateway openings
with nine capsule sweeps, separately from the animated keyed leaves.
The isolated source-game gallery smoke also passes, including expanded-coast
aim/navigation and an actual sparse-scroll/click-QTE catch. Backups are under
`Saved/EnvironmentPolish/BeforeAssembly`. Actual art captures are separate from
the concept boards. No identical-concept match is claimed for this assembly.

The composition revision retains the original capture cameras for comparison.
The previous map/capture snapshots are under `Saved/EnvironmentPolish/BeforeComposition`.
Placement changes preserve the whole clear visitor corridor, not just collision
flags; roofed groups, stairs and raised foundations remain behind it.

Keep the existing faceted character style, matte surfaces and ocean palette.
Use existing assets and clearly licensed free low-poly kits for ordinary scenery.
Limit original hero structures to one or two per scene and share them where useful.
The user's hard ceiling is **eight new Meshy models across the entire polish**.
Three are currently allocated; five remain unallocated unless a real assembly
gap justifies one. The limit is a ceiling, not a target to fill.
The present handoff identifies **three initial core meshes**. This is a
provisional allocation, not proof that these three alone cover every important
silhouette in the boards. Final additional needs must be checked against an
in-engine assembly, within the eight-model ceiling.

Use broad readable silhouettes, quiet material detail and a few deliberate focal
points. Palette edits must preserve neutral ivory interiors. Glass, emissive
materials, particles, animated door leaves and collision are assembled separately
in UE; they must not be baked into a generated architectural model.

## Concepts and asset allocation

Current boards are under `SourceArt/EnvironmentPolish/Concepts/v2`.

| Scene | Lighting and composition | Reuse / free kit | New Meshy hero |
| --- | --- | --- | --- |
| Original Shore | Clear late-morning sky, warm sand, turquoise foreground; low timber promenade and small beach facilities behind an open shore | Existing lifeguard tower, palms, chairs and umbrellas; Pirate Kit platforms, timber and props | None required |
| Scenic Cove | Warm late-afternoon limestone, cool teal shadows; arrival reef, central promenade and distant pavilion form three connected landmarks | Existing boat, umbrellas and rock meshes; Pirate Kit decking; selected Nature Kit foliage if needed | Cove Pavilion Bay, repeated to form the rear viewing promenade |
| Moonlit Ruins | Readable silver-blue night; crescent entry, moon-disc court and broken-column garden; continuous arches unify the three areas | Existing Castle Kit low walls, pillars, steps and banners; repeated fragments derived from the shared arch; existing rock/plant set | Moon Colonnade Bay and Moon Crescent Gateway |
| Deep Ocean | Diffuse cyan illumination, sandy routes and reef shelves; central market with distinct west/east/north routes; gallery southeast and wreck southwest | Existing Pirate Kit market, boat/wreck and rocks; current credited coral and fish; Nature Kit as a small optional supplement | Shares Moon Crescent Gateway; no additional unique model |
| Pearl Conservatory | Cool submerged water aisle, softly lit neutral-warm dry side pods, ivory/gold shell rhythm; rare particles surround the human exhibit | Existing Pearl Shell entrance, Emerald Shrine display bay and Pearl Gate rib/end arch; independent UE glass | None required before testing the existing assembly |

The small module strips in the boards explain construction and repetition. They
are not an instruction to generate every illustrated component. Pavilion details,
furnishings, ornaments and materials may be simplified to fit the existing kit.

## Verified source inventory

| Source | License | Local availability / intended use |
| --- | --- | --- |
| [Kenney Pirate Kit](https://kenney.nl/assets/pirate-kit) | CC0 1.0, verified on author page | Selected FBX, palette and license already in `SourceArt/Ocean/Kenney`: structure, roof, platform, boat, wreck, rocks, grass, crates and barrels |
| [Kenney Castle Kit](https://kenney.nl/assets/castle-kit) | CC0 1.0, verified on author page | Selected FBX, palette and license already in `SourceArt/MoonlitRuins/Kenney`: wall, pillar, gate, stone stair, bridge and banner |
| [Kenney Nature Kit](https://kenney.nl/assets/nature-kit) | CC0 1.0, verified on author page and included license | Nine selected rocks/palms/plants/flowers imported; original glTF and converted FBX in `SourceArt/EnvironmentPolish/KenneyNature` |
| [Quaternius Ultimate Nature Pack](https://quaternius.com/packs/ultimatenature.html) | CC0 1.0, verified on this specific pack page | Optional alternative for a few recognizable plant silhouettes; avoid importing two overlapping nature packs |
| Existing MiniPoly coral set | Mixed CC BY licenses; see `THIRD_PARTY_ASSETS.md` | Already imported and credited. Preserve attribution; do not relabel the entire reef kit CC0 |
| Existing beach and user-supplied Meshy assets | Existing project / supplied provenance | Reuse without claiming a new CC0 license |

Only selected models should enter Content. Complete downloaded packs and high-poly
archives remain outside the repository. Do not download paid packs or enable
unnecessary rendering features to imitate a concept image.

## Playable layout constraints

- Original Shore remains approximately 18 x 30 m; Cove remains 18 x 60 m and
  Moonlit Ruins 36 x 60 m. Keep the existing 18 m maximum cast range.
- Preserve a continuous straight playable shoreline and about 6 m of clear sand
  for visitors and reeling. Curved headlands belong outside the playable edge.
- Keep rear visitor routes connected. Platforms, stairs, columns and planting
  stay behind that route or outside the capture lanes. Recheck water bounds,
  collision and navigation after dressing, including both ends of each beach.
- Deep Ocean retains east Shore, west Cove, north Ruins, central market and
  southeast gallery routes. Gate collision must follow the frame, leaving the
  visible opening free; use multiple simple hulls, never one sealed convex hull.
- The conservatory has a fully water-filled central swimming aisle, with a solid
  pale floor below it and no internal water surface. The side rooms are sealed,
  dry one-person displays. Preserve all 12 berth positions, ownership and IDs.
- Concept people are scale placeholders, not replacement character designs.
  Existing captured-human models and animations remain the source of truth.

## Lighting implementation priorities

Block out lighting with existing meshes before increasing prop density. Compare
fixed camera views against these boards and change one major source at a time.

1. Establish sky/directional key and broad fill first. Preserve readable sand,
   paths and faces; avoid black fog or a market point-light hotspot.
2. Use a controlled exposure range per scene and check both entrance and darkest
   gameplay area. Warm local accents should not provide the only usable light.
3. Use fog and material color for depth in Deep Ocean, with restrained caustics.
   Keep paths brighter than surrounding shelves without neon outlines.
4. Conservatory interiors use shared shadowless directional fill on the gallery
   lighting channel. Keep walls ivory, faces below clipping, pearl lamps as
   accents and glass minimally tinted. Remove overlapping tinted surfaces.
5. Rare-human Niagara remains attached to the human/plinth area. Gold/red counts
   affect one capped shared gallery light treatment, not one overlapping rig per
   person. Retain distance-based animation and particle budgets.
6. Retain the current lightweight UE 5.2.1 renderer. Do not enable Lumen, ray
   tracing, Nanite or many shadow-casting point lights for this polish pass.

## Meshy handoff and budgets

Four separate images per new mesh are in
`SourceArt/EnvironmentPolish/Meshy_References`:

| Folder | Intended size W x D x H | Target triangles after cleanup |
| --- | --- | ---: |
| `01_Cove_Pavilion_Bay` | 4 x 3 x 3.6 m | 4,000 or fewer |
| `02_Moon_Colonnade_Bay` | 3.2 x 0.65 x 3.6 m | 3,000 or fewer |
| `03_Moon_Crescent_Gateway` | 4.8 x 1 x 5.4 m | 5,000 or fewer |

These are design/cleanup targets, not measured generated-mesh statistics.
Use Main / Left / Back / Right images from the same folder in one Meshy job.
Generate the structure only, retain openings and return both textured source and
low-poly mesh if Meshy separates those outputs. No glass, water, people, floors,
plants, particles or fixed lighting in these new modules. Separate door leaves
will be fitted and animated in UE, not generated with the gateway frame.

Use 1K runtime textures by default, shared matte material families and no cloth
simulation. New selected cooked environment assets should target a combined
20 MiB or less; measure the actual delta after import and cook. Reference PNGs
live in SourceArt and are not runtime textures.

## Current coverage and fidelity limits

### Coverage and fidelity limits

Actual five-scene captures have been checked against the boards. The shared
buildings now establish the intended composition, and the conservatory has a
connected glass roof, ribs, base and pale aisle. Deep Ocean's rooted reef walls
frame three distinct routes. Its visible ceiling water plane is hidden; the
separate invisible gameplay boundary remains. A cyan gradient, fog and soft
fill convey depth, while the opaque seabed carries restrained moving caustics.

The terrain is still faceted and modular; the rocks, water, dense planting and
architectural ornament are less detailed than the illustration. Existing gray
gallery pod backs remain visually plainer than the concept's exterior. These
differences are documented rather than presented as an exact visual match.

Keep the three delivered module references as the initial core set. Before
locking the complete Meshy request list, assemble existing assets and temporary
structures into representative in-engine views, compare against the boards,
then identify only consequential silhouette/structure gaps. Up to five further
models remain available within the hard ceiling; do not promise no further
models are needed, or guarantee an identical concept-image result before this
comparison. Judge progress using actual game screenshots with visible gameplay
space and readable characters.

The built-in image generation tool produced the boards and separate module
views. Original and correction prompts are retained beside the concepts;
module prompts and file manifests are retained beside the Meshy references.
Views are visual reconstruction guidance, not certified dimensionally exact CAD.

The three supplied polish models and three previous conservatory modules all
have visible roles. Additional Meshy allocation is not needed for this pass.
Unused duplicate variants, legacy particle meshes superseded by Niagara, and
props that would obstruct routes are intentionally left out. Inventory counts
distinguish visible use from hidden legacy references and dynamic gallery use.
