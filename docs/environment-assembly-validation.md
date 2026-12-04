# Five-scene environment review — 4 December 2026

This records actual UE assembly and game checks, distinct from the concept
illustrations in `SourceArt/EnvironmentPolish/Concepts/v2`. Four outdoor maps
and the dynamically built Pearl Conservatory receive this pass. Gameplay
dimensions, cast distance, visitors, keys and the player's saved progress are
preserved. No new renderer feature or Meshy generation is introduced.

## Concept comparison

| Scene | Gap found in the previous assembly | Implemented response | Remaining visual limit |
| --- | --- | --- | --- |
| Original Shore | Unfinished sky, pale foliage, isolated props and a weak promenade | Clear sky/far coast, corrected palms, connected at-grade timber strip, grouped existing stalls/chairs/umbrellas, hanging warm lamps | Original facilities and straight coastline are simpler than the painted board |
| Scenic Cove | Repetitive building row and uniform lighting | Pavilion bays grouped 1 / 3 / 2 at unequal depths/heights, uncovered lounge, rear focal pavilion, six warm hanging lanterns, cooler background | Sparse planting and modular terrain remain less detailed |
| Moonlit Ruins | Flat arcade row with little depth or warm/cool contrast | Unequal angled wings, crescent court, broken bays/columns, raised rear terrace, stone steps, hill fortress and small arch/court lights | Faceted hillside and limited architectural ornament |
| Deep Ocean | Floating reef/decor, raw pillar silhouettes, market hotspot and a visible overhead water sheet | Rooted rock shelves and stone openings, actual surface probes for coral/plants, market footings, grounded wreck/cargo, diffuse cyan background/fog, smaller practical lights; overhead water plane hidden | Blocky rock shapes, sparse small-life detail and simple caustics |
| Pearl Conservatory | Disconnected roof rhythm, floating base, plain interior and uneven lighting | Continuous submerged aisle roof/ribs, foundation embedded into the bed, pale aisle, end pearl plinth, shared soft fill and pearl accents; retained rarity particles | Original solid pod backs are plainer than the concept exterior; no illustrated ornament is claimed |

The floor's moving light pattern is an opaque material effect, not a second
water surface. Deep Ocean retains its separate invisible upper gameplay boundary.
The conservatory's central aisle is water-filled; its side displays remain dry.

Actual views: [Shore](media/environment-shore.png),
[Cove](media/environment-cove-overview.png),
[Ruins](media/environment-ruins-overview.png),
[Deep Ocean](media/environment-deep.png),
[grounded reef](media/environment-deep-reef.png),
[gallery interior](media/environment-gallery-interior.png),
[gallery exterior](media/environment-gallery-exterior.png) and
[gallery foundation](media/environment-gallery-ground.png).

## Reuse and asset budget

The full before inventory contains 141 meshes and 73 distinct map-referenced
meshes. The final inventory contains 143 meshes, 78 map-referenced and 74 visibly
placed distinct meshes across the four maps. These counts exclude dynamic
gallery assembly and distinguish hidden legacy references from visible use.
The inventory is scoped to the project's scenery directories, not every mesh
in Content.

All three supplied polish structures and all three previous gallery structures
have visible roles. Existing BeachSetB stalls, chairs, menu boards and rock
meshes, Pirate Kit market/wreck/props, Castle Kit stairs/pillars/fortress and
credited corals are reused. Nine selected Nature Kit meshes are shared across
scenes. Duplicate variants and obsolete particle meshes are not inserted merely
to increase a usage count or obstruct a playable route.

The three supplied polish structures retain 8,178 combined triangles and 1K
runtime textures. Two UV-sharing damaged derivatives add 2,152 triangles. New
project-authored additions are a shared 108-triangle lantern, a 24-triangle glass
roof segment and a 256-pixel caustic mask. This uses **3 of the 8 permitted new
Meshy models**. Source manifests and hashes are retained under
`SourceArt/EnvironmentPolish`.

## Lighting and grounding

Outdoor scenes use a main key/sky fill plus small shadowless practical lights.
The deep market's original large fills are replaced by softer local lights and
reef rim lighting. No Lumen, ray tracing, Nanite or volumetric fog is enabled.
Gallery pearl lamps use short radii and no dynamic shadows; nearby gold/red
exhibits increase one capped shared treatment rather than duplicating an entire
lighting rig per character. Gallery accents cull beyond 32 m.

Deep Ocean's seabed top remains Z = -1800 cm. Wrecks, cargo and footing geometry
overlap the bed; coral and grass bases are placed 2 cm into a visible supporting
surface using complex downward traces from above all reef geometry. Market
supports reach the rocks below. The gallery root remains at -1780 cm, and its
32 cm foundations reach **-1812 cm**, embedding 12 cm into the seabed. Character
positions are unchanged; no model is lowered through its platform to mask a gap.

