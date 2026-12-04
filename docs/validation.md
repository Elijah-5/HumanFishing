# Validation — 20 November 2026

## Progressive beach population — 4 December 2026

The actual maps previously had caps of **8 / 6 / 12** for the original shore,
Scenic Cove and Moonlit Ruins. Cove also had no opening top-up despite its
expanded coastline. The revised caps are **8 / 12 / 18**, with Cove/Ruins opening
targets of **8 / 12** and arrival intervals **7–10 / 4–7 seconds**. The original
shore stays at its authored 8-person cap and 10–16-second interval. Rarity,
capture thresholds, unique-visitor policy and visit durations are unchanged.

The updated source compiles. A real Standalone three-map fixture passed with
an isolated fresh profile and no developer spawns, modified spawn intervals or
capture grants. It observes 50 game seconds per map at 2× world time dilation:

| Observation | Original shore | Scenic Cove | Moonlit Ruins |
| --- | ---: | ---: | ---: |
| Opening sample | 1 | 8 | 12 |
| After 50 observed game seconds | 6 | 12 | 18 |
| Cap | 8 | 12 | 18 |

Both samples satisfy **Shore < Cove < Ruins**, and no live count exceeded its
cap. This is a short population regression, not a long-session balance study.
The updated five-map Mac cook/package and isolated startup also pass, with
0 cook errors and 0 warnings; the current Mac app contains these map settings.
Reproduce with `python3 Scripts/validate_project.py smoke --population`.
`Scripts/tune_beach_population.py` changes only the authored crowd settings;
it does not regenerate map scenery. The opening wave uses coastline bands,
and failed entries try alternate positions before a one-second retry.

## Compact backpack HUD — 3 December 2026

The read-only lower-left occupancy preview compiles and the five-map Mac
package passes with 0 cook errors / 0 warnings. The existing packaged Net
smoke passes; visual review at 1280×720 confirms two captured visitors occupy
12/16 cells with 4 free, shown as separate rarity-colored footprints on a
small translucent panel. No textures, save fields or input handlers were added.

## Integrated Net and local expansion — 3 December 2026

The integrated UE 5.2.1 source compiles. **38 / 38** named project automation
tests pass, including both branches' legacy save layouts, Net ownership and
the existing bait, line, backpack, gallery, audio, shark and tutorial checks.
The validation runner now returns a failing exit status if a named project
test fails, even when the engine process itself returns zero.

| Final check | Result |
| --- | --- |
| All project Blueprints | Passed, 0 errors / 0 warnings |
| Five-map Mac cook, package and startup | Passed, 0 cook errors / 0 warnings |
| Asset Registry closure | 155 roots, 541 reachable packages, zero missing project dependencies |
| Packaged Net, 1280×720, sound enabled | Actual Blueprint deployment, collision overlaps, two distinct catches, sparse wheel + click QTE, one bait charge, one celebration, reusable Net, empty-net pause/refund and duplicate landing protection passed |
| Packaged gallery, 3456×2168 fullscreen, sound enabled | Real pointer deposit, exact-cell retrieval, berth swap, saved continuation, expanded Cove/Ruins aim + navigation, and ordinary sparse-wheel/QTE capture passed |

The refund fixture explicitly moves any older wandering visitors away before
testing an empty net. An occupied net correctly consumes its bait even if it
is subsequently cancelled. Input assertions run after the next input tick;
the line is checked while hooked, before the normal successful-catch reset.

Reproduction:

```sh
python3 Scripts/build_macos.py
python3 Scripts/validate_project.py tests
python3 Scripts/validate_project.py blueprints
python3 Scripts/run_editor_python.py Scripts/audit_assets.py --commandlet
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --net --audio
python3 Scripts/validate_project.py smoke --packaged --gallery --audio --width 3456 --height 2168 --fullscreen
```

All gameplay fixtures used the disposable validation profile. Player saves were
not modified. The current Mac app is under `Build/Mac-Walkthrough`. See
[merge decisions](net-integration.md) for the three-way Blueprint/catalog
resolution and v11 save compatibility. Long-session balance and manual listening
on other hardware remain play-test work.

