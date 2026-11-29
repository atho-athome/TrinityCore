-- WoW Forever fixes of existing quests: sides, prerequisites, givers and turn-ins, objectives, reward items.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever quests that are one faction only on original WoW Forever but open to all races here.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua side / races_mask, players seen) and
-- Wowhead Forever (www.wowhead.com/forever quest pages, side). Both sources agree for every quest below; the opposite
-- faction has its own copy with the same title where one exists (79358, 95189, 94449/94465, 97243+), so after this
-- change each faction keeps exactly one quest of that title.
-- Masks: Forever Alliance 4294967373, Forever Horde 8589934770 (same values as the other Forever quests in this DB).
-- Guarded on the old all-races value, so a second run changes nothing.

-- Horde
UPDATE `quest_template` SET `AllowableRaces`=8589934770 WHERE `AllowableRaces`=18446744073709551615 AND `ID` IN
(79361,95204,95314,97223,97225,97279,97558);

-- Alliance
UPDATE `quest_template` SET `AllowableRaces`=4294967373 WHERE `AllowableRaces`=18446744073709551615 AND `ID` IN
(91725,91741,91743,91752,91772,91775,91777,92457,92867,94466,95212,95213,95214,95737,95772,96390,96391,96392,96393,
97236,97977,98072,98208,98319,98321,98322,98323,98386,98387,98815);

-- ---------------------------------------------------------------------------------------------------------------------
-- Prerequisite quests of Forever quests, from original WoW Forever.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua quests_before / prev_quest_confirmed, i.e.
-- players had the previous quest rewarded before they could take the quest) and Wowhead Forever quest pages (prev /
-- series). Both sources give the same previous quest for every row below.
-- Trinity: PrevQuestID > 0 = that quest must be rewarded first.
--   79235 On the Lam            <- 79229 Highway Robbery
--   94617 Coyote Huntin'        <- 94615 Foal Play
--   94887 Saving Marshal Ryan   <- 94885 Field Marshal's Log (item-started, the chain goes on to 94892 -> 94893)
--   94893 Delivering Closure    <- 94892 Dying Wish
--   95383 Shipping and Handling <- 95296 Shipping and Handling
--   97331 Zimmix's Great Escape <- 97329 Where's the Key?
--   99258 Mana Mania            <- 99257 A Heart of Crystal
--   98189 Return the Statuette  <- 286 Return the Statuette (was 285 Search More Hovels; 286 already has
--                                  RewardNextQuest 98189 and itself needs 285, so the chain only gets its missing step)
-- 96984 Heart of Disruption (Horde, from 92434 Blood in the Streets) leads to 97287 Shrewd Negotiations on both sources,
-- not to 92459 Friend of the Kirin Tor (Alliance, prev_quest_confirmed 92458). 2026_11_20_95 set NextQuestID 92459 on
-- both Heart of Disruption quests from Questie; the Horde one is reverted here, 92458 -> 92459 stays.
-- Idempotent: addon rows are created with INSERT IGNORE, updates are guarded on the old value.

INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (94887),(97331),(99258);

UPDATE `quest_template_addon` SET `PrevQuestID`=79229 WHERE `ID`=79235 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=94615 WHERE `ID`=94617 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=94885 WHERE `ID`=94887 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=94892 WHERE `ID`=94893 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=95296 WHERE `ID`=95383 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=97329 WHERE `ID`=97331 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=99257 WHERE `ID`=99258 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=286 WHERE `ID`=98189 AND `PrevQuestID`=285;

UPDATE `quest_template_addon` SET `NextQuestID`=0 WHERE `ID`=96984 AND `NextQuestID`=92459;

-- ---------------------------------------------------------------------------------------------------------------------
-- Quest givers / turn-in targets of existing quests, from original WoW Forever.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua starts / ends, player-recorded on Forever) and
-- Wowhead Forever quest pages (start / end). Only rows where both sources name the NPC/object and it is spawned here.
--   2954 The Stone Watcher: Forever starts and ends at the Uldum Pedestal (object 142343); Stone Watcher of Norgannon
--        7918 is the talk-to objective, not the giver (both sources). The pedestal summons 7918 (smart_scripts
--        14234300) and 7918's gossip gives the quest credit, so the quest works from the pedestal. Ender 142343 stays.
--   6402 Stormwind Rendezvous: ends at Squire Rowe 17804 on Forever (Wowhead lists 17804 and 12580). Reginald Windsor
--        12580 stays as a second ender; he has no spawn here, so 6402 could not be turned in before.
--   8922 A Supernatural Device: also starts at Deliana 230319 (Wowhead lists 16013 and 230319, ForeverDB saw 230319).
--   96125 In Need of Relief: ends at Dunston Willis 259057 in Bolder'ok, not at the giver Watcher Cornelius 259352
--        (both sources, objective text "Find Dunston Willis ...").

