# Environment polish art package

This package contains concept boards, Meshy references, supplied-model assembly
and the five-scene atmosphere/grounding pass. Actual UE captures and documented
fidelity limits are separate from the painted concepts.
The user's limit is **8 new Meshy models in total**; only **3** are allocated.
These are the initial core references. The complete allocation remains
provisional until an in-engine assembly checks visual coverage; there is no
guarantee that these three alone reproduce the concepts.

- `Concepts/v2`: current boards for Original Shore, Scenic Cove, Moonlit Ruins,
  Deep Ocean and Pearl Conservatory. Beach visitors carry no fishing equipment;
  the gallery's central corridor is fully submerged.
- `Meshy_References`: three model folders, each with four separate cardinal
  images and a handoff README. These are the files to upload to Meshy.
- `Concepts/v1`: first draft prompt/provenance archive, superseded by v2. Draft
  PNGs remain local; only the selected v2 boards are enabled for versioning.
- `Final`: supplied pavilion, colonnade and gateway, preserving their original
  geometry/UVs, normalized to metres with 1K matte textures and separate UCX hulls.
- `Procedural`: project-authored water/decks/court, 108-triangle shared lantern,
  24-triangle gallery roof glass and a 256-pixel caustic mask; plus two
  UV-preserving arch fragments sharing the supplied colonnade's textures.
- Prompt JSON and manifests record built-in image generation and source files.

Ordinary scenery primarily uses existing project assets and verified CC0 kits.
See `docs/environment-art-direction.md` for scene identity, exact reuse/free
asset allocation, playable layout, lighting constraints and import budgets.

The pass changes four outdoor maps and dynamic gallery assembly. It retains
gameplay water/beach bounds, crowd populations, keys and Arrival destinations.
Deep Ocean's visible overhead water sheet is hidden; its invisible gameplay
boundary remains. Player saves and unrelated pending work are untouched.
Application/package status, asset reuse and actual checks are recorded in
`docs/environment-assembly-validation.md`.
