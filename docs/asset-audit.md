# Asset audit — 20 November 2026

This audit covers UE 5.2.1 on `main`. Sizes are logical file sizes, excluding
`Saved`, caches, builds and Git history.

| Measurement | Size |
| --- | ---: |
| Original Content at HEAD | 539.93 MiB |
| After imports, before cleanup | 544.08 MiB |
| Removed unreachable template packages | 380.86 MiB |
| FBX sources moved out of Content | 38.73 MiB |
| Current Content | 136.12 MiB |
| New ocean runtime assets | 4.23 MiB |
| Generated UI runtime assets | 11.39 MiB |
| Jellyshock runtime meshes and materials | 0.13 MiB |
| Generated UI source art, outside Content | 11.62 MiB |
| Ocean reimport sources, outside Content | 3.24 MiB |
| Net reduction of Content | 403.81 MiB |

## Dependency evidence

The Asset Registry traversal includes hard, soft and management package references.
Roots are the four maps, the catalog, project configuration and native `/Game/`
load paths extracted from plugin source. The recorded closure has
34 roots and 414 reachable project packages;
missing project dependencies: **0**. Editor preview references
are retained by this traversal and were inspected before deleting anything.

The legacy `Characters/Mannequin_UE4/Meshes/Human1` Blueprint remains referenced by
the player. Its unused template skeletal component pointed at `SKM_Quinn`, which
pulled in the Manny/Quinn skeleton, post-process rigs, pose assets and large
textures. That default component now uses the existing `SK_BeachHuman` mesh.
The legacy actor class and its behavior are retained. A fresh traversal then
proved that **105** template packages were unreachable.

The [complete removal manifest](asset-removals.json) lists every package, its
size, and the reason for deletion. Removed packages were backed up under
`Saved/AssetRemovalBackups` first. Required visitor/player meshes, animations,
skeletons, materials and Enhanced Input assets remain.

Original FBX files from `Content/Assets` were moved to
`SourceArt/OriginalImports/Assets`; they were archived, not discarded. Import
metadata was repointed to the archived sources. Selected ocean source FBX/GLB
files and palette textures are in `SourceArt/Ocean`, with licenses. The cook
includes `/Game/HumanFishing/Ocean/Fauna` explicitly because shark meshes are
loaded by native runtime path. Credits are staged as NonUFS files.
The generated UI library is kept under `UI/Theme`, with source PNGs and exact
prompts outside Content. Its native runtime paths and explicit cook directory
are included in the dependency audit. Unused alternate action icons remain
available as part of the requested art set but are not displayed in the shop.

## Retained data

The user's macOS configuration and Retina resource files are retained. At the
user's later cleanup request, the old prototype project, UE 5.8 copy, old packaged
builds, plugin binary backups, removed-asset backups and duplicate staging output
were deleted. The current app is `Build/Mac-Walkthrough/HumanFishing.app`.
Original player saves were backed up under `Saved/WalkthroughBackups` before
increasing the two packaged-game slots to at least 1,000 seaweed for the demo.
Git history was not
rewritten, so existing historical Git packs do not shrink. No whole downloaded
model pack was added. Generated validation output remains under ignored `Saved`.

## Reproduce

```sh
python3 Scripts/run_editor_python.py Scripts/audit_assets.py
python3 Scripts/validate_project.py blueprints
python3 Scripts/validate_project.py cook
```

The final validation results and remaining manual checks are recorded in
[validation.md](validation.md). Asset provenance is in
[THIRD_PARTY_ASSETS.md](THIRD_PARTY_ASSETS.md).

## Audio addition — 2 December 2026

The audio catalog references 45 selected WAV assets through 47 event mappings.
Runtime audio assets occupy **2.851 MiB**; prepared PCM sources occupy **4.20 MiB**.
Selected originals, processing recipes and notices bring `SourceArt/Audio` to
**5.840 MiB**. The `Content` tree after import is **138.916 MiB**. These additions
are below the 15 MiB audio budget and the project's 150 MiB Content target.
No complete audio pack is included. The four original packs remain in the
temporary download cache; all retained inputs are named and hashed in the audio
manifest. Only selected samples from Impact Sounds and Music Jingles were added
for sand landings and rarity celebrations; superseded original UI samples were
removed from the generated source archive. The audio directory is an explicit cook root, and focused catalog
validation checks every runtime reference and loop flag.

## Moonlit Ruins expansion — 3 December 2026

Current logical `Content` size is **150.339 MiB**. The expanded regions' cooked
asset packages, key icon, catalog and coin clips have a conservative combined
size of **5.187 MiB**, within the 20 MiB regional asset budget. This counts the
full changed Ocean/Cove maps, catalog and clips rather than subtracting their
baseline sizes. Shared renderer libraries and executable files are outside this
asset-package measurement. The exact files and category totals are in
[moon-resource-budget.json](moon-resource-budget.json).

| Cooked asset-package group | MiB |
| --- | ---: |
| Moon models, materials and portraits | 3.940 |
| Moon key icon | 1.001 |
| Three changed region maps | 0.214 |
| Catalog | 0.019 |
| Three coin-result clips | 0.014 |