## Contextual tutorials, gallery particles and drag transfers — 3 December 2026

The current source plugin compiles on UE 5.2.1. **35 / 35** named project
automation checks pass, including the new v1–v9 tutorial migration, tutorial-only
reset, retained progress, exact-cell retrieval, swaps and atomic failed transfers.
All project Blueprints compile with **0 errors and 0 warnings**. The Asset Registry
audit follows maps, catalog, native loads and explicitly cooked folders: **154
roots, 539 reachable packages, zero missing project dependencies**.

The isolated source onboarding smoke passed first-use shore detection, paused
movie time, continuing/replaying a tutorial and no repeat after completion. It
spawned a shark inside the ocean with a clear approach, checked one actual arrival
cue, then deliberately blocked every spawn candidate: no ghost record, repeated
warning or direction marker was created. The source gallery smoke passed real
pointer-driven deposit, exact-cell retrieval, occupied-berth swap, unchanged
capture IDs and saved continuation, plus the existing sparse-scroll/QTE checks.
The gallery systems use separate near, far, crown and deposit-bloom assets. Every
final system and particle script passes an explicit compiled-VM error check. This
avoids UE 5.2's unimplemented individual-emitter switch and the position-type
conversion in its stock orbit module. A lightweight component transform provides
rotation while Niagara handles emission, upward movement, lifetime and fading.
Final packaged visual verification is recorded below.

Reproduction:

```sh
python3 Scripts/build_macos.py
python3 Scripts/run_editor_python.py Scripts/create_gallery_particles.py
python3 Scripts/run_editor_python.py Scripts/finalize_onboarding_assets.py
python3 Scripts/validate_project.py tests
python3 Scripts/validate_project.py blueprints
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --gallery --audio
python3 Scripts/validate_project.py smoke --packaged --onboarding --audio --width 3456 --height 2168 --fullscreen
python3 Scripts/report_onboarding_budget.py
```

All gameplay fixtures use `/private/tmp/humanfishing-validation-profile`. They do
not top up, reset or otherwise modify the player's real save slots. The engine's
previously documented `VectorRound32-FloatMax` startup self-check remains visible;
it is separate from the 35 passing project tests. These checks do not replace
long-session play, physical trackpad feel or manual listening on other hardware.

Final packaged results:

| Check | Result |
| --- | --- |
| Five-map Mac Development cook, archive and startup | Passed, 0 cook errors / 0 warnings |
| 1280×720 gallery smoke | Passed: real drag in/out, exact cells, swaps, saved identities and scroll/QTE regression |
| 1280×720 final onboarding smoke | Passed after the overlay/focus correction, including the gallery movie and actual deposit |
| 3456×2168 fullscreen onboarding smoke | Passed: paused movies, non-repeating tips, gallery coach inside a paused menu, actual drag completion and shark success/failure alerts |
| Visual review | Brighter shadowless gallery fill, purple/gold/red particles, separate overhead crown, portraits/movie aspect ratio and readable coaching above the UMG dimmer |
| Incremental cooked content | 4.784 MiB teaching movies + 0.244 MiB particles = 5.028 / 8 MiB |

The gallery coach initially sat below the management dimmer. Its viewport layer
and focus return were corrected, then the fullscreen fixture was repeated on the
updated package. `docs/media/tutorial-gallery-retina.png` records the corrected
layer; `gallery-red-display.png` and `gallery-particles.gif` show final live effects.

Environment: Unreal Engine 5.2.1, Apple Silicon macOS, installed Xcode 26.6,
with the scoped 15.4 build-version shim described in the README.

