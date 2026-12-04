# Line upgrades

Buy the next Braided Line level from the existing shop row. The row shows current
and next durability, updates the price immediately, and displays `Max 210` after
the final purchase. The existing spool icon and single coin/upgrade result cue
are reused. No additional product rows or duplicate prices are introduced.

| Level | Line durability | This upgrade costs |
| --- | ---: | ---: |
| 0 | 60 | Free |
| 1 | 75 | 12 seaweed |
| 2 | 90 | 30 seaweed |
| 3 | 110 | 60 seaweed |
| 4 | 135 | 100 seaweed |
| 5 | 165 | 160 seaweed |
| 6 | 185 | 240 seaweed |
| 7 | 210 | 360 seaweed |

Total cost from a new game to maximum: **962 seaweed**. Purchases advance one
level, reject insufficient funds, autosave, and cannot charge again at maximum.
The fishing Blueprint's existing `GetLineCapacity(Context, BaseCapacity)` path
now uses the current tier multiplier. The table assumes its existing base of 60;
changing that base in the Blueprint preserves proportional upgrades.

Inventory queries available to Blueprint are `GetLineTier`, `GetLineCapacity`,
`GetLineCapacityMultiplier`, `GetLineUpgradeCost` and `IsLineMaxed`.
`BuyBraidedLine()` remains the purchase entry point. `HasBraidedLine()` continues
to mean at least one purchased level.

Save version **9** retains `LineTier`. Versions 1–6 map the old purchased flag to
level 1, or level 0 if unpurchased. Existing backpack tiers, catches, positions,
health, bait, equipment, both keys and the one-time v1 compensation are retained.
Version 6's Moonlit Ruins Key is preserved during this migration.

The two existing Mac walkthrough slots were backed up and topped up to at least
**5,000 seaweed** on 3 December 2026. The preparation script changes only the
Seaweed property, verifies other serialized progress fields byte-for-byte, and
recomputes each file's checksum. Its report is
`Saved/WalkthroughSaveReport.json`; backups are under `Saved/WalkthroughBackups`.
New games still start with their normal balance.

```sh
python3 Scripts/validate_project.py tests --filter HumanFishing.Line
python3 Scripts/validate_project.py smoke --packaged --line
# Run while the actual game is closed; creates a backup first:
python3 Scripts/prepare_walkthrough_save.py --minimum 5000
```
