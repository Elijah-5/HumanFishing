# Contextual tutorials and compact demonstrations

Tutorials are driven by actual gameplay events and current context. The player
does not receive the whole control scheme on first launch. New games opt in;
v1–v9 saves migrate to v10 with tips off. Tab → Help can toggle, replay or restart
the tutorial state independently of the rest of the save.

| First relevant moment | Guidance |
| --- | --- |
| Idle near a beach surface | Paused aim/cast card with an animated demonstration |
| First hook | Small reeling/retrieval prompt |
| First click QTE | Paused click-count card with a looping demonstration |
| First successful backpack capture | Deep Ocean / exchange route guidance |
| First trading visit, then first sale | Sell bands and a restocking suggestion |
| First advanced bait / owned equipment used in its region | Bait cycling, blue/violet capsule or fins controls |
| First visible nearby or chasing shark | Paused defense/escape explanation |
| Purchased beach access | The corresponding gate route, until first visit |
| Open gallery with an owned berth and a backpack catch | Placement movie and drag instructions |
| First capacity failure or land damage | Brief backpack/health tip |

Critical cards own only the pause they introduce. Continuing restores input and
the previous menu focus; it does not terminate the current catch or consume bait.
The QTE timer and shark clock remain frozen. Menu ambience is reduced and reel /
sprint loops stop while a paused card is open. Completed tips are deduplicated and
persist per slot. Gallery coaching hides during dragging so it cannot intercept
the destination. Higher-priority relevant tips can replace a lightweight card.
Cards use a viewport overlay above both the game layer and UMG menus, so a shop /
gallery dimmer does not darken their text or movies. Closing a lightweight card
returns keyboard focus to the underlying menu.

## Movies and budget

The three movies use real game captures: aim/cast, live click QTE, and an actual
pointer-driven gallery transfer. The drag recording includes a small cursor ring
from recorded Slate pointer coordinates, because the native drag decorator lives
in another OS window and is excluded from viewport screenshots.

Each movie is 3 seconds, 24 frames, 8 fps and 480×270 in-game. Frames occupy a
3072×1088 opaque atlas: six columns, four rows, 512×272 cells, padding (16,1).
Atlas UVs sample only the original frame. This avoids dozens of textures, a GIF
decoder or a movie plugin. UI time drives playback, including during world pause.
Only the active movie is retained by the tutorial component. Textures use BC1
compression and no mipmaps; see the cooked budget report for measured size.

`SourceArt/UI/Tutorial` contains the source atlases and capture manifests. The
README GIFs are independently resized if necessary to stay under 500 KiB each;
that does not reduce the in-game frame resolution. No external art was downloaded
for these loops or the procedural star particle material.

Rebuild from recorded frames and import:

```sh
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/build_tutorial_media.swift Saved/Validation/TutorialFrames/Cast Cast 0 3
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/build_tutorial_media.swift Saved/Validation/TutorialFrames/QTE QTE 0 3
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/build_tutorial_media.swift Saved/Validation/TutorialFrames/Gallery Gallery 0 3
python3 Scripts/run_editor_python.py Scripts/import_tutorial_media.py
python3 Scripts/run_editor_python.py Scripts/create_gallery_particles.py
```

The isolated `smoke --onboarding --audio` fixture records Cast and verifies pause,
real-time movie playback, replay, one-time tips, actual shark placement and silent
failed retries. `smoke --gallery --audio` records Gallery/QTE and checks real
bidirectional drag transfers, swaps, saved identities and touchpad resumption.
Player saves are not used by either fixture.