| Check | Result |
| --- | --- |
| Final runtime and editor plugin compilation | Passed |
| Equipment focused checks | 6 / 6 passed: purchases, sprint, v2 migration, temporary shark stun, aim cone/prediction, violet stock and v3 migration |
| Final focused `HumanFishing.Shop.BackpackUpgrade` check | Passed |
| Packaged equipment smoke, 1280×720 | Passed: shop, expansion, swimming/jaw animation, normal stun/recovery, blocked launch without spending, point-blank aiming and violet defeat with separate stock |
| Packaged Retina-sized layout, 3456×2168 | Passed: same short equipment flow; shop portraits, currency and both jellyfish icons inspected for uniform proportions |
| Walkthrough Development app build and cook | Passed: 0 cook errors, 0 warnings; archived Mac app |
| Packaged app startup | Passed: isolated profile, NullRHI startup and clean exit; Retina capability enabled |
| Earlier `HumanFishing.*` automation | 10 / 10 passed before the final backpack/UI refinements |
| Earlier compile of all Blueprints | 0 errors, 0 warnings |
| Earlier Mac cook of all four maps | 0 errors, 0 warnings |
| Asset Registry after template removal | 0 missing project dependencies |
| Ocean scene captures | Inspected; corrected prop rotation and overexposure |
| Isolated Standalone flow | Passed: 19 stages, including purchase, refund, consumption, key, Cove round trip and continue |
| Native Retina pointer check | Passed with the user's physical mouse: green-button native fullscreen, quantity controls, purchases and details; 3456×2168 backing view with origin 0,66 |

At the user's request, final verification was limited to plugin compilation,
focused equipment checks and one short equipment smoke run. A later request for a
walkthrough build reran the necessary cook/package and one simple packaged startup;
the full travel flow was not repeated. The expansion test covers
purchase cost, repeat-purchase rejection, the fifth column, preserving existing
positions, load fraction, and in-memory save serialization/validation.

Automation covers stock, affordability, quantity and overflow bounds, zero-stock
cast rejection, reserve/retrieve/commit/failure and repeated settlement, unlimited
Dollar bait, merchant acceptance of Flash, Flash bonuses, key repeat purchase,
v1 migration and one-time compensation, existing shop redemption/upgrades, and
shark state/load/theft rules.

`validate_project.py standalone` uses a disposable profile under `/private/tmp`.
It tests capture registration and redemption, purchases, the real fishing
inventory interfaces, key gating, map travel, Arrival spawn selection, saving and
continuing. It captures the native game UI at 1280×720 and 1920×1080. The fixture
does not replace manual assessment of visitor aiming/reeling feel.

On this Xcode/macOS combination, UE's startup math self-check logs
`VectorRound32-FloatMax`. This precedes the project suite; all ten earlier named project
tests and the final focused expansion test pass. The earlier Blueprint/cook commandlets finished successfully. Logs retain
this engine diagnostic instead of suppressing it.

Generated reports, logs and images: `Saved/Validation` (ignored by Git). No player
profile, old packaged build or Git history was modified by validation.

Final quick checks can be reproduced with:

```sh
python3 Scripts/build_macos.py
python3 Scripts/validate_project.py tests --filter HumanFishing.Shop.BackpackUpgrade
python3 Scripts/validate_project.py tests --filter HumanFishing.Equipment
python3 Scripts/validate_project.py smoke
```

## Short Mac performance capture

Two packaged-game captures used the same initial Deep Ocean view, a 1280×720
window, no audio and separate disposable profiles on the M1 Max. Each recorded
600 frames; the first 120 were discarded. These are short scene samples, not
a guarantee for every map or fullscreen resolution.

| Timing, milliseconds | Previous mean / p95 | Updated mean / p95 |
| --- | ---: | ---: |
| GPU | 12.99 / 13.34 | 4.78 / 4.94 |
| Render thread | 2.78 / 2.99 | 1.46 / 1.56 |
| RHI thread | 4.75 / 5.06 | 3.23 / 3.46 |
| Game thread | 1.00 / 1.07 | 1.01 / 1.11 |
| Frame interval | 13.67 / 14.11 | 16.67 / 16.79 |

The updated frame interval reflects the intentional 60 FPS cap. GPU work fell
about 63% with the lighter effects and 75% scene render scale; UI remains native
resolution. Raw summaries are `Saved/Validation/performance-before.json` and
`performance-after.json`. Reproduce a current sample with
`python3 Scripts/benchmark_macos.py --label after` while other game/editor windows
are closed.

