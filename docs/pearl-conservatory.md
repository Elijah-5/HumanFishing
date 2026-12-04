# Pearl Conservatory and coastal fishing update

The conservatory is a physical, modular dry-room gallery southeast of the Deep
Ocean market. Fish swim through the open central water corridor. Each sealed
side room holds one actual captured person, independent of backpack footprint.

## Ownership and upgrades

There are initially no owned berths. The first purchase activates the building;
each subsequent purchase adds one room, alternating left and right. The Seaweed
Exchange and the gallery's E management panel use the same purchase API.

| Berth | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Seaweed | 20 | 25 | 40 | 65 | 100 | 145 | 200 | 265 | 340 | 425 | 520 | 625 |

The nth price is `20 + 5 * (n - 1)^2`, totaling 2,770. At maximum, purchases are
rejected without charging. The gallery has no passive income.

Drag a backpack catch into an empty owned berth. Drag a displayed person back
onto fitting backpack cells, or onto another berth to move or swap. Hover shows a
green/red destination preview. Esc, an outside drop or a locked berth cancels
without removing anything. Transfers validate the original capture ID and settle
once. The selection buttons remain available as an alternative.

**Retrieve** finds room in the current backpack grid; if it cannot fit,
the catch stays in its berth. **Move / swap** chooses another owned berth.
Transfers preserve the original catch ID, footprint and collection discovery;
they do not increment captures or replay catch celebrations. Sell-all, discard
and shark theft operate on backpack catches only. Management pauses gameplay,
including shark timers, and closing it restores normal controls.

The Blueprint inventory APIs are `GetExhibitCapacity`, `GetExhibits`,
`GetExhibitUpgradeCost`, `IsExhibitMaxed`, `BuyExhibitSlot`, `DepositExhibit`,
`WithdrawExhibit`, `WithdrawExhibitToCell` and `MoveExhibit`. Save **v9** added berth capacity and entries; **v10** adds tutorial preferences/progress.
Versions 1–8 initialize an empty gallery while retaining previous migrations,
positions, equipment, keys, balance and ocean threat state. Catch IDs and berth
indices are checked for uniqueness across the two containers.

## Art and materials

The approved ivory/gold/seafoam design and three orthographic concept sheets
were made with the built-in image-generation tool. Four individually exported
Meshy reference images per component are in `SourceArt/Gallery/Meshy_References`.
Symmetric left views mirror the right panel. Prompts and approval provenance
are in `SourceArt/Gallery/Concepts/prompts-v1.json`; the shop icon's prompt is in
`SourceArt/UI/gallery-prompt.json`.

The user supplied separate high-poly textured and low-poly FBX files:

| Component | Source triangles | Game triangles |
| --- | ---: | ---: |
| Pearl Gate, terminal arch / corridor rib | 621,848 | 2,310 |
| Emerald Shrine, one display bay | 1,256,430 | 3,726 + 11 glass |
| Pearl Shell, entrance core | 1,016,042 | 3,646 |

Selected-to-active emission baking transfers albedo and surface maps onto the
original low-poly UVs. Runtime textures are 1024px. Material roughness is kept
at least .52 and metallic reduced for the existing matte ocean style. Generated
high-poly normal-map noise is not applied to the faceted silhouette.

The source bay has no glass. Three independent glass meshes cover its front
and sides. Before adding these, the green filter baked into the wall, plinth,
floor and inner ceiling was neutralized to warm ivory using a geometry-aware
UV mask. The external seafoam roof remains colored. UE glass is lightly tinted,
two-sided and minimally opaque, with refraction fixed at 1 to avoid distortion.
Neither source painting nor a second glass shell supplies another strong tint.
The original pendant is shortened and scaled down above the display, rather
than hanging across a person's torso. Gallery bodies fit a 165cm presentation
height and stand on the existing plinth; accessories inherit the same scale.
Three shadowless directional fills use the gallery's own lighting channel. They
approximate a soft ambient fill with no distance falloff or nearby point-light
hotspot, leaving the rest of the ocean lighting unchanged.

Purple displays have a soft orbiting particle aura. Gold adds more star motes
and an overhead crown; red has denser rose-red spirals and a brighter crown.
These are actual Niagara particles, replacing the old static sparkle meshes.
The highest
display rarity controls one shared architectural trim treatment. Unlocking the
first berth adds warm, shadowless interior lighting. Each gold catch adds 18%
and each red catch adds 30% to a single shared brightness multiplier, capped at
3× baseline. The shared light rig is created once per gallery. A brief deposit
bloom plays for a new incoming rare catch, without replaying on load or slot moves.
Particle budgets are 24 / 64 / 96 for purple / gold / red at close range; outer
motes and crowns turn off around 18m (17–19m hysteresis prevents rapid switching),
and all particles stop beyond 35m. Separate low-count far systems are used because
UE 5.2 does not implement its individual-emitter enable call. Body
components for unchanged catches survive updates to other berths. Mesh animation visibility and update frequency
decrease with distance. Display people have no AI, movement or capture logic.
The overhead crown is positioned separately above the head, keeping faces clear.

High-poly sources and full downloaded ZIPs stay outside Content and the repo.
Final FBX/GLB/Blender derivatives, 1024px maps and source hashes are in
`SourceArt/Gallery/Final`. The original downloads are unchanged.

## Expanded coast and touchpad input

The fishing Blueprint's water bounds now come from the actual tagged
`TRG_WaterZone` box at BeginPlay. Cove and Ruins span Y = −3000…3000, matching
their expanded coast; the original beach keeps its original bounds. Maximum
cast range remains 18m. Aim, hook water checks and line handling share the
updated fields.
The two Ruins trees formerly put walkable foliage islands across the outer
coast. They now sit in the rear garden; navigation is rebuilt after relocation.

All reel routes use the shared native session. Both wheel directions and the
wheel axis feed the same .4s intent window, deduplicated per frame. QTE input
consumes scroll but does not require a quiet interval afterward: the next pulse
resumes reeling. The old .24s Blueprint delay and discrete wheel route are
disconnected. Pauses and short AI idle periods do not release a target.
Temporarily blocked routes retry at .25s intervals for up to two seconds;
blocked movement does not add line wear. A failed path is distinct from line
depletion. Capture distance matches navigation's arrival tolerance.

Line upgrades retain the old levels and add **165 → 185 → 210** at **240 / 360**
seaweed. See [line progression](line-upgrades.md).

Reproduce the asset and focused checks after compiling the plugin:

```sh
python3 Scripts/run_editor_python.py Scripts/import_gallery_update.py
python3 Scripts/validate_project.py tests --filter HumanFishing.Gallery
python3 Scripts/validate_project.py tests --filter HumanFishing.Line
python3 Scripts/validate_project.py smoke --gallery --audio
```

Run the import in editor mode: UE 5.2's navigation build requires the editor
world rather than the Python commandlet.
