# Click challenges, ocean persistence and visitor update

## Input and QTEs

Scroll remains the normal reel input. Each challenge shows a 0.6s preparation
cue, then a large left-click count and countdown. Click anywhere in the viewport;
holding/repeat events do not count. Normal line wear and pulling pause during
preparation, input and the 0.45s result feedback. Failure normally costs 20 line
once. The Doctor's two-stage trials cost **45**, retry on failure, and include
rhythm windows; see [the current encounter](doctor-encounter.md).
Scroll is consumed throughout. The next wheel pulse after feedback resumes
reeling; no quiet interval is required. The later conservatory update adds a
0.4s touchpad intent window; see [current controls](pearl-conservatory.md).

| Trigger | Requirement |
| --- | --- |
| Ordinary shore tension, 4s of sustained effective pulling | 4 clicks / 2s |
| Pulse visitors, each 4s of effective pulling | 5 clicks / 2.5s |
| The Doctor, at 20/40 percent | 8 clicks / 3s |
| The Doctor, at 55/85 percent | Four beats, at least three hits, ±0.20s |
| The Doctor, at 70/95 percent | 10 clicks / 3s |
| Oracle, after 2.4s of effective pulling | 6 clicks / 3s |

The shared `FHumanFishingClickQTE` state owns preparation, count, timeout and
single result settlement. `AHumanFishingBeachCrowd` owns gameplay input during a
challenge; Slate renders it in logical coordinates. Old Canvas brace text and
stop-scrolling penalties are superseded. Pause freezes challenges; cancellation,
death and world travel remove their owning session.

## Stable prices and longer visits

Prices are integer seaweed per occupied cell, with no additive base payout.
`SeaweedPerCellOverride` is configured per character; a zero override uses the
rarity default. All sale, quote and shark-theft comparisons share the catalog
query. Existing backpack contents use the updated values without random rerolls.

| Rarity | Visit seconds | Fixed cell prices |
| --- | --- | --- |
| White | 90–120 | Tourist / Casual Woman 2 |
| Green | 80–105 | Farmer 3; Lifeguard 4 |
| Blue | 70–95 | Worker 5; Delivery Rider 6; Surveyor 7 |
| Purple | 60–85 | Businessman 8; Surf Instructor 9; Curator 10 |
| Gold | 50–75 | Diver 15; Photographer 18; Navigator 20 |
| Red | 45–60 | The Doctor 100 (two-stage encounter); Tide Oracle 48 |

## Persistent ocean population

Save version 8 stores `FHumanFishingOceanThreatState`: an active-play clock,
the next arrival deadline, and at most two sharks' identities, transforms and
stun deadlines. Versions 1–7 initialize this state while retaining prior
migrations, balances, catches, keys, equipment and placements.

The first dive schedules a patrol about 45s later. New arrivals are at least
360s apart; at capacity no queue accumulates. Timers advance in every playable,
unpaused world, including beaches, and stop in loading, pause and offline time.
Returning restores the same population, clears pursuit and grants 20s of entry
protection. A pending arrival announces itself for five seconds, then starts its
next six-minute interval from the actual spawn time.

Blue Jellyshock (12) stuns one shark for 180s; repeated hits refresh rather than
stack. Stunned sharks still occupy slots. A waking shark warns at five seconds
and retreats for ten seconds before chasing. Violet Jellyshock (35) defeats one
individual and postpones every new arrival until at least 360s after that kill.
Map unloading only snapshots actors; it never counts as a defeat.

Spawn anchors are outside the view, at least 25m from the fish and 10m from the
shop and entrances, and must pass a collision check. Unavailable positions retry
after ten seconds. Major state changes save immediately; normal clock changes
use the existing five-second autosave batch. Developer previews isolate state.

## Model, entrance and UI art

The Oracle uses fitted shoulder/elbow/wrist joints and a dedicated, smoothly
blended upper-limb IK layer after the existing body pose. The independent rigid
staff and fused grip seam follow `Wrist_R`; lower-body fixes and UVs are retained.

The moon arch's imported convex collision filled the visible doorway. Its
visual mesh now has collision disabled; separate hidden column/lintel/base
colliders leave the opening clear. Door leaves retain their key-controlled
collision and opening animation. The interaction volume reaches the front.
Nearby world labels yield to one screen-space instruction.

The illustrated moon key replaces the old model render in the shop and locked
entrance. The built-in image-generation tool used the Cove key as its style
reference. Source: `SourceArt/UI/T_UI_MoonKey-illustrated.png`; prompt/provenance:
`SourceArt/UI/moon-key-illustrated.json`. Runtime size is 512px, with alpha and
aspect ratio preserved. Key geometry is no longer generated or imported.

Gold and red catches use original ascending C-major chime compositions, about
2.1s and 4s. QTE start/click/success/failure and distant arrivals have separate
soft cues. All follow the existing Master/Effects mix.

Reproduce after building the plugin:

```sh
python3 Scripts/prepare_audio_assets.py
python3 Scripts/run_editor_python.py Scripts/apply_gameplay_update.py --commandlet
python3 Scripts/validate_project.py tests --filter HumanFishing.Update
python3 Scripts/validate_project.py smoke --update --audio
python3 Scripts/package_macos.py
```

See [validation](validation.md#click-qte-oracle-arms-and-ocean-persistence--3-december-2026)
for scoped checks and captures. The illustrated key is also shown in the final
[shop capture](media/moon-key-shop.png).