The smoke run uses the same disposable profile and stops after its short shop/equipment check;
it does not replay the 19-stage end-to-end fixture. Manual follow-up is left to
the user: fishing/reeling feel, travel-zone placement, scene brightness, shop
quantity controls and selling, and other resolutions/displays. The native
fullscreen purchase/quantity/details check was completed on this Mac. Automated
coordinate clicks retained an old system-cursor position in UE; a temporary input
probe identified that automation limitation, and the user confirmed physical
mouse clicks worked. The probe was removed after verification.

The Jellyshock presentation update uses the cooked app for visual checks so
editor-only shader compilation does not delay inspection. Captures include
`JellyshockModel1280`, `JellyshockBurst1280`, `VioletJellyshockModel1280`,
`VioletJellyshockBurst1280`, and corresponding `3456` captures under
`Saved/Validation/Images`. Normal impacts have two soft-edged pressure rings,
eight arcs and eighteen bubbles; violet hits remove the first shark and use
three rings, sixteen arcs and twenty-eight bubbles. Four simultaneous bursts
are allowed. The brief opaque flash is hidden before it can become a dark ball.

Current reproduction commands:

```sh
python3 Scripts/validate_project.py tests --filter HumanFishing.Equipment
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged
python3 Scripts/validate_project.py smoke --packaged --width 3456 --height 2168
```

README demos use `smoke --packaged --readme-capture` to record actual 1280×720
gameplay frames. The short fixture removes the map's other sharks before spawning
its target so a passing patrol cannot intercept the test shot. The optional capture
mode writes PNG sequences under `Saved/Validation/ReadmeFrames`; the macOS ImageIO
encoder preserves frame proportions and capture timing. See the README for commands.

## Audio update — 2 December 2026

| Check | Result |
| --- | --- |
| Final audio runtime/editor plugin build | Passed on UE 5.2.1 / Apple Silicon |
| `HumanFishing.Audio` automation | 3 / 3 passed: catalog references/loop flags, warning/repeat gates, independent volume defaults and bounds |
| Source WAV checks | 30 finite, non-silent, unclipped PCM16 files; 44.1kHz; output recipes and source hashes recorded |
| Audio Blueprint import | Passed; existing Tick and durability execution links retain their original destinations |
| Mac Development cook/package/startup | Passed: 0 cook errors, 0 warnings |
| Packaged `smoke --audio` | Passed with an active native audio output device and a disposable profile |
| Audio page | Inspected at 1280×720; three sliders and percentage readouts visible |

The audible smoke checks one ocean environment loop, starting/stopping the reel
loop, throttling repeated feedback, the real fishing Blueprint property schema,
splash/hook/low-line/break cues and silent voluntary cancellation, normal/violet
launch and impact counts, preference persistence and final loop cleanup. It also
retains the short shop/equipment assertions. Player saves are not used.

The initial volume test fixture created a subsystem without its required game
instance owner. Its ownership was corrected; the final three-test run passes.
UE's previously documented `VectorRound32-FloatMax` startup diagnostic remains
visible in the automation log and does not fail these named project tests.

Relevant logs are `Saved/Validation/tests-HumanFishing-Audio.log`,
`Saved/Validation/smoke.log` and `/private/tmp/humanfishing-package-ue52/package.log`.
`docs/media/audio-settings.png` is the selected settings capture. Further balance,
long-session repetition and additional hardware listening are left to the user;
the full gameplay/travel regression suite was not repeated for this update.

## Backpack tiers and categorized feedback — 2 December 2026

| Check | Result |
| --- | --- |
| Final runtime/editor plugin build | Passed on UE 5.2.1 / Apple Silicon |
| `HumanFishing.Shop.Backpack` automation | 2 / 2 passed: five grids, four prices, bounds, retained positions, insufficient funds, max-tier rejection and v1–v4 migration |
| `HumanFishing.Audio` automation | 4 / 4 passed: catalog, repeat gates, volumes, rarity mapping and single-dispatch UI actions |
| Prepared audio | 45 finite, non-silent PCM16 / 44.1kHz WAVs; 47 catalog events; only selected CC0 source clips retained |
| Mac Development cook/package/startup | Passed: 0 cook errors, 0 cook warnings; current app replaced successfully |
| Packaged audible smoke, 1280×720 | Passed |
| Packaged audible smoke, 3456×2168 Retina | Passed |
| Visual inspection | All five 720p grids plus 20- and 36-slot Retina grids fit their frames; cells remain square, portraits retain aspect ratio and buckles stay centered |

