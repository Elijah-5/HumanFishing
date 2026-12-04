# Net integration — 3 December 2026

The integration branch combines the local gameplay/art checkpoint `ed2621a`
with Taylor Ninesling's Net commit `790b2bf`, using `23efb6b` as the common
ancestor. Main is not rewritten. The checkpoint was pushed before merging.

## Conflict resolution

The fishing Blueprint was merged by node GUID and pin connection changes, not
by choosing one entire binary. The incoming change adds 24 nodes, removes 13
obsolete ring/material nodes and changes 42 added / 28 removed connections.
A structural comparison confirms that all independently added local nodes and
connections remain, alongside the complete incoming graph delta: 1,235 nodes
and 1,575 connections in the resulting Blueprint. Copied self references are
rebound to the destination class before compilation.

This retains local 18-metre casting, expanded water bounds, native touchpad hold,
click-count QTEs and fishing audio. The Net adds deployment, six-second closure,
two-person hauling, restrained-diver handling, cancellation and multi-capture
toasts. A haul plays one celebration for the highest rarity actually stored.
Placement explicitly plays the existing sand event. Non-character and destroyed
overlaps cannot enter the trap.

The catalog retains all local character definitions, portraits and balance
values. Only `NetMesh`, `ClosedNetMesh` and `NetPortrait` are imported from the
incoming catalog. Existing maps and conservatory assets are retained.

The shop retains dynamic backpack/line upgrades, both keys, capsules, fins and
conservatory berths. Net ownership is a permanent 12-seaweed purchase. Its icon
uses the same aspect-preserving image layout as other catalog items.

## Saves

Version 11 accepts both branches' previous schemas. Incoming v5's deprecated
Cast Net flag and v6's Net flag retain ownership. Legacy backpack and line
booleans restore their first tiers; modern tiers are preserved. Local v10
exhibits, capture IDs, keys, tutorial preferences, seaweed and ocean timers stay
intact. Migration remains idempotent; the v1 compensation still applies once.
Active traps and casts are not restored by loading a save.

## Verification

`HumanFishing.Merge.NetPurchase` checks price, insufficient funds, repeated
purchase and reusable selection. `HumanFishing.Merge.DualHistoryMigration`
checks the remote v5/v6 layouts and the local v10 collection, progression,
settings and save round trip. The incoming `HumanFishing.Save.V5Net` test is
also retained.

`Scripts/validate_project.py smoke --net --audio` uses the actual merged flight
Blueprint to deploy, real registered visitors and collision overlaps to bait,
then real left-click and sparse 0.32-second wheel events to haul two catches.
It checks distinct IDs, one bait charge, one celebration, reusable selection,
empty-net pause/refund and duplicate-settlement protection. Its disposable
profile is separate from player saves.

`Scripts/inspect_net_merge.py` and `Scripts/merge_net_blueprint.py` are the
one-time editor audit/migration tools. Their original three-way snapshots and
machine-readable reports live in ignored `Saved/MergeAudit/net-790b2bf`.
Final build, automation, cook and packaged results are recorded in
[validation](validation.md).
