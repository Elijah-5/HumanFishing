# HUMANING

*It’s the humans’ turn to get hooked.*

Swim to shore, lure visitors with bait, reel them in, and make room for your catches as you explore new fishing spots.

Built for **Unreal Engine 5.2.1**, with Blueprint content and a native gameplay plugin.
The current version includes consumable bait, a reusable two-person Net, a backpack-based trading economy,
key-gated travel, animated low-poly sharks, two jellyfish weapons and water sprint.
The Pearl Conservatory protects and displays catches, with direct backpack drag
transfers, rarity particles and soft, shared interior lighting.

## Learning as you play

New saves introduce fishing when you first reach the shallows, then reeling,
mouse-click challenges, trading, new equipment and the conservatory as they become
relevant. Casting, QTE and the first visible shark encounter pause for a short
explanation; other tips stay compact. Casting, QTE and display placement include
three-second animated demonstrations that keep playing while gameplay is paused.

Existing saves keep tips **off**. Open **Tab → Help** to enable them, replay any
card, or restart only the tutorial progress. Your catches, money and upgrades stay
intact. The first catch adds a route cue toward Deep Ocean and the exchange.

![Aim and cast tutorial](docs/media/tutorial-cast.gif)
![Click-count QTE tutorial](docs/media/tutorial-qte.gif)
![Drag a catch into the conservatory](docs/media/tutorial-gallery.gif)

Each documentation GIF is below 500 KiB. In-game demonstrations use compressed
frame atlases, with one animation referenced by the active card; see
[contextual tutorials](docs/onboarding.md).

## Controls at a glance

| Input | Action |
| --- | --- |
| WASD + mouse | Move and look; swim toward the camera direction |
| Hold right mouse button + mouse | Orbit the camera around the fish without changing its heading |
| Space | Jump on land |
| B | Cycle bait and the purchased Net |
| E at a fishing spot | Open the cast preview |
| Left mouse button | Cast / hook; rapidly click the shown count during a QTE |
| Scroll wheel (either direction) | Reel in a hooked catch |
| Q / X | Skip the approaching visitor / retrieve bait or end the cast |
| E near a shop or entrance | Trade or travel |
| Tab / Esc | Open the backpack / pause; close the active panel |
| F / G underwater | Fire Jellyshock / Violet Jellyshock from separate consumable stocks |
| Shift underwater | Sprint after purchasing Tidal Fins |

## Sound and volume

The game includes fishing feedback, shop and backpack sounds, electric jellyfish
impacts, shark warnings, splashes, sprint water flow and ocean ambience.
Reeling follows actual scroll-driven pulling and stops when the pull ends.
A clear chime opens a timed left-click QTE; scrolling is automatically paused
during that window. A separate cue warns at 25% line durability. Cancelling a cast does not play the line-break sound.
Valid casts landing on the beach use a soft sand/grain sound. Water splashes
remain separate for entering water and underwater impacts.

Buttons use soft bubbles, wooden plucks and shell-like notes: navigation,
quantity changes, expand/collapse, confirmation, upgrades, selling, cancellation
and refusal each have their own feedback. A transaction plays its result once.
Every successful catch has a rarity-specific cue; gold catches play an approximately
2-second celebration and red catches an approximately 4-second fanfare, including
repeat captures. These stingers follow the Effects volume and gently lower ambience.

Open **Tab → Audio** to adjust **Master**, **Effects** and **Ambience**. Defaults
are 80%, 100% and 35%. Changes apply immediately and persist on this device
across save slots. Underwater and beach ambience crossfade; menus lower ambience
while keeping interface feedback audible. Normal and violet jellyfish have
distinct launches and impacts, with a deeper, longer violet discharge.

The selected audio sources are CC0. See [audio implementation and reimport notes](docs/audio.md)
and [third-party credits](docs/THIRD_PARTY_ASSETS.md).

![Audio settings in the pause panel](docs/media/audio-settings.png)

## Movement and health

Move with **WASD** and look with the mouse. In the water, look up or down and
press **W** to rise or dive. On land, press **Space** to jump.

Hold the **right mouse button** and move the mouse to orbit the camera around the
fish, for example to check on a shark behind you. The fish keeps swimming in its
current direction while you look around, and a Jellyshock fires where the camera
is looking. Release the button and the camera swings back behind the fish. The
orbit pauses while casting or reeling and while a menu or tutorial card is open.
Set `hf.OrbitKeepView 1` to have the fish turn to face where you were looking on
release instead. The key, speed, pitch limits and return speed can be changed in
`Config/DefaultGame.ini` under `[/Script/HumanFishingGameplay.HumanFishingOrbitCamera]`
(for example `OrbitKey=MiddleMouseButton`).

The fish has 100 HP and loses 10 HP per second while on the beach, including
while jumping. The Mudskipper upgrade halves this to 5 HP per second. Returning
to the shallows stops the damage. In the deep ocean,
the fish recovers 20 HP per second. At zero HP, the current cast ends and the
fish respawns in the deep ocean.

![Camera-directed swimming and transitions between water and land](docs/media/human-fishing-demo.gif)

## Bait, casting, and reeling

Press **B** before casting to cycle **Dollar → $100 Bill → Flash**. Buying the Net adds it after Flash.
Dollar Bait is free and unlimited. New games start with no advanced bait.
The HUD shows the selected bait and its available count. Empty bait stays
selectable, appears gray with `0`, and cannot be cast; restock at the shop.

