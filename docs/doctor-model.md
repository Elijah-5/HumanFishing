# The Doctor: model, material and cape

The existing red graduate visitor is displayed as **The Doctor**. Its internal
type remains `Elijah`; saved catches, Field Guide progress, exhibit entries and
developer commands retain that stable identifier. This page records the original
outfit's model replacement. The subsequent [two-stage encounter](doctor-encounter.md)
adds a second outfit, changes the reward to 900 seaweed and upgrades saves to v12.
Rarity, footprint and ordinary regional uniqueness rules remain unchanged.

## Source and optimization

Two user-supplied Meshy archives were inspected. The segmented print-oriented
version contains 1,186,350 triangles in seven pieces. The subsequent textured
reference contains only **4,934 triangles**, with matching base-color and normal
maps. The latter is the final geometry source and is **not decimated further**.
The segmented file supplies only nearest-surface labels for identifying the
hat, bear, gown, hands and shoe; its million-face geometry is not imported.
The full archives remain in Downloads and temporary inspection directories.
No CC0 claim is made for supplied Meshy content.

The first 16,450- and 24,300-triangle experiments are superseded. Their torso
preview lost shape/detail through material simplification and aggressive
reduction. The final source retains the supplied low-poly surface and restores
its matching normal map. Face and torso paint are projected continuously across
the original UV seams through two additional UV channels and vertex blend masks.
The rejected whole-atlas repaint is not used.

The final material retains the approved face, chest volume and softer abdominal
definition. Two 2K source maps and two 1K paint maps are shared by one material;
the actual-model backpack/Field Guide portrait is a 512px transparent render.
Final maps, editable models, selected prompts and audits
are retained under `SourceArt/Elijah`; curated game captures are in `docs/media`.
The current game-ready export is in
`SourceArt/Elijah/DoctorGame`.

## Skeleton and held props

The shared visitor hierarchy is fitted to the supplied pose. The hat is rigid
to Head, and the entire bear is rigid to the carrying wrist. The original low
surface is split only along semantic ownership boundaries to avoid one vertex
following two body parts, then joined for export with its UVs/colors preserved.
All 4,934 triangles remain; no vertex is unweighted. The pre-export audit records
79 Blender bones (the armature object becomes the shared extra FBX root).

The upper shoulder/collar region is rigid to Chest. The runtime head/neck frames
retain their authored relation to Chest rather than inheriting the old graduate
clip's neck stretch. A restrained rigid turn (±2.5°) and nod (±1.2°) keep the face
alive without scaling it. The hat follows Head. Shared soft body/gown boundary
vertices use reconciled weights and wind masks, avoiding opened seams.

The existing held-prop arm solver adds restrained motion while keeping the
authored grip coherent. Existing walking, inspection and struggle clips remain
on the common skeleton. Import retains this file's original armature object
transform (zero added yaw) and rebinds its joint axes to the common reference.
The extra yaw used by the hand-authored Moonlit visitors is not applied here.

## Lightweight cape animation

The gown's free panels carry a separate vertex-alpha wind mask. Shoulders,
neck, face, hands, torso, hat and bear have zero cape influence. Wind is restricted
to free panels below 1.30m in the authoring mesh, away from the collar. Two time-based
waves displace the masked panels along their animated normal and vertically;
the UV-based phase follows the garment rather than sliding through world space.
The material's `CapeMotion` parameter starts at 0.75, rises by up to 0.55 while
walking and another 0.25 during struggle. The largest displacement is about
16 cm at full motion. Component culling bounds expand by 15%; the asset bounds
used to size gallery people remain unchanged.

This is vertex-shader wind, with no cloth simulation, new physics bodies or
extra cape skeleton. Game time drives the waves, so they respect pause. The
animation also runs on gallery displays whose preview walk speed is zero.
UE 5.2 hides the world-position-offset enum from Python; the editor library
provides the native material connection. No editor helper is needed at runtime.

## Reproduction

```sh
# Reimport from the final FBX/maps under SourceArt/Elijah/DoctorGame.
python3 Scripts/build_macos.py
python3 Scripts/run_editor_python.py Scripts/import_doctor_model.py
python3 Scripts/validate_project.py smoke --doctor
python3 Scripts/validate_project.py blueprints
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --doctor
```

The focused smoke uses an isolated profile, checks the new appearance through
the old `Elijah` identifier, records idle/walk/struggle cape motion, and stores,
displays and reloads a legacy-ID catch. Player SaveGames are untouched.

## Verification — 4 December 2026

- Editor plugin and Mac Development game compiled successfully.
- Project Blueprint compilation: **0 errors, 0 warnings**.
- All five configured maps cooked and the Mac app was updated successfully.
- Source and packaged `--doctor` smoke: **PASS**. Both inspect the actual
  SK_Doctor pawn, check head/neck position and scale against the authored Chest
  relationship, and bound the rigid head rotation below 3.5°.
- The isolated flow deposits the legacy-ID catch into a real display berth,
  saves, returns to the menu, continues, and verifies the same ID/type.
- Idle, rear walking and struggle frames were visually reviewed at 1280×720.
  The prior sideways import and opened collar/neck seams were corrected.

The final GIFs are recordings of the **packaged application**, cropped and scaled
with macOS ImageIO. They contain no generated animation. Each is under 500 KiB;
the nine-frame excerpts are intended as compact previews, not full-rate video.
Cooked Doctor payload: **10.644 MiB**. Exact counts and hashes are in
`SourceArt/Elijah/doctor-resource-budget.json`; detailed logs remain under
`Saved/DoctorReview`. Extended play and a separate Retina interaction sweep
were not repeated for this character-only change.

![Idle cape and restrained upper-body motion](media/doctor-cape.gif)
![Struggle with stable head/collar and held bear](media/doctor-struggle.gif)
![Actual packaged close-up](media/doctor-face.png)
