# The Doctor: two-stage encounter

The stable catalog/save ID remains `Elijah`; display name is The Doctor. His
3×3 footprint and ordinary spawn eligibility are retained. The sale value is
now **900 seaweed**, shared by both appearances and all catalog value queries.

## Hook, transition and trials

A hook relocates him to a collision-checked NavMesh point, normally 8–10m from
the landing goal. A second relocation accompanies the outfit change at 50%.
Candidates require a complete path and at least 7.5m direct separation. If no
safe candidate exists, mandatory checkpoints and minimum effective-pull time
still prevent a point-blank instant capture. The transition pauses input,
movement and ordinary line wear for one second; it uses an existing gold burst.

| Progress | Trial |
| --- | --- |
| 20%, 40% | Eight clicks within 3s |
| 50% | One-second outfit transition and safe relocation |
| 55%, 85% | Four rhythm windows, at least three hits |
| 70%, 95% | Ten clicks within 3s |

Rhythm beats arrive at 0.8, 1.6, 2.4 and 3.2 seconds, with ±0.20s tolerance.
The moving indicator, four target windows and short audio cues show when to
click. A duplicate press in an already-hit window is ignored; missed/off-beat
windows count as errors. Two errors fail the trial. Holding the button is not
repeated input. Each failure deducts **45 durability once** and retries the same
checkpoint; only success advances it. Trials and result feedback pause ordinary
wear and pulling. Scroll inertia is discarded; the next fresh scroll resumes.

The Net makes him the lead even if another visitor entered first, keeps the
other passenger and cannot land him before all six trials succeed. The maximum
210-durability line has a conservative budget for two 10.5m routes plus one
failed trial. Extended balance remains a playtest decision.

## Appearance, rig and persistence

The supplied second-outfit mesh retains 4,932 triangles, its original UV atlas
and one material slot. Base color is 2048px, normal/face paint 1024px and portrait
512px. Face paint is projected through a separate UV channel. A matte backing
removes a baked cape blemish. Runtime mesh swaps clear previous material
overrides before assigning the new outfit, preventing stage-one atlas textures
from being displayed on stage-two geometry.

Head/collar stabilization and masked cape wind reuse the first outfit's system.
The second outfit uses its fitted bind stance with bounded procedural shoulder,
arm and leg rotations, rather than the old character's joint translations and
arm IK. This preserves the asymmetric hand-on-hip sculpt and avoids shearing
at shoulders, wrists and groin. Portraits retain their aspect ratio. Old
captures keep the full outfit; new encounters store `Ragged` in backpack,
conservatory and v12 saves. Versions 1–11 default existing catches to `Original`;
IDs, placements and other progress are retained. Failed encounters, cancelled
casts and duplicate award callbacks grant nothing.

## First-capture collection assist

Only Moonlit Ruins gets the assist. After all other catalog entries have been
caught, an uncaught Doctor has exactly **30% per eligible natural arrival**.
The remaining 70% excludes him from the ordinary roll. A full crowd or an
already-present Doctor blocks it. Failure retains eligibility; the first
successful backpack entry permanently ends it through existing collection data.
Shore and Cove retain ordinary rules. A 50,000-sample production-picker audit
measured 29.788% in the ready Ruins context; missing/complete contexts retained
ordinary rates. No test catch was inserted into the player's save.

## Reproduction and verification

```sh
python3 Scripts/build_macos.py
python3 Scripts/run_editor_python.py Scripts/import_doctor_phase2.py --commandlet
python3 Scripts/validate_project.py tests --filter HumanFishing.Doctor
python3 Scripts/validate_project.py tests --filter HumanFishing.Moon
python3 Scripts/validate_project.py smoke --doctor-encounter --audio
python3 Scripts/validate_project.py smoke --doctor-review --width 1920 --height 1080
python3 Scripts/validate_project.py blueprints
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --doctor-encounter --audio
```

