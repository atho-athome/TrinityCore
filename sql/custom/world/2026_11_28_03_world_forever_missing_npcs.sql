-- WoW Forever NPCs our world did not have (templates and spawns), and spawns for templates without one.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Six WoW Forever NPCs our world DB did not have at all: Rix Xizzix (214954), Amaryllis Webb (217412), Reagent Bot (242498),
-- Dala Fairmaw (256629), Bordolf Axegrim (270278) and Happy Camper (277945): template, model, level, spawn, vendor / trainer data.
--   Data from ForeverDB.net, build 71139 (NPCs.lua: names, positions, sold items, class trainer list; Supplies.lua: Reagent Bot)
--   and Wowhead Forever (wowhead.com/forever) page data fetched 2026-11-27 (g_npcs level/type/react, Quick Facts, display id, map points, sells list).
-- Displays, item ids, ItemExtendedCost, FactionTemplate and the summon spells checked against the 71139 client DB2 (+ s1_hotfixes).
-- Faction templates: Rix 120 (Booty Bay, like Pix Xizzix), Amaryllis/Reagent Bot 35 (friendly to all), Dala 3569 (client template of
--   faction 2747 Barkskin Burrow, same kind as Timbermaw 414 of Meilosh: base standing Hostile -3400, so she is hostile until players earn rep,
--   as Wowhead shows), Bordolf 694 (Wildhammer Clan, like the Aerie Peak innkeeper), Happy Camper 29 (Orgrimmar, Horde only).
-- Reagent Bot: no spawn, item 279950 casts 1307266 = effect 28 summon of 242498 (SummonProperties 5851). Happy Camper: none of its camping
--   items (273085..273141) summons it (they teach / create items), so it gets the ForeverDB spawn in Durotar.
-- Positions: x/y from the map points (converted with the client UiMapAssignment of the uiMap), z from the terrain height of our .map files;
--   Rix stands at Pix Xizzix's spot (same map point in both sources, z of Pix), Bordolf on the lower floor of the Aerie Peak inn (z of the chairs there).
-- Quests on the Wowhead pages (96379 State Secrets, 93176 My Little Friends, 93834 Burrow Beetles) are not in our quest_template: no quest links.
-- guid block 46200000-46200099 (ours).

DELETE FROM `creature_template` WHERE `entry` IN (214954,217412,242498,256629,270278,277945);
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(214954,0,0,'Rix Xizzix',NULL,'Lost and Found',NULL,NULL,0,0,120,4224,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0),
(217412,0,0,'Amaryllis Webb',NULL,NULL,NULL,NULL,0,0,35,128,1,1.14286,1,0,0,2000,2000,1,1,8,0,2048,0,0,0,6,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0),
(242498,0,0,'Reagent Bot',NULL,NULL,NULL,NULL,0,0,35,128,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,9,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0),
(256629,0,0,'Dala Fairmaw',NULL,'Quartermaster',NULL,NULL,0,0,3569,4224,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0),
(270278,0,0,'Bordolf Axegrim',NULL,'Warrior Trainer',NULL,'trainer',0,0,694,51,1,1.14286,1,0,0,2000,2000,1,1,1,512,2048,0,0,1,7,0,'',0,1,0,0,0,0,1,0,66,'',NULL,0),
(277945,0,0,'Happy Camper',NULL,'PTR Camping Vendor',NULL,NULL,0,0,29,128,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (214954,217412,242498,256629,270278,277945);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`VerifiedBuild`) VALUES
(214954,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0),
(217412,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0),
(242498,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0),
(256629,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0),
(270278,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0),
(277945,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0);

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (214954,217412,242498,256629,270278,277945);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`) VALUES
(214954,0,116260,1,1,0),
(217412,0,117088,1,1,0),
(242498,0,15200,1,1,0),
(256629,0,6826,1,1,0),
(270278,0,146355,1,1,0),
(277945,0,148471,1,1,0);

-- Model info for the two displays that have none yet (a real one wins), from a display of the same client model.
INSERT IGNORE INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 117088,`BoundingRadius`,`CombatReach`,0,0 FROM `creature_model_info` WHERE `DisplayID`=1592;
INSERT IGNORE INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 146355,`BoundingRadius`,`CombatReach`,0,0 FROM `creature_model_info` WHERE `DisplayID`=825;

DELETE FROM `creature_classic_level` WHERE `entry` IN (214954,217412,242498,256629,270278,277945);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`) VALUES
(214954,45,45),
(217412,35,35),
(242498,25,25),
(256629,61,61),
(270278,45,45),
(277945,60,60);