The backpack tests check old saves before and after v5 migration, preserve item
coordinates and other progress, and verify that the original v1 compensation
runs only once. Upgrades add space without rearranging existing catches. Each
grid's exclusive right/bottom boundary and full-capacity rejection are covered.

The audible smoke buys through 16 → 20 → 25 → 30 → 36, rejects another upgrade,
and exercises the shared button action wrappers. It confirms one sand landing
cue and no water splash for the beach cast, one cue for each successful rarity,
and no celebration for a rejected full-backpack catch. Gold and red receive
their complete roughly two- and four-second phrases. Environment/reel cleanup,
volume persistence and normal/violet equipment checks also pass. Runs use the
disposable validation profile; player saves were not changed.

Screenshots and runtime logs are under `Saved/Validation/Images`,
`Saved/Validation/smoke-backpack-1280.log` and
`Saved/Validation/smoke-backpack-retina.log`. Named test logs are
`tests-HumanFishing-Shop-Backpack.log` and `tests-HumanFishing-Audio.log` in the
same validation directory. Cook output remains in
`/private/tmp/humanfishing-package-ue52/package.log`. The audio device reports a
sample-rate query warning at startup, then initializes and completes both runs.

Rendering and input use the same dynamic grid geometry; pointer mapping was not
changed in this update. These runs do not replace a physical fullscreen click
check on every display. Longer listening, mix balance and play sessions are left
to the user; no broad gameplay regression run was added.

## Moon expansion and illustrated portraits — 3 December 2026

Final app: `Build/Mac-Walkthrough/HumanFishing.app`, UE 5.2.1, Mac arm64
Development. The supplied Meshy Oracle replaces the earlier model studies.
Its skinning is rebound to the original game's joint reference bases. The four
illustrated portraits use final-model screenshots and existing game art as
references, preserving identity, costume, 4/6/6/9-cell footprints and aspect ratio.

| Check | Result |
| --- | --- |
| Editor plugin and Mac game compilation | Passed |
| All project Blueprint compilation | 0 errors, 0 warnings |
| Five-map cook/package | 0 errors, 0 warnings; successful package and startup |
| Five-map asset dependency closure | 38 roots, 494 reachable packages, 0 missing |
| `HumanFishing.Moon` focused automation | 2/2 passed: key economy, v1–v5 migration, one-shot compensation, eligibility and phase boundaries |
| Standalone region flow, 1280×720 | Passed, including six initial visitors / 12 cap, exact model references, four valid catches, MoonTide single penalty, key purchases, both round trips and v6 continue |
| Real-pointer drag flow, 1280×720 with audio | Passed: left/right sale, one sale coin cue, discard confirmation/Keep, vertical/outside-window/Esc cancellation and confirmed deletion |
| Final packaged region flow, 1280×720 | Passed with final illustrated portraits and hinged doors |
| Final packaged Retina fullscreen, 3456×2168 | Passed with actual `WindowedFullscreen` viewport; real-pointer drag, buttons, four new portraits and old Farmer art shown together |
| Cooked changed asset packages | Conservative 5.078 MiB, regional asset budget 20 MiB |

The pause discard bands were initially painted outside their centered widget's
hit area. Drops now bubble through the full pause surface into the same shared
grid geometry. Shop, relocation and pause drops share a settled flag and catch-ID
validation. The final tests check exact sale values and confirmed removals by ID.
Purchase/sale/upgrade feedback has one result owner.

The initial-wave generator retries positions for the same rolled character when
a decoration blocks a spawn. It switches to the normal 8–12s interval after the
sixth arrival; retries do not add a second rarity roll. Cove retains its six-person
cap and 10–16s interval. Authored weight tables are checked directly in both maps.

