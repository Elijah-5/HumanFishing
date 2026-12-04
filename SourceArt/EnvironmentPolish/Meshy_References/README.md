# Environment Meshy handoff

All three referenced models were received and imported on 4 December 2026.
Their prepared derivatives are in `SourceArt/EnvironmentPolish/Final`. These
reference images remain as design/provenance; they are not a request to generate
the same three models again. No additional Meshy model is requested in this pass.

There is a hard ceiling of **8 new Meshy models in total**. Only the following
**3** are requested now. The other five slots are unallocated, not a request for
more generation. Existing conservatory models do not need to be generated again.
These three are a provisional first set, not a guarantee of complete visual
coverage. Existing conservatory roof/connector suitability still needs checking
in an actual assembled scene before the full model list is locked.

| Folder | Purpose | Usage |
| --- | --- | --- |
| `01_Cove_Pavilion_Bay` | Open-sided viewing pavilion structure | Repeat in Scenic Cove; add deck, rails and furniture separately |
| `02_Moon_Colonnade_Bay` | Single intact stone arch bay | Repeat in Moonlit Ruins; derive broken pieces after import |
| `03_Moon_Crescent_Gateway` | Open moon-emblem gateway frame | Shared by the Deep Ocean entrance and Moonlit Ruins arrival |

Each folder contains four **separate** images, one view per file:

1. `01_Main.png` -> Main View
2. `02_Left.png` -> Left
3. `03_Back.png` -> Back
4. `04_Right.png` -> Right

Use all four images from one folder in one generation. Do not upload the full
scene concept board into the other view slots. No people, water, glass, particles,
vegetation, background terrain or floor slab belong in these structural models.
Keep openings hollow. Doors will be added separately in UE for animation.

Return textured source plus the low-poly version if Meshy exports them separately.
Exact application settings depend on the Meshy UI version; these files do not
require purchasing an extra pack. Neutral view lighting is intentional: the game
will supply scene lighting and effects.

The original module generation prompts are in `prompts.json`; additional view
prompts and output provenance are retained alongside it. References are visual
guidance, not dimensionally exact CAD. Final pivots, depth, scale, material sharing
and collision are checked after the actual generated meshes are received.

For scene concepts, the verified free-asset allocation and lighting plan, see
`docs/environment-art-direction.md` at the project root.