-- Bordolf: the warrior trainer list (23) and the gossip menu of the Ironforge warrior trainer Kelv Sternhammer (5113).
DELETE FROM `creature_trainer` WHERE `CreatureID`=270278;
INSERT INTO `creature_trainer` (`CreatureID`,`TrainerID`,`MenuID`,`OptionID`) VALUES (270278,23,4570,0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=270278;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES (270278,4570,0);

DELETE FROM `creature` WHERE `guid` BETWEEN 46200000 AND 46200099;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(46200000,214954,0,0,33,'0',0,0,0,-1,0,0,-14391.90,408.56,9.110,4.71,300,0.0,0,100,0,0,0,0,0,'',NULL,0),
(46200001,217412,0,0,8,'0',0,0,0,-1,0,0,-10437.41,-2796.35,22.816,0.0,300,0.0,0,100,0,0,0,0,0,'',NULL,0),
(46200002,256629,1,0,616,'0',0,0,0,-1,0,0,4489.53,-1652.23,1378.590,0.0,300,0.0,0,100,0,0,0,0,0,'',NULL,0),
(46200003,270278,0,0,47,'0',0,0,0,-1,0,0,363.00,-2129.40,113.880,0.0,300,0.0,0,100,0,0,0,0,0,'',NULL,0),
(46200004,277945,1,0,14,'0',0,0,0,-1,0,0,1364.18,-4357.74,26.425,0.0,300,0.0,0,100,0,0,0,0,0,'',NULL,0);

DELETE FROM `npc_vendor` WHERE `entry` IN (214954,217412,242498,256629,277945);
INSERT INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`incrtime`,`ExtendedCost`,`type`,`BonusListIDs`,`PlayerConditionID`,`IgnoreFiltering`,`VerifiedBuild`) VALUES
(214954,1,2820,0,0,0,1,NULL,0,0,0),
(214954,2,4984,0,0,0,1,NULL,0,0,0),
(214954,3,10418,0,0,0,1,NULL,0,0,0),
(214954,4,11122,0,0,0,1,NULL,0,0,0),
(214954,5,19141,0,0,0,1,NULL,0,0,0),
(214954,6,208424,0,0,0,1,NULL,0,0,0),
(214954,7,211527,0,0,0,1,NULL,0,0,0),
(214954,8,219147,0,0,0,1,NULL,0,0,0),
(214954,9,221315,0,0,0,1,NULL,0,0,0),
(214954,10,221316,0,0,0,1,NULL,0,0,0),
(214954,11,221418,0,0,0,1,NULL,0,0,0),
(214954,12,226678,0,0,0,1,NULL,0,0,0),
(214954,13,226680,0,0,0,1,NULL,0,0,0),
(214954,14,226856,0,0,0,1,NULL,0,0,0),
(214954,15,227687,0,0,0,1,NULL,0,0,0),
(214954,16,228130,0,0,0,1,NULL,0,0,0),
(214954,17,228131,0,0,0,1,NULL,0,0,0),
(217412,1,213565,0,0,0,1,NULL,0,0,0),
(242498,1,159,0,0,0,1,NULL,0,0,0),
(242498,2,2320,0,0,0,1,NULL,0,0,0),
(242498,3,2321,0,0,0,1,NULL,0,0,0),
(242498,4,2324,0,0,0,1,NULL,0,0,0),
(242498,5,2325,0,0,0,1,NULL,0,0,0),
(242498,6,2604,0,0,0,1,NULL,0,0,0),
(242498,7,2605,0,0,0,1,NULL,0,0,0),
(242498,8,2678,0,0,0,1,NULL,0,0,0),
(242498,9,2692,0,0,0,1,NULL,0,0,0),
(242498,10,2880,0,0,0,1,NULL,0,0,0),
(242498,11,2901,0,0,0,1,NULL,0,0,0),
(242498,12,3466,0,0,0,1,NULL,0,0,0),
(242498,13,3713,0,0,0,1,NULL,0,0,0),
(242498,14,3857,0,0,0,1,NULL,0,0,0),
(242498,15,4289,0,0,0,1,NULL,0,0,0),
(242498,16,4291,0,0,0,1,NULL,0,0,0),
(242498,17,4340,0,0,0,1,NULL,0,0,0),
(242498,18,4341,0,0,0,1,NULL,0,0,0),
(242498,19,4342,0,0,0,1,NULL,0,0,0),
(242498,20,4357,4,7200,0,1,NULL,0,0,0),
(242498,21,4364,4,10800,0,1,NULL,0,0,0),
(242498,22,4399,0,0,0,1,NULL,0,0,0),
(242498,23,4400,0,0,0,1,NULL,0,0,0),
(242498,24,4470,0,0,0,1,NULL,0,0,0),
(242498,25,4471,0,0,0,1,NULL,0,0,0),
(242498,26,4536,0,0,0,1,NULL,0,0,0),
(242498,27,5565,0,0,0,1,NULL,0,0,0),
(242498,28,5956,0,0,0,1,NULL,0,0,0),
(242498,29,6256,0,0,0,1,NULL,0,0,0),
(242498,30,6260,0,0,0,1,NULL,0,0,0),
(242498,31,6261,0,0,0,1,NULL,0,0,0),
(242498,32,6529,0,0,0,1,NULL,0,0,0),
(242498,33,6530,0,0,0,1,NULL,0,0,0),
(242498,34,6532,0,0,0,1,NULL,0,0,0),
(242498,35,7005,0,0,0,1,NULL,0,0,0),
(242498,36,8343,0,0,0,1,NULL,0,0,0),
(242498,37,10284,0,0,0,1,NULL,0,0,0),
(242498,38,10290,0,0,0,1,NULL,0,0,0),
(242498,39,10647,0,0,0,1,NULL,0,0,0),
(242498,40,10648,0,0,0,1,NULL,0,0,0),
(242498,41,11291,0,0,0,1,NULL,0,0,0),
(242498,42,14341,0,0,0,1,NULL,0,0,0),
(242498,43,16583,0,0,0,1,NULL,0,0,0),
(242498,44,17020,0,0,0,1,NULL,0,0,0),
(242498,45,17021,0,0,0,1,NULL,0,0,0),
(242498,46,17026,0,0,0,1,NULL,0,0,0),
(242498,47,17028,0,0,0,1,NULL,0,0,0),
(242498,48,17029,0,0,0,1,NULL,0,0,0),
(242498,49,17030,0,0,0,1,NULL,0,0,0),
(242498,50,17031,0,0,0,1,NULL,0,0,0),
(242498,51,17032,0,0,0,1,NULL,0,0,0),
(242498,52,17033,0,0,0,1,NULL,0,0,0),
(242498,53,17034,0,0,0,1,NULL,0,0,0),
(242498,54,17035,0,0,0,1,NULL,0,0,0),
(242498,55,17036,0,0,0,1,NULL,0,0,0),
(242498,56,17037,0,0,0,1,NULL,0,0,0),
(242498,57,17038,0,0,0,1,NULL,0,0,0),
(242498,58,18567,0,0,0,1,NULL,0,0,0),
(242498,59,21099,0,0,0,1,NULL,0,0,0),
(242498,60,21177,0,0,0,1,NULL,0,0,0),
(242498,61,21219,0,0,0,1,NULL,0,0,0),
(242498,62,253665,0,0,0,1,NULL,0,0,0),
(242498,63,253668,0,0,0,1,NULL,0,0,0),
(242498,64,272941,0,0,0,1,NULL,0,0,0),
(242498,65,273636,0,0,0,1,NULL,0,0,0),
(256629,1,2130,0,0,0,1,NULL,0,0,0),
(256629,2,2320,0,0,0,1,NULL,0,0,0),
(256629,3,2321,0,0,0,1,NULL,0,0,0),
(256629,4,2678,0,0,0,1,NULL,0,0,0),
(256629,5,2901,0,0,0,1,NULL,0,0,0),
(256629,6,3371,0,0,0,1,NULL,0,0,0),
(256629,7,3372,0,0,0,1,NULL,0,0,0),
(256629,8,3713,0,0,0,1,NULL,0,0,0),
(256629,9,4289,0,0,0,1,NULL,0,0,0),
(256629,10,4291,0,0,0,1,NULL,0,0,0),
(256629,11,4399,0,0,0,1,NULL,0,0,0),
(256629,12,4400,0,0,0,1,NULL,0,0,0),
(256629,13,6530,0,0,0,1,NULL,0,0,0),
(256629,14,6532,0,0,0,1,NULL,0,0,0),
(256629,15,13517,0,0,11562,1,NULL,0,0,0),
(256629,16,254134,0,0,11562,1,NULL,0,0,0),
(256629,17,256036,0,0,0,1,NULL,0,0,0),
(256629,18,262801,0,0,11567,1,NULL,0,0,0),
(256629,19,268873,0,0,11566,1,NULL,0,0,0),
(256629,20,274415,0,0,11563,1,NULL,0,0,0),
(256629,21,274417,0,0,11562,1,NULL,0,0,0),
(256629,22,274418,0,0,11562,1,NULL,0,0,0),
(256629,23,274419,0,0,11565,1,NULL,0,0,0),
(256629,24,274420,0,0,11565,1,NULL,0,0,0),
(256629,25,274424,0,0,11562,1,NULL,0,0,0),
(277945,1,273085,0,0,0,1,NULL,0,0,0),
(277945,2,273086,0,0,0,1,NULL,0,0,0),
(277945,3,273087,0,0,0,1,NULL,0,0,0),
(277945,4,273092,0,0,0,1,NULL,0,0,0),
(277945,5,273096,0,0,0,1,NULL,0,0,0),
(277945,6,273097,0,0,0,1,NULL,0,0,0),
(277945,7,273098,0,0,0,1,NULL,0,0,0),
(277945,8,273099,0,0,0,1,NULL,0,0,0),
(277945,9,273102,0,0,0,1,NULL,0,0,0),
(277945,10,273103,0,0,0,1,NULL,0,0,0),
(277945,11,273105,0,0,0,1,NULL,0,0,0),
(277945,12,273106,0,0,0,1,NULL,0,0,0),
(277945,13,273141,0,0,0,1,NULL,0,0,0);