DELETE FROM `creature_queststarter` WHERE `id`=7918 AND `quest`=2954;
DELETE FROM `gameobject_queststarter` WHERE `id`=142343 AND `quest`=2954;
INSERT INTO `gameobject_queststarter` (`id`,`quest`) VALUES (142343,2954);

DELETE FROM `creature_questender` WHERE `id`=17804 AND `quest`=6402;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (17804,6402);

DELETE FROM `creature_queststarter` WHERE `id`=230319 AND `quest`=8922;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (230319,8922);

DELETE FROM `creature_questender` WHERE `quest`=96125 AND `id` IN (259352,259057);
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (259057,96125);

-- ---------------------------------------------------------------------------------------------------------------------
-- 79094 The Lessons of Ta'zo: collect 1 The Lessons of Ta'zo (item 207972), as on original WoW Forever.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (objectives i207972 x1) and Wowhead Forever (objective "collect
-- The Lessons of Ta'zo" x1). The item has a source here: the spawned Mural of Ta'zo 405149 casts spell 417293
-- (gameobject Data10), whose effect 24 creates 207972 (client SpellEffect). Same layout as its sibling book quests
-- 79091/79092/79093/79095 (one item objective, StorageIndex 0).
-- Objective id from the f1 range 47703200-47703299 (no collision). DELETE + INSERT, idempotent.

DELETE FROM `quest_objectives` WHERE `ID`=47703200 OR (`QuestID`=79094 AND `Type`=1 AND `ObjectID`=207972);
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(47703200,79094,1,0,0,207972,1,0,0,0,0,0,1,'',0);

-- ---------------------------------------------------------------------------------------------------------------------
-- Reward items of existing Forever quests.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua reward_items, Forever evidence) and Wowhead
-- Forever quest pages (rewards.items). Both agree on every value below.
--
-- 79007 "... and that note you found" (Horde): 1 Swiftness Potion 2459 and 1 Lesser Trollblood Elixir 3388, the same as its
-- Alliance twin 79008, which already has them. Guarded on the empty reward slots.
UPDATE `quest_template` SET `RewardItem1`=2459, `RewardAmount1`=1, `RewardItem2`=3388, `RewardAmount2`=1
WHERE `ID`=79007 AND `RewardItem1`=0 AND `RewardItem2`=0;

-- Craftsman's Writ, Artisan quests (treasure picker 4819): players receive 1 Coin Pouch 284586. ForeverDB and Wowhead
-- both show it for 94316, 94340 and 94355. In the live quest record it comes from the treasure picker (EG Link data in
-- 2026_11_21_97/98: "Artisan: 200 and the treasure picker only"), but this core does not hand out treasure picker
-- rewards (QueryHandler HandleQueryTreasurePicker TODO), so Artisan writs gave no pouch at all. Journeyman (4817 ->
-- 284584) and Expert (4818 -> 284585) writs already carry their pouch as RewardItem1 next to the picker; Artisan gets the
-- same shape. Applied to all 34 writs of picker 4819: the picker is the same record for each, so its content is the
-- same (INFERRED from the 3 measured writs of that picker). If treasure pickers are implemented one day, remove
-- RewardItem1 here again so the pouch is not given twice.
UPDATE `quest_template` SET `RewardItem1`=284586, `RewardAmount1`=1
WHERE `RewardItem1`=0 AND `ID` IN (SELECT `QuestID` FROM `quest_treasure_pickers` WHERE `TreasurePickerID`=4819);

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever: Squire Rowe 17804 ends quest 6402 Stormwind Rendezvous since an earlier section of this file (ForeverDB "ends" on Forever +
-- Wowhead Forever both list 17804). The core only offers a turn-in when the npc has UNIT_NPC_FLAG_QUESTGIVER (2);
-- DBErrors: "creature_questender has creature entry (17804) for quest 6402, but npcflag does not include
-- UNIT_NPC_FLAG_QUESTGIVER". Add the flag, keep gossip (1). Guarded on the old value.
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=17804 AND `npcflag`=1;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: quest givers / enders that Forever moved to other objects. The quest check
-- (`trinity-cli data check show quest --actionable`) reports for each the same starter/ender from ForeverDB and Wowhead.
-- Sources:
--  * Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua / QuestQuestie.lua: quest starts/ends, offered spots).
--  * Wowhead Forever quest and object pages (www.wowhead.com/forever, crawl 2026-11-28): starter/ender, object pins.
--  * EG Link live data: Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/
--    object_details (type, display, size, Data0-34 from the client object cache) and npcs.json (object that offered a quest,
--    with world position).
--  * Client DB2 1.60.1.71139: UiMapAssignment (map % -> world), extracted terrain (data/maps) for heights.
-- Compared: our starter/ender rows and spawns with the sources (see each block); the EG templates with ours where we have one.
-- INFERRED values are marked. VerifiedBuild -1 marks estimated rows. Gameobject guids 47715000-47715009.
-- Safe to run again: templates/addons only added while missing, spawns by guid DELETE+INSERT, relation rows DELETE+INSERT.

