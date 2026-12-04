# The Doctor authoring sources

`DoctorGame` contains the final first-outfit FBX, fitted editable Blender model,
2K base/normal maps, two 1K paint layers and 512px portrait. The supplied source
has 4,934 triangles. `PhaseTwo/Game` contains the corresponding second-outfit
export, editable model, compact maps and audits; it retains 4,932 triangles.

Reimport the finished assets with `Scripts/import_doctor_model.py` and
`Scripts/import_doctor_phase2.py`. The import scripts preserve the stable
`Elijah` type, use the shared skeleton and restore its reference joint axes.
The saved Blender files retain skinning and packed materials for later model
edits. Original full Meshy archives remain outside the repository.

Selected face/torso-paint prompts and the approved surface audit remain in
`DoctorMaterialReview/ProjectedV2`. The final second-outfit concept, face paint
and generation metadata are under `PhaseTwo/Concepts`. Earlier modeling,
whole-atlas paint, concept and binding experiments were removed at release.

The release uses the verified procedural second-stage motion and head/neck
protection. The unfinished editable-keyframe conversion is not included.
See `docs/doctor-model.md` and `docs/doctor-encounter.md` from the project root.
