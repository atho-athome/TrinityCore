# quest_poi_gen

Builds **self-made (inferred) map areas** (`quest_poi` / `quest_poi_points`) for the quests that have objectives but no
map area at all: the `marker` findings of [tools/quest_health](../quest_health/quest_health.py) (variant matrix
"teilweise / Kartenmarker"). Blizzard's real POI polygons only exist in packet sniffs; no Forever source has them, so the
areas come from our own spawn and loot data, the way the hand-made Testing the Wells and Darkshore markers were built
(`sql/custom/world/2026_11_16_16_...` and `2026_11_21_53_...`).

Read-only: reads the world database through the `mysql` client and the client DB2 / `maps` files of the server's
`DataDir`, writes one SQL file (split into the next file numbers when it gets bigger than `--max-bytes`).

```
python3 -I tools/quest_poi_gen/quest_poi_gen.py --repo . --world s1_world --user trinity --password trinity \
    --data /home/claude/forever-test/data \
    --out sql/custom/world/2026_11_29_00_world_forever_quest_markers_inferred.sql \
    --report quest-poi-gen.md
```

`--quests 123,456` limits the run to some quests (still only marker findings). `--also 123,456` adds quests that
quest_health does not report (quests without objectives): they get only the turn-in area. `--replace` writes one file
that replaces the quests' rows (see SQL), `--note '...'` adds a header line (sources, cross-checks; repeatable).

## Method

- **Quests**: `quest_health.sweep()` (same exclusions: startable Forever quests, not disabled), finding `marker`; quests
  that already have `quest_poi_points` rows are skipped.
- **Objective targets** (per objective):
  - Monster / TalkTo: creature spawns of `ObjectID` and of the creatures whose `KillCredit1/2` is `ObjectID`; when none
    is spawned (a credit-only creature), the creatures whose SmartAI gives that credit (`smart_scripts` action 33) and
    the condition targets (`conditions` 13/17, type 31) of the client spells with a KILL_CREDIT effect for it;
  - Item: creatures (`creature_template_difficulty.LootID`) and gameobjects (chest / fishing hole / gathering node
    `Data1`) whose loot holds the item, reference loot resolved; sources below 20 % of the best chance are left out;
    no area for world drops (more than 40 loot tables or spawned kinds) and rare drops (best chance below 1 %);
    fallbacks: skinning / pickpocket loot, the container item it comes out of, vendors, the spell focus object
    (`SpellCastingRequirements.RequiresSpellFocus`, at most 10 spawns) of the client spell that creates the item;
    no area for materials skinned / pickpocketed from more than 40 loot tables (their few ordinary drops are
    incidental) and for the quest's own `StartItem`;
  - GameObject: its spawns;
  - AreaTrigger: position and radius / box from the client `AreaTrigger.db2` (`ObjectID -1`: the quest's
    `areatrigger_involvedrelation` triggers), else the server-side spawns (`areatrigger` + `areatrigger_create_properties`
    radius);
  - currency, money, reputation, criteria tree ... objectives get no area.
- **Areas**: positions clustered per map (single linkage 80 yd); at most 3 clusters per objective, each with at least
  10 % of the biggest one's spawns; a cluster wider than 1500 yd is split (linkage 40 / 20 yd, then 700 yd cells). One
  blob per cluster: convex hull of the spawns widened by 15 yd, an octagon of 20 yd round a single spawn.
- **Turn-in**: `ObjectiveIndex -1`, `Flags 1`, octagon of 20 yd round the ender spawn (`creature_questender` /
  `gameobject_questender`) nearest to the objective areas (or to the quest giver).
- **Rows**: `Idx1` 0 = turn-in, then the objective blobs in objective order; `BlobIndex` counts per objective;
  `ObjectiveIndex` = `StorageIndex`, `QuestObjectiveID` = objective `ID`, `QuestObjectID` = `ObjectID` (as in the sniffed
  rows); `MapID` from the spawns; `UiMapID` from `UiMapAssignment` by the position's terrain area
  (`tools/forever_data` `Core.ui_pos`; battleground UiMaps such as Alterac Valley as fallback); `Z` = average spawn
  height; `VerifiedBuild 0`.
- **Sanity checks** (a quest failing one is left out): no blob wider than 1500 yd (+ widening), the UiMap exists in
  `UiMap.db2` and has an assignment on the blob's map, every polygon has 3+ points.

## SQL

The rows go into two temporary tables, then

```
INSERT INTO quest_poi_points ... WHERE NOT EXISTS (quest_poi of the quest) AND NOT EXISTS (quest_poi_points of the quest);
INSERT INTO quest_poi        ... WHERE NOT EXISTS (quest_poi of the quest);
```

so rows only go in for a quest without any map area: a later real sniff (DELETE + INSERT of its quests) wins, and a
second run is a no-op. The file must be applied in one mysql session (the updater does that).

With `--replace` (version 1.1) the file instead lists the quests with their ender and per-objective sources in the
header, then `DELETE FROM quest_poi_points` / `quest_poi WHERE QuestID IN (...)` and plain INSERTs: for a hand-picked
set of quests whose rows this file owns.

## Limits

- The areas are where our spawns are, not where Blizzard draws them; wide spawn spreads give up to 3 areas.
- The Forever client has no UiMaps for dungeons and raids: objectives (and enders) inside them get no area. A quest
  whose objectives are all inside an instance only gets its turn-in area, which the client shows once the objectives
  are done.
