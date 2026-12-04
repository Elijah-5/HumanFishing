# Audio — Human Fishing

The UE 5.2.1 audio layer follows scroll reeling plus timed left-click QTEs.
Audio preferences remain independent of progress-save migrations.

## Playing and mixing

`Tab → Audio` contains Master, Effects and Ambience sliders. The defaults are
0.80, 1.00 and 0.35. Preferences live in the `HumanFishing.Audio` section of the
local `GameUserSettings.ini`, shared across slots. Drag release, closing the
pause panel and normal application shutdown save the settings. No save migration
is needed. Effects includes quieter UI sounds; ambience is reduced to 20% of its
normal level while the shop or pause panel is open.

`DA_AudioCatalog` under `/Game/HumanFishing/Audio` maps 52 semantic events to
50 WAVs. Its entries expose variations, gain, minimum repeat interval,
spatial playback, UI playback and ambience routing. Edit this catalog to tune
individual effects. Most short events have 80–500ms repeat guards; shark warnings
have a five-second guard. A shared concurrency limit allows 12 transient effects.
Managed loops are separate: one environment layer plus active reel/sprint loops.

`UHumanFishingAudioSubsystem` owns playback for a game instance. Blueprint-facing
`UHumanFishingAudioLibrary` provides `PlaySFX`, `SetLoopActive`, `GetAudioVolume`
and `SetAudioVolume`. The native `HumanFishingAudio::Play` helper uses the same
catalog and repeat policy. New mechanics such as nets can reuse these interfaces.
UI sounds play in 2D and remain audible during pause. Short UI tails may finish
across map travel; loops and celebrations are always cleaned up. World impacts use a 1.5m
inner radius and 33.5m attenuation falloff. Muted loops remain virtualized so
unmuting does not require a movement-state change.

## Event ownership

| Event group | Trigger |
| --- | --- |
| Bait / cast / hook / retrieve | Existing bait transaction and fishing interfaces; invalid casts use denied feedback |
| Sand landing / hook prompt / low line | Fishing state transitions: flight 2 → wait 3, prompt 5, hooked/reeling 6/7; sand and water are separate events |
| Break | Durability crosses zero during hooked/reeling, sampled before Blueprint reset; voluntary cancel stays silent |
| Reel / QTE | Actual pull state; QTE preparation, counted press, success and timeout, each with one owner |
| Catch | Successful insertion into the backpack, selecting one of six rarity cues. A Net haul plays one cue for the highest rarity actually stored; released/full-backpack visitors do not celebrate |
| Purchase / sell | Successful shop action once per transaction, including bulk actions |
| UI select / open / close | Actual user selection or panel transition, not repaint or inventory reload |
| Jellyfish | Successful shot and actual impact; wall impact uses a smaller fizzle sound |

Net placement explicitly owns its sand-landing event because the deploy branch
returns directly to aim rather than entering the ordinary bait-wait phase. It
reuses the existing sand, switch, hook, reel, QTE, purchase and retrieval events;
no duplicate audio samples or new music downloads are required.
| Shark / health | Distant arrival / imminent recovery, entering chase, attack damage and knockout |
| Water / sprint | Existing flying/swimming state and effective sprint state |
| Locked / travel | Entrance interaction result |

Two idempotent observer calls are added to `BP_ShoreFishing`: at Tick and after
the durability assignment, before its failure/reset branch. Existing input and
gameplay execution links are preserved. A normal reset, pause, death or travel
stops reel and sprint playback. Reel fade-out is 120ms; environment changes
crossfade over 750ms. World cleanup stops active and fading components, and
resets transition state so a new level cannot inherit a loop.

## Sources and preparation

All external source recordings are **CC0 1.0**. New melodic cues are original
procedural synthesis; their per-sound manifest entries identify that provenance:

| Author | Pack | Use |
| --- | --- | --- |
| Kenney | [Interface Sounds](https://kenney.nl/assets/interface-sounds) | Clicks, confirmations, ratchet and short fishing cues |
| Kenney | [Sci-fi Sounds](https://kenney.nl/assets/sci-fi-sounds) | Jellyfish launch, electric impact and low nova tail |
| rubberduck | [40 Water / Splash / Slime SFX](https://opengameart.org/content/40-cc0-water-splash-slime-sfx) | Splashes, bubbles, water loops and wet impact layer |
| jasinski, submitted by qubodup | [Beach Ocean Waves](https://opengameart.org/node/11174) | Shore ambience |
| Kenney | [Impact Sounds](https://kenney.nl/assets/impact-sounds) | Light granular/soft-ground mix for beach landing |
| Project-generated | Procedural C-major chimes | Ascending gold/red celebrations, QTE feedback and distant-arrival cue |
| Kenney | [Casino Audio](https://kenney.nl/assets/casino-audio) | Soft filtered chip layer for purchase, sale and upgrade results |

`SourceArt/Audio/manifest.json` records each output's inputs, processing, duration,
channels and original source SHA-256 hashes. `Originals` contains selected reimport inputs and the small archived jingles
from the previous celebration mix. `Licenses` retains author/source notices plus the included Kenney
license files. Complete downloaded packs remain outside the repository.

Prepared files use 44.1kHz PCM16. Short effects are mono; ambience uses a dual-mono
stereo bed. Peaks are normalized to 0.65 (about −3.7dBFS), and one-shots have short
edge fades. Environmental loops use a 150ms overlap splice. Water and bubble
layers are low-pass filtered for underwater/sprint effects. The violet impact
mixes an electric transient, a pitched low-frequency tail and a delayed splash.
The 50 prepared WAVs total approximately **4.38 MiB**, before runtime compression.

## Button categories and rarity cues

`HumanFishingUI::Action` owns a single categorized click. `ResultAction` executes
its callback once and emits either success or refusal. Purchases and selling do
not add a generic click on top. Disabled buttons do not call these wrappers.

| Category | Playback |
| --- | --- |
| Open / close | Filtered bubble/pluck, 2.5kHz lowpass; open is about 8dB lower in peak playback level than the former metallic sample |
| Navigation / selection | Rounded bubble pop, 40ms minimum interval |
| Increment / decrement | Small shell notes with rising/falling pitch |
| Expand / collapse | Bubble plus high/low note |
| Confirm / upgrade | Two/three ascending notes |
| Purchase / sell | Soft chip/coin layer with descending / ascending shell notes, once per transaction |
| Cancel / danger | Lower pluck / deeper wooden note |
| Denied / locked | Soft descending two-note cue |

Slider release emits one selection cue after saving; dragging stays silent.
All UI and celebration sounds follow Master and Effects.
Dragging a catch into a shop Sell band uses the same single sale-result owner as
Sell selected and Sell all. Backpack upgrades combine the coin and upgrade phrase
in one prepared clip. QTE start, accepted click, success and failure are separate
soft cues. Input result sounds settle once; they do not trigger capture music.

`PlayCatchSFX(Context, Rarity)` routes successful catches to White (0.15s), Green
(0.25s), Blue (0.45s), Purple (0.8s), Gold (2.1s) or Red (4s). Gold and red
play their full phrase on every success, including previously discovered visitors.
Only one celebration is active; a new one fades out the previous phrase. During
a celebration ambience is reduced to 35% of normal. Failure, full inventory,
load and UI refresh do not celebrate. Existing sound enum values are preserved;
new entries were appended. Original `Catch` and `Splash` remain available for
compatibility, while valid beach landings use `BaitLandSand`.

Reproduce on macOS:

```sh
python3 Scripts/prepare_audio_assets.py
python3 Scripts/build_macos.py
python3 Scripts/run_editor_python.py Scripts/import_audio.py --commandlet
```

Preparation caches downloads and Python processing dependencies under
`/private/tmp/humanfishing-audio-*`. It uses Kenney's official free-download
session to obtain fresh signed links. UE import does not require those Python
dependencies. Audio is included explicitly in the cook directories.

## Short verification

```sh
python3 Scripts/validate_project.py tests --filter HumanFishing.Audio
python3 Scripts/package_macos.py
python3 Scripts/validate_project.py smoke --packaged --audio
```

The four focused audio tests cover warning rearming/repeat guards, independent
volume bounds, catalog completeness, loop flags, six rarity mappings and
single-dispatch UI actions. The optional audible smoke checks the real output
device, environment/reel loop lifecycle, Blueprint state/schema cues, separate
sand/water routing, normal and violet impacts, and preference persistence. It
also buys all backpack tiers, plays six successful-catch cues and rejects a catch
with a full backpack without celebrating. Captures of all five grids and the
Audio page are under `Saved/Validation/Images`; runs passed at 1280×720 and
3456×2168. Default smoke runs remain silent. The fixture uses its disposable
profile and leaves player slots intact.

Gold uses C5–E5–G5–C6 and a bright C-major closing chord. Red extends the
ascending phrase through D6/E6/G6 and resolves with a longer major chord. These
replace the old downward steel/brass jingles; they are new compositions rather
than reversed clips. [Gold then red preview](media/catch-celebrations.wav).

QTE clicks have a 45ms audio guard without suppressing the gameplay click count.
Start is a clear upper-register double chime; success rises and failure uses a
soft lower pair. `SharkArrival` is a quiet two-note distant warning.

An arrival warning now follows a successfully spawned shark only. Failed
candidate searches and placement retries are silent. Contextual tutorial cards
reuse the soft Open/Close, Select and cancellation/confirmation cues; they follow
Master/Effects. Paused critical cards lower ambience and stop reel/sprint loops
without terminating the fishing session. The live QTE and capture feedback resume
normally after the card closes.