-- ---------------------------------------------------------------------------------------------------------------------
-- Happy Camper (277945) exists on Wowhead Forever only as a PTR NPC. Keep the spawn near Orgrimmar, but mark the name
-- so players can tell it is PTR content. Dala Fairmaw (256629) stays as in Forever (Barkskin Burrow, starts Hated).
UPDATE `creature_template` SET `name`='Happy Camper (PTR)' WHERE `entry`=277945;
DELETE FROM `creature_template_locale` WHERE `entry`=277945 AND `locale`='deDE';
INSERT INTO `creature_template_locale` (`entry`,`locale`,`Name`,`NameAlt`,`Title`,`TitleAlt`,`VerifiedBuild`) VALUES
(277945,'deDE','Happy Camper (PTR)',NULL,'PTR-Campinghändler',NULL,0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: two npcs the gap scan (`trinity-cli data check show gaps --actionable`) reports as missing.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua npc names, quests started/ended, seen spots;
--   QuestQuestie.lua trace), Wowhead Forever npc pages (www.wowhead.com/forever, crawl 2026-11-27: type, reaction,
--   displayId, map spots), the client DB2 of 1.60.1.71139 (SpellEffect/SummonProperties for the summon, CreatureDisplayInfo,
--   CreatureModelData, UiMapAssignment for map % -> world) and the extracted terrain (data/maps) for the height.
-- Compared: names in ForeverDB and Wowhead (equal), the spot of ForeverDB and Wowhead (within 0.4 %), the display's model
--   in the client. Not in client Creature.db2 (neither id). Rule: Forever source rule, inferred values marked INFERRED.
-- VerifiedBuild -1 marks estimated rows. Creature guid 47700900. Safe to run again: rows are only added while missing.