-- ------------------------------------------------------------------ 465 / 474: Dragonmaw Catapult 1609 -> 630696
-- ForeverDB, Wowhead and QuestieDB (lookup) name only object 630696 as ender of 465 and starter of 474; 1609 is in no
-- Forever source (EG has no record of it). EG 70959/71037: type 2, display 131, size 1, Data0 93 (lock, as 43 of our
-- type 2 templates), Data1 292 (as our 1609), Data10 152939 (PlayerCondition not in the client DB2: counts as met).
-- Spawn: our 1609 spawn 30013742 (ForeverDB spot 1437 47.5/47.0 lies on it) is replaced by 630696 at the same place.
-- Addon faction 84 / flags 4 INFERRED: copied from 1609.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 630696,2,131,'Dragonmaw Catapult','','','',1,93,292,0,0,0,0,0,0,0,0,152939,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=630696);
INSERT INTO `gameobject_template_addon` (`entry`,`faction`,`flags`,`mingold`,`maxgold`,`artkit0`,`artkit1`,`artkit2`,`artkit3`,`artkit4`,`WorldEffectID`,`AIAnimKitID`)
SELECT 630696,84,4,0,0,0,0,0,0,0,0,0 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template_addon` WHERE `entry`=630696);
DELETE FROM `gameobject` WHERE `guid`=30013742 AND `id`=1609;
DELETE FROM `gameobject` WHERE `guid`=47715000;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715000,630696,0,0,0,'0',0,0,0,-1,-3443.71,-2352.21,51.9211,2.81871,0,0,0.986996,0.160743,10,100,1,'',NULL,0);
DELETE FROM `gameobject_queststarter` WHERE (`id`=1609 AND `quest`=474) OR (`id`=630696 AND `quest`=474);
DELETE FROM `gameobject_questender` WHERE (`id`=1609 AND `quest`=465) OR (`id`=630696 AND `quest`=465);
INSERT INTO `gameobject_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (630696,474,0);
INSERT INTO `gameobject_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (630696,465,0);

-- ------------------------------------------------------------------ 510 / 511: Syndicate Documents 1738-1740 -> 556628
-- ForeverDB, Wowhead and QuestieDB (lookup) name only object 556628 as starter of 510 and 511. Our template 556628 already
-- matches EG (type 2, display 163, Data1 314) but had no spawn; the three documents 1738/1739/1740 gave the quests.
-- Wowhead has 3 pins for 556628 (1416 58.1/67.2, 58.2/67.9, 58.5/68.0), ForeverDB spot 58.3/67.9: on our three spawns
-- (231-232 / -849..-850). 556628 replaces them at the same three places (guids 47715001-47715003).
-- Addon faction 84 / flags 4 INFERRED: copied from 1738.
INSERT INTO `gameobject_template_addon` (`entry`,`faction`,`flags`,`mingold`,`maxgold`,`artkit0`,`artkit1`,`artkit2`,`artkit3`,`artkit4`,`WorldEffectID`,`AIAnimKitID`)
SELECT 556628,84,4,0,0,0,0,0,0,0,0,0 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template_addon` WHERE `entry`=556628);
DELETE FROM `gameobject` WHERE (`guid`=30013788 AND `id`=1738) OR (`guid`=30013789 AND `id`=1739) OR (`guid`=30030063 AND `id`=1740);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47715001 AND 47715003;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715001,556628,0,0,0,'0',0,0,0,-1,231.099,-849.387,147.583,3.6652,0,0,-0.965925,0.258821,7200,100,1,'',NULL,0),
(47715002,556628,0,0,0,'0',0,0,0,-1,231.55,-850.062,147.57,2.60053,0,0,0.96363,0.267241,7200,100,1,'',NULL,0),
(47715003,556628,0,0,0,'0',0,0,0,-1,232.146,-849.549,147.566,1.9984,0,0,0.841039,0.540974,7200,100,1,'',NULL,0);
DELETE FROM `gameobject_queststarter` WHERE `id` IN (1738,1739,1740,556628) AND `quest` IN (510,511);
INSERT INTO `gameobject_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (556628,510,0),(556628,511,0);

-- ------------------------------------------------------------------ 95912: WANTED! 645166 -> Wanted 707245
-- ForeverDB and Wowhead: 95912 starts at object 707245. EG 71139 npcs.json: 707245 offered 95912 at world -9090.3/-5089.1
-- (uiMap 2548 65.93/81.14); the poster 645166 offered only 95991 (at -9075.9/-5071.9). EG 70938/71091/71139 template:
-- type 2, display 15, size 0.5, Data1 30951, name "Wanted". z 39.81 INFERRED: terrain at the spot (our Sentry Brennan
-- 16 yd away stands at 39.81). Orientation 0 INFERRED, respawn 120 s INFERRED (as our Wanted poster 707249).
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 707245,2,15,'Wanted','','','',0.5,0,30951,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71139
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=707245);
DELETE FROM `gameobject` WHERE `guid`=47715004;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715004,707245,0,0,0,'0',0,0,0,-1,-9090.3,-5089.1,39.81,0,0,0,0,1,120,255,1,'',NULL,-1);
DELETE FROM `gameobject_queststarter` WHERE (`id`=645166 AND `quest`=95912) OR (`id`=707245 AND `quest`=95912);
INSERT INTO `gameobject_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (707245,95912,0);

