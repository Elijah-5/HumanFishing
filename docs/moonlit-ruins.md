# Moonlit Ruins and the expanded Cove

## Routes and layout

Deep Ocean has an eastern shore return, western natural Cove arch, central
Seaweed Exchange and northern moon gate. The 180-seaweed Moonlit Ruins Key is
independent of the 60-seaweed Cove Key. Keys are permanent, duplicate purchases
are rejected, and returns are free. E owns the interaction; menus and the shop
take priority. Travel saves before fading, and arrivals stay outside exit volumes.
The moon gate uses two hinged mesh leaves and a matching crescent key emblem.

| Beach | Sand dimensions | Population | Arrivals | Landmarks |
| --- | --- | --- | --- | --- |
| Original Shore | 1800×3000 UE units | 8 | 10–16 seconds; existing placed visitor | Original fishing shore |
| Scenic Cove | 1800×6000 UE units | 12 | 7–10 seconds; opening target 8 | Entry reef bay, central viewing sand, far wooden promenade |
| Moonlit Ruins | 3600×6000 UE units | 18 | 4–7 seconds; opening target 12 | Entry shallows, moon-disc plaza, broken-column garden |

The expanded beaches have increasing population caps, faster arrivals and a
short opening wave. The wave fills to its target, counting placed visitors,
and spreads its visitors along the coast. A blocked entry retries alternate
positions for the same selected type, then retries after one second if needed,
instead of losing an entire arrival interval. Rarity weights, capture gates,
visitor lifetimes and unique-visitor restrictions are independent of this tuning.

Architecture stays behind the visitor route; the fishing edge is continuous.
Selected Castle Kit props share a small palette and matte materials. Soft blue
shore fills keep all three fishing areas readable. No cloth simulation is used.

## Spawn selection

| Rarity | Cove weight | Ruins weight |
| --- | ---: | ---: |
| White | 280 | 100 |
| Green | 170 | 120 |
| Blue | 200 | 230 |
| Purple | 180 | 280 |
| Gold | 155 | 240 |
| Red | 15 | 30 |

Weights sum to 1000 in each region. Eligibility is evaluated first; the roll
chooses a populated rarity pool, then chooses uniformly within that pool.
Ordinary rolls have no new-character priority or separate exclusive-character draw.
Cove keeps capture thresholds and historical unique-visitor restrictions.
Ruins ignores capture thresholds, allows Photographer and The Doctor to return
after capture, and still prevents simultaneous duplicates of unique visitors.

### First Doctor collection assist

Only Moonlit Ruins adds this late-collection exception: if every current catalog
type except `Elijah` has been successfully captured, and `Elijah` has never been
captured, each eligible natural arrival has exactly **30%** chance to select him.
The remaining 70% uses the ordinary rarity picker with Elijah removed, so the
30% is not added on top of another red roll. Eligibility and single-instance
rules still apply; a full beach creates no extra visitor. When he is already
present, other visitors use normal selection.

The condition reads the persistent CaughtTypes collection rather than backpack
contents, sightings, purchases or raw collection count. Selling, discarding or
exhibiting other captures does not erase their discovery. Failed captures and
an overfull backpack do not end the assist. The first successful Elijah entry
ends it permanently, including after sale, discard or save/continue. Existing
captured Elijah records already disable it. There is no additional save flag,
timer or migration, and Shore/Scenic Cove receive no assist.

### Spawn audit: 4 December 2026

The graduate's current display name is **The Doctor**, with the approved supplied
Meshy body, glasses, cap, held bear and animated free cape. Its stable catalog ID
is still `Elijah`; the numerical audit below uses that ID. The identity screenshots
below predate this appearance replacement. See [current model notes](doctor-model.md).

Uniform choice means uniform **among currently eligible members**, not equal
live populations. Photographer, The Doctor and Tide Oracle each allow at most one
active instance. Diver, Astral Navigator and the three purple visitors allow
duplicates. An active Photographer is removed from the gold candidate pool,
so Diver and Astral Navigator receive the next gold rolls between them. The
rarity's total weight remains unchanged. Both red visitors have the same
single-instance rule. These existing policies are preserved.

The native picker was sampled 200,000 times on the serialized Ruins director,
with no visitors present and zero prior captures:

| Visitor | Count | Fraction of all rolls |
| --- | ---: | ---: |
| Businessman | 18,569 | 9.2845% |
| Surf Instructor | 18,688 | 9.3440% |
| Moon Curator | 18,578 | 9.2890% |
| Photographer | 15,892 | 7.9460% |
| Diver | 16,046 | 8.0230% |
| Astral Navigator | 15,982 | 7.9910% |
| Elijah | 2,954 | 1.4770% |
| Tide Oracle | 3,043 | 1.5215% |

This supports the intended empty-pool probabilities: purple 28% / 3, gold
24% / 3 and red 3% / 2. It is not a promise of those proportions during a
short game or while unique visitors are already present. There is no pity roll.