-- 271181 Eye of Kilrogg ("Va'xug's Eye of Kilrogg", ender of 98252 A Void Path, Horde, Ashenvale).
-- A guardian, not a spawn: client spell 1308017 "Beschwören" effect 0 = SUMMON (28) of 271181 with SummonProperties 6801
-- (Control 1 = ally/guardian), effect 2 an aura; spell 1308018 "DNT" removes it again. So only a template, no spawn: the
-- ForeverDB/Questie spot (Ashenvale 38.2/58.5) is where players had it summoned. Its level comes from the summoner
-- (TempSummon::InitStats, guardian without scaling), so no creature_classic_level row (Questie trace saw 24-27).
-- Wowhead Forever: type Demon (3), displayId 14430 (client: model 222, scale 2; creature_model_info 14430 already exists).
-- npcflag 2: quest ender per ForeverDB/Questie/Wowhead. Faction 35 INFERRED (a guardian takes its owner's faction at summon).
-- Quest 98252 itself is not in our world (not added: script mechanic), so nothing summons the eye yet and no
-- creature_questender row is added here.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 271181,0,0,'Eye of Kilrogg',NULL,NULL,NULL,NULL,0,0,35,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,3,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=271181);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 271181,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=271181 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 271181,0,14430,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=271181);

-- 278305 Velician, "Wild God" (deDE "Wilder Gott" from the Questie trace, lookup only, not stored), Mount Hyjal; starts
-- 96321 The Dying God (ForeverDB: ender 257753 Curious Crow). A real spawn: ForeverDB seen spot 2482 36.7/78.2, Questie
-- trace 36.68/78.23, Wowhead 36.4/78.4, 36.6/78.2, 36.6/78.6 (one npc). One spawn at the ForeverDB spot.
-- Wowhead Forever: type Beast (1), friendly to Alliance and Horde, level "??" (9999), displayId 146374 (client: model 373,
-- scale 1), ability "Camp Benefits" 1229741 (not scripted here: no Forever data on what it does).
-- Faction 35 INFERRED from "friendly to A and H" (as our Wild God 259695 Renalard). Level 60 INFERRED from our Wild Gods
-- 259695/267113/267158 (Wowhead only shows "??"). creature_model_info 0.35/1.5 INFERRED: the value of the displays 4877,
-- 144559, 146349 that use the same model 373 at scale 1. Respawn 300 s INFERRED. Orientation unknown (0).
-- npcflag 2 (quest giver) per ForeverDB/Wowhead. Quest 96321 is not in our world yet (not part of this group), so no
-- creature_queststarter row is added.
-- Height: terrain 1173.46 at the spot (no spawn of ours within 40 yd; Hyjal Owl 97 yd away at 1190); check in game.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 278305,0,0,'Velician',NULL,'Wild God',NULL,NULL,0,0,35,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,1,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=278305);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 278305,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=278305 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 278305,0,146374,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=278305);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 146374,0.35,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=146374);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 278305,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=278305);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700900,278305,1,0,0,'0',0,0,0,-1,0,0,4494.16,-2197.48,1173.46,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700900) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=278305);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: npc 219 is the quest giver and ender of 92867 Ground to Keep (Arathi Highlands, spawn
-- 47600400), but our template still carries the unused Classic placeholder "[UNUSED] Logan Mar" <Cloth & Leather Armor
-- Merchant>.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua: name "Groundskeeper Lomar", starts/ends 92867,
--   seen spot Arathi 27.1/57.0) and the Wowhead Forever npc page (www.wowhead.com/forever/npc=219, crawl 2026-11-28:
--   name "Groundskeeper Lomar", no subname, starts/ends 92867, spot Arathi 27/57). Both agree on the name; neither shows
--   a subname. Not in the client Creature.db2 of 1.60.1.71139 (no client name to compare).
-- The stale locale rows ("[UNUSED] Logan Mar" / armour merchant titles in 10 locales) are removed, so every client shows
-- the enUS name until a Forever source for the localized names is imported (left for a later deDE import).
-- Not changed (only Wowhead has it, below the two-source bar): level 45 elite (ours 20-20, normal). The faction agrees
-- (Wowhead: Stormwind 72; ours: FactionTemplate 12 of Faction 72).
-- Safe to run again: the UPDATE is guarded on the old name, the DELETE only removes the placeholder rows.
UPDATE `creature_template` SET `name`='Groundskeeper Lomar', `subname`=NULL
WHERE `entry`=219 AND `name`='[UNUSED] Logan Mar';
DELETE FROM `creature_template_locale` WHERE `entry`=219
AND (`Name` LIKE '%Logan Mar%' OR `Name` IN ('[미사용] 로간 마르','洛甘·玛尔'));

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: spawns for five npcs whose templates exist in our world but have no spawn, so the npc
-- check (`trinity-cli data check show npc --actionable`) reports them in the wrong zone / missing.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestQuestie.lua: name and seen spots), the Wowhead Forever npc
--   pages (www.wowhead.com/forever, crawl 2026-11-28: level, classification, reaction, map spots), the client DB2 of
--   1.60.1.71139 (UiMapAssignment for map % -> world, CreatureDisplayInfo) and the extracted terrain (data/maps) for the
--   height. The QuestieDB Forever player traces were used as a lookup only (they confirm the clusters; nothing copied).
-- Rule: a Wowhead spot is used when a ForeverDB spot or a player trace of the same npc lies in the same cluster (two
--   sources). Spots closer than 10 yd are merged. Height = terrain at the spot; checked against our spawns nearby (the
--   terrain matches our spawn z within 0.7 yd in Arathi, Azshara, Riverglades and Hyjal). Orientation unknown (0).
-- Respawn 300 s INFERRED, critters wander 5 yd (MovementType 1) INFERRED: the values our Classic critter spawns use
--   (Rabbit 721, Squirrel 1412, Toad 1420). VerifiedBuild -1 marks estimated rows. Creature guids 47702600-47702633.
-- Safe to run again: guid ranges are deleted and inserted again, the other rows are only added while missing.