## Focused verification

| Check | Result |
| --- | --- |
| Native beach/water bounds, functional actors and crowd settings | Preserved by assembly assertions |
| Coast navigation | **49 / 49** complete non-partial paths across Shore, Cove and Ruins, including ends and reeling approaches |
| Deep fixed entrances | **9 / 9** capsule sweeps across east, west and north; animated keyed leaves excluded intentionally |
| Visible water ceiling | Hidden, noncolliding; diffuse background present |
| Gallery 0 / 1 / 12 berths in real Standalone | Foundation contact and three aisle capsule sweeps pass at each stage |
| Gallery character appearance | All 12 actual character models render, including the default beach model fallback |
| Gallery lights | 0 / 7 / 17 pearl lights, none casting dynamic shadows |
| Visitor population, earlier composition build | Packaged opening counts 1 / 8 / 12; after 50 game seconds 7 / 12 / 18, within 8 / 12 / 18 caps |
| Real visitor routes, earlier composition build | 72 visitors / 36 natural departures over 180 game seconds per coast; no persistent stalls, unmoved visitors or scenery bounds overlaps |

The earlier visitor run predates the Shore prop rearrangement; the final Shore
navigation checks cover that change. No subsequent edit changes Cove/Ruins
visitor corridors, rates or eligibility. The route observer pauses simulation
during screenshot readback and follows actual AI goals and exit positions.

Reports are in `Saved/EnvironmentPolish`: `atmosphere-assembly.json`,
`scene-inventory-current.json`, `path-checks.json`, `deep-passage-checks.json`,
`crowd-route-runtime.json` and `packaged-population.json`. Actual game foundation
evidence is `Saved/Validation/EnvironmentGalleryRuntime.json`. Fixtures use
isolated `/private/tmp` profiles and do not write normal player SaveGames.

## Reproduction and captures

```sh
# Source prep/import is needed only when regenerating the small shared assets.
# Blender --background --python Scripts/prepare_atmosphere_fixtures.py
python3 Scripts/run_editor_python.py Scripts/import_atmosphere_fixtures.py
python3 Scripts/run_editor_python.py Scripts/polish_scene_atmospheres.py
python3 Scripts/run_editor_python.py Scripts/check_environment_paths.py
python3 Scripts/run_editor_python.py Scripts/check_deep_passages.py
python3 Scripts/run_editor_python.py Scripts/audit_environment_scenes.py
python3 Scripts/validate_project.py smoke --environment
python3 Scripts/run_editor_python.py Scripts/capture_scene_atmospheres.py --render --async-task
python3 Scripts/validate_project.py blueprints
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --environment
python3 Scripts/validate_project.py smoke --packaged --gallery
```

`polish_scene_atmospheres.py` owns only `Atmosphere_` additions and explicitly
adjusted legacy scenery. Backups precede edits in
`Saved/EnvironmentPolish/BeforeAtmosphere`. Presentation cameras are not saved.
Capture provenance/hashes are in `docs/media/environment-captures.json`.
## Final Mac delivery

The current Mac application is `Build/Mac-Walkthrough/HumanFishing.app`.
The five configured maps (save menu plus four playable maps) cook successfully:
**0 errors, 0 warnings**. Blueprint compilation also reports 0 errors and 0
warnings. Build, ad-hoc signing and isolated application startup pass.
The package log contains the existing UE `lsregister` path-with-spaces warning;
it does not prevent the executable from starting or the game fixtures running.

The final packaged environment fixture passes foundation/aisle checks at
0 / 1 / 12 berths and confirms all twelve character models render. Its actual
game captures supply the gallery images above. Evidence is retained in
`Saved/EnvironmentPolish/packaged-atmosphere.log` and
`packaged-gallery-grounding.json`.

The final packaged gallery/reel smoke also passes: expanded coastal aim and
navigation, sparse 0.32-second scroll pulses, stop/resume without an escape,
click QTE and a completed capture. Its log is
`Saved/EnvironmentPolish/packaged-reel.log`. The application contains no `.sav`
files; fixture money and exhibit contents belong only to isolated test profiles.

Selected new environment payloads total **5.985 MiB**: 6,245,698 bytes in
EnvironmentPolish plus 30,417 bytes in the four added gallery packages. This
excludes old shared assets and global shader-library changes. The detailed
budget is versioned in `SourceArt/EnvironmentPolish/atmosphere-cooked-budget.json`.