A six-second natural-crowd sample in the packaged Moon map collected 24 spot
samples: mean **16.679 ms**, p95 **16.697 ms** at the current 60 FPS cap. Loading
frames above 250ms are excluded. Longer full-population sessions and balance are
left for playtesting.

Final captures:

- [World models](media/moon-models.png)
- [Four illustrated portraits at 1280×720](media/moon-portraits.png)
- [Retina fullscreen, old and new art together](media/moon-portraits-retina.png)

Runtime logs remain under ignored `Saved/Validation`: `moon-packaged-1280.log`,
`drag-packaged-retina.log`, `drag-1280-summary.txt`, `tests-HumanFishing-Moon.log`
and `blueprints.log`. The latest package log is
`/private/tmp/humanfishing-package-ue52/package.log`; raw images remain in
`Saved/Validation/Images`. The fixtures use disposable profiles; player slots
are preserved. The packager uses a scoped Xcode 15.4 declaration, the real compiler
and local ad-hoc signing. Its optional Developer ID attempt is bounded to avoid
waiting for certificate/keychain access during a local coursework build.

```sh
python3 Scripts/validate_project.py smoke --packaged --moon
python3 Scripts/validate_project.py smoke --packaged --drag --audio --width 3456 --height 2168 --fullscreen
python3 Scripts/report_moon_budget.py
```

## Line levels and walkthrough refill — 3 December 2026

The latest Mac app adds five paid line upgrades: 60 → 75 → 90 → 110 → 135 → 165
durability, priced at 12 / 30 / 60 / 100 / 160 seaweed. Save version 7 maps legacy
owned lines to level 1 and preserves version 6's Moonlit Ruins access.

`HumanFishing.Line.Progression` and `HumanFishing.Line.Migration` both passed.
They cover every price and capacity, insufficient funds, maximum rejection,
serialization, and owned/unowned v1–v6 migration with progress/key preservation.
The packaged `--line` smoke passed the gameplay capacity API at every tier,
dynamic next-price/max shop states, save/continue and exact retained balance.
The final cook reports zero errors and warnings; application signature validation
also passed. Relevant logs are `Saved/Validation/tests-HumanFishing-Line.log`
and `Saved/Validation/line-upgrades-packaged.log`.

Both existing Mac walkthrough slots, including their A/B recovery copies, were
backed up and raised to 5,000 seaweed. A read-only check after the packaged smoke
confirmed 5,000 and valid checksums in all four real save files. The smoke used
the separate disposable profile. See `Saved/WalkthroughSaveReport.json`.

![Line upgrade showing current and next durability and the next price](media/line-upgrades.png)

## Cast reach and visitor rig repair — 3 December 2026

The packaged motion smoke passed the actual fishing actor's UpdateAim path at
**18 m maximum** and **1.5 m minimum**. The shared preview/cast endpoint is used
by both surface and flying casts. The original visitor and all four new visitor
meshes loaded together after the +90° yaw geometry alignment and reference-axis
repair. All Oracle material slots are assigned to the original albedo material.

The Oracle staff is an independent rigid prop, including its previously fused
ground-contact seam. Twenty-seven non-wood tip remnants were removed. Incorrect
pelvis weights on the inner sandal edge were replaced; neighboring garment and
joint weights were smoothed. Imported-pose diagnostics sampled idle, struggle,
water entry/reel/return and two walk phases without the prior long stretched
seams. This is a focused regression check, not an exhaustive animation review.

A **15.935 s / 63-frame** close-up was captured from the final packaged app using
the shipped animation blueprint: walking, idle, struggling and restrained water
pose. Screenshot readback samples about four frames per second; the recording
preserves that timing and is not a gameplay performance benchmark. Visual checks
confirmed the textured body and continuous staff through all four stages.
The authored holding-arm pose and ankle roll remain deliberately simplified.