-- 217588 Arbor Tarantula (critter, Stranglethorn Vale, Venture Co. Base Camp area 1740). Wowhead: 9 spots 43.6-45.6 /
-- 18.4-23.2; ForeverDB: 4 spots 43.1-46.1 / 16.8-22.5 (all Wowhead spots within 2.5 % of one). Display 117131 (client:
-- model 63, scale 0.1) has no creature_model_info row, without it the creature does not load: 0.066/0.125 INFERRED
-- (display 1091 of the same model at scale 1 has 0.66/1.25, scaled to 0.1).
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 117131,0.066,0.125,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=117131);

-- spawns: guids 47702600-47702608 (43.6/18.4, 43.8/18.6, 44.2/22.0, 45.0/19.4, 45.2/19.6, 45.4/22.2, 45.4/23.2, 45.6/22.2, 45.6/23.0)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702600 AND 47702608;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702600,217588,0,0,0,'0',0,0,0,-1,0,0,-11951.52,-561.39,15.69,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702601,217588,0,0,0,'0',0,0,0,-1,0,0,-11960.02,-574.15,16.98,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702602,217588,0,0,0,'0',0,0,0,-1,0,0,-12104.67,-599.68,15.08,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702603,217588,0,0,0,'0',0,0,0,-1,0,0,-11994.06,-650.73,20.23,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702604,217588,0,0,0,'0',0,0,0,-1,0,0,-12002.57,-663.49,18.03,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702605,217588,0,0,0,'0',0,0,0,-1,0,0,-12113.17,-676.25,17.83,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702606,217588,0,0,0,'0',0,0,0,-1,0,0,-12155.72,-676.25,17.1,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702607,217588,0,0,0,'0',0,0,0,-1,0,0,-12113.17,-689.02,19.64,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702608,217588,0,0,0,'0',0,0,0,-1,0,0,-12147.21,-689.02,15.65,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 217589 Hay Weevil (critter, Arathi Highlands). Wowhead: 12 spots in three clusters (Go'Shek Farm 30-32/26-31,
-- Dabyrie's Farmstead 54-57/38-40, Hammerfall 59-63/55-57); ForeverDB: 6 spots, 5 in the first cluster and 52.6/41.6 at
-- the farmstead; the player traces also cover the Hammerfall cluster (within 0.2 % of each Wowhead spot). 12 spots
-- merged to 8. creature_model_info 117132 exists.
-- spawns: guids 47702609-47702616 (30.6/28.4, 31.0/26.2, 32.2/31.0, 54.0/38.6, 57.0/39.8, 59.6/57.0, 61.2/55.4, 62.4/55.8)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702609 AND 47702616;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702609,217589,0,0,0,'0',0,0,0,-1,0,0,-814.93,-1968.27,34.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702610,217589,0,0,0,'0',0,0,0,-1,0,0,-762.13,-1982.67,34.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702611,217589,0,0,0,'0',0,0,0,-1,0,0,-877.33,-2025.87,34.15,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702612,217589,0,0,0,'0',0,0,0,-1,0,0,-1059.73,-2810.67,42.2,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702613,217589,0,0,0,'0',0,0,0,-1,0,0,-1088.53,-2918.67,42.2,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702614,217589,0,0,0,'0',0,0,0,-1,0,0,-1501.33,-3012.27,12.16,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702615,217589,0,0,0,'0',0,0,0,-1,0,0,-1462.93,-3069.87,12.96,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702616,217589,0,0,0,'0',0,0,0,-1,0,0,-1472.53,-3113.07,13.23,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 217590 Flesh Picker (critter, Desolace, Kodo Graveyard area 596). Wowhead: 17 spots 49-54 / 56-63; ForeverDB: 6 spots
-- in the same field (every Wowhead spot within 3.8 % of one, within 0.5 % of a player trace). 17 spots merged to 15.
-- creature_model_info 5905 exists.
-- spawns: guids 47702617-47702631 (49.0/58.4, 50.0/56.0, 50.0/59.2, 51.2/58.0, 51.4/59.8, 52.0/57.2, 52.2/58.2, 52.4/58.6, 52.6/58.2, 52.8/56.4, 52.8/56.8, 53.0/59.2, 53.0/59.6, 53.4/61.8, 54.0/62.6)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702617 AND 47702631;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702617,217590,1,0,0,'0',0,0,0,-1,0,0,-1298.7,2030.37,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702618,217590,1,0,0,'0',0,0,0,-1,0,0,-1226.75,1985.42,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702619,217590,1,0,0,'0',0,0,0,-1,0,0,-1322.68,1985.42,50.15,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702620,217590,1,0,0,'0',0,0,0,-1,0,0,-1286.71,1931.47,51.1,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702621,217590,1,0,0,'0',0,0,0,-1,0,0,-1340.67,1922.47,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702622,217590,1,0,0,'0',0,0,0,-1,0,0,-1262.72,1895.5,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702623,217590,1,0,0,'0',0,0,0,-1,0,0,-1292.7,1886.51,50.93,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702624,217590,1,0,0,'0',0,0,0,-1,0,0,-1304.7,1877.52,50.17,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702625,217590,1,0,0,'0',0,0,0,-1,0,0,-1292.7,1868.52,50.41,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702626,217590,1,0,0,'0',0,0,0,-1,0,0,-1238.74,1859.53,50.19,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702627,217590,1,0,0,'0',0,0,0,-1,0,0,-1250.73,1859.53,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702628,217590,1,0,0,'0',0,0,0,-1,0,0,-1322.68,1850.54,51.08,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702629,217590,1,0,0,'0',0,0,0,-1,0,0,-1334.67,1850.54,51.15,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702630,217590,1,0,0,'0',0,0,0,-1,0,0,-1400.63,1832.56,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702631,217590,1,0,0,'0',0,0,0,-1,0,0,-1424.61,1805.58,50.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 314 Eliza (Duskwood, cemetery north of Raven Hill; level 31 elite, our template already has her SmartAI). ForeverDB:
-- spot 28.8/30.9 (QuestQuestie.lua), Wowhead: 7 spots 27.0-28.9 / 30.4-33.9, the closest 28.8/30.7. One spawn at the
-- ForeverDB spot (terrain 41.52; Abercrombie 289 of ours is 21 yd away at 38.9).
-- spawns: guids 47702632-47702632 (28.8/30.9)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702632 AND 47702632;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702632,314,0,0,0,'0',0,0,0,-1,0,0,-10272.87,55.73,41.52,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 258652 Twilight Thrall (Riverglades, map 0 area 16685; objective of 94907, which our world does not have yet: see
-- ForeverDB). ForeverDB: spot 26.6/47.8, Wowhead: 26.5/47.8 (one spot), player trace 26.62/47.77. Level 44 from
-- Wowhead and the player trace (our template has no creature_classic_level row, so it would spawn at level 1). One spawn
-- at the ForeverDB spot (terrain 182.97; our Twilight Champions 140 yd south stand on the terrain).
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 258652,44,44 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=258652);
-- spawns: guids 47702633-47702633 (26.6/47.8)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702633 AND 47702633;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702633,258652,0,0,0,'0',0,0,0,-1,0,0,-8012.2,-3181.77,182.97,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: six npcs the npc check and the gap scan (`trinity-cli data check show npc|gaps
-- --actionable`) report as missing from our world: templates and spawns.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestForever.lua: names, quests started/ended, seen spots;
--   QuestQuestie.lua: names and spots), the Wowhead Forever npc pages (www.wowhead.com/forever, crawl 2026-11-28: level,
--   classification, type, reaction, faction, displayId, abilities, map spots), the client DB2 of 1.60.1.71139
--   (CreatureDisplayInfo: every display exists; FactionTemplate; UiMapAssignment for map % -> world) and the extracted
--   terrain (data/maps) for the height. The QuestieDB Forever player traces were used as a lookup only (they confirm
--   names, levels and spots; nothing copied). None of the six is in the client Creature.db2.
-- Compared: the names of ForeverDB and Wowhead (equal), the levels of Wowhead and the player traces (equal), the spots
--   (see each npc). Rule: Forever source rule, inferred values marked INFERRED, VerifiedBuild -1 marks estimated rows.
-- Template defaults as in 2026_11_28_20 (speed 1/1.14286, attack time 2000, unit_flags2 2048, no loot, no scripts: the
--   abilities Wowhead lists are not scripted here). Respawn 300 s INFERRED, orientation unknown (0). Height = terrain at
--   the spot (it matches our spawns nearby within 0.7 yd). Creature guids 47702700-47702718.
-- Several of them give or end quests our world does not have yet : npcflag 2 is set from the
--   sources, but no creature_queststarter/ender rows are added.
-- Safe to run again: guid ranges are deleted and inserted again, the other rows are only added while missing.