The user's 39.49 MB FBX had 1,110,514 triangles and no rig or animation. The
retained Oracle derivative has **13,973 triangles**, **7,043 vertices** and a
**1024px albedo**. The raw download remains outside the repository. Its staff pose
is preserved, and torso/head/lower-body skinning uses the existing skeleton and
animation assets. No new animation pack, cloth simulation or physics asset was
imported. The original joint reference bases are restored during UE import.

Only seven selected CC0 Castle Kit pieces are used in the region layouts.
The unused runtime key model was removed after checking Asset Registry references.
The generated gate study remains an authoring leftover outside the cook closure. Earlier model-study files are preserved locally and
excluded from Git and packaging. Final exports, selected portrait art, prompts,
reference renders and source notices remain available for reimport.

The five-map dependency audit has **38 roots, 494 reachable packages and zero
missing dependencies**. Final illustrated portraits replace the temporary
model-render portraits at the same package paths; their rectangular footprints
are unchanged. Maximum runtime texture size is 512px, with aspect ratio retained.
Player saves and Git history were not modified by the resource audit.

```sh
python3 Scripts/run_editor_python.py Scripts/validate_moon_content.py
python3 Scripts/report_moon_budget.py
```

## Click-QTE and ocean-persistence update — 3 December 2026

The new illustrated moon key retains a 1024px transparent source and a 512px
runtime texture at the existing package path. No key geometry is generated or
imported. The Oracle retains its 13,973-triangle surface and original albedo;
shoulder/elbow/wrist fitting and rigid staff weights change deformation only.
Separate hidden gate column/lintel colliders replace the visual arch's filled
convex doorway.

The audio catalog now maps 52 events to 50 WAVs. Runtime audio packages occupy
**3.036 MiB**; selected audio sources, recipes and notices occupy **5.972 MiB**.
New QTE and arrival cues and ascending gold/red compositions use original
procedural synthesis. Existing CC0 inputs and their hashes remain documented.
The current Content total is 150.339 MiB, slightly above the earlier 150 MiB
target; the regional asset budget remains 5.187 / 20 MiB. No large packs were
added and no player saves or Git history were cleaned.

## Pearl Conservatory — 3 December 2026

Only three low-poly Meshy derivatives are imported: 2,310-triangle Pearl Gate,
3,726-triangle Emerald Shrine and 3,646-triangle Pearl Shell. The separate clear
glass panes add 11 triangles per bay. Their high-poly sources total about
2.9 million triangles and remain outside the repository with the original ZIPs.
Each building uses a 1024px albedo and packed surface map. The bay's baked green
interior filter is corrected before adding glass; its pendant is shortened
above the exhibit. Glass UVs avoid degenerate tangents. Halo, sparkle, console
and the shop icon are the only additional gallery assets.

Final editable/export source files occupy **10.950 MiB** outside Content.
Gallery packages plus the icon occupy **5.433 MiB cooked**, including texture
mips. Full Content is **155.784 MiB**, up **5.445 MiB** from the preceding
150.339 MiB snapshot. The Moon expansion's conservative cooked bound is now
**5.181 / 20 MiB**. Reports are `gallery-resource-budget.json` and
`moon-resource-budget.json`; reproduce after packaging:

```sh
python3 Scripts/report_gallery_budget.py
python3 Scripts/report_moon_budget.py
```

Only intersecting seabed decoration was cleared from the conservatory footprint.
The Ruins' two near-shore trees moved to its rear garden because their generated
foliage hulls created disconnected navigation islands. No character, animation,
save, packaged player profile or Git history was removed.

## Contextual tutorials and gallery particles — 3 December 2026

The final Mac cook adds **4.784 MiB** for three teaching atlases and **0.244 MiB**
for eleven Niagara systems plus one procedural star material: **5.028 / 8 MiB**
combined. The movies stay below their separate 5 MiB cooked limit. Documentation
GIFs are **450.6 / 379.4 / 36.1 KiB** for Cast / QTE / Gallery; each is below
500 KiB. No new model pack, particle texture or audio download was added.

The gallery including its earlier models, textures and icon is now **5.677 MiB
cooked**. Total uncooked Content is **188.931 MiB**; most of this update's extra
uncooked size is Niagara editor graph/metadata and image source data, which is
stripped or compressed by cook. The compiled particle payload is only 0.244 MiB.
The full Moon expansion bound remains **5.181 / 20 MiB**.

The final Asset Registry audit includes configured always-cook folders, including
dynamically chosen tutorial, near/far and crown assets: **154 roots, 539 reachable
project packages and zero missing project dependencies**. Reproduce with
`Scripts/finalize_onboarding_assets.py`; measured package listings are in
`onboarding-resource-budget.json` and `gallery-resource-budget.json`. Runtime
atlases explicitly use opaque BC1 compression, not the uncompressed icon preset.

## Net integration — 3 December 2026