The five-map Mac build/cook completed with **0 errors and 0 warnings**. Startup,
packaged motion smoke and strict deep signature verification passed. The updated
regional cooked-asset upper bound is **5.188 MiB**, below its 20 MiB budget.
Fixtures used the disposable validation profile, preserving the player's slots.
The final app is `Build/Mac-Walkthrough/HumanFishing.app`.

Logs and MP4 are retained under ignored `Saved/Validation`:
`oracle-motion-packaged.log`, `SmokeResult.txt`, `TideOracle-Motion.mp4` and
`OracleMotionFrames`. The model manifest is in `SourceArt/MoonlitRuins/Final`.

![Packaged Tide Oracle animation and rigid staff](media/tide-oracle-motion.gif)

## Click-QTE, Oracle arms and ocean persistence — 3 December 2026

The scoped `HumanFishing.Update` automation run passed all four tests:
`ClickWindows`, `EconomyAndAudio`, `OceanCadence` and `SaveV8`. These cover
preparation/click-count/timeout/pause and single settlement, all 15 fixed
character prices and stay ranges, all new cue mappings, shark cadence and cap,
duplicate defeat, and v1–v7 migrations retaining prior progress. UE 5.2's known
startup `VectorRound32-FloatMax` self-test message occurs before the automation
queue; every requested project test completed with `Result={Success}`.

The source and final packaged `--update --audio` fixtures passed. The actual
fish collision root was swept through the moon doorway at three heights
(−700/−850/−1050), and the nearby world label was hidden while one screen HUD
instruction remained. The former blocker was the imported arch's solid convex
hull. Separate column/lintel/base colliders now leave its front opening clear.

The packaged QTE smoke sends real left mouse press/release events through the
PlayerController input stack. It completes one six-click challenge, consumes
scroll inertia, keeps the fishing route alive during automatic pull suspension,
and verifies one failure cue after a subsequent timeout. The captured HUD shows
the count, remaining time, and a fully visible “LEFT CLICK — anywhere” subtitle.
Gold/red celebration cues are played with sound enabled. This is a short
functional/audible smoke, not a full mix or long-term balance review.

The same managed shark ID and absolute stun deadline survive beach travel and
return; no extra shark appears. A blue stun supports 180 seconds. Defeat removes
that record and moves the next arrival at least 360 active-play seconds ahead.
All fixture saves use `/private/tmp/humanfishing-validation-profile`; the
player's walkthrough slots are untouched.

All project blueprints and the five-map Mac cook completed with **0 errors and
0 warnings**. The packaged startup check and strict deep signature verification
passed. Regional cooked asset packages total **5.187 MiB / 20 MiB**. The current
app is `Build/Mac-Walkthrough/HumanFishing.app`.

Logs retained under ignored `Saved/Validation` include
`tests-HumanFishing-Update.log`, `gameplay-update-source.log`,
`gameplay-update-packaged.log`, and `blueprints.log`. The 1280×720 capture
produced a 13.71-second / 52-frame QTE clip. Screenshot readback controls its
sample rate; this clip is not a performance measurement.

![Click challenge with count and timer](media/click-qte.gif)

![Clear front doorway and one HUD instruction](media/moon-gate-front.png)

![Illustrated moon key in the shop](media/moon-key-shop.png)

The packaged **3456×2168 fullscreen Retina** update smoke also passed. Static
captures confirmed the QTE fits, the single entrance instruction remains clear,
and the key/shop images retain their aspect ratio. QTE press events were routed
through the PlayerController; this is not an exhaustive physical-pointer
calibration test for every UI control. Continuous readback is disabled at this
resolution so capture overhead cannot consume the click window.

The final packaged motion fixture passed and recorded **63 frames / 15.88s** of
walking, idle, struggle and restrained water pose with the shipped AnimBP plus
the new upper-limb layer. Representative samples were inspected for retained
albedo, moving arms, continuous staff and attached grip. The staff is rigidly
held by the right wrist; fingers and ankle roll remain simplified. The README
motion GIF was replaced with this final recording. Additional logs are
`gameplay-update-retina.log` and `oracle-motion-packaged.log`; MP4 previews are
`ClickQTE.mp4` and `TideOracle-Motion.mp4` in `Saved/Validation`.