A separate real SIE observation retained natural arrivals and AI for 1,800 game
seconds at 8x time, without forced people, modified odds or active fishing. It
observed 181 arrivals: Elijah 1, Tide Oracle 2, Photographer 10, Diver 17,
Astral Navigator 21, Moon Curator 16, Businessman 12 and Surf Instructor 18.
This small live sample confirms real spawning/model assignment; it cannot
establish long-term balance or reproduce every active fishing/save condition.
The first natural Elijah used `SK_Elijah`, with gown, glasses/hair, cap and bear
accessories; the Oracle used `SK_TideOracle`. Both had visible body components
and normal beach-height bounds. No swapped model or Elijah exclusion was found
in these checks.

Actual identity captures below force the named IDs through a transient catalog
and the existing visitor spawn interface solely to compare appearance. They are
separate from the natural-arrival/probability tests; no map or catalog is saved.

![Left to right: Elijah, Moon Curator (purple), Astral Navigator (gold)](media/visitor-identity-curator.png)

Elijah wears glasses and a graduation robe and carries a bear. The purple
Curator has an asymmetric shawl and relic case. The gold Navigator has a peaked
hat, long coat and navigation instrument; its dark coat silhouette is similar
to Elijah's at a distance. Their registered IDs and mesh assets are distinct.

![Left: Elijah; right: Tide Oracle](media/visitor-identity-red.png)

Detailed counts, mesh/portrait paths, observed instances and capture hashes are
in `spawn-probability-audit.json`. Reproduce with
`Scripts/inspect_spawn_probabilities.py`, `Scripts/audit_legendary_visitors.py`
and `Scripts/capture_legendary_identity.py` through `run_editor_python.py`.

| Visitor | Rarity / size | Base mechanics | Distinct silhouette |
| --- | --- | --- | --- |
| Relic Surveyor | Blue / 2×2 | Worker; steady struggle | Stocky field worker, helmet, map slate, backpack and pouch |
| Moon Curator | Purple / 2×3 | Businessman; pulse | Bob hair, asymmetric purple shawl, long skirt and relic book |
| Astral Navigator | Gold / 3×2 | Photographer; pulse | Peaked naval cap, long open coat and compass |
| Tide Oracle | Red / 3×3 | Elijah; MoonTide | Supplied Meshy moon warrior with ivory mantle and crescent staff |

All four naturally spawn only in Ruins, can be caught repeatedly, and accept
Dollar, $100 Bill and Flash Bait. Only one Tide Oracle is present at a time.
Rarity determines payout, duration and capture celebration. Their descriptions
and individual hints are part of the existing Field Guide.

MoonTide alternates 2.4 seconds of effective scroll pulling with a 0.6s
preparation cue and a six-click / three-second challenge. Reeling and base wear
pause during the challenge; a failed window adds 20 durability wear once. The
shared Slate QTE panel supplies count, countdown and left-button instruction.

## Final character assets

`SourceArt/MoonlitRuins/Final` contains only the optimized exports, albedos,
same-model portraits and the editable final Oracle Blender file. The other three
visitors derive from the existing CC0 Quaternius humans. Tide Oracle comes from
the user's `Meshy_AI_low_poly_moon_warrior_20261203_texture.zip`; the raw archive
stays outside the repository. No CC0 license is claimed for that supplied model.

Oracle optimization preserves its geometry silhouette, UV layout and albedo:
1,110,514 source triangles become 13,973, with a 1024×1024 texture. It shares the
existing game skeleton and body animations. Fitted shoulder/elbow/wrist joints
and a dedicated upper-limb IK layer animate both arms during idle, walking and
struggle. The independent staff and fused grip seam follow the right wrist.
The editor importer restores the original game's exact joint reference bases
after FBX import, so existing animation rotations do not twist the new meshes.

Final model renders remain under `Final` as visual references. At the user's
request, the shipped portraits are newly illustrated with the built-in image
generation tool from those models and the existing Farmer, Businessman and Elijah
portrait style. The Surveyor kneels over his slate (2×2), Curator turns a book
page (2×3), Navigator observes from a wide braced stance (3×2), and Oracle holds
his crescent staff diagonally (3×3). Footprints and saved positions are unchanged.
`PortraitsAI/manifest.json` selects the four versioned transparent PNGs; prompts,
style references and original model renders are retained. Runtime textures are
limited to 512px on the long edge. All portrait views preserve aspect ratio.
Earlier Oracle studies and
concepts remain outside cooked Content and are not game-model alternatives.

## Transactions and persistence

During a drag, the grid exposes left/right Sell bands in the shop and Discard
bands in other backpack panels. Painting and hit testing share `SideRect` and
the cached grid geometry; no screen-pixel constants are used for hit testing.
Outside-window and vertical drops cancel. Discard requires confirmation; Keep
and Esc preserve the catch. Item IDs and a settled flag prevent duplicate sales.
Successful inventory changes use the existing autosave path.