- **Dollar Bait** attracts the first eligible visitor to fill their interest
  ring. The Businessman refuses it.
- **Flash Bait** attracts every visitor. On a regular hook, it prioritizes
  rarer visitors who can reach the bait, doubles interest gain, and gives you
  four extra seconds to hook.
- **$100 Bill** attracts every visitor, including the Businessman, with normal
  interest gain. It costs **5 seaweed per bill**.

Flash is the highest tier, costs **10 seaweed per bait**, and also attracts
the Businessman. Both advanced baits are consumables. A valid cast reserves one;
retrieving it before hooking returns it. Hooking, escape, failure, a broken line,
or death consumes it once. Invalid casts, aim cancellation, and **Q** skips do not
spend extra bait. Opening the pause menu, changing maps, or quitting normally
retrieves unhooked bait. Continuing a save starts without an active cast.

Swim to the surface, face the beach, and tap **E** to open the cast preview.
Surface casting now reaches **18 metres** (previously 11), with the close target
remaining at 1.5 metres. The preview and launched bait use the same endpoint.
Aim down for a shorter throw or up for a longer one. When the landing ring
turns green, **left-click** to cast. Press **Esc** to leave the preview.

When a visitor approaches or inspects the bait, press **Q** to pass on them.
The bait stays out for the next visitor. **Left-click** at the hook prompt to
hook the visitor. Press **X** to retrieve the bait before hooking.

After hooking, **scroll in either direction** to reel. Each notch gives a short
pull. When **CLICK QUICKLY!** appears, left-click anywhere in the game view until
the shown count is reached before time runs out. Reeling and normal line wear
pause automatically; scroll inertia is discarded. Holding the button does not
count repeatedly. A missed window normally costs 20 line durability once; The
Doctor's trials cost **45** and retry the same checkpoint. Zero durability
breaks the line. The next scroll resumes immediately after feedback. Press **X** to end the
cast. The Field Guide lists each visitor's rules.

Ordinary tension asks for 4 clicks in 2s and pulse visitors 5 in 2.5s. The Oracle
alternates 2.4s of effective pulling with a 6-click / 3s moon-charge challenge.
The Doctor has two stages and six mandatory trials: 8-click / 3s bursts at
20/40%, a four-beat rhythm at 55%, a 10-click / 3s burst at 70%, another rhythm
at 85%, and a final 10-click / 3s burst at 95%. Rhythm needs at least three
accurate clicks in four marked windows; follow the moving indicator and beat cue.
He warps to a reachable spot about 8–10m away on hook and at the 50% outfit
change. Reeling and wear pause during the transition and trials. A high-tier
line is strongly recommended; the Net also requires his full encounter.

![Timed left-click challenge with live count and countdown](docs/media/click-qte.gif)

![Switch bait, cast, skip a visitor, and reel in the next catch](docs/media/bait-and-catch.gif)

### Net

Buy the **Net** once for **12 seaweed** at the Seaweed Exchange. Press **B**
until the HUD shows **Net**. Aim at sand and cast with the usual controls.
The Net stays equipped. Cast again onto the mesh to toss free Dollar Bait,
or use **B** to choose another bait first. Bait that misses the mesh
starts an ordinary cast. To move an empty Net, cycle back to Net and cast again.

Any beach visitor can walk across the baited Net and step off again, even if
they ignore the bait. The first visitor to step inside starts a six-second timer.
**Left-click** to catch up to two visitors on the mesh at that moment. The
durability ring follows the center of the closed Net.
After hooking, **scroll to reel**. Stop scrolling to ease tension, watch
the line durability and follow the lead visitor’s struggle prompts. Landing the
net puts each visitor that fits into the backpack. A broken line or **X** releases
the catch. The first visitor consumes one bait for the whole net. After a haul the Net is ready to cast again.

Reeling speed depends on the total backpack space the catch takes up. Two
two-cell visitors reel at half the speed of one. The diver takes six cells.
The Net holds his fins and lets you land him at the shoreline. With a regular
hook, you have to pull him through the water until he reaches your fish.

## Backpack and field guide

A small translucent occupancy map stays in the lower-left HUD during play. It
shows the actual item footprints, used/total cells and remaining free cells;
`FULL` turns orange when no cells remain. It is read-only and hides while a
menu or tutorial dialog is open.

Press **Tab** to pause and open the backpack. Buy **Backpack Expansion** at the
Seaweed Exchange to progress through **16 → 20 → 25 → 30 → 36 cells**:

| Capacity | Grid (columns × rows) | Upgrade price |
| --- | --- | ---: |
| 16 | 4×4 | Initial |
| 20 | 5×4 | 50 seaweed |
| 25 | 5×5 | 80 seaweed |
| 30 | 6×5 | 120 seaweed |
| 36 | 6×6 | 180 seaweed |

The frame follows the current grid without stretching its corners or buckles.
Expansion preserves existing catch positions; the shop displays the next capacity
and shows **Max 36** at the final tier.

![36-cell backpack with an adapted frame and square cells](docs/media/backpack-36.png)

The [20-cell rectangular layout](docs/media/backpack-20.png) uses the same fixed
corners and centered buckles.
A successful catch fills the
first space large enough for its footprint and adds to the capture counter,
which shows how many catches the backpack holds.
If the backpack has no room, the visitor returns to patrol.

Drag catches to rearrange them. Select a catch to see its rarity, size, and
seaweed value. To free space, select **Discard…**, then **Confirm discard**.
Press **Tab** or **Esc** to close the backpack.