## Pearl Conservatory, coastal bounds and touchpad reel — 3 December 2026

The focused `HumanFishing.Gallery` and `HumanFishing.Line` suites passed all
four requested tests. Coverage includes all 12 berth prices, insufficient funds,
maximum purchases, ID-preserving storage, full-backpack retrieval protection,
move slots, exclusion from sale/discard/theft, v1–v8 migration, v9 serialization,
duplicate IDs, and line levels 185 / 210. The familiar editor startup
`VectorRound32-FloatMax` self-test precedes the project queue; requested test
results are all `Success`.

All project blueprints compiled with **0 errors / 0 warnings**. The final
five-map Mac cook/package also completed with **0 errors / 0 warnings**;
packaged startup and strict deep signature verification passed. The app is
`Build/Mac-Walkthrough/HumanFishing.app`.

The source smoke and final packaged **1280×720** and **3456×2168 fullscreen
Retina** gallery fixtures passed. Actual Slate pointer input purchased a berth,
selected a backpack catch, deposited it, retrieved the original Oracle and
closed the panel. The paused ocean clock stayed constant. Save/menu/continue
retained capacity, the remaining displays and 210 line durability.

Both expanded beaches were checked at Y = −2400, 0 and 2400. Aim uses the actual
6000-unit water volume, and each section has a complete route from the visitor
lane to the shoreline. The Ruins' former partial routes came from two generated
tree foliage hulls; relocating them to the rear garden and rebuilding NavMesh
removed those islands.

Sparse .32-second wheel pulses moved a real Worker in the fishing Blueprint's
phase 7. A two-second input pause retained the hook with positive durability;
resumed pulses and actual left-click QTE input produced exactly one successful
capture. Axis and discrete events were submitted in the same frame to exercise
deduplication. The fixture ticker runs every .01s for this check; the older .25s
test ticker rounded intended .32s pulses to .5s and was unsuitable for validating
the .4s hold window. This is synthetic input through the real controller stack,
not a physical trackpad gesture recording or a long play/balance session.

Actual packaged views were inspected for the separate glass, neutral interior,
retained portrait aspect ratios, clear corridor and plinth fit. The pendant is
raised above the person, fill lights avoid facial hotspots, and gold/red sparkles
stay outside the face. Shared brightness is `1 + min(2, .18*gold + .30*red)`;
one gold plus one red produces 1.48× baseline. The rarities retain individual
effects without duplicating full-room lights. The cooked gallery set is
**5.433 MiB**; full Content is **155.784 MiB**.

Logs under ignored `Saved/Validation` include `gallery-source.log`,
`gallery-packaged.log`, `gallery-retina.log`, `tests-HumanFishing-Gallery.log`,
`tests-HumanFishing-Line.log` and `blueprints.log`. Tests use the disposable
`/private/tmp/humanfishing-validation-profile`; player slots were not changed.
The final 62-frame, 800px GIF was recorded from the packaged game. Frame readback
affects sample rate, so the clip is not a performance benchmark.

![Packaged conservatory and storage](media/pearl-conservatory.gif)

![Red display with a clear face and raised pendant](media/gallery-red-display.png)

![Fullscreen Retina storage layout](media/gallery-storage-retina.png)

## Doctor two-stage release — 4 December 2026

Approved in-game front/side/back, face, walking and struggle views were checked
at 1920×1080 after fixing material override reuse and template limb deformation.
Doctor automation **3/3**, Moon automation **3/3**, all project Blueprints
**0 errors / 0 warnings**, five-map Mac cook/package **PASS**, ad-hoc signature
and startup **PASS**. Both source and packaged encounter smokes **PASS**:
single hook, two phases, safe warps, six required trials, exact 45-cost retry,
real two-person Net haul, duplicate settlement protection and v12 save/continue
with original and second outfits. The catalog value is 900 seaweed.

The app includes no saved game. Test profiles are disposable, and existing
player slots remain unchanged. Full Retina pointer and long balance sessions
were not repeated. See [encounter details and reproduction](doctor-encounter.md).