-- 247006 Lieutenant Suncrest (Azshara, blood elf camp area 16577). Wowhead: level 53, normal, humanoid, hostile to both,
-- displayId 144435, casts Mana Burn and Counterspell (unit_class 8 INFERRED); 5 spots 66.4-67.0 / 28.4-29.8. ForeverDB:
-- 4 spots 65.2-67.2 / 23.3-30.0 (every Wowhead spot within 0.9 % of one). One npc seen at several spots (the player traces
-- follow one moving npc): one static spawn at the middle Wowhead spot 66.7/28.8. faction 74 INFERRED from our Blood Elf
-- Arcanist 246920 of the same camp (5 yd away). creature_model_info 0.383/1.5 INFERRED (most used row of the displays
-- of the same client model 8102 at scale 1).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247006,0,0,'Lieutenant Suncrest',NULL,NULL,NULL,NULL,0,0,74,0,1,1.14286,1,0,0,2000,2000,1,1,8,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247006);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247006,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247006 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247006,0,144435,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247006);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 144435,0.383,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=144435);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247006,53,53 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247006);
-- spawns: guids 47702700-47702700 (66.7/28.8)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702700 AND 47702700;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702700,247006,1,0,0,'0',0,0,0,-1,0,0,4367.87,-6659.33,100.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 247013 Ranger Lydrea (Azshara, same camp). Wowhead: level 53, normal, humanoid, hostile to both, displayId 130233, uses
-- Net, Shoot and Summon Eagle Companion; 8 spots 69.4-70.9 / 28.4-31.0. ForeverDB: 4 spots 68.2-70.1 / 29.3-31.0 (every
-- Wowhead spot within 1.1 % of one). One static spawn at the middle Wowhead spot 69.8/30.2. faction 74 INFERRED as
-- 247006. creature_model_info 0.383/1.5 INFERRED (displays of model 8103 at scale 1).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247013,0,0,'Ranger Lydrea',NULL,NULL,NULL,NULL,0,0,74,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247013);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247013,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247013 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247013,0,130233,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247013);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 130233,0.383,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=130233);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247013,53,53 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247013);
-- spawns: guids 47702701-47702701 (69.8/30.2)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702701 AND 47702701;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702701,247013,1,0,0,'0',0,0,0,-1,0,0,4320.53,-6816.52,90.66,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 249236 Doomguard (Mount Hyjal, area 16866). Wowhead: level 58-59, elite, demon, faction Demon (73), hostile to both,
-- displayId 4426 (creature_model_info exists), casts Dispel Magic and Rain of Fire (unit_class 2 INFERRED); 15 spots
-- 52.0-54.8 / 29.9-45.2. ForeverDB: 6 spots in the same field, the player traces within 0.7 % of every Wowhead spot.
-- faction 90 INFERRED: the FactionTemplate of Faction 73 that most of our spawned Classic demons use (83 templates, e.g.
-- Felguard 6115, Felguard Elite 8717, Mannoroc Lasher 11697). 15 spots merged to 12.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249236,0,0,'Doomguard',NULL,NULL,NULL,NULL,0,0,90,0,1,1.14286,1,1,0,2000,2000,1,1,2,0,2048,0,0,0,3,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249236);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249236,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249236 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249236,0,4426,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249236);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249236,58,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249236);
-- spawns: guids 47702702-47702713 (52.0/30.7, 52.4/30.4, 52.4/31.8, 52.4/36.9, 52.6/37.6, 53.0/30.1, 53.6/30.6, 53.8/29.9, 53.9/45.2, 54.2/42.4, 54.4/38.7, 54.8/44.0)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702702 AND 47702713;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702702,249236,1,0,0,'0',0,0,0,-1,0,0,5593.59,-2728.83,1495.94,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702703,249236,1,0,0,'0',0,0,0,-1,0,0,5600.53,-2742.73,1500.54,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702704,249236,1,0,0,'0',0,0,0,-1,0,0,5568.13,-2742.73,1497.4,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702705,249236,1,0,0,'0',0,0,0,-1,0,0,5450.08,-2742.73,1494.84,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702706,249236,1,0,0,'0',0,0,0,-1,0,0,5433.88,-2749.67,1497.64,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702707,249236,1,0,0,'0',0,0,0,-1,0,0,5607.48,-2763.56,1502.15,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702708,249236,1,0,0,'0',0,0,0,-1,0,0,5595.9,-2784.4,1501.79,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702709,249236,1,0,0,'0',0,0,0,-1,0,0,5612.11,-2791.35,1504.73,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702710,249236,1,0,0,'0',0,0,0,-1,0,0,5257.97,-2794.82,1525.46,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702711,249236,1,0,0,'0',0,0,0,-1,0,0,5322.78,-2805.24,1512.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702712,249236,1,0,0,'0',0,0,0,-1,0,0,5408.42,-2812.18,1510.9,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702713,249236,1,0,0,'0',0,0,0,-1,0,0,5285.75,-2826.08,1523.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 275173 Blackthorne Outrunner <Blackthorne Pact> (Mount Hyjal, Blackthorne area 16849). Wowhead: level 60, elite,
-- humanoid, hostile to both, displayId 148136; 8 spots from 70.9/30.4 east to 83.0/34.7 (an outrunner on the move).
-- ForeverDB and the player trace: one spot 70.8/34.6, 3.7-4.3 % (about 140 yd) south of the three western Wowhead
-- spots. Only those three spots (next to our Blackthorne Adepts 264570) are used; the eastern five have no second
-- source. faction 14 INFERRED (our Blackthorne Cultist 249551 and Adept 264570). creature_model_info 0.306/1.5 INFERRED
-- (displays of model 7300 at scale 1).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 275173,0,0,'Blackthorne Outrunner',NULL,'Blackthorne Pact',NULL,NULL,0,0,14,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=275173);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 275173,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=275173 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 275173,0,148136,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=275173);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 148136,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=148136);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 275173,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=275173);
-- spawns: guids 47702714-47702716 (70.9/30.4, 71.7/31.0, 72.5/30.7)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702714 AND 47702716;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702714,275173,1,0,0,'0',0,0,0,-1,0,0,5600.53,-3385.21,1581.86,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702715,275173,1,0,0,'0',0,0,0,-1,0,0,5586.65,-3413.0,1577.84,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47702716,275173,1,0,0,'0',0,0,0,-1,0,0,5593.59,-3440.78,1578.17,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 255038 Veteran of the Third War (Mount Hyjal, area 16848). ForeverDB: starts 92101 and 93510, ends 96550, seen spots
-- 8.8/46.4 and 8.8/46.5; Wowhead: level 61, elite, undead, friendly to both, displayId 144574 (creature_model_info
-- exists), spots 8.8/46.4 and 8.8/46.6. One spawn at 8.8/46.4. faction 35 INFERRED (friendly to Alliance and Horde).
-- The three quests are not in our world yet.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 255038,0,0,'Veteran of the Third War',NULL,NULL,NULL,NULL,0,0,35,2,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,6,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=255038);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 255038,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=255038 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 255038,0,144574,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=255038);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 255038,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=255038);
-- spawns: guids 47702717-47702717 (8.8/46.4)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702717 AND 47702717;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702717,255038,1,0,0,'0',0,0,0,-1,0,0,5230.2,-1228.53,1368.33,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 270438 Deathstalker Masoj (Hillsbrad Foothills, area 289). ForeverDB: starts 98095, ends 98094 and 98095, seen spot
-- 64.1/53.8; Wowhead: level 30, normal, humanoid, faction Undercity (68), friendly to the Horde, displayId 146378,
-- spots 64.0/53.8 and 64.2/53.4. One spawn at the ForeverDB spot. faction 68 INFERRED: the FactionTemplate of Faction 68
-- that most of our Deathstalker npcs use. creature_model_info 0.383/1.5 INFERRED (displays of model 7233 at scale 1).
-- The two quests are not in our world yet.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 270438,0,0,'Deathstalker Masoj',NULL,NULL,NULL,NULL,0,0,68,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=270438);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 270438,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=270438 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 270438,0,146378,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=270438);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 146378,0.383,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=146378);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 270438,30,30 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=270438);
-- spawns: guids 47702718-47702718 (64.1/53.8)
DELETE FROM `creature` WHERE `guid` BETWEEN 47702718 AND 47702718;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702718,270438,0,0,0,'0',0,0,0,-1,0,0,-747.73,-984.53,53.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: spawn for npc 267227 Brown Riding Kodo. The template exists (2026_11_05_99), but there is
-- no spawn, so the npc check (`trinity-cli data check show npc --actionable`) reports its zone as missing in ours.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestQuestie.lua: name, seen spot Mulgore 46.8/62.0), the
--   Wowhead Forever npc page (www.wowhead.com/forever/npc=267227, crawl 2026-11-28: level 1, beast, friendly to the
--   Horde, displayId 11641 = our template model, one spot Mulgore 46.8/62.0, objective of quest 96982 "Your First
--   Riding Kodo"), the client DB2 of 1.60.1.71139 (UiMapAssignment for map % -> world) and the extracted terrain
--   (data/maps) for the height. The QuestieDB Forever player traces were used as a lookup only (they confirm the spot
--   46.81/62.00 and level 1; nothing copied).
-- Compared: the spots of ForeverDB and Wowhead (equal). The spot is the same one our Grey Riding Kodo 267226 and White
--   Riding Kodo 267216 stand on (guids 26722600 and 26721600, from 2026_11_05_99, Bloodhoof Village area 222), so the
--   brown kodo gets the same position, height (terrain -9.36, the two kodos stand at -9.362) and respawn (300 s).
-- Quest 96982 itself is not in our world yet; this only adds the missing third kodo.
-- Creature guid 47702901. Safe to run again: the guid is deleted and inserted again.

DELETE FROM `creature` WHERE `guid` BETWEEN 47702901 AND 47702901;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47702901,267227,1,0,0,'0',0,0,0,-1,0,0,-2276.62,-400.983,-9.362,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: npc 252457 Mazzogore (Mount Hyjal), missing from our world. It is one of the sources of
-- Scrap of Horde Heraldry 274949 for quest 91794 Flags of Our Forebears (with our Felguard Sentinel 249229 / Doomguard
-- 249236 and others).
-- Sources:
--  * Wowhead Forever npc page (www.wowhead.com/forever/npc=252457, crawl 2026-11-28): name Mazzogore, level 60, elite,
--    demon, faction Demon (73), hostile to both, 5 pins 2482 50.1-50.7/38.4-39.7, 218 kills, Scrap of Horde Heraldry 3/218.
--  * Data from ForeverDB.net, build 1.60.1.71139: seen in Forever (questie, as "Mazzogore the Weak"), spots 2482
--    49.1-50.5/32.7-39.6, item 274949 drops_from 252457.
--  * EG Link live data: Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/), github.com/JIVESCORP/eg-link-output-wowf 71037/71091
--    creature_details (client creature cache: name Mazzogore, classification 1, type 3, unit class 1, hpMultiplier 5.0,
--    display 137433 scale 1.5, quest item 274949) and creatures.json (level 60, seen at world 5400.3/-2670.4).
--  * Client DB2 1.60.1.71139: CreatureDisplayInfo 137433 (model 551, scale 1.3), FactionTemplate 90 (faction 73 Demon),
--    extracted terrain.
--  * QuestieDB Forever player traces: lookup only (name Mazzogore, level 60, rank elite; nothing copied).
-- Compared: name (Wowhead, EG client cache and QuestieDB "Mazzogore"; "the Weak" only in the addon/ForeverDB names), level
--   and classification (Wowhead = EG), spot (EG position lies between the Wowhead pins).
-- INFERRED: faction 90 (the FactionTemplate of faction 73 that our Doomguard 249236 uses), creature_model_info
--   1.25896/1.3 (display 9017 of the same model 551 at the same scale 1.3), respawn 300 s, orientation 0, no wander, no
--   abilities scripted (Wowhead: Mortal Strike, Whirlwind), no gold and no normal loot, quest item chance 9 % as our
--   Felguard Sentinel 249229 (Wowhead's 3/218 counts every kill, not only kills on the quest). Template defaults as in
--   an earlier section of this file. VerifiedBuild -1 marks estimated rows. Creature guid 47715500.
-- Safe to run again: template rows only added while missing, spawn/loot/quest item DELETE+INSERT by key.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 252457,0,0,'Mazzogore',NULL,NULL,NULL,NULL,0,0,90,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,3,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=252457);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 252457,0,0,0,0,0,5,1,1,1,0,0,0,0,252457,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=252457 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 252457,0,137433,1.5,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=252457);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 137433,1.25896,1.3,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=137433);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 252457,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=252457);
DELETE FROM `creature_questitem` WHERE `CreatureEntry`=252457 AND `DifficultyID`=0 AND `Idx`=0;
INSERT INTO `creature_questitem` (`CreatureEntry`,`DifficultyID`,`Idx`,`ItemId`,`VerifiedBuild`) VALUES (252457,0,0,274949,71091);
DELETE FROM `creature_loot_template` WHERE `Entry`=252457 AND `ItemType`=0 AND `Item`=274949;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(252457,0,274949,9,1,1,0,1,1,'Mazzogore - Scrap of Horde Heraldry (quest 91794), chance INFERRED');
-- 1 spawn at the EG position (2482 50.32/39.05), z 1485.78 = terrain (no own spawn within 60 yd; Felguard Sentinel
-- 24922900 140 yd away at 1480.37).
DELETE FROM `creature` WHERE `guid`=47715500;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715500,252457,1,0,0,'0',0,0,0,-1,0,0,5400.3,-2670.4,1485.78,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);