Open **Field Guide** from the pause panel to read visitor notes and capture
tips. The first successful catch reveals its entry, which stays available
after you discard the catch.

![A catch in the backpack and the Field Guide tab with visitor notes](docs/media/backpack-and-field-guide.gif)

## Ocean shop

Swim up to the wooden Seaweed Exchange stall in the deep ocean and press **E** to trade.
Sell three common catches for 12 seaweed to buy Mudskipper, Braided Line, or the Net.
Press E, Esc, Tab, or Close to return to swimming.

The shop puts the live, dynamically sized backpack on the left. Drag a catch into
either side band to **Sell** it immediately; the band shows its seaweed value.
Select a catch and choose
**Sell selected**, or use the prominent **Sell all** button to redeem the whole
backpack. Lifetime captures and Field Guide entries are kept.
Outside the shop, those side bands say **Discard** and request confirmation.
Dropping above/below the backpack, outside the window, or pressing Esc cancels.

Products are grouped on the right. Click an item name or its arrow to expand its
description. Each consumable has its own quantity control (1–99), per-item price and
purchase total, with no bulk discount. Permanent upgrades show their price once,
on the purchase button. Icons retain their original proportions. The seaweed icon represents currency
throughout the HUD, shop, backpack and locked entrance prompt. Purchases autosave.
The HUD uses `Flash Bait (3) | Switch(B)` for compact stock feedback.

| Item | Seaweed price | Effect |
| --- | ---: | --- |
| $100 Bill | 5 each | Attracts all visitors, including the Businessman |
| Flash Bait | 10 each | Attracts all visitors. Regular hooks gain rarity priority, ×2 interest, and 4 extra seconds to hook |
| Net | 12, once | Reusable two-person sand trap; bait it, click to close, then scroll to haul |
| Mudskipper | 12 | Permanently halves damage on land |
| Braided Line | 12 / 30 / 60 / 100 / 160 / 240 / 360 | Permanent steps: 60 → 75 → 90 → 110 → 135 → 165 → 185 → 210 durability |
| Conservatory berth | 20 + 5 × existing berths² | One protected human display, up to 12 berths |
| Backpack Expansion | 50 / 80 / 120 / 180 | Permanent steps: 16 → 20 → 25 → 30 → 36 cells |
| Jellyshock Capsule | 12 each | Press F underwater; the first shark hit is stunned for 3 minutes |
| Violet Jellyshock | 35 each | Press G underwater; defeats the first shark hit in a violet nova |
| Tidal Fins | 50 | Permanently unlocks Shift water sprint: 1.6× speed for up to 5 seconds |
| Scenic Cove Key | 60 | Permanently unlocks Scenic Cove |
| Moonlit Ruins Key | 180 | Permanently opens the northern moon gate, independently of Cove access |

![Compact shop with a plain backpack grid, quantity controls and expansion](docs/media/shop-ui.png)

Backpack Expansion adds its fifth column immediately, including in the open shop:

![The shop backpack expands from four columns to five after purchasing the upgrade](docs/media/shop-expansion.gif)

## Sharks

Buy **Jellyshock Capsules** at the Seaweed Exchange. Aim with the camera and press
**F** underwater to launch one. A successful launch uses one capsule even if it
misses; walls block the shot. A stunned shark cannot move, bite or steal for
3 minutes. Another hit refreshes the duration. A five-second wake warning is
followed by a ten-second retreat before the shark can chase again.

The center crosshair turns seafoam when a visible shark is within the 8-degree
assist cone and 30-meter launch range. Firing applies a small movement lead
(at most half a second); the jellyfish then flies straight. Rocks and walls
prevent target assistance. A blocked launch point shows a warning and spends
no capsule. The 50-centimeter sweep radius makes close misses more forgiving.

The capsule releases a luminous low-poly jellyfish matching the shop illustration:
a translucent teal bell, warm lightning core and three curled, swaying tentacles.
Its electric wake and bubble trail lead into a 1.1-second discharge with expanding
pressure rings, branching arcs and outward bubbles. The wide visual burst still
stuns only the first shark hit; a wall impact produces a smaller fizzle.

![Aim at a shark and launch a teal Jellyshock, producing an electric burst and stopping the shark](docs/media/jellyshock-stun.gif)

**Violet Jellyshock** is the premium, lethal version. Press **G** to fire one
from its separate stock. A hit defeats and removes that shark immediately in a
larger violet discharge with three pressure rings, sixteen arcs and more bubbles.
It affects one shark, and walls still block it. A kill prevents all new shark
arrivals for at least six minutes; travel and save/continue preserve that delay.
Both variants share the same aim assistance and short firing cooldown.

![A Violet Jellyshock defeats the targeted shark in an expanding purple discharge](docs/media/violet-jellyshock.gif)

**Tidal Fins** permanently unlock **Shift** sprint while swimming. Full energy
lasts 5 seconds; after releasing Shift, recharge starts after a 1-second rest and
takes 8 seconds from empty. Release and press again after exhaustion. Land speed
is unchanged. The small energy meter appears while using or recharging the fins.

Sharks use the supplied skeletal swim cycle with speed-dependent tail motion and
smooth banking. The modified CC0 shark has a separate lower-jaw bone and mouth
cavity; a lightweight native animation graph adds jaw opening without interrupting
the swim cycle. Both map sharks and `hf.shark` use this appearance.