The incoming Net contributes two static meshes and one UI texture, **167.6 KiB
uncooked / 592.3 KiB cooked** in total. Their FBX/PNG authoring sources are retained under
`SourceArt/Equipment/Net` and `SourceArt/UI`. No other character, map, gallery
or tutorial asset is replaced wholesale, and no extra asset pack is downloaded.

After the binary graph/catalog merge, total uncooked Content is **189.110 MiB**.
The read-only Asset Registry closure reports **155 roots, 541 reachable project
packages, zero missing dependencies and zero unused character packages**. This
includes the Net meshes/icon through the catalog and the native struggle-animation
fallback. The earlier tutorial and gallery budgets remain unchanged.

## Coastal scenery assembly — 4 December 2026

Three supplied Meshy structures preserve 8,178 triangles combined and use six
1K runtime maps. Nine selected CC0 Nature Kit pieces total 1,063 source triangles.
Only those pieces enter Content; the full downloaded kit and the supplied ZIPs
stay outside the repository. Simple plank, inlay and water geometry and compact
palette/sky materials are project-authored. No heavy renderer feature is enabled.

The composition revision derives one broken bay and one column stump from the
supplied colonnade (2,152 triangles combined), sharing its existing texture set.
These are local mesh derivatives, not additional Meshy generations or downloads.

The five-scene atmosphere revision measures **6,245,698 bytes** in the cooked
`Content/HumanFishing/EnvironmentPolish` directory (121 payload files), plus
**30,417 bytes** in four new gallery roof/material packages (8 payload files).
Together these selected additions are **5.985 MiB**, below the 20 MiB environment
target. The existing gallery folder totals 5,590,391 bytes; its older assets are
not counted again in the new environment allocation. This measures package
payloads, excluding global shader-library delta and shared existing assets.
Geometry, material provenance and source hashes are retained under
`SourceArt/EnvironmentPolish`; detailed checks and current limitations are in
`environment-assembly-validation.md`. No prior gallery, character, save or
packaged data is removed as part of this incremental assembly.

The scoped scenery inventory contains 143 meshes: 78 distinct map-referenced
and 74 visibly placed, with dynamic gallery assembly recorded separately.
Three current supplied structures and all three old gallery structures are
used. Existing BeachSetB furnishings, Pirate Kit rocks/market/wreck, Castle Kit
architecture and credited corals are reused. Unused duplicate props and legacy
particle meshes remain outside new placements; no bulk asset purge is attempted.
The 108-triangle lantern, 24-triangle roof section and 256-pixel procedural mask
are the only new authored fixtures in this revision. Small lights have no
dynamic shadows; no heavy renderer feature is enabled.

## The Doctor replacement — 4 December 2026

The approved textured source is already **4,934 triangles**; no further reduction
is applied. The million-triangle segmented source supplies labels only. Seven
semantic regions export as one skinned mesh/material, with at most five weights
per vertex after shared-seam reconciliation. There are no new cloth simulations,
physics bodies or cape bones. Wind uses the existing mesh's vertex alpha.

The new Doctor directory measures **11,161,002 bytes / 10.644 MiB cooked** across
18 payload files, including original 2K base/normal maps, two 1K projected paint
maps, a 512px portrait, mesh and material. This excludes shared skeleton/clips
and the global shader library. Full source archives remain outside Content;
only the game-ready derivative is imported. Existing legacy assets are retained.
Per-file measurements, hashes and validation scope are recorded in
`SourceArt/Elijah/doctor-resource-budget.json`.

## Doctor second outfit — 4 December 2026

The supplied Midnight Hero source retains **4,932 triangles**, one material
slot and the common visitor rig, with at most three influences per vertex.
The second outfit adds **6,205,040 bytes / 5.918 MiB cooked**, across 15 payload
files: a 2K albedo, 1K normal and projected face maps, 512px portrait, mesh and
material. Shared clips, skeleton, particles and shader libraries are excluded
from this incremental asset measurement. No cloth/physics asset or downloaded
animation/VFX pack is added. The full supplied archive remains outside Content.

The five maps cooked successfully. Both source and packaged two-stage/Net/save
flows passed, and project Blueprint compilation reported zero errors/warnings.
The updated app measures **503.151 MiB** of logical files, contains no `.sav`
and passes signature/startup checks. Counts and hashes are recorded in
`SourceArt/Elijah/PhaseTwo/resource-budget.json`. Player saves are untouched.

## Release source cleanup — 4 December 2026

The release retains the final two Doctor Blender/FBX exports, required source
maps, selected concepts, paint provenance and reusable import/audit scripts.
Superseded geometry, whole-atlas paint trials, earlier concept revisions and
one-off preparation scripts were removed. The unfinished editable-keyframe
conversion and its unused animation assets are excluded; the verified larger
procedural motion remains the shipped implementation. Source-study cleanup
removed **71.86 MiB**. Current game meshes, materials, maps and player saves are
retained. Build/cache cleanup occurs locally after the Git push, with its report
kept under ignored `Saved/ReleaseCleanupReport.json`.
