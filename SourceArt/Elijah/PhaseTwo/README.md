# The Doctor: second outfit

Current review image: `Concepts/Doctor_PhaseTwo_v3.png` (1254px square, alpha).
The user requested battle-damaged glasses and warm cheek blush after v1.
V3 strengthens the broken lens/frame; superseded portrait variants were removed at release.
Built-in image_gen prompts and source references are stored alongside the images.

The subject is the same clearly adult 25-year-old Doctor. Black hair, glasses,
skin tone and body proportions follow the approved in-game model. The second
outfit has opaque blue/gold double-strap underwear, bare feet and a tattered
black/gold cape. This is a portrait/reference, not a rigged runtime model.

The user subsequently supplied `Meshy_AI_Midnight_Hero_20261204_texture-2.zip`.
Its original **4,932 triangles** and UV atlas are retained; no extra Meshy split
or decimation is needed. The source archive stays in Downloads. `Game` contains
the fitted shared rig, FBX, compact maps and audits. The portrait above supplies
the 512px backpack image. Actual-model face paint adds blush and a cracked lens.

The game material uses the original atlas in UV0, face projection in UV1 and
cape phase in UV2. Vertex channels select normal strength, face paint, matte
cape backing and wind. Custom-data layers are created before resolving UV
wrappers, so UV0 survives export. Mesh swaps clear the previous outfit's dynamic
material overrides before selecting the new mesh/material.

Shoulders and collar are rigid to Chest; the head retains its authored Chest
relation with only a small nod/turn. The second outfit retains its authored
stance with bounded procedural limb rotations instead of the old arm/hip pose.
There is no cloth simulation or new physics asset. Old saved catches keep their original
appearance; successfully caught new encounters retain phase two in v12 saves.

Approved encounter rules: 50% phase change; burst and rhythm checkpoints;
each failed checkpoint costs **45 line durability** and retries until passed.
Only Moonlit Ruins gets the separate first-capture collection assist (30% per
eligible arrival after discovering every other catalog member). That feature
uses the existing CaughtTypes save data and does not depend on this model.