The first deep-ocean patrol arrives after about 45 seconds. At most two sharks
exist, and new arrivals are at least six minutes apart. Stunned sharks occupy a
population slot. All playable maps advance the same unpaused clock; loading,
pause and offline time do not. Returning restores the same individuals and grants
20 seconds of entry protection. New sharks appear beyond 25m, away from entrances
and the shop. An alert plays only after a shark actually spawns, accompanied by an
eight-second direction and distance marker. Failed placement retries stay silent.
Each newcomer swims along a checked approach before it can attack. Missed arrivals never accumulate.

Sharks patrol the deep ocean. If the fish swims within a shark's detection
range, the shark gives chase and an alert appears at the top of the screen.
A fuller backpack draws more attention: with every backpack cell in use,
sharks notice the fish from 50% farther away and chase 25% faster.

Chasing sharks don't just follow the fish: they read its heading and swim to
where it is about to be, cutting off straight-line escapes. They look up to
1.5 seconds ahead with an empty backpack and up to 3 seconds ahead with a full
one. Sudden turns take the shark a moment to read, so dodging sideways at the
last second is the best way to make it miss. Set **Intercept Target** to off
under **Shark|Intercept** for a plain chase, or tune the lead time there.

Each bite costs 25 HP and steals the most valuable catch in the backpack.
Lifetime captures, Field Guide entries, and seaweed are kept. After a bite,
the shark ignores the fish for a few seconds and the deep ocean stops healing
the fish for 4 seconds. At zero HP, the fish returns to where it entered the
deep ocean. Swim far enough away and the shark gives up and returns to its
patrol. Sharks leave the fish alone while the shop or backpack is open.

To add a shark, place `HumanFishingShark` (C++ class, under
`HumanFishingGameplay`) or a Blueprint subclass of it in `L_DeepOcean`. Its
placed location is the center of its patrol area. Select it to see its
patrol (green), detection (orange), and give-up (blue) ranges. Tune speeds and
ranges under **Shark** in the Details panel. Both placed sharks and `hf.shark`
use the Quaternius low-poly skeletal shark and looping swim animation, with
swim speed matched to movement. Patrol, chase, collision and bite logic are
unchanged. `OnSharkStateChanged` and `OnCatchesStolen` remain available.

## Giant clams

Up to three giant clams sit on the open seafloor of the deep ocean at a time,
each in a random spot away from the shop, gates and Pearl Conservatory. A soft
green glow helps you find them. Each clam stays shut for a few seconds, rattles
and flickers as a warning, then opens for just under a second before snapping
shut again.

Swim up to a clam and press **E** while it is open to collect 3 to 8 seaweed.
Grabbing in the middle of the window is a **Perfect** grab and doubles the
reward. Pressing too early or too late snaps the clam on you for 5 HP and
locks it shut, glowing red, for 3 seconds. The prompt at the bottom of the
screen changes to **E  Grab the seaweed!** while a grab will count.

A collected clam closes and sinks into the sand, and a new one appears
elsewhere 20 to 40 seconds later. Clams that are left alone for four minutes
move to a new spot once you are far away. Clams aren't saved: each visit to the
deep ocean starts with a fresh set.

## Exploration and saves

Approach a marked entrance and press **E** to travel. All six exits show
their destination and distance, with an on-screen prompt inside their interaction
range. The ocean entrance volumes span the visible rock-arch openings, including
deeper approaches; no floating sphere or range sprite is displayed. Moving
through an entrance alone does not change maps. The original
shore is on the east side of the deep ocean; Scenic Cove is through the western
rock arch, near the shipwreck. Buy the **60-seaweed Scenic Cove Key** at the
Seaweed Exchange first. The locked entrance explains the requirement.
The northern double stone gate leads directly from Deep Ocean to **Moonlit
Ruins**. Its separate key costs **180 seaweed**; Cove access is not required.
Unlocked gate leaves open before travel. Return trips are free.

Travel saves before a short fade, then places the fish outside the return trigger.
Returning from the cove preserves the `Arrival=ScenicCove` spawn. Menus and the
shop take input before entrances, which take input before fishing.

The underwater route now uses authored coral, rock, sea-grass, wreck and market
models, with ambient animated fish. Ambient sky lighting and soft fills keep the
reefs, wreck and entrances readable without relying on the market's lamp.
See [asset credits](docs/THIRD_PARTY_ASSETS.md)
and the [dependency and size audit](docs/asset-audit.md).
The [UI art set and prompts](docs/ui-assets.md) document the generated ocean theme.

![The low-poly seaweed market, reef coral and Cove arch](docs/media/ocean-market.png)

![Shipwreck and coral landmarks on the Cove side of the ocean](docs/media/ocean-wreck.png)

Scenic Cove has a **1800×6000-unit** beach, twice its former area, with a reef
bay, central viewing beach and wooden promenade. **Moonlit Ruins** is a separate
**3600×6000-unit** moonlit beach with entry shallows, a moon-disc plaza and
broken-column garden. Population increases as you explore:

| Area | Visitor cap | Opening target | Arrival interval |
| --- | ---: | ---: | --- |
| Original Shore | 8 | Existing placed visitor | 10–16 seconds |
| Scenic Cove | 12 | 8 | 7–10 seconds |
| Moonlit Ruins | 18 | 12 | 4–7 seconds |

Opening waves count existing visitors and spread along the expanded coast.
Blocked entries retry promptly without rerolling the selected rarity during
that attempt. The rarity tables and unlock requirements below are unchanged.

| Rarity | Scenic Cove | Moonlit Ruins |
| --- | ---: | ---: |
| White | 28% | 10% |
| Green | 17% | 12% |
| Blue | 20% | 23% |
| Purple | 18% | 28% |
| Gold | 15.5% | 24% |
| Red | 1.5% | 3% |