The smoke uses a disposable profile. It starts a point-blank encounter, fails
one trial deliberately, passes both phases, checks actual material ownership,
repeats with the real Blueprint Net, stores a second-outfit exhibit, then saves
and continues alongside an old full-outfit catch. Final validation results and
media are recorded after the package check.

The separate review fixture captures front, side, back, face, quarter, walking
and struggle views from the actual game renderer. It holds encounter logic
while animation continues, hides the HUD and adds a temporary camera fill light
to inspect dark material seams. This inspection light is not saved into a map
or enabled in normal play. The user approved these views before packaging.

Review — 4 December 2026: native build and the 1920×1080 review fixture **PASS**.
Eight original PNGs, the runtime log and SHA-256 manifest are retained under
`Saved/DoctorPhase2Review/InGameReview-20261204`. The review checks the actual
second-outfit material and settled head/neck position, scale and angular bounds.
Front, side, back, face, quarter, walking and struggle stills were inspected
after replacing the old arm/hip pose. The prior large wrist/shoulder/groin folds
are absent in these views. These are source-game captures with inspection fill,
not renders from Blender.

Release — 4 December 2026: all five configured maps cooked successfully and
`Build/Mac-Walkthrough/HumanFishing.app` was updated. Blueprint compilation
reports **0 errors, 0 warnings**. Source and packaged `--doctor-encounter --audio`
flows both **PASS**, including all six trials after a deliberate miss, the
real Blueprint two-person Net haul, duplicate-award protection, original/new
outfit persistence and the 900-seaweed catalog value. Doctor and Moon focused
automation suites passed **3/3 each**. The scoped spawn audit is retained in
[first-doctor-spawn-audit.json](first-doctor-spawn-audit.json).

The app passes ad-hoc signature verification and startup; no `.sav` is bundled.
All validation used a disposable profile; player saves were not changed. A
separate Retina pointer sweep and extended balance session were not repeated.
The second outfit adds **5.918 MiB** of cooked asset payload. Exact sizes,
hashes and the executable fingerprint are in
`SourceArt/Elijah/PhaseTwo/resource-budget.json`. Runtime logs and the saved
exhibit capture are archived under `Saved/DoctorPhase2Review/ReleaseValidation`.

The compact GIF below uses four actual packaged-game frames, cropped/scaled
with macOS ImageIO. It shows cape motion without the inspection fill light;
it is a short appearance preview rather than a complete encounter recording.

![Packaged second outfit](media/doctor-phase-two.gif)

## Larger motion revision — 4 December 2026

The second outfit keeps the same mesh, skin weights, reference pose, UVs and
rigid head/neck safeguards. Walking thigh/knee arcs increase from 7°/4° to
11°/7°; struggle adds a small leg response. Chest roll grows from 0.8° to a
bounded 2–4.5°. The free arm uses a 2–10° shoulder arc while preserving the
authored elbow and wrist frame. The hand-on-hip arm uses 28% of that amplitude.
All movement remains branch rotation around existing joints.

Only the requested motion check was rerun: `smoke --doctor-motion` goes directly
to the second outfit and checks idle, walk, struggle and their maximum blend.
It measured 14.41° at the free upper arm including chest roll, and 12.50° at
the thigh. Every bone retained its reference scale and parent-joint distance
through the preview; head/neck bounds also passed. Front/side/back and moving
frames showed no recurrence of the earlier shoulder, wrist or groin folds.
Encounter, shop, inventory and migration tests were not repeated for this
animation-only revision. Evidence is in
`Saved/DoctorPhase2Review/LargerMotion-20261204`.

The Mac app was re-exported successfully with this revision. Startup and
signature verification passed; its cooked skeletal mesh payload is unchanged.

Release finalization: the unfinished editable-keyframe experiment was removed
at the user's request. The published implementation keeps the validated
procedural motion above. After restoring it, the focused motion check passed
again, all 15 catalog entries and the 900-seaweed value were retained, and the
catalog has no references to the discarded animation assets.

![Larger motion in the focused game preview](media/doctor-larger-motion.gif)