Purchase, sale and upgrade results have one semantic sound owner. Soft CC0 Casino
Audio chips are filtered and mixed with short shell-note phrases; purchase falls,
sale rises, and upgrades add a brighter phrase. Failed transactions only reject.

Save version 6 adds permanent moon access. Versions 1–5 initialize it locked;
version 5 backpack tiers and all prior catch placements/progress are preserved.
Versions 1–4 keep the earlier backpack conversion and v1 compensation rules.
Ruins participates in save/continue, death/respawn, area labels and developer mode.

## Reproduce

```sh
python3 Scripts/build_macos.py
# Blender 4.5 LTS, background mode:
# --python Scripts/prepare_user_moon_model.py
# --python Scripts/finalize_moon_visitors.py
python3 Scripts/run_editor_python.py Scripts/import_moon_assets.py --commandlet
python3 Scripts/run_editor_python.py Scripts/import_moon_portraits.py --commandlet
python3 Scripts/run_editor_python.py Scripts/update_moon_layout.py
python3 Scripts/prepare_audio_assets.py
python3 Scripts/run_editor_python.py Scripts/import_audio.py --commandlet
python3 Scripts/run_editor_python.py Scripts/validate_moon_content.py
python3 Scripts/validate_project.py tests --filter HumanFishing.Moon
python3 Scripts/validate_project.py blueprints
python3 Scripts/validate_project.py smoke --moon
python3 Scripts/package_macos.py
```

The Meshy preparation script reads the unpacked user source from the temporary
cache. Full downloaded CC0 packs remain outside the project. Acceptance results,
captures and resource measurements are recorded in [validation](validation.md)
and the [asset audit](asset-audit.md).
If the local `ReviewV2` source exports are absent, first run
`create_moon_visitors_v2.py` in Blender to regenerate the three derivative inputs.
The retained `Final` exports can be imported directly without regenerating models.

### Visitor animation coordinates

The four Blender-derived visitor meshes use a **+90° yaw import rotation** to
match the original visitors' component space. Apply this both to new FBX import
options and to an existing mesh's `asset_import_data` before reimporting: UE 5.2
uses the saved import settings on reimport. Python rotators use keyword arguments
(`unreal.Rotator(yaw=90.0)`) to avoid positional pitch/roll confusion.

The original animation axes and the mesh-specific joint positions are rebound together;
inverse reference matrices are rebuilt. Replacing only bone transforms left
vertices a quarter turn out of alignment and distorted animated limbs. Mesh
component rotation remains the same as the old visitors (-90° yaw); no runtime
facing workaround is applied. Use `Scripts/fix_visitor_motion.py` for a targeted
mesh-only refresh that preserves portraits and material graphs.

On reimport, FBX source names can append material slots (the supplied Oracle has
a second `Material_001` slot). Bind **every slot** to the original albedo material
and assert that no material interface is null. Keeping only slot zero textured
produced a dark untextured body after the orientation repair.

The supplied staff leans inward near the feet and was fused with the body.
Its faces are now a separate rigid mesh (516 vertices / 963 triangles), with
boundary vertices duplicated so the moving sandal and cloth cannot stretch
the shaft. Every prop vertex has **Wrist_R weight 1**, following the animated
hand contact. The combined model has 13,973 triangles; source-pose
reconstruction error stays below 0.001 mm, and all original UVs are preserved.
The ground-level seam is included even where the original texture separates
the shaft and sandal: those overlooked boundary faces previously moved with
the foot and appeared as a detached lower staff segment. Twenty-seven
non-wood ground-contact remnant triangles were removed from the fused tip.

Knee and ankle positions are fitted from the sculpt's skin cross-sections,
including its backward ankle offset and wider left stance. Leg translations use
**AnimationRelative** offsets from each mesh's reference pose. The Oracle's
sandals follow their shins rigidly, avoiding incompatible root-parented heel/toe
controls on this sculpt. This keeps the simplified gait and does not add a
separate articulated ankle roll. Foot bind directions are aligned to the walk
cycle with a gentle correction fading into the shin. The earlier geometry
counter-rotation has been removed.
Garment selection uses the source UV colors, with neighboring weights smoothed
at body/cloth and joint boundaries. All sandal vertices follow the shin,
including the inner edge: an earlier center-width test incorrectly bound that
edge to the pelvis and stretched a sub-centimeter seam by over 40 cm on a step.

The original imported stone-arch convex hull sealed the moon gate opening.
`Scripts/fix_moon_gate.py` replaces that collision with separate hidden column,
lintel and base boxes. Doors retain their key-controlled collision, and a front
approach volume activates the single screen-space instruction. Nearby world
labels are hidden. The moon key now uses a separate generated item illustration
matching Cove's icon style, rather than a key model render.

Current cell prices, visit durations, v8 ocean state and click windows are in
[gameplay-update.md](gameplay-update.md).