These are the weights with all tiers eligible. Cove retains lifetime-capture and
special-visitor restrictions. Moonlit Ruins has no capture thresholds, permits
repeat Photographer/The Doctor catches, and allows one of each unique visitor at a
time. Each roll selects a rarity, then uniformly selects an eligible character
within it. The four new visitors have no separate weighting or priority.
This uniform choice applies to the currently eligible pool. Photographer,
The Doctor and Tide Oracle cannot have simultaneous duplicates; other visitors can.
Their presence, capture requirements outside Ruins, and player capture choices
can therefore produce different live counts. See the
[picker and actual-model audit](docs/moonlit-ruins.md#spawn-audit-4-december-2026).

The game offers three save slots. Each slot keeps its own backpack, Field Guide,
HP, captures, seaweed balance, consumable bait counts, upgrades and both beach keys.
Saves now use version 12 and retain the backpack and line tiers, equipment purchases,
Net ownership, both capsule stocks, conservatory catches, tutorial settings and the ocean population/remaining timers. Versions 1–11 migrate
automatically; older slots initialize the new ocean state on their first dive. A previously purchased
Braided Line becomes level 1 (75 durability); version 6 moon access is preserved.
Versions 1–5 initially leave moon access locked. Version 5+ backpack tiers stay unchanged; older backpacks retain 16 cells,
or 20 if the original expansion was purchased. Earlier equipment migration rules
and existing catch placements are retained.
The earlier Net branch's v5/v6 saves are also supported: the old Cast Net purchase,
fifth backpack column and Braided Line are retained. Local v10 saves keep their
display collection and tutorial choices, and can purchase the Net normally.
Version 12 records the Doctor's captured outfit; earlier catches keep his full
outfit while new completed encounters retain the second outfit.
Version 1 saves keep their migration rules: an old permanent $100 Bill purchase receives
30 seaweed once; a save already located in Scenic Cove keeps it unlocked.
Choose **Save & Return** from the pause panel
to return to the menu. **Continue** starts at the last area's safe spawn point.
The [line upgrade table](docs/line-upgrades.md) lists all seven paid levels.

Visit the **Pearl Conservatory** southeast of the deep-ocean market. Purchase
berths at the shop or management console, then press E at its entrance to move
actual catches between backpack and protected display rooms. Drag directly in either
direction; drag between berths to move or swap. Retrieval needs
backpack space. Purple, gold and red displays add increasingly ornate effects.
Unlocking the gallery lights its corridor and rooms. Each additional gold or red
display makes the shared lighting brighter, with a cap, while keeping its own
sparkles or crown effect.
The gallery pauses the world while open. Older saves start with no owned berths.
See [gallery, coastal fishing and touchpad controls](docs/pearl-conservatory.md).

![Pearl Conservatory and protected display storage](docs/media/pearl-conservatory.gif)

![Current soft lighting and animated rarity particles](docs/media/gallery-particles.gif)

![Swim through the rock arch to Scenic Cove, then save and continue](docs/media/scenic-cove-travel.gif)

The shop-expansion and jellyfish GIFs show the current packaged Mac Development
build with scripted encounters in a disposable profile. The short teal clip shows
the hit and initial stun; the current stun lasts 3 minutes and survives travel. Earlier swimming, fishing,
inventory and travel clips were recorded in Unreal Editor and may show older UI.

## Visitor roster

The red graduate is now **The Doctor**, using the approved supplied model with
its original 4,934 triangles, refined face/chest paint, cap and held bear.
His free cape panels ripple in the breeze, with more motion while walking or
struggling. The shoulder/collar silhouette stays stable; head motion is limited
to a small rigid nod and turn. Existing `Elijah` catches and Field Guide progress
retain their IDs and rarity. New successful encounters retain his second outfit:
damaged glasses, cheek blush, blue/gold underwear and a tattered cape. Old saved
catches keep the original outfit. Both forms are worth **900 seaweed** and occupy
3×3 cells. Backpack portraits, catch notices and conservatory models follow the
saved appearance. See [two-stage encounter and verification](docs/doctor-encounter.md).

Moonlit Ruins has a first-capture collection assist: after successfully capturing
every other catalog visitor, an uncaught Doctor has a **30% chance per eligible
natural arrival**. He still requires a free crowd slot and cannot have a duplicate
present. Failed captures keep the assist; the first successful backpack entry
ends it permanently. Shore and Scenic Cove retain their ordinary odds.

See [model, materials, cape and verification](docs/doctor-model.md).

Rarity affects spawn odds, visit duration and value per occupied cell. Each
character has a fixed cell price inside its rarity band; total value is cells ×
that price. Existing stored catches use the new prices; seaweed balances are retained. Footprints
are width by height. Interest drain and line wear are measured per second.

| Visitor | Rarity | Footprint | Seaweed value | Bait interest | Interest drain | Line wear |
| --- | --- | --- | --- | --- | --- | --- |
| Beach tourist | White | 1×2 | 4 | 1.25× | 8 | 8 |
| Casual woman | White | 2×1 | 4 | 1.05× | 11 | 6 |
| Farmer | Green | 2×2 | 12 | 0.85× | 6 | 10 |
| Lifeguard | Green | 1×3 | 12 | 1.15× | 10 | 7 |
| Worker | Blue | 2×3 | 30 | 0.90× | 9 | 15 |
| Delivery rider | Blue | 2×2 | 24 | 1.45× | 18 | 11 |
| Businessman | Purple | 1×3 | 24 | 1.70× | 20 | 17 |
| Surf instructor | Purple | 3×1 | 27 | 0.85× | 18 | 18 |
| Photographer | Gold | 3×2 | 108 | 0.72× | 22 | 20 |
| Diver | Gold | 2×3 | 90 | 0.65× | 25 | 22 on shore, 30 while swimming |
| The Doctor | Red | 3×3 | 900 | 0.53× | 19 | 9 |
| Relic Surveyor | Blue | 2×2 | 28 | 0.90× | 9 | 15 |
| Moon Curator | Purple | 2×3 | 60 | 1.70× | 20 | 17 |
| Astral Navigator | Gold | 3×2 | 120 | 0.72× | 22 | 20 |
| Tide Oracle | Red | 3×3 | 432 | 0.53× | 19 | 9 |

The four new visitors naturally spawn only in Moonlit Ruins and accept all three
baits. Tide Oracle follows a **2.4s reel → 0.6s warning → 6 clicks within 3s**
moon cycle. Only a failed window costs 20 extra line wear. Visits now last
90–120s / 80–105s / 70–95s / 60–85s / 50–75s / 45–60s from white through red.

Tide Oracle uses the supplied Meshy moon-warrior model, reduced from 1,110,514 to
13,973 triangles with a 1024px albedo. Fitted shoulders, elbows and wrists drive
a dedicated upper-limb animation layer; the rigid staff follows the right hand. The four illustrated
portraits use final-model screenshots and the original game's faceted portrait
style, with poses composed for their unchanged 2×2, 2×3, 3×2 and 3×3 footprints.
Backpack and Field Guide views preserve their aspect ratios. See [region and character
notes](docs/moonlit-ruins.md). Earlier model studies are archived and not imported.

The staff is one rigid prop throughout the animation cycle. Both arms move with
idle, walking and struggle motion; ankle roll remains simplified. This recording shows walking,
idle, struggle and the restrained water pose on the shipped animation graph:

![Tide Oracle walking, idle, struggling and restrained, with the textured rigid staff](docs/media/tide-oracle-motion.gif)

![The four Moonlit Ruins models on the moonlit shore](docs/media/moon-models.png)

![New illustrated portraits composed for their unchanged inventory footprints](docs/media/moon-portraits.png)

## Five-scene environment polish

Cove now has an arrival shelter, a short promenade, open lounges and a larger
raised pavilion, with staggered depths and heights. Moonlit Ruins has angled
arcade wings around its crescent court, broken columns and hillside ruins.
A shared moon gateway replaces
the northern Deep Ocean entrance. Decorative structures sit behind the visitor
routes; coast size, rarity weights, prices and save progress are retained.

Original Shore reuses the beach stalls, chairs, palms and timber promenade.
Cove has warm hanging lamps; Ruins mixes cool moonlight with small warm arch
lights. Deep Ocean uses grounded reef shelves, stone openings and a diffuse cyan
background, with **no visible overhead water plane**. Coral rests on the seabed
or an actual rock surface. The conservatory now has continuous foundations,
an arched glass aisle roof, pearl accents and a softly lit interior. Its base
embeds into the seabed rather than floating above it.

The three supplied low-poly structures retain their geometry/UVs (8,178 triangles
combined) and use 1K runtime textures. Existing beach, Pirate/ Castle Kit and coral
assets are reused alongside nine selected CC0 Nature Kit meshes. Small lantern,
roof-glass and caustic assets are project-authored. This pass uses three of the
eight permitted new Meshy models. Terrain and material detail remain simpler
than the concept illustrations; the images below show the actual UE result.

![Current Cove pavilion promenade in UE](docs/media/environment-cove.png)

![Current moonlit arcade and crescent court in UE](docs/media/environment-ruins.png)

![Deep Ocean: grounded reefs and open water overhead](docs/media/environment-deep.png)

![Conservatory: connected roof, pearl accents and central swimming aisle](docs/media/environment-gallery-interior.png)

See [art direction and asset allocation](docs/environment-art-direction.md) and
[focused verification](docs/environment-assembly-validation.md). The images above
are actual UE editor views, distinct from the target concept boards.

## Run the project

Open `HumanFishing.uproject`. The standalone game opens the HUMANING title screen.
Click **Start**, or press **Enter** / **Space**, to choose a save and start or continue.
Press **Esc** or **Back** in the save menu to return to the title.
In the editor, play `L_SaveMenu` to use a save slot or `L_ShorePrototype` for
a temporary session. Test the **Esc** aim-cancel input in **Standalone Game**,
since **Esc** stops Play in Editor by default.

On a fresh checkout, build the `HumanFishingGameplay` plugin with the Unreal
Engine 5.2 C++ toolchain for your platform when the editor prompts you to
rebuild project modules.

On macOS, with UE 5.2.1 installed, run the repeatable plugin build after source
changes (close this project's editor first):

```sh
python3 Scripts/build_macos.py
```

Set `UE_ROOT` if the engine is not at `/Users/Shared/Epic Games/UE_5.2`.
On newer Xcode installations, the script provides a local `xcodebuild -version`
response of **15.4** only to UnrealBuildTool. It uses the installed compiler with
`-Wno-deprecated-literal-operator -fno-access-control` for UE 5.2 headers and
`-OverrideBuildEnvironment`. It does not change the engine or system Xcode.
Build artifacts are cached in `/private/tmp/humanfishing-build-ue52`; previous
plugin binaries are backed up under `Saved/PluginBackups` before installation.

Validation commands:

```sh
python3 Scripts/validate_project.py tests --filter HumanFishing.Shop.BackpackUpgrade
python3 Scripts/validate_project.py tests --filter HumanFishing.Equipment
python3 Scripts/validate_project.py smoke
```

To check the packaged game's audio output, loop cleanup, fishing cues and both
jellyfish variants with a disposable profile:

```sh
python3 Scripts/validate_project.py tests --filter HumanFishing.Audio
python3 Scripts/validate_project.py smoke --packaged --audio
```

Optional full checks:

```sh
python3 Scripts/validate_project.py tests
python3 Scripts/validate_project.py blueprints
python3 Scripts/validate_project.py cook
python3 Scripts/validate_project.py standalone
```

Logs and reports are written under `Saved/Validation`. The editor-only migration
scripts under `Scripts` document model import, Blueprint integration and map layout;
they are not required to play an existing checkout.
The Standalone fixture uses `/private/tmp/humanfishing-validation-profile` and
does not read or overwrite player save slots. It exercises the normal inventory,
shop, travel and save interfaces, and captures both 1280×720 and 1920×1080 UI.
The short `smoke` check opens the shop, expands the backpack, buys equipment,
checks actual shark bone motion and jaw opening, and confirms capsule consumption,
temporary stun, recovery and a violet defeat in an isolated shark encounter.
See [validation notes](docs/validation.md) for results
and the manual checks left to the player.

### Package for Windows

Use a **Windows x64** build host with **UE 5.2.1**, Visual Studio 2022's C++
game-development tools and a compatible Windows SDK. UE 5.2 prefers the
optional MSVC **14.34 / VS 17.4** toolchain; see
[Epic's UE 5.2 toolchain requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.2).
The current Mac-installed engine cannot perform the Windows native build.

On Windows, double-click `Scripts/package_windows.cmd`. It uses UE's bundled
Python, so no separate Python installation is required. Set `UE_ROOT` if the
engine is installed outside `C:\Program Files\Epic Games\UE_5.2`. With a separate
Python installation, the equivalent command is:

```powershell
python Scripts/package_windows.py --engine-root 'C:\Program Files\Epic Games\UE_5.2' --compiler-version 14.34.31933
```

This compiles the source plugin's Windows editor modules, builds a **Shipping**
game, cooks the same five maps and includes the runtime prerequisites. It
rejects save/debug files in the release tree, performs a headless startup in an
empty temporary profile outside the release, then creates a ZIP under
`Build/Windows-Releases`. No walkthrough money, captured people or save slots are
copied; a fresh player profile starts at the save menu. Existing player saves
on the recipient's computer are left intact.

The pipeline has a Mac-readable `--dry-run` plan and release-file checks. **A
Windows executable has not yet been built or tested for this revision**; a
Windows build host is still required to complete those steps.

### Package for macOS

The Mac preset targets 60 FPS, uses TAA and 75% scene rendering while retaining
native Retina UI. Lumen, virtual shadows, distance fields and unused heavy
postprocessing are disabled. Existing Mac settings receive this preset once;
save slots, audio and window preferences are preserved. Native fullscreen size
and input synchronization is described in [macOS display notes](docs/macos-display.md).

Use Unreal Engine **5.2.1** and keep these project files in version control so
each checkout gets the same display defaults.

For a repeatable Development build with the local Xcode compatibility shim:

```sh
python3 Scripts/package_macos.py
```

The current app is written to `Build/Mac-Walkthrough/HumanFishing.app`.
For a walkthrough, `Scripts/prepare_walkthrough_save.py` can top up an existing
local save while preserving its other serialized progress fields and checksum.
Original saves are backed up under `Saved/WalkthroughBackups`. Save files and
packaged builds are local artifacts and are not included in the repository.

| File | Purpose |
| --- | --- |
| `Config/Mac/MacGameUserSettings.ini` | Starts new profiles in windowed mode and lets Unreal choose the resolution for the display. |
| `Config/Mac/MacEngine.ini` | Enables high DPI in game and sets the viewport's secondary resolution scale to 100%. |
| `Source/HumanFishing/Resources/Mac/Info.plist` | Enables Retina support in the generated Mac app bundle. |

In Unreal Editor, use **Platforms → Mac → Package Project** and choose a fresh
output folder. If the packaged bundle fails the Retina check below, enable
**Build → Always** and **Full Rebuild** in **Project Settings → Packaging** and
package again. [Epic's packaging guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project)

Check the new app in Terminal. The first command after setting the path should
print `true`. The launch uses a temporary profile so existing display settings
and save slots stay separate from the test.

```sh
app="/path/to/HumanFishing.app"
plutil -extract NSHighResolutionCapable raw "$app/Contents/Info.plist"
profile=$(mktemp -d "${TMPDIR:-/tmp}/humanfishing-test.XXXXXX") &&
  "$app/Contents/MacOS/HumanFishing" "-UserDir=$profile"
```

Verify that the game opens in a window at a usable size, then enter Scenic Cove
and check that menu and backpack buttons respond at their visible positions.

### Refresh the README GIFs

After packaging, capture the short shop and equipment fixture in its disposable
profile. It does not use the player's save slots:

```sh
python3 Scripts/validate_project.py smoke --packaged --readme-capture
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/encode_readme_gif.swift Saved/Validation/ReadmeFrames/shop-expansion docs/media/shop-expansion.gif
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/encode_readme_gif.swift Saved/Validation/ReadmeFrames/jellyshock-stun docs/media/jellyshock-stun.gif
swift -module-cache-path /private/tmp/hf-swift-cache Scripts/encode_readme_gif.swift Saved/Validation/ReadmeFrames/violet-jellyshock docs/media/violet-jellyshock.gif 960 1.8
```

The macOS encoder uses ImageIO and keeps image proportions. Raw captures remain
under ignored `Saved/Validation`; only the compressed GIFs belong in Git.

## Developer mode

Start play in `L_ShorePrototype` in the editor or in a Development build.
Open the console with the backtick key, below **Esc** on a US keyboard.

| Command | Effect |
| --- | --- |
| `hf.dev on` | Start a temporary test, reveal the full Field Guide, and pause random arrivals. |
| `hf.dev list` | List the visitor IDs in the current catalog. |
| `hf.dev spawn <type>` | Spawn a visitor of the given catalog type on the beach near the fish. |
| `hf.dev off` | Restore progress and the area from before the test. |
| `hf.shark [distance]` | Spawn a test shark ahead of the fish (default 2000 units). Works in any level. |
| `hf.OrbitKeepView 1` | After a right-mouse orbit, turn the fish to face where the camera was looking instead of swinging the camera back. `0` restores the default. |
| `hf.clam [distance]` | Place a giant clam on the floor ahead of the fish (default 300 units). Works in any level and ignores the three-clam limit. |
| `hf.SharkDebug 1` | Draw where each chasing shark is aiming: a red line and sphere at its intercept point, and a yellow line from the fish. `0` turns it off. |
| `hf.give <type> [count]` | Add catches of a visitor type to the backpack. Run without arguments to list types. Works in any level. |
| `hf.seaweed <amount>` | Set the seaweed balance. Works in any level. |
| `hf.shop` | Open the shop directly for UI checks in a Development game. |

`hf.give` and `hf.seaweed` save to the current slot unless `hf.dev on` is active.

Manual spawns bypass rarity, unlocks, and the crowd cap. They use the normal
visitor AI and can be caught. Testing can continue across both beaches.
Returning to the menu or quitting discards temporary test progress.

## Technical notes

The `HumanFishingGameplay` plugin provides the backpack and health UI.
Tune `DollarAppeal` and `MaxLineDurability` in `BP_ShoreFishing` Class Defaults.
Visitor profiles, catch sizes, and portraits are configured in
`DA_HumanFishingCatalog`. Its `GetCatchSeaweedValue` function reports the total
value of a catch.

The upper-left HUD reads `GetCaptureCount` and `GetSeaweedBalance` from the
inventory subsystem. Call `SetSeaweed` on the `HumanFishingInventory`
game-instance subsystem to update the balance and autosave the active slot.

| Asset | Purpose |
| --- | --- |
| `Content/HumanFishing/Maps/L_ShorePrototype` | Test map with a beach, a bounded swim area, and a graybox base |
| `Content/HumanFishing/Maps/L_DeepOcean` | Coral reefs, seaweed market, shipwreck and marked return routes |
| `Content/HumanFishing/Maps/L_ScenicCove` | Second beach beyond the deep ocean with its own visitor spawn weights |
| `Content/HumanFishing/Maps/L_MoonlitRuins` | Northern moon gate, three fishing zones and four region-exclusive visitors |
| `HumanFishingTravelZone` | Native E-to-travel actor with DestinationMap, ArrivalTag, key gate and save/fade |
| `Content/HumanFishing/Maps/L_SaveMenu` | Start or continue one of three save slots |
| `Content/HumanFishing/Core/BP_HumanFishingGameInstance` | Game-instance Blueprint used by the project |
| `Content/HumanFishing/UI/WBP_PlayerHUD` | Bound capture/currency display |
| `Content/HumanFishing/Core/BP_HumanFishingGameMode` | Default game mode and pawn selection |
| `Content/HumanFishing/Player/BP_FishPlayer` | Player pawn with swimming, land movement, camera following, and swim animation speed control |
| `Content/Assets/Fish/A_FishSwim` | Looping fish tail animation |
| `Content/ThirdPerson/Input` | Enhanced Input assets used by the player |

Use regular Git for the project assets. Keep individual new assets under 20 MiB;
the Moonlit Ruins expansion also has a 20 MiB incremental cooked-resource budget.
Reimport sources remain outside cooked `Content`; complete downloaded packs,
superseded local model studies and generated builds are excluded from Git.

The Blueprint-callable inventory API is `GetBaitCount`, `BuyBait`,
`ReserveSelectedBait`, `CommitHookedBait`, and `FinishBaitUse`. The fishing graph
uses world-context wrappers `ReserveFishingBait`, `HookFishingBait`, and
`FinishFishingBait`, with input guards and pre-hook pause retrieval. Reservations
are transient; only committed consumption changes the durable owned count.

Fish model: [Low poly fish](https://www.fab.com/listings/e6d7b903-fdea-4ce6-9d60-6ec09baaf78d) by Kultasusi.

Shore tourist: [Beach Character](https://poly.pizza/m/DojKLcO34E) by Quaternius, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

Original dollar asset: [Dollar](https://poly.pizza/m/YmaCrICQe2) by J-Toastie, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). The current bait models and HUD illustrations were made for this project.

See [the gameplay update notes](docs/gameplay-update.md) for QTE timing, stable
cell prices, persistent shark rules and the illustrated moon key.