-- ------------------------------------------------------------------ 94841: npc 255897 -> Lost Shipping Crate 656789
-- ForeverDB (offered at 1443 64.6/10.3) and Wowhead (starter object 656789, pins 64.7/10.4 and 64.7/10.5): 94841 starts at
-- object 656789; npc 255897 stays the ender (all sources agree). EG has no record of 656789.
-- Template INFERRED from its siblings 658115/658116/658117 "Lost Shipping Crate" (EG and ours: type 2, display 285, size
-- 0.75, each its own Data1): display 285, size 0.75, Data1 0. Spawn at 64.65/10.4 (map 1 140.3/1326.78), z 192.27 =
-- terrain (our Baritanas Skyriver 4 yd away at 193.58), orientation 0 and respawn 300 s INFERRED (as 658115).
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 656789,2,285,'Lost Shipping Crate','','','',0.75,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=656789);
DELETE FROM `gameobject` WHERE `guid`=47715005;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715005,656789,1,0,0,'0',0,0,0,-1,140.3,1326.78,192.27,0,0,0,0,1,300,255,1,'',NULL,-1);
DELETE FROM `creature_queststarter` WHERE `id`=255897 AND `quest`=94841;
DELETE FROM `gameobject_queststarter` WHERE `id`=656789 AND `quest`=94841;
INSERT INTO `gameobject_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (656789,94841,0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: Alliance Skyborne need 97205 Learning to Ride before 96996 Your First Riding
-- Galestrider.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139: 97205 next 96996, 96996 previous 97205. Wowhead Forever
--   (www.wowhead.com/forever, crawl 2026-11-28): 97205 series next 96996; 96996 previous quests 97205 and 99203 (the
--   Horde counterpart, missing from our world: no quest_template row).
-- Compared: ours had no link at all (97205 and 96996 have no PrevQuestID/NextQuestID/RewardNextQuest).
-- 96996 is for both Skyborne races (AllowableRaces 12884901888 = bits 32 Alliance + 33 Horde), 97205 only for the Alliance
-- one (bit 32). NextQuestID 96996 on 97205 would make 97205 a hard requirement for both races and lock the Horde Skyborne
-- out until 99203 exists, so the link is a quest-available condition: Alliance needs 97205 rewarded, Horde passes (team
-- check; a race-mask condition cannot hold bit 33). When 99203 is added, give it the same role (or replace this by
-- NextQuestID 96996 on 97205 and 99203: NextQuestID links are any-of).
-- Safe to run again: DELETE+INSERT by key.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=96996 AND `SourceId`=0 AND `ElseGroup` IN (0,1) AND `ConditionTypeOrReference` IN (6,8);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(19,0,96996,0,0,8,0,97205,0,0,0,'Your First Riding Galestrider: Alliance after Learning to Ride 97205'),
(19,0,96996,0,1,6,0,67,0,0,0,'Your First Riding Galestrider: Horde (their Learning to Ride 99203 is not in our world yet)');
