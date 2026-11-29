-- WoW Forever: npcs, objects, spawns, area triggers and quest item loot that the missing Forever quests of
-- 2026_11_28_21_world_forever_missing_quests.sql need in our world.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: five quest NPCs that had no template, so their quests could not be added (see a later section of this file).
-- Sources: Wowhead Forever npc pages (www.wowhead.com/forever, crawl 2026-11-27/28: name, subname, level, type humanoid,
-- reaction/faction, map spot) and the client CreatureDisplayInfo (display ids checked to exist). All five are listed by
-- Wowhead as Forever NPCs (added 1.60.1.69913) and are named as quest giver/ender by ForeverDB.net (Data from ForeverDB.net,
-- build 71139, seen in Forever) for the quests they unlock:
--   217300 Skonk "Amateur Chef"  lvl 40, A+H friendly -> faction 35   (79624, 79677; 79678 is in already). Not SoD-only:
--          ForeverDB lists it as seen in Forever. Spawn exists already (guid 47600009, 2026_11_20_77); only the template.
--   235903 Ekkal                 lvl 50, A+H friendly -> faction 35   (86746)
--   220984 Fizbuz Mithril        lvl 35, Gadgetzan, neutral -> faction 474 as Quinn/Marin in Gadgetzan (95312, 95321)
--   218229 Captain Aransas       lvl 40, Booty Bay, neutral -> faction 120 as Fin Fizracket in Booty Bay (97048)
--   270723 Drazzit Dripvalve     lvl 40, Gadgetzan, friendly -> faction 474 as his neighbour Gizzix 270727 (98205, 98215)
-- Template values otherwise as the core convention of 2026_11_20_77 / 2026_11_21_98 (Kirala): core default speeds, class 1,
-- unit_flags2 2048, gossip + quest flags (npcflag 3). Spawns: the Wowhead map spot turned into world coordinates (inverse of
-- the client UiMapAssignment), height from our nearest own spawn on level ground (Ekkal: campfire 7.7 yd; Fizbuz: Elder
-- Dreamseer 9.5 yd; Aransas: Bruiser 3.1 yd; Drazzit: Gizzix 7.4 yd), orientation unknown (0). Model size for displays without
-- a creature_model_info row (117557, 146435) INFERRED: 0.306/1.5 humanoid default as 2026_11_21_98. VerifiedBuild -1 marks
-- estimated rows. Guids 47700000-47700003. Safe to run again: every row is only added while missing.
-- 217300 Skonk
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 217300,0,0,'Skonk',NULL,'Amateur Chef',NULL,NULL,0,0,35,3,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=217300);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 217300,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=217300 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 217300,0,3189,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=217300);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 3189,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=3189);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 217300,40,40 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=217300);
-- 235903 Ekkal
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 235903,0,0,'Ekkal',NULL,NULL,NULL,NULL,0,0,35,3,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=235903);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 235903,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=235903 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 235903,0,5851,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=235903);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 5851,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=5851);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 235903,50,50 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=235903);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700000,235903,1,0,0,'0',0,0,0,-1,0,0,4029.74,-5406.83,116.29,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700000) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=235903);
-- 220984 Fizbuz Mithril
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 220984,0,0,'Fizbuz Mithril',NULL,NULL,NULL,NULL,0,0,474,3,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=220984);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 220984,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=220984 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 220984,0,10747,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=220984);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 10747,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=10747);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 220984,35,35 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=220984);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700001,220984,1,0,0,'0',0,0,0,-1,0,0,-7153.8,-3779.15,9.16,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700001) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=220984);
-- 218229 Captain Aransas
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 218229,0,0,'Captain Aransas',NULL,NULL,NULL,NULL,0,0,120,3,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=218229);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 218229,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=218229 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 218229,0,117557,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=218229);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 117557,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=117557);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 218229,40,40 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=218229);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700002,218229,0,0,0,'0',0,0,0,-1,0,0,-14427.44,459.61,15.34,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700002) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=218229);
-- 270723 Drazzit Dripvalve
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 270723,0,0,'Drazzit Dripvalve',NULL,NULL,NULL,NULL,0,0,474,3,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=270723);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 270723,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=270723 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 270723,0,146435,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=270723);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 146435,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=146435);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 270723,40,40 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=270723);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700003,270723,1,0,0,'0',0,0,0,-1,0,0,-4686.33,-3127.5,45.44,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700003) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=270723);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: quest item drops for new quests in 2026_11_28_21 whose only missing piece was the objective item drop.
-- Rule: the npc is named as drop source by ForeverDB.net (Data from ForeverDB.net, build 71139, player-recorded questie drop
-- sources) AND by the Wowhead Forever item page (dropped_by, crawl 2026-11-27/28) with at least 50 kills counted; the npc is
-- in our world and spawned. Chance = Wowhead Forever count/outof (in each row comment). Quest items: QuestRequired 1.
-- 249053 Hyjal Owl and 260422 Ashen Acolyte had no loot id, they get their own entry (only while LootID is 0).
-- Safe to run again: rows are replaced by key.
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `Entry` IN (249053,260422) AND `DifficultyID`=0 AND `LootID`=0;
DELETE FROM `creature_loot_template` WHERE `Entry`=5990 AND `ItemType`=0 AND `Item`=280181;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (5990,0,280181,17.78,1,1,0,1,1,'Redstone Basilisk - quest 87295, Wowhead Forever 284/1597 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=5991 AND `ItemType`=0 AND `Item`=280181;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (5991,0,280181,18.21,1,1,0,1,1,'Redstone Crystalhide - quest 87295, Wowhead Forever 220/1208 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6004 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6004,0,220214,1.83,1,1,0,1,1,'Shadowsworn Cultist - quest 81917, Wowhead Forever 32/1750 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6005 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6005,0,220214,0.84,1,1,0,1,1,'Shadowsworn Thug - quest 81917, Wowhead Forever 14/1673 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6006 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6006,0,220214,1.38,1,1,0,1,1,'Shadowsworn Adept - quest 81917, Wowhead Forever 22/1598 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6007 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6007,0,220214,10.53,1,1,0,1,1,'Shadowsworn Enforcer - quest 81917, Wowhead Forever 18/171 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6008 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6008,0,220214,11.67,1,1,0,1,1,'Shadowsworn Warlock - quest 81917, Wowhead Forever 21/180 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=6009 AND `ItemType`=0 AND `Item`=220214;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (6009,0,220214,10.98,1,1,0,1,1,'Shadowsworn Dreadweaver - quest 81917, Wowhead Forever 18/164 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=9019 AND `ItemType`=0 AND `Item`=272019;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (9019,0,272019,14.77,1,1,0,1,1,'Emperor Dagran Thaurissan - quest 96075, Wowhead Forever 353/2390 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=9568 AND `ItemType`=0 AND `Item`=272018;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (9568,0,272018,15.14,1,1,0,1,1,'Overlord Wyrmthalak - quest 96075, Wowhead Forever 272/1797 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=249053 AND `ItemType`=0 AND `Item`=253341;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249053,0,253341,38.37,1,1,0,1,1,'Hyjal Owl - quest 92609,95027, Wowhead Forever 1908/4973 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=256899 AND `ItemType`=0 AND `Item`=265750;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (256899,0,265750,85.52,1,1,0,1,1,'Chogg''Zac - quest 95562, Wowhead Forever 1500/1754 + ForeverDB');
DELETE FROM `creature_loot_template` WHERE `Entry`=260422 AND `ItemType`=0 AND `Item`=274396;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260422,0,274396,39.19,1,1,0,1,1,'Ashen Acolyte - quest 95317, Wowhead Forever 3660/9338 + ForeverDB');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: objective item sources for nine quests added in 2026_11_28_21 (79096, 82084, 88756, 89001,
-- 91488, 92960). The other three of them (88917, 89228, 90854) already have a live source in our world.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (QuestQuestie.lua drop/contain sources, QuestRates.lua observed
-- loot rates, object spots); Wowhead Forever item pages (dropped_by / contained_in count/outof, crawl 2026-11-27/28);
-- client 1.60.1.71139 DB2 (ItemSparse, Lock, SpellEffect, UiMapAssignment) and the extracted terrain (.map) for z.
-- Rule: chance = Wowhead Forever count/outof when >= 50 samples, else the ForeverDB observed rate, else 100 % only
-- when ForeverDB names one single npc/object as the source (marked inferred). The source of every row is in its comment.
-- Quest items: QuestRequired 1. A creature's LootID is set only while it is 0.
-- Safe to run again: rows are replaced by key, the spawns by guid.

-- 79096 Ataeric: On Arcane Curiosities: 210177 from object 410299 Arcane Secrets (type 3 chest, Data1 loot 119849, spawned
-- in Undercity). ForeverDB names only this object; no rate anywhere -> 100 % inferred.
DELETE FROM `gameobject_loot_template` WHERE `Entry`=119849 AND `ItemType`=0 AND `Item`=210177;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (119849,0,210177,100,1,1,0,1,1,'Arcane Secrets - quest 79096, ForeverDB single source, 100 inferred');

-- 82084 A Lesson in Literacy: 221360 Farraki Papyrus. Wowhead Forever dropped_by 7286 Zul''Farrak Zombie 400/6866; contained_in
-- Shallow Grave 128308 44/2971 and 128403 86/9060. Both graves use loot 8367 (one row): pooled (44+86)/(2971+9060) = 1.08 %.
-- The zombies are summoned by the graves (classic_go_shallow_grave). ForeverDB questie names the same three sources.
DELETE FROM `creature_loot_template` WHERE `Entry`=7286 AND `ItemType`=0 AND `Item`=221360;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (7286,0,221360,5.83,1,1,0,1,1,'Zul''Farrak Zombie - quest 82084, Wowhead Forever 400/6866 + ForeverDB');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=8367 AND `ItemType`=0 AND `Item`=221360;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (8367,0,221360,1.08,1,1,0,1,1,'Shallow Grave - quest 82084, Wowhead Forever 128308 44/2971 + 128403 86/9060 pooled + ForeverDB');

-- 88756 Bring Back a Bang: 280806 Stolen Explosives from object 673206 Stolen Explosives (template already in our world: type 3,
-- Lock 4492 = spell 1308379 open lock in the client, Data1 loot 143081, gameobject_questitem 280806) which had no spawn and
-- no loot. ForeverDB names only this object -> 100 % inferred. Spawns at the two ForeverDB questie spots (uiMap 1437
-- Wetlands 59.8/24.7 and 62.1/26.5, Dark Iron camps on Direforge Hill) converted with UiMapAssignment; z from the client
-- terrain (matches the Dark Iron spawns next to them within 0.1); orientation, rotation and respawn time 120 s inferred.
DELETE FROM `gameobject_loot_template` WHERE `Entry`=143081 AND `ItemType`=0 AND `Item`=280806;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (143081,0,280806,100,1,1,0,1,1,'Stolen Explosives - quest 88756, ForeverDB single source, 100 inferred');
DELETE FROM `gameobject` WHERE `guid` IN (47700200,47700201);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47700200,673206,0,0,0,'0',0,0,0,-1,-2828.71,-2862.56,32.86,0,0,0,0,1,120,255,1,'',NULL,0),
(47700201,673206,0,0,0,'0',0,0,0,-1,-2878.32,-2957.68,33.71,0,0,0,0,1,120,255,1,'',NULL,0);

-- 89001 / 91488 Home on the Range: 238463 Mosshoof Hide. ForeverDB QuestRates: 8759 Mosshoof Runner 47.62 % of 21 looted
-- corpses (below 50, no Wowhead page crawled -> ForeverDB observed rate). ForeverDB questie also names 8760 Mosshoof Stag
-- and 8761 Mosshoof Courser, but without any rate: not added (no Wowhead item data).
DELETE FROM `creature_loot_template` WHERE `Entry`=8759 AND `ItemType`=0 AND `Item`=238463;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (8759,0,238463,47.62,1,1,0,1,1,'Mosshoof Runner - quest 89001,91488, ForeverDB QuestRates 10/21');

-- 92960 Siphoned Ephemeral Essence: 271220 from 249230 Defiling Hound (spawned, LootID 0). ForeverDB names only this npc,
-- no rate anywhere -> 100 % inferred; the npc gets its own loot id while LootID is 0.
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `Entry`=249230 AND `DifficultyID`=0 AND `LootID`=0;
DELETE FROM `creature_loot_template` WHERE `Entry`=249230 AND `ItemType`=0 AND `Item`=271220;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249230,0,271220,100,1,1,0,1,1,'Defiling Hound - quest 92960, ForeverDB single source, 100 inferred');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: loot sources and spawns for the objective items of 2026_11_28_21 quests.
-- Sources:
--  * Object templates (type, display, size, Data0-34 incl. lock and loot ids) and quest item lists: EG Link live data
--    (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/)),
--    github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/object_details.enUS.json, builds 70938-71139,
--    the same data and row shape as 2026_11_13_88 (eg_sql.py). Fill-only: a template we already have stays.
--  * Spawn positions: Wowhead Forever quest map pins (crawl 2026-11-27/28, zone % turned into world x/y with the client
--    UiMapAssignment), EG Link player positions next to the object (world x/y) and ForeverDB.net object/npc spots (Data from
--    ForeverDB.net, build 1.60.1.71139). Height from the extracted client terrain (.map files, GridMap::getHeightFromFloat),
--    checked against our nearest own spawn where one is close. Orientation unknown (0). VerifiedBuild -1 = estimated row.
--    Pins are thinned (spread, at least 4 yd apart) to the count given per object.
--  * Drop chances: Wowhead Forever count/outof (>= 50 samples, named per row); else the EG Link observed rate; quest-only
--    container items without numbers 100 % INFERRED (named per row). Stack counts from the Wowhead pctstack where given.
-- Compared: our world (s1_world copy, 2026-11-28): templates, spawns, loot ids and loot rows listed per block.
-- Rule: (ForeverDB first, Wowhead fill, never Classic/CMaNGOS values). Guids 47700300-47700399 (both tables).
-- Safe to run again: templates/levels are fill-only, loot rows DELETE+INSERT by key, spawns DELETE+INSERT by guid,
-- LootID updates only where LootID is still 0.

-- 626685 Scarlet Dart Tuber (quest 93759, item 267289), loot id 139185 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 626685,3,122946,'Scarlet Dart Tuber','','','',0.6,43,139185,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=626685);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 626685,0,267289,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=626685 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139185 AND `ItemType`=0 AND `Item`=267289;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139185,0,267289,100,1,1,0,1,1,'Scarlet Dart Tuber - quest 93759, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700300;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700300,626685,1,0,0,0,0,0,0,-1,4589.1,-2951.1,1067.36,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700301;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700301,626685,1,0,0,0,0,0,0,-1,4468.7,-3166.4,1034.63,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700302;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700302,626685,1,0,0,0,0,0,0,-1,4677.0,-3145.6,1049.69,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700303;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700303,626685,1,0,0,0,0,0,0,-1,4392.3,-2978.9,1035.55,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700304;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700304,626685,1,0,0,0,0,0,0,-1,4684.0,-2982.4,1079.55,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 620422 Riverweed (quest 94734, item 265806), loot id 138719 (Data1), EG Link build 71139
DELETE FROM `gameobject_loot_template` WHERE `Entry`=138719 AND `ItemType`=0 AND `Item`=265806;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (138719,0,265806,100,1,1,0,1,1,'Riverweed - quest 94734, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700305;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700305,620422,0,0,0,0,0,0,0,-1,-8092.3,-4553.6,10.54,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037
DELETE FROM `gameobject` WHERE `guid`=47700306;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700306,620422,0,0,0,0,0,0,0,-1,-9093.7,-4307.0,10.07,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700307;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700307,620422,0,0,0,0,0,0,0,-1,-7613.7,-5027.3,11.63,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037
DELETE FROM `gameobject` WHERE `guid`=47700308;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700308,620422,0,0,0,0,0,0,0,-1,-8578.3,-3916.0,10.32,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700309;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700309,620422,0,0,0,0,0,0,0,-1,-8643.8,-4479.6,8.46,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700310;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700310,620422,0,0,0,0,0,0,0,-1,-7828.5,-4727.3,10.62,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037
DELETE FROM `gameobject` WHERE `guid`=47700311;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700311,620422,0,0,0,0,0,0,0,-1,-7579.8,-4725.5,10.95,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 13.3 yd z 12.31
DELETE FROM `gameobject` WHERE `guid`=47700312;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700312,620422,0,0,0,0,0,0,0,-1,-9064.6,-4537.3,10.44,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700313;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700313,620422,0,0,0,0,0,0,0,-1,-7678.8,-4822.0,9.39,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037
DELETE FROM `gameobject` WHERE `guid`=47700314;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700314,620422,0,0,0,0,0,0,0,-1,-7963.3,-4597.2,10.53,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037

-- 620424 Freshly Picked Berries (quest 94734, item 265808), loot id 138721 (Data1), EG Link build 71139
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 620424,3,125757,'Freshly Picked Berries','','','',0.5,57,138721,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=620424);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 620424,0,265808,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=620424 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=138721 AND `ItemType`=0 AND `Item`=265808;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (138721,0,265808,100,1,1,0,1,1,'Freshly Picked Berries - quest 94734, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700315;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700315,620424,0,0,0,0,0,0,0,-1,-7697.5,-5723.7,58.50,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 18.3 yd z 58.48
DELETE FROM `gameobject` WHERE `guid`=47700316;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700316,620424,0,0,0,0,0,0,0,-1,-7655.7,-5690.2,58.54,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 4.2 yd z 58.53
DELETE FROM `gameobject` WHERE `guid`=47700317;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700317,620424,0,0,0,0,0,0,0,-1,-7678.6,-5769.7,60.80,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 8.5 yd z 60.88
DELETE FROM `gameobject` WHERE `guid`=47700318;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700318,620424,0,0,0,0,0,0,0,-1,-7663.7,-5725.4,58.83,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 15.6 yd z 58.48
DELETE FROM `gameobject` WHERE `guid`=47700319;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700319,620424,0,0,0,0,0,0,0,-1,-7681.2,-5716.1,58.48,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 7.4 yd z 58.48
DELETE FROM `gameobject` WHERE `guid`=47700320;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700320,620424,0,0,0,0,0,0,0,-1,-7666.2,-5708.3,58.53,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 19.7 yd z 58.48
DELETE FROM `gameobject` WHERE `guid`=47700321;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700321,620424,0,0,0,0,0,0,0,-1,-7696.8,-5740.1,58.48,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959

-- 622001 Discarded Doll (quest 94858, item 266251), loot id 138917 (Data30), EG Link build 71091
DELETE FROM `gameobject_loot_template` WHERE `Entry`=138917 AND `ItemType`=0 AND `Item`=266251;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (138917,0,266251,100,1,1,0,1,1,'Discarded Doll - quest 94858, INFERRED 100 % (quest item of this object only, no numbers)');

-- 629451 Powder Keg (quest 95123, item 268346), loot id 139539 (Data1), EG Link build 71139
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 629451,3,33,'Powder Keg','','','',1.5,43,139539,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,4099,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=629451);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 629451,0,268346,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=629451 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139539 AND `ItemType`=0 AND `Item`=268346;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139539,0,268346,100,1,1,0,1,1,'Powder Keg - quest 95123, Wowhead Forever 7943/7943');
DELETE FROM `gameobject` WHERE `guid`=47700322;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700322,629451,0,0,0,0,0,0,0,-1,-7588.2,-5685.2,60.77,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 15.0 yd z 61.06
DELETE FROM `gameobject` WHERE `guid`=47700323;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700323,629451,0,0,0,0,0,0,0,-1,-7453.7,-5758.4,59.38,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 4.2 yd z 58.95
DELETE FROM `gameobject` WHERE `guid`=47700324;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700324,629451,0,0,0,0,0,0,0,-1,-7534.9,-5790.2,85.69,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700325;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700325,629451,0,0,0,0,0,0,0,-1,-7671.1,-5690.0,58.93,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959, nearest own spawn 11.4 yd z 58.53
DELETE FROM `gameobject` WHERE `guid`=47700326;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700326,629451,0,0,0,0,0,0,0,-1,-7501.8,-5740.8,59.06,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71037, nearest own spawn 12.9 yd z 61.10
DELETE FROM `gameobject` WHERE `guid`=47700327;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700327,629451,0,0,0,0,0,0,0,-1,-7556.4,-5655.4,49.12,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959, nearest own spawn 5.7 yd z 51.00
DELETE FROM `gameobject` WHERE `guid`=47700328;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700328,629451,0,0,0,0,0,0,0,-1,-7530.2,-5762.5,63.18,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959

-- 652442 Pristine Crystallized Fel-Slime (quest 95319, item 268990), loot id 140805 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 652442,3,125305,'Pristine Crystallized Fel-Slime','','','',1.0,4088,140805,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=652442);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 652442,0,268990,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=652442 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140805 AND `ItemType`=0 AND `Item`=268990;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140805,0,268990,100,1,1,0,1,1,'Pristine Crystallized Fel-Slime - quest 95319, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700329;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700329,652442,1,0,0,0,0,0,0,-1,4390.0,-2593.4,1095.78,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 637622 Crystallized Fel-Slime (quest 95319, item 274412), loot id 141072 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 637622,3,86152,'Crystallized Fel-Slime','','','',0.3,4088,141072,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=637622);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 637622,0,274412,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=637622 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141072 AND `ItemType`=0 AND `Item`=274412;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141072,0,274412,100,1,1,0,1,1,'Crystallized Fel-Slime - quest 95319, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700330;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700330,637622,1,0,0,0,0,0,0,-1,4596.0,-2409.3,1155.22,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700331;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700331,637622,1,0,0,0,0,0,0,-1,4392.3,-2589.9,1096.15,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700332;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700332,637622,1,0,0,0,0,0,0,-1,4440.9,-2339.9,1117.26,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 6.5 yd z 1117.34
DELETE FROM `gameobject` WHERE `guid`=47700333;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700333,637622,1,0,0,0,0,0,0,-1,4357.6,-2430.2,1088.81,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700334;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700334,637622,1,0,0,0,0,0,0,-1,4589.1,-2530.9,1095.71,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700335;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700335,637622,1,0,0,0,0,0,0,-1,4427.0,-2405.9,1082.12,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 654618 Rog'mar Supply Crate (quest 95426, item 274975), loot id 141342 (Data1), EG Link build 71139
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141342 AND `ItemType`=0 AND `Item`=274975;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141342,0,274975,100,1,1,0,1,1,'Rog''mar Supply Crate - quest 95426, Wowhead Forever 7271/7271');
DELETE FROM `gameobject` WHERE `guid`=47700336;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700336,654618,0,0,0,0,0,0,0,-1,-7692.1,-4748.3,11.96,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700337;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700337,654618,0,0,0,0,0,0,0,-1,-7504.6,-4816.2,22.17,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 10.8 yd z 22.17
DELETE FROM `gameobject` WHERE `guid`=47700338;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700338,654618,0,0,0,0,0,0,0,-1,-7591.9,-4918.1,21.18,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 11.7 yd z 21.18

-- 642129 Untainted Flower (quest 95568, item 260176), loot id 140082 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 642129,3,126317,'Untainted Flower','','','',1.2,43,140082,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=642129);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 642129,0,260176,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=642129 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140082 AND `ItemType`=0 AND `Item`=260176;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140082,0,260176,100,1,1,0,1,1,'Untainted Flower - quest 95568, Wowhead Forever 1711/1711');
DELETE FROM `gameobject` WHERE `guid`=47700339;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700339,642129,1,0,0,0,0,0,0,-1,4649.2,-3225.5,1035.81,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700340;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700340,642129,1,0,0,0,0,0,0,-1,4616.8,-3690.8,957.02,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700341;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700341,642129,1,0,0,0,0,0,0,-1,4443.2,-3472.0,1007.40,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700342;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700342,642129,1,0,0,0,0,0,0,-1,4572.9,-3569.3,986.40,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700343;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700343,642129,1,0,0,0,0,0,0,-1,4628.4,-3611.0,969.34,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568

-- 642130 Untainted Flower (quest 95568, item 260176), loot id 140082 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 642130,3,126316,'Untainted Flower','','','',1.2,43,140082,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=642130);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 642130,0,260176,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=642130 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140082 AND `ItemType`=0 AND `Item`=260176;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140082,0,260176,100,1,1,0,1,1,'Untainted Flower - quest 95568, Wowhead Forever 854/854');
DELETE FROM `gameobject` WHERE `guid`=47700344;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700344,642130,1,0,0,0,0,0,0,-1,4616.8,-3690.8,957.02,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700345;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700345,642130,1,0,0,0,0,0,0,-1,4621.5,-3902.7,944.20,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700346;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700346,642130,1,0,0,0,0,0,0,-1,4725.6,-3767.2,948.36,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700347;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700347,642130,1,0,0,0,0,0,0,-1,4628.4,-3781.1,945.37,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700348;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700348,642130,1,0,0,0,0,0,0,-1,4658.5,-3718.6,949.23,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568, nearest own spawn 17.5 yd z 951.35

-- 642131 Untainted Flower (quest 95568, item 260176), loot id 140082 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 642131,3,126318,'Untainted Flower','','','',1.2,43,140082,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=642131);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 642131,0,260176,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=642131 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140082 AND `ItemType`=0 AND `Item`=260176;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140082,0,260176,100,1,1,0,1,1,'Untainted Flower - quest 95568, Wowhead Forever 1881/1881');
DELETE FROM `gameobject` WHERE `guid`=47700349;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700349,642131,1,0,0,0,0,0,0,-1,4436.3,-3433.8,1007.39,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700350;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700350,642131,1,0,0,0,0,0,0,-1,4714.0,-3666.5,960.96,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700351;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700351,642131,1,0,0,0,0,0,0,-1,4519.6,-3604.0,983.40,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700352;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700352,642131,1,0,0,0,0,0,0,-1,4589.1,-3597.1,971.29,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568
DELETE FROM `gameobject` WHERE `guid`=47700353;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700353,642131,1,0,0,0,0,0,0,-1,4646.9,-3652.6,960.30,0,0,0,0,1,180,255,1,'',NULL,-1); -- WH q95568

-- 644820 Hyjal Owl Egg (quest 95569, item 269920), loot id 140083 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 644820,3,124000,'Hyjal Owl Egg','','','',0.5,93,140083,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,1287051,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=644820);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 644820,0,269920,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=644820 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140083 AND `ItemType`=0 AND `Item`=269920;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140083,0,269920,100,1,1,0,1,1,'Hyjal Owl Egg - quest 95569, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700354;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700354,644820,1,0,0,0,0,0,0,-1,4466.4,-3360.9,1012.71,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700355;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700355,644820,1,0,0,0,0,0,0,-1,4561.3,-2965.0,1062.82,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700356;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700356,644820,1,0,0,0,0,0,0,-1,4660.8,-3242.8,1035.75,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700357;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700357,644820,1,0,0,0,0,0,0,-1,4440.9,-3156.0,1037.13,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700358;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700358,644820,1,0,0,0,0,0,0,-1,4336.8,-3256.7,1058.16,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700359;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700359,644820,1,0,0,0,0,0,0,-1,4464.1,-3024.0,999.80,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 607122 Pylon Shard (quest 96010, item 255656), loot id 136286 (Data30), EG Link build 71139
DELETE FROM `gameobject_loot_template` WHERE `Entry`=136286 AND `ItemType`=0 AND `Item`=255656;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (136286,0,255656,100,1,1,0,1,1,'Pylon Shard - quest 96010, EG Link 71139 1/1 windows');
DELETE FROM `gameobject` WHERE `guid`=47700360;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700360,607122,1,0,0,0,0,0,0,-1,-1919.0,1173.0,91.35,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71139, nearest own spawn 15.8 yd z 90.34

-- 607123 Pylon Shard (quest 96010, item 255657), loot id 136287 (Data30), EG Link build 71139
DELETE FROM `gameobject_loot_template` WHERE `Entry`=136287 AND `ItemType`=0 AND `Item`=255657;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (136287,0,255657,100,1,1,0,1,1,'Pylon Shard - quest 96010, EG Link 71139 1/1 windows');
DELETE FROM `gameobject` WHERE `guid`=47700361;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700361,607123,1,0,0,0,0,0,0,-1,-2114.7,2608.5,60.87,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 71139, nearest own spawn 10.6 yd z 61.05

-- 650902 Tarnished Highfeather Bangle (quest 96252, item 273164), loot id 140813 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 650902,3,124842,'Tarnished Highfeather Bangle','','','',0.6,4088,140813,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=650902);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 650902,0,273164,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=650902 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140813 AND `ItemType`=0 AND `Item`=273164;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140813,0,273164,100,1,1,0,1,1,'Tarnished Highfeather Bangle - quest 96252, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700362;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700362,650902,1,0,0,0,0,0,0,-1,4929.3,-2534.3,1434.40,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700363;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700363,650902,1,0,0,0,0,0,0,-1,5026.5,-2478.8,1444.60,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700364;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700364,650902,1,0,0,0,0,0,0,-1,4954.8,-2638.5,1424.40,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 19.6 yd z 1426.85

-- 651048 Prickly Pinecone (quest 96262, item 273304), loot id 140834 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 651048,3,124906,'Prickly Pinecone','','','',2.0,4088,140834,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=651048);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 651048,0,273304,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=651048 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140834 AND `ItemType`=0 AND `Item`=273304;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140834,0,273304,100,1,1,0,1,1,'Prickly Pinecone - quest 96262, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700365;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700365,651048,1,0,0,0,0,0,0,-1,4262.7,-2638.5,1120.22,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700366;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700366,651048,1,0,0,0,0,0,0,-1,4378.4,-2312.1,1154.46,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700367;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700367,651048,1,0,0,0,0,0,0,-1,4415.5,-2659.4,1119.56,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700368;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700368,651048,1,0,0,0,0,0,0,-1,4272.0,-2409.3,1164.12,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700369;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700369,651048,1,0,0,0,0,0,0,-1,4362.2,-2694.1,1106.59,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700370;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700370,651048,1,0,0,0,0,0,0,-1,4295.1,-2364.2,1166.72,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 11.8 yd z 1164.50

-- 656518 Sun-Bleached Bonepile (quest 96957, item 275927), loot id 141719 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 656518,3,125135,'Sun-Bleached Bonepile','','','',0.8,4088,141719,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=656518);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 656518,0,275927,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=656518 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141719 AND `ItemType`=0 AND `Item`=275927;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141719,0,275927,100,1,1,0,1,2,'Sun-Bleached Bonepile - quest 96957, Wowhead Forever 3140/3140, stack 1-2');
DELETE FROM `gameobject` WHERE `guid`=47700371;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700371,656518,1,0,0,0,0,0,0,-1,5163.1,-1707.8,1343.89,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 16.1 yd z 1341.08
DELETE FROM `gameobject` WHERE `guid`=47700372;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700372,656518,1,0,0,0,0,0,0,-1,5005.7,-1836.3,1322.28,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700373;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700373,656518,1,0,0,0,0,0,0,-1,4987.2,-1707.8,1339.94,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700374;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700374,656518,1,0,0,0,0,0,0,-1,5107.5,-1829.3,1332.55,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 656604 Abandoned Supplies (quest 96971, item 275958), loot id 141742 (Data1), EG Link build 71091
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 656604,3,318,'Abandoned Supplies','','','',1.0,4088,141742,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=656604);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 656604,0,275958,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=656604 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141742 AND `ItemType`=0 AND `Item`=275958;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141742,0,275958,100,1,1,0,1,1,'Abandoned Supplies - quest 96971, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700375;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700375,656604,1,0,0,0,0,0,0,-1,5475.5,-2631.6,1481.30,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 2.9 yd z 1481.34
DELETE FROM `gameobject` WHERE `guid`=47700376;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700376,656604,1,0,0,0,0,0,0,-1,5582.0,-2815.7,1508.92,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700377;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700377,656604,1,0,0,0,0,0,0,-1,5570.4,-2642.0,1485.43,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700378;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700378,656604,1,0,0,0,0,0,0,-1,5424.6,-2711.5,1485.96,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700379;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700379,656604,1,0,0,0,0,0,0,-1,5517.2,-2767.0,1499.50,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700380;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700380,656604,1,0,0,0,0,0,0,-1,5440.8,-2659.4,1485.71,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB

-- 666694 Gnomish Garbage (quest 97534, item 278191), loot id 142409 (Data1), EG Link build 71139
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142409 AND `ItemType`=0 AND `Item`=278191;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142409,0,278191,100,1,1,0,1,1,'Gnomish Garbage - quest 97534, Wowhead Forever 4442/4442');
DELETE FROM `gameobject` WHERE `guid`=47700381;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700381,666694,1,0,0,0,0,0,0,-1,-7081.7,-3941.6,10.96,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700382;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700382,666694,1,0,0,0,0,0,0,-1,-8920.2,-2123.1,10.07,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700383;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700383,666694,1,0,0,0,0,0,0,-1,-8681.0,-2295.6,9.97,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 12.4 yd z 12.65
DELETE FROM `gameobject` WHERE `guid`=47700384;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700384,666694,1,0,0,0,0,0,0,-1,-8961.6,-2385.3,17.33,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700385;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700385,666694,1,0,0,0,0,0,0,-1,-7008.9,-4186.6,10.28,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959
DELETE FROM `gameobject` WHERE `guid`=47700386;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700386,666694,1,0,0,0,0,0,0,-1,-8901.8,-2316.3,8.88,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700387;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700387,666694,1,0,0,0,0,0,0,-1,-6998.0,-3937.6,18.34,0,0,0,0,1,180,255,1,'',NULL,-1); -- EG 70959

-- 667674 Explorers' League Supplies (quest 97617, item 278403), loot id 142449 (Data1), EG Link build 71037
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 667674,3,128430,'Explorers'' League Supplies','','','',0.4,43,142449,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=667674);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 667674,0,278403,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=667674 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142449 AND `ItemType`=0 AND `Item`=278403;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142449,0,278403,100,1,1,0,1,1,'Explorers'' League Supplies - quest 97617, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700388;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700388,667674,0,0,0,0,0,0,0,-1,-6461.7,-3400.0,241.67,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 5.8 yd z 241.71

-- 667676 Pristine Mattock (quest 97617, item 278404), loot id 142450 (Data1), EG Link build 71091
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142450 AND `ItemType`=0 AND `Item`=278404;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142450,0,278404,100,1,1,0,1,1,'Pristine Mattock - quest 97617, INFERRED 100 % (quest item of this object only, no numbers)');
DELETE FROM `gameobject` WHERE `guid`=47700389;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700389,667676,0,0,0,0,0,0,0,-1,-7023.9,-3303.0,237.98,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 17.6 yd z 238.19

-- 671892 Razormaw Eggs (quest 98246, item 280132), loot id 142837 (Data1), EG Link build 71037
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142837 AND `ItemType`=0 AND `Item`=280132;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142837,0,280132,100,1,1,0,2,3,'Razormaw Eggs - quest 98246, Wowhead Forever 2967/2967, stack 2-3');
DELETE FROM `gameobject` WHERE `guid`=47700390;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700390,671892,0,0,0,0,0,0,0,-1,-2478.7,-1808.0,10.07,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 18.8 yd z 10.16
DELETE FROM `gameobject` WHERE `guid`=47700391;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700391,671892,0,0,0,0,0,0,0,-1,-3189.8,-3147.9,65.36,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 16.0 yd z 70.38
DELETE FROM `gameobject` WHERE `guid`=47700392;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700392,671892,0,0,0,0,0,0,0,-1,-2834.2,-2006.5,29.16,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700393;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700393,671892,0,0,0,0,0,0,0,-1,-3024.4,-3061.1,67.32,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 18.9 yd z 48.14
DELETE FROM `gameobject` WHERE `guid`=47700394;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700394,671892,0,0,0,0,0,0,0,-1,-2655.1,-1837.0,9.29,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 19.0 yd z 9.27

-- 671931 Razormaw Egg (quest 98246, item 280132), loot id 142838 (Data1), EG Link build 71037
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142838 AND `ItemType`=0 AND `Item`=280132;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142838,0,280132,100,1,1,0,1,1,'Razormaw Egg - quest 98246, Wowhead Forever 12539/12539');
DELETE FROM `gameobject` WHERE `guid`=47700395;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700395,671931,0,0,0,0,0,0,0,-1,-3261.4,-3288.5,64.91,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700396;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700396,671931,0,0,0,0,0,0,0,-1,-2481.4,-1812.2,10.00,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700397;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700397,671931,0,0,0,0,0,0,0,-1,-2726.7,-1973.4,20.48,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 17.7 yd z 17.29
DELETE FROM `gameobject` WHERE `guid`=47700398;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700398,671931,0,0,0,0,0,0,0,-1,-2649.6,-1832.8,10.14,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB
DELETE FROM `gameobject` WHERE `guid`=47700399;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700399,671931,0,0,0,0,0,0,0,-1,-2765.3,-1853.5,11.09,0,0,0,0,1,180,255,1,'',NULL,-1); -- FDB, nearest own spawn 13.8 yd z 12.04

-- Creature loot. Rows keyed by the creature entry (= its LootID).
DELETE FROM `creature_loot_template` WHERE `Entry`=5709 AND `ItemType`=0 AND `Item`=272026;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (5709,0,272026,0.37,1,1,0,1,1,'quest 96088, Wowhead Forever 6/1601');
DELETE FROM `creature_loot_template` WHERE `Entry`=247234 AND `ItemType`=0 AND `Item`=272027;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (247234,0,272027,0.71,1,1,0,1,1,'quest 96088, Wowhead Forever 7/983');
DELETE FROM `creature_loot_template` WHERE `Entry`=261809 AND `ItemType`=0 AND `Item`=272028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (261809,0,272028,1.1,1,1,0,1,1,'quest 96088, Wowhead Forever 6/546');
DELETE FROM `creature_loot_template` WHERE `Entry`=247209 AND `ItemType`=0 AND `Item`=276893;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (247209,0,276893,28.49,1,1,0,1,1,'quest 97173, Wowhead Forever 159/558 (EG Link 1/1); also quest 97198');
DELETE FROM `creature_loot_template` WHERE `Entry`=248041 AND `ItemType`=0 AND `Item`=251641;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (248041,0,251641,100,1,1,0,1,1,'quest 93759, EG Link 71037 2/2 windows, ForeverDB questie source; 100 % INFERRED (own quest drop, < 50 samples)');
DELETE FROM `creature_loot_template` WHERE `Entry`=256809 AND `ItemType`=0 AND `Item`=251641;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (256809,0,251641,100,1,1,0,1,1,'quest 93759, ForeverDB questie source + Wowhead pin; 100 % INFERRED (own quest drop, no numbers)');
DELETE FROM `creature_loot_template` WHERE `Entry`=243509 AND `ItemType`=0 AND `Item`=273008;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (243509,0,273008,35,1,1,0,1,1,'quest 95380, EG Link 71037 8/23 windows (34.8 %), ForeverDB questie source');
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `Entry` IN (248041,256809,243509) AND `DifficultyID`=0 AND `LootID`=0;

-- 243509 Noxious Slime (quest 95380): template exists without spawns. Levels 56-57 from EG Link creatures.json (71037: 56 x6,
-- 57 x5). Spawns: EG Link positions where players met it (world x/y), thinned; height from the client terrain.
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`) SELECT 243509,56,57 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=243509);
DELETE FROM `creature` WHERE `guid`=47700300;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700300,243509,1,0,0,0,0,0,0,-1,0,0,4481.6,-2618.2,1107.34,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700301;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700301,243509,1,0,0,0,0,0,0,-1,0,0,4426.0,-2407.8,1081.52,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700302;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700302,243509,1,0,0,0,0,0,0,-1,0,0,4581.2,-2492.0,1102.95,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700303;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700303,243509,1,0,0,0,0,0,0,-1,0,0,4321.2,-2523.6,1101.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700304;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700304,243509,1,0,0,0,0,0,0,-1,0,0,4584.6,-2586.2,1096.53,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700305;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700305,243509,1,0,0,0,0,0,0,-1,0,0,4346.8,-2604.4,1116.34,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700306;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700306,243509,1,0,0,0,0,0,0,-1,0,0,4409.0,-2637.8,1116.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700307;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700307,243509,1,0,0,0,0,0,0,-1,0,0,4377.5,-2456.2,1066.31,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700308;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700308,243509,1,0,0,0,0,0,0,-1,0,0,4550.9,-2438.7,1100.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700309;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700309,243509,1,0,0,0,0,0,0,-1,0,0,4524.4,-2574.9,1094.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700310;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700310,243509,1,0,0,0,0,0,0,-1,0,0,4446.5,-2570.8,1118.69,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link
DELETE FROM `creature` WHERE `guid`=47700311;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES (47700311,243509,1,0,0,0,0,0,0,-1,0,0,4346.6,-2478.3,1090.57,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1); -- EG Link

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: quest givers, enders and objective npcs that had no template or no spawn, so the quests of
-- 2026_11_28_21 could not be added. Built only from Forever data:
--   Data from ForeverDB.net, build 1.60.1.71139 (npc/object records: seen in Forever, name, map spot, quests started/ended),
--   Wowhead Forever npc/object pages (www.wowhead.com/forever, crawl 2026-11-27/28: name, level, type, reaction/faction,
--   map spots, displayId), the client DB2 (UiMapAssignment for map % -> world, CreatureDisplayInfo/FactionTemplate checked)
--   and the extracted terrain (data/maps of 1.60.1.71139) for the height.
-- Compared: name in ForeverDB and Wowhead (equal for all), the map spot (ForeverDB spot used; Wowhead's spots lie within
-- 0.3 % of it), level/faction only from Wowhead (ForeverDB has none labelled Forever).
-- Spot -> world: inverse of the client UiMapAssignment (as G4b npcpos.py). Height: terrain height of the extracted .map at
-- that x/y (port of GridMap::getHeight, read only), checked against our nearest spawns. Orientation unknown (0).
-- VerifiedBuild -1 marks estimated rows. Guids 47700400-47700401 (creature) and 47700400-47700401 (gameobject).
-- Safe to run again: rows are only added while missing, smart_scripts are replaced by key.

-- 417353 Extinguished Campfire (Desolace; starts 79229 Highway Robbery). Template exists (type 2, display 86801 as on the
-- Wowhead page); it had no spawn. ForeverDB spot 1443 47.5/54.6 (Wowhead 47.4/54.6, 47.5/54.4, 47.5/54.6: one object).
-- Height: terrain 92.33.
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700400,417353,1,0,0,'0',0,0,0,-1,-1184.78,2097.81,92.33,0,0,0,0,1,120,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47700400) AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `id`=417353);

-- 658117 Lost Shipping Crate (Thousand Needles; starts 94930). Template exists (type 2, display 285 as on the Wowhead page).
-- ForeverDB spot 1441 45.3/49.2 (Wowhead 45.3/49.2, 45.4/49.5). Height: terrain 89.44 (our Nyse 7.4 yd away: 89.7).
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700401,658117,1,0,0,'0',0,0,0,-1,-5409.87,-2426.53,89.44,0,0,0,0,1,120,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47700401) AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `id`=658117);

-- 217305 Ancient Fire Elemental (Strahnbrad, Alterac Mountains; objective of 95534 Strahnbrad Mystery). No template.
-- Wowhead Forever: level 34-35, normal, type elemental (4), hostile to Alliance and Horde, faction "Elemental" (Faction 74),
-- displayId 117072 (client CreatureDisplayInfo: model 160, scale 2), 3 spots 1416 60/45.5, 60/46.6, 60.1/45.4.
-- ForeverDB: name, seen in Forever, spot 1416 60.1/45.6. One spawn at the ForeverDB spot (the quest needs 1 kill).
-- faction 91 = the FactionTemplate of Faction 74 that our Fire Elemental 575 uses (INFERRED from Faction 74).
-- creature_model_info 1.0/2.0 INFERRED: 575's display 4607 (0.5/1) times the display scale 2. Respawn 300 s INFERRED.
-- Height: terrain 163.72 (our Syndicate spawn 635.9/-895.7, 13 yd off: 163.71). Abilities are not scripted (no Forever data);
-- the Wowhead loot table (93 samples) is not added here: no quest needs it.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 217305,0,0,'Ancient Fire Elemental',NULL,NULL,NULL,NULL,0,0,91,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,4,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=217305);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 217305,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=217305 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 217305,0,117072,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=217305);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 117072,1,2,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=117072);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 217305,34,35 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=217305);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700400,217305,0,0,0,'0',0,0,0,-1,0,0,648.80,-899.47,163.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700400) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=217305);

-- 13155 Deathstalker Agent (Wetlands, "in the hills above the Dragonmaw camp"; ends 95663, starts/ends 95682). Template
-- exists (faction 1214, level 40); it had no spawn. ForeverDB seen spot 1437 51.5/59.3 (no Wowhead page). Height: terrain
-- 167.00 on the hill top (the Dragonmaw excavation below it lies at ~31, our ore veins 20 yd away); check in game.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47700401,13155,0,0,0,'0',0,0,0,-1,0,0,-3782.37,-2519.32,167.00,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47700401) AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=13155);

-- 251320 Peasant (Hyjal camp, 2 spawns; objective of 90750 More Work?: "Speak with the peasant to let him know the job's
-- done", objective kind creature x1 in ForeverDB and Wowhead). He is friendly, so the credit comes from a SmartAI on gossip
-- hello (INFERRED mechanic: no source shows how Blizzard credits it): gossip flag so the click opens the gossip, then kill
-- credit 251320 for the clicking player. Only set while the template has no other AI or script.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry`=251320 AND `AIName` IN ('','SmartAI') AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=251320 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(251320,0,0,0,'',64,0,100,0,0,0,0,0,0,'',33,251320,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Peasant - On gossip hello - Quest credit More Work? (90750)');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: loot sources for the objective items of the quests in 2026_11_28_21 (those that
-- were skipped for "objective item has no loot source"). New npcs and objects are built only from Forever data:
--  * Wowhead Forever npc/object/item pages (www.wowhead.com/forever, crawl 2026-11-27/28, read from the local store
--    ~/forever-data/wowhead/raw via trinity-cli data wh): name, level, classification, type, family, reaction, map pins,
--    displayId (from the page model viewer), drop counts (count/outof).
--  * Data from ForeverDB.net, build 1.60.1.71139: npc/object seen in Forever (questie records), map spot (compared, named
--    per block), the quest -> item source link.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/
--    {object,creature}_details.enUS.json: object type/display/size/Data0-34 (lock, loot id) and quest items; creature
--    unit class, health multiplier (HealthModifier) and display (compared with the Wowhead display: equal for all).
--  * Client DB2 of 1.60.1.71139: CreatureDisplayInfo (model + scale for the model info), Lock (lock ids exist),
--    GameObjectDisplayInfo (displays exist), FactionTemplate (inferred factions are hostile), UiMapAssignment (map % -> world).
--  * Height: terrain height of the extracted .map files at the pin (port of GridMap::getHeight; terrain only, no WMO/vmap),
--    compared with our nearest own spawn within 20 yd where there is one ("CHECK" when they differ by > 4 yd).
-- Rule: ForeverDB first, Wowhead Forever fills; never Classic/CMaNGOS values. Drop chances: Wowhead
-- count/outof when >= 50 samples (named per row), else 100 % INFERRED for an item only this npc/object gives (QuestRequired 1).
-- INFERRED (no Forever source has them): faction (from the neighbours named per npc, FactionTemplate checked hostile),
-- creature_model_info (scaled from a display of the same model), respawn 300 s (npcs) / 180 s (objects), orientation 0,
-- no wander, no abilities (Wowhead lists some; nothing is scripted), no gold, no normal loot (only the quest items).
-- Spawns: Wowhead pins thinned (at least 8 yd apart) to the count named per block; a named npc gets one spawn at the pin
-- nearest the middle of its pins. VerifiedBuild -1 marks estimated rows. Guids 47701000-47701499 (creature and gameobject).
-- Safe to run again: templates/models/levels/spawns are only added while missing; loot rows are DELETE+INSERT by key;
-- LootID is set only where it is still 0.

-- ======================================================== creatures
-- 213795 Gharrik (quests 78830). Wowhead Forever: level 40-40, normal, type beast (1), family 7, react A/H [-1, -1], 5 pins (Badlands 5), display 115693 (EG Link the same).
--   ForeverDB: seen in Forever, spot 1418 22.2/68.2, 1418 24.2/65.8. EG Link: unit class 1, HealthModifier 1.15, build 71037.
--   faction 73 INFERRED: 73 = Giant Buzzard 2831 next to it (same family, carrion bird). Model info: INFERRED default 1/1.5 (no display of model 453 has model info).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 213795,0,0,'Gharrik',NULL,NULL,NULL,NULL,0,0,73,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,7,0,1,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=213795);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 213795,0,0,0,0,0,1.15,1,1,1,0,0,0,0,213795,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=213795 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 213795,0,115693,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=213795);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 115693,1,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=115693);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 213795,40,40 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=213795);
--   1 spawn(s) of 5 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701000,213795,0,0,0,'0',0,0,0,-1,0,0,-7007.30,-2641.34,297.36,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701000); -- Wowhead 1418 22.6/67.4

-- 239939 Lord Sarthiss (quests 88809). Wowhead Forever: level 52-52, normal, type humanoid (7), react A/H [-1, -1], 20 pins (Azshara 20), display 4764 (EG Link the same).
--   ForeverDB: seen in Forever, spot 1447 34.9/58.2, 1447 38.0/56.8, 1447 38.5/53.2. EG Link: unit class 2, HealthModifier 1.3, build 70959.
--   faction 74 INFERRED: 74 = the Spitelash naga around it (6190/6193/6194). Model info: creature_model_info 4764 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 239939,0,0,'Lord Sarthiss',NULL,NULL,NULL,NULL,0,0,74,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=239939);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 239939,0,0,0,0,0,1.3,1,1,1,0,0,0,0,239939,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=239939 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 239939,0,4764,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=239939);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 239939,52,52 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=239939);
--   1 spawn(s) of 20 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701001,239939,1,0,0,'0',0,0,0,-1,0,0,3434.64,-5173.57,83.46,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701001); -- Wowhead 1447 37.4/56.4, own cr 6194 16 yd: z 82.63

-- 236028 Honey Wasp (quests 89013, 91608). Wowhead Forever: level 47-49, normal, type not_specified (10), react A/H [-1, -1], 38 pins (Azshara 38), display 13095 (EG Link the same).
--   ForeverDB: seen in Forever, spot 1447 22.2/58.3, 1447 15.0/51.0, 1447 16.3/54.6, 1447 16.5/49.8. EG Link: unit class 1, HealthModifier 1.3, build 71037.
--   faction 14 INFERRED: 14 = hostile monster (no wasp neighbours; react hostile/hostile). Model info: creature_model_info 13095 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 236028,0,0,'Honey Wasp',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,10,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=236028);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 236028,0,0,0,0,0,1.3,1,1,1,0,0,0,0,236028,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=236028 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 236028,0,13095,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=236028);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 236028,47,49 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=236028);
--   12 spawn(s) of 38 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701002,236028,1,0,0,'0',0,0,0,-1,0,0,3603.70,-4057.99,101.15,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701002); -- Wowhead 1447 15.4/51.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701003,236028,1,0,0,'0',0,0,0,-1,0,0,3410.97,-4468.73,117.17,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701003); -- Wowhead 1447 23.5/57.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701004,236028,1,0,0,'0',0,0,0,-1,0,0,3312.92,-4149.27,102.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701004); -- Wowhead 1447 17.2/60.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701005,236028,1,0,0,'0',0,0,0,-1,0,0,3647.66,-4331.82,105.80,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701005); -- Wowhead 1447 20.8/50.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701006,236028,1,0,0,'0',0,0,0,-1,0,0,3468.45,-4230.40,96.78,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701006); -- Wowhead 1447 18.8/55.4, own cr 6375 16 yd: z 93.44
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701007,236028,1,0,0,'0',0,0,0,-1,0,0,3637.52,-4189.83,113.45,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701007); -- Wowhead 1447 18.0/50.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701008,236028,1,0,0,'0',0,0,0,-1,0,0,3502.27,-4118.84,103.68,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701008); -- Wowhead 1447 16.6/54.4, own cr 16356 7 yd: z 103.92
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701009,236028,1,0,0,'0',0,0,0,-1,0,0,3387.30,-4372.38,117.36,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701009); -- Wowhead 1447 21.6/57.8, own cr 8759 10 yd: z 116.68
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701010,236028,1,0,0,'0',0,0,0,-1,0,0,3542.84,-4281.11,102.45,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701010); -- Wowhead 1447 19.8/53.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701011,236028,1,0,0,'0',0,0,0,-1,0,0,3458.31,-4316.60,104.80,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701011); -- Wowhead 1447 20.5/55.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701012,236028,1,0,0,'0',0,0,0,-1,0,0,3407.59,-4169.55,106.16,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701012); -- Wowhead 1447 17.6/57.2, own cr 6375 14 yd: z 100.48 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701013,236028,1,0,0,'0',0,0,0,-1,0,0,3316.30,-4220.26,107.20,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701013); -- Wowhead 1447 18.6/59.9

-- 239971 Razorgill (quests 89037). Wowhead Forever: level 52-52, normal, type humanoid (7), react A/H [-1, None], 16 pins (Azshara 16), display 1762.
--   ForeverDB: seen in Forever, spot 1447 87.4/31.6, 1447 87.9/29.7, 1447 88.5/34.1, 1447 90.1/33.0. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 18 INFERRED: 18 = Murloc (as Mirefin Murloc 4359; Wowhead react hostile to Alliance). Model info: creature_model_info 1762 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 239971,0,0,'Razorgill',NULL,NULL,NULL,NULL,0,0,18,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=239971);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 239971,0,0,0,0,0,1,1,1,1,0,0,0,0,239971,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=239971 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 239971,0,1762,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=239971);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 239971,52,52 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=239971);
--   1 spawn(s) of 16 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701014,239971,1,0,0,'0',0,0,0,-1,0,0,4286.72,-7790.12,7.63,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701014); -- Wowhead 1447 89.0/31.2, own cr 6352 17 yd: z 8.91

-- 249237 Eternal Sentry (quests 90865). Wowhead Forever: level 57-58, normal, type undead (6), react A/H [-1, -1], 33 pins (Mount Hyjal 33), display 7855 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 22.9/46.0. EG Link: unit class 1, HealthModifier 1.0, build 71091.
--   faction 14 INFERRED: 14 = our Forever Hyjal undead 249228/249247 nearby. Model info: creature_model_info 7855 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249237,0,0,'Eternal Sentry',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,6,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249237);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249237,0,0,0,0,0,1,1,1,1,0,0,0,0,249237,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249237 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249237,0,7855,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249237);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249237,57,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249237);
--   12 spawn(s) of 33 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701015,249237,1,0,0,'0',0,0,0,-1,0,0,5075.12,-1673.07,1328.83,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701015); -- Wowhead 2482 21.6/53.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701016,249237,1,0,0,'0',0,0,0,-1,0,0,4855.24,-1850.19,1300.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701016); -- Wowhead 2482 26.7/62.6, own cr 255771 17 yd: z 1306.73 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701017,249237,1,0,0,'0',0,0,0,-1,0,0,5248.72,-1714.74,1358.96,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701017); -- Wowhead 2482 22.8/45.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701018,249237,1,0,0,'0',0,0,0,-1,0,0,5070.49,-1843.24,1335.48,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701018); -- Wowhead 2482 26.5/53.3, own cr 255691 9 yd: z 1338.24
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701019,249237,1,0,0,'0',0,0,0,-1,0,0,4973.28,-1815.46,1321.04,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701019); -- Wowhead 2482 25.7/57.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701020,249237,1,0,0,'0',0,0,0,-1,0,0,5128.36,-1773.78,1337.52,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701020); -- Wowhead 2482 24.5/50.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701021,249237,1,0,0,'0',0,0,0,-1,0,0,5035.77,-1756.42,1321.73,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701021); -- Wowhead 2482 24.0/54.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701022,249237,1,0,0,'0',0,0,0,-1,0,0,5139.93,-1700.85,1336.88,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701022); -- Wowhead 2482 22.4/50.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701023,249237,1,0,0,'0',0,0,0,-1,0,0,4987.17,-1877.97,1326.15,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701023); -- Wowhead 2482 27.5/56.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701024,249237,1,0,0,'0',0,0,0,-1,0,0,5086.70,-1725.16,1327.70,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701024); -- Wowhead 2482 23.1/52.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701025,249237,1,0,0,'0',0,0,0,-1,0,0,5068.18,-1787.67,1328.58,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701025); -- Wowhead 2482 24.9/53.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701026,249237,1,0,0,'0',0,0,0,-1,0,0,5047.35,-1718.21,1322.16,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701026); -- Wowhead 2482 22.9/54.3

-- 247015 Vek'zol (quests 91548). Wowhead Forever: level 55-55, elite, type demon (3), react A/H [None, -1], 7 pins (Blasted Lands 5, Deadwind Pass 2), display 130228.
--   ForeverDB: seen in Forever, spot 1419 38.6/31.6, 1419 39.1/34.4. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 90 INFERRED: 90 = Shadowsworn cultists 6007/6008/6009 around it. Model info: INFERRED from display 15298 (same model 551, 2/3) times scale 2/2.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247015,0,0,'Vek''zol',NULL,NULL,NULL,NULL,0,0,90,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,3,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247015);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247015,0,0,0,0,0,1,1,1,1,0,0,0,0,247015,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247015 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247015,0,130228,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247015);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 130228,2,3,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=130228);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247015,55,55 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247015);
--   1 spawn(s) of 7 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701027,247015,0,0,0,'0',0,0,0,-1,0,0,-11299.20,-2548.17,88.71,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701027); -- Wowhead 1419 39.0/32.8, own cr 6007 9 yd: z 97.12 CHECK

-- 247470 Makrinni Burrower (quests 91568). Wowhead Forever: level 50-51, normal, type humanoid (7), react A/H [-1, -1], 27 pins (Azshara 27), display 11371.
--   ForeverDB: seen in Forever, spot 1447 44.8/62.2, 1447 46.2/58.2, 1447 44.0/55.6, 1447 44.2/53.0. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 129 INFERRED: 129 = Makrinni Scrabbler 6370 (same Makrinni group). Model info: creature_model_info 11371 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247470,0,0,'Makrinni Burrower',NULL,NULL,NULL,NULL,0,0,129,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247470);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247470,0,0,0,0,0,1,1,1,1,0,0,0,0,247470,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247470 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247470,0,11371,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247470);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247470,50,51 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247470);
--   10 spawn(s) of 27 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701028,247470,1,0,0,'0',0,0,0,-1,0,0,3742.34,-5548.82,16.19,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701028); -- Wowhead 1447 44.8/47.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701029,247470,1,0,0,'0',0,0,0,-1,0,0,3143.85,-5680.66,29.01,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701029); -- Wowhead 1447 47.4/65.0, own cr 6195 8 yd: z 26.44
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701030,247470,1,0,0,'0',0,0,0,-1,0,0,3488.74,-5680.66,5.50,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701030); -- Wowhead 1447 47.4/54.8, own cr 16356 8 yd: z 4.78
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701031,247470,1,0,0,'0',0,0,0,-1,0,0,3823.49,-5756.72,14.14,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701031); -- Wowhead 1447 48.9/44.9, own cr 6195 7 yd: z 10.22
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701032,247470,1,0,0,'0',0,0,0,-1,0,0,3346.73,-5609.67,10.59,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701032); -- Wowhead 1447 46.0/59.0, own cr 6195 7 yd: z 9.85
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701033,247470,1,0,0,'0',0,0,0,-1,0,0,3894.49,-5619.81,21.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701033); -- Wowhead 1447 46.2/42.8, own cr 6195 7 yd: z 21.00
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701034,247470,1,0,0,'0',0,0,0,-1,0,0,3637.52,-5685.73,7.07,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701034); -- Wowhead 1447 47.5/50.4, own cr 6195 18 yd: z 4.12
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701035,247470,1,0,0,'0',0,0,0,-1,0,0,3211.48,-5609.67,31.94,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701035); -- Wowhead 1447 46.0/63.0, own cr 6195 13 yd: z 31.91
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701036,247470,1,0,0,'0',0,0,0,-1,0,0,3580.04,-5609.67,10.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701036); -- Wowhead 1447 46.0/52.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701037,247470,1,0,0,'0',0,0,0,-1,0,0,3722.05,-5675.59,6.43,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701037); -- Wowhead 1447 47.3/47.9, own cr 6195 11 yd: z 7.89

-- 246920 Blood Elf Arcanist (quests 91569). Wowhead Forever: level 52-53, normal, type humanoid (7), react A/H [-1, -1], 11 pins (Azshara 11), display 144437.
--   ForeverDB: seen in Forever, spot 1447 66.2/25.8, 1447 65.2/26.6, 1447 66.0/29.4, 1447 67.3/30.0. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 74 INFERRED: 74 = our Azshara Blood Elf Surveyor/Reclaimer 6198/6199. Model info: INFERRED from display 4245 (same model 8102, 0.214/1.5) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 246920,0,0,'Blood Elf Arcanist',NULL,NULL,NULL,NULL,0,0,74,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=246920);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 246920,0,0,0,0,0,1,1,1,1,0,0,0,0,246920,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=246920 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 246920,0,144437,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=246920);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 144437,0.214,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=144437);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 246920,52,53 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=246920);
--   8 spawn(s) of 11 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701038,246920,1,0,0,'0',0,0,0,-1,0,0,4394.92,-6633.97,100.63,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701038); -- Wowhead 1447 66.2/28.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701039,246920,1,0,0,'0',0,0,0,-1,0,0,4330.67,-6846.95,94.57,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701039); -- Wowhead 1447 70.4/29.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701040,246920,1,0,0,'0',0,0,0,-1,0,0,4405.06,-6755.67,110.20,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701040); -- Wowhead 1447 68.6/27.7, own go 2047 8 yd: z 112.61
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701041,246920,1,0,0,'0',0,0,0,-1,0,0,4313.77,-6765.82,88.19,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701041); -- Wowhead 1447 68.8/30.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701042,246920,1,0,0,'0',0,0,0,-1,0,0,4354.34,-6699.90,95.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701042); -- Wowhead 1447 67.5/29.2, own cr 8766 14 yd: z 93.51
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701043,246920,1,0,0,'0',0,0,0,-1,0,0,4398.30,-6699.90,101.04,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701043); -- Wowhead 1447 67.5/27.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701044,246920,1,0,0,'0',0,0,0,-1,0,0,4367.87,-6664.40,100.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701044); -- Wowhead 1447 66.8/28.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701045,246920,1,0,0,'0',0,0,0,-1,0,0,4347.58,-6816.52,92.44,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701045); -- Wowhead 1447 69.8/29.4

-- 247972 Celegosa (quests 91685). Wowhead Forever: level 54-54, elite, type dragonkin (2), react A/H [-1, -1], 6 pins (Azshara 6), display 9996.
--   ForeverDB: seen in Forever, spot 1447 38.1/82.3, 1447 38.4/77.6, 1447 42.0/78.1. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 60 INFERRED: 60 = Blue Dragonspawn 193 near it (blue dragonflight, model 571). Model info: creature_model_info 9996 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247972,0,0,'Celegosa',NULL,NULL,NULL,NULL,0,0,60,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,2,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247972);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247972,0,0,0,0,0,1,1,1,1,0,0,0,0,247972,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247972 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247972,0,9996,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247972);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247972,54,54 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247972);
--   1 spawn(s) of 6 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701046,247972,1,0,0,'0',0,0,0,-1,0,0,2643.43,-5325.70,70.06,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701046); -- Wowhead 1447 40.4/79.8

-- 259874 Deadwood Warden (quests 91698). Wowhead Forever: level 58-58, normal, type humanoid (7), react A/H [-1, -1], 7 pins (Mount Hyjal 7), display 1010 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 27.5/61.8, 2482 30.1/57.8, 2482 30.3/60.2. EG Link: unit class 1, HealthModifier 1.25, build 71091.
--   faction 82 INFERRED: 82 = Deadwood furbolgs (7153-7158); Wowhead react hostile/hostile. Model info: creature_model_info 1010 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 259874,0,0,'Deadwood Warden',NULL,NULL,NULL,NULL,0,0,82,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=259874);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 259874,0,0,0,0,0,1.25,1,1,1,0,0,0,0,259874,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=259874 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 259874,0,1010,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=259874);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 259874,58,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=259874);
--   6 spawn(s) of 7 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701047,259874,1,0,0,'0',0,0,0,-1,0,0,4945.51,-1930.06,1398.88,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701047); -- Wowhead 2482 29.0/58.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701048,259874,1,0,0,'0',0,0,0,-1,0,0,4947.82,-2020.36,1409.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701048); -- Wowhead 2482 31.6/58.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701049,259874,1,0,0,'0',0,0,0,-1,0,0,4980.22,-1964.79,1428.30,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701049); -- Wowhead 2482 30.0/57.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701050,259874,1,0,0,'0',0,0,0,-1,0,0,4991.80,-2002.99,1374.82,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701050); -- Wowhead 2482 31.1/56.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701051,259874,1,0,0,'0',0,0,0,-1,0,0,4968.65,-2013.41,1399.75,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701051); -- Wowhead 2482 31.4/57.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701052,259874,1,0,0,'0',0,0,0,-1,0,0,4970.97,-1964.79,1435.02,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701052); -- Wowhead 2482 30.0/57.6

-- 248395 Tainted Shrubbery (quests 91755). Wowhead Forever: level 55-56, normal, type elemental (4), react A/H [-1, -1], 65 pins (Mount Hyjal 65), display 8151 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 55.5/82.0, 2482 58.4/70.6, 2482 56.8/72.2, 2482 56.9/77.5. EG Link: unit class 1, HealthModifier 1.0, build 71091.
--   faction 14 INFERRED: 14 = hostile monster (react hostile/hostile; neighbours are friendly npcs). Model info: creature_model_info 8151 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 248395,0,0,'Tainted Shrubbery',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,4,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=248395);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 248395,0,0,0,0,0,1,1,1,1,0,0,0,0,248395,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=248395 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 248395,0,8151,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=248395);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 248395,55,56 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=248395);
--   15 spawn(s) of 65 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701053,248395,1,0,0,'0',0,0,0,-1,0,0,4475.65,-2902.48,1080.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701053); -- Wowhead 2482 57.0/79.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701054,248395,1,0,0,'0',0,0,0,-1,0,0,4584.43,-3451.20,1004.16,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701054); -- Wowhead 2482 72.8/74.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701055,248395,1,0,0,'0',0,0,0,-1,0,0,4737.19,-3145.58,1066.38,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701055); -- Wowhead 2482 64.0/67.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701056,248395,1,0,0,'0',0,0,0,-1,0,0,4670.07,-2958.05,1082.01,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701056); -- Wowhead 2482 58.6/70.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701057,248395,1,0,0,'0',0,0,0,-1,0,0,4702.47,-3315.76,1037.10,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701057); -- Wowhead 2482 68.9/69.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701058,248395,1,0,0,'0',0,0,0,-1,0,0,4744.14,-3044.87,1079.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701058); -- Wowhead 2482 61.1/67.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701059,248395,1,0,0,'0',0,0,0,-1,0,0,4674.70,-3221.99,1040.40,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701059); -- Wowhead 2482 66.2/70.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701060,248395,1,0,0,'0',0,0,0,-1,0,0,4563.60,-2940.68,1068.64,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701060); -- Wowhead 2482 58.1/75.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701061,248395,1,0,0,'0',0,0,0,-1,0,0,4649.24,-3388.69,1017.88,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701061); -- Wowhead 2482 71.0/71.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701062,248395,1,0,0,'0',0,0,0,-1,0,0,4656.18,-3024.03,1065.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701062); -- Wowhead 2482 60.5/71.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701063,248395,1,0,0,'0',0,0,0,-1,0,0,4725.62,-3197.68,1063.95,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701063); -- Wowhead 2482 65.5/68.2, own cr 249053 14 yd: z 1059.76 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701064,248395,1,0,0,'0',0,0,0,-1,0,0,4683.96,-3145.58,1051.49,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701064); -- Wowhead 2482 64.0/70.0, own go 626685 7 yd: z 1049.69
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701065,248395,1,0,0,'0',0,0,0,-1,0,0,4741.82,-3096.96,1076.37,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701065); -- Wowhead 2482 62.6/67.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701066,248395,1,0,0,'0',0,0,0,-1,0,0,4626.09,-2985.83,1069.84,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701066); -- Wowhead 2482 59.4/72.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701067,248395,1,0,0,'0',0,0,0,-1,0,0,4602.95,-3399.11,1013.12,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701067); -- Wowhead 2482 71.3/73.5

-- 260826 Zarrat Wormwing (quests 91883, 92147). Wowhead Forever: level 59-59, normal, type humanoid (7), react A/H [-1, -1], 18 pins (Mount Hyjal 18), display 3218 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 46.7/58.6, 2482 46.0/55.6, 2482 50.1/55.8, 2482 50.3/60.0. EG Link: unit class 4, HealthModifier 1.3, build 71091.
--   faction 514 INFERRED: 514 = harpy faction (Bloodfeather/Windfury harpies). Model info: creature_model_info 3218 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260826,0,0,'Zarrat Wormwing',NULL,NULL,NULL,NULL,0,0,514,0,1,1.14286,1,0,0,2000,2000,1,1,4,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260826);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260826,0,0,0,0,0,1.3,1,1,1,0,0,0,0,260826,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260826 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260826,0,3218,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260826);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260826,59,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260826);
--   1 spawn(s) of 18 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701068,260826,1,0,0,'0',0,0,0,-1,0,0,4991.80,-2728.83,1429.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701068); -- Wowhead 2482 52.0/56.7

-- 249051 Celastrus the Bitter (quests 91923). Wowhead Forever: level 57-57, elite, type elemental (4), react A/H [-1, -1], 10 pins (Mount Hyjal 10), display 131805 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 60.3/73.2, 2482 61.4/70.0, 2482 62.4/67.6, 2482 62.7/79.8. EG Link: unit class 1, HealthModifier 3.5, build 71091.
--   faction 14 INFERRED: 14 = hostile monster (react hostile/hostile). Model info: INFERRED from display 13109 (same model 951, 2/3) times scale 2/2.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249051,0,0,'Celastrus the Bitter',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,4,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249051);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249051,0,0,0,0,0,3.5,1,1,1,0,0,0,0,249051,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249051 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249051,0,131805,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249051);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 131805,2,3,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=131805);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249051,57,57 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249051);
--   1 spawn(s) of 10 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701069,249051,1,0,0,'0',0,0,0,-1,0,0,4644.61,-3211.57,1035.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701069); -- Wowhead 2482 65.9/71.7, own go 642129 15 yd: z 1035.81

-- 249491 Mountain Squallclimber (quests 92017). Wowhead Forever: level 58-59, normal, type beast (1), react A/H [-1, -1], 40 pins (Mount Hyjal 40), display 10893 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 36.5/66.8. EG Link: unit class 2, HealthModifier 1.3, build 71091.
--   faction 14 INFERRED: 14 = hostile monster (react hostile/hostile). Model info: creature_model_info 10893 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249491,0,0,'Mountain Squallclimber',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,1,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249491);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249491,0,0,0,0,0,1.3,1,1,1,0,0,0,0,249491,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249491 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249491,0,10893,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249491);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249491,58,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249491);
--   12 spawn(s) of 40 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701070,249491,1,0,0,'0',0,0,0,-1,0,0,4646.92,-1641.81,1289.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701070); -- Wowhead 2482 20.7/71.6, own cr 256978 3 yd: z 1289.58
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701071,249491,1,0,0,'0',0,0,0,-1,0,0,5568.13,-3770.71,1604.50,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701071); -- Wowhead 2482 82.0/31.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701072,249491,1,0,0,'0',0,0,0,-1,0,0,4739.51,-2211.37,1197.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701072); -- Wowhead 2482 37.1/67.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701073,249491,1,0,0,'0',0,0,0,-1,0,0,5202.42,-3367.85,1637.84,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701073); -- Wowhead 2482 70.4/47.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701074,249491,1,0,0,'0',0,0,0,-1,0,0,5794.96,-3326.18,1636.60,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701074); -- Wowhead 2482 69.2/22.0, own cr 264867 16 yd: z 1645.14 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701075,249491,1,0,0,'0',0,0,0,-1,0,0,5244.09,-3722.09,1621.40,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701075); -- Wowhead 2482 80.6/45.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701076,249491,1,0,0,'0',0,0,0,-1,0,0,5649.14,-3531.08,1591.82,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701076); -- Wowhead 2482 75.1/28.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701077,249491,1,0,0,'0',0,0,0,-1,0,0,5417.68,-3669.99,1591.80,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701077); -- Wowhead 2482 79.1/38.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701078,249491,1,0,0,'0',0,0,0,-1,0,0,5301.95,-3517.19,1588.45,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701078); -- Wowhead 2482 74.7/43.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701079,249491,1,0,0,'0',0,0,0,-1,0,0,4619.15,-2079.40,1238.84,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701079); -- Wowhead 2482 33.3/72.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701080,249491,1,0,0,'0',0,0,0,-1,0,0,4545.08,-1746.00,1269.18,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701080); -- Wowhead 2482 23.7/76.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701081,249491,1,0,0,'0',0,0,0,-1,0,0,5197.80,-3604.01,1622.58,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701081); -- Wowhead 2482 77.2/47.8

-- 249220 Wormwing Harpy (quests 92147). Wowhead Forever: level 57-58, normal, type humanoid (7), react A/H [-1, -1], 37 pins (Mount Hyjal 37), display 10872 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 48.5/55.7. EG Link: unit class 2, HealthModifier 1.25, build 71091.
--   faction 514 INFERRED: 514 = harpy faction. Model info: creature_model_info 10872 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249220,0,0,'Wormwing Harpy',NULL,NULL,NULL,NULL,0,0,514,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249220);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249220,0,0,0,0,0,1.25,1,1,1,0,0,0,0,249220,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249220 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249220,0,10872,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249220);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249220,57,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249220);
--   10 spawn(s) of 37 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701082,249220,1,0,0,'0',0,0,0,-1,0,0,4982.54,-2534.35,1428.50,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701082); -- Wowhead 2482 46.4/57.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701083,249220,1,0,0,'0',0,0,0,-1,0,0,4929.30,-2846.91,1441.68,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701083); -- Wowhead 2482 55.4/59.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701084,249220,1,0,0,'0',0,0,0,-1,0,0,5003.37,-2704.52,1428.75,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701084); -- Wowhead 2482 51.3/56.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701085,249220,1,0,0,'0',0,0,0,-1,0,0,4873.75,-2711.47,1437.46,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701085); -- Wowhead 2482 51.5/61.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701086,249220,1,0,0,'0',0,0,0,-1,0,0,5026.52,-2614.23,1426.70,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701086); -- Wowhead 2482 48.7/55.2, own go 651430 17 yd: z 1429.38
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701087,249220,1,0,0,'0',0,0,0,-1,0,0,4901.53,-2544.77,1443.33,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701087); -- Wowhead 2482 46.7/60.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701088,249220,1,0,0,'0',0,0,0,-1,0,0,4982.54,-2798.29,1441.52,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701088); -- Wowhead 2482 54.0/57.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701089,249220,1,0,0,'0',0,0,0,-1,0,0,4957.08,-2589.92,1424.44,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701089); -- Wowhead 2482 48.0/58.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701090,249220,1,0,0,'0',0,0,0,-1,0,0,4929.30,-2721.89,1429.49,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701090); -- Wowhead 2482 51.8/59.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701091,249220,1,0,0,'0',0,0,0,-1,0,0,4975.60,-2659.38,1424.47,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701091); -- Wowhead 2482 50.0/57.4

-- 249221 Wormwing Windwitch (quests 92147). Wowhead Forever: level 57-59, normal, type humanoid (7), react A/H [-1, -1], 23 pins (Mount Hyjal 23), display 10282 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 54.2/58.6, 2482 44.0/53.4, 2482 44.9/57.0, 2482 46.0/58.7. EG Link: unit class 2, HealthModifier 1.3, build 71091.
--   faction 514 INFERRED: 514 = harpy faction. Model info: creature_model_info 10282 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249221,0,0,'Wormwing Windwitch',NULL,NULL,NULL,NULL,0,0,514,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249221);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249221,0,0,0,0,0,1.3,1,1,1,0,0,0,0,249221,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249221 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249221,0,10282,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249221);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249221,57,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249221);
--   8 spawn(s) of 23 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701092,249221,1,0,0,'0',0,0,0,-1,0,0,5019.57,-2565.61,1427.92,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701092); -- Wowhead 2482 47.3/55.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701093,249221,1,0,0,'0',0,0,0,-1,0,0,4940.88,-2874.70,1458.42,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701093); -- Wowhead 2482 56.2/58.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701094,249221,1,0,0,'0',0,0,0,-1,0,0,4968.65,-2714.94,1428.70,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701094); -- Wowhead 2482 51.6/57.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701095,249221,1,0,0,'0',0,0,0,-1,0,0,4901.53,-2791.35,1437.61,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701095); -- Wowhead 2482 53.8/60.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701096,249221,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2648.96,1427.20,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701096); -- Wowhead 2482 49.7/55.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701097,249221,1,0,0,'0',0,0,0,-1,0,0,4970.97,-2787.87,1434.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701097); -- Wowhead 2482 53.7/57.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701098,249221,1,0,0,'0',0,0,0,-1,0,0,4913.10,-2725.36,1431.35,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701098); -- Wowhead 2482 51.9/60.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701099,249221,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2756.62,1447.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701099); -- Wowhead 2482 52.8/55.6

-- 249222 Wormwing Ambusher (quests 92147). Wowhead Forever: level 57-58, normal, type humanoid (7), react A/H [-1, -1], 25 pins (Mount Hyjal 25), display 10282 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 45.6/58.5, 2482 54.3/58.4, 2482 42.1/52.1, 2482 46.0/55.9. EG Link: unit class 4, HealthModifier 1.3, build 71091.
--   faction 514 INFERRED: 514 = harpy faction. Model info: creature_model_info 10282 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249222,0,0,'Wormwing Ambusher',NULL,NULL,NULL,NULL,0,0,514,0,1,1.14286,1,0,0,2000,2000,1,1,4,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249222);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249222,0,0,0,0,0,1.3,1,1,1,0,0,0,0,249222,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249222 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249222,0,10282,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249222);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249222,57,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249222);
--   8 spawn(s) of 25 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701100,249222,1,0,0,'0',0,0,0,-1,0,0,4989.48,-2475.31,1457.18,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701100); -- Wowhead 2482 44.7/56.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701101,249222,1,0,0,'0',0,0,0,-1,0,0,4894.58,-2857.33,1452.29,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701101); -- Wowhead 2482 55.7/60.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701102,249222,1,0,0,'0',0,0,0,-1,0,0,5001.06,-2680.21,1427.21,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701102); -- Wowhead 2482 50.6/56.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701103,249222,1,0,0,'0',0,0,0,-1,0,0,4915.42,-2732.31,1431.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701103); -- Wowhead 2482 52.1/60.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701104,249222,1,0,0,'0',0,0,0,-1,0,0,4994.11,-2846.91,1452.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701104); -- Wowhead 2482 55.4/56.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701105,249222,1,0,0,'0',0,0,0,-1,0,0,4924.67,-2541.30,1434.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701105); -- Wowhead 2482 46.6/59.6, own go 650902 8 yd: z 1434.40
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701106,249222,1,0,0,'0',0,0,0,-1,0,0,5072.81,-2482.26,1438.60,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701106); -- Wowhead 2482 44.9/53.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701107,249222,1,0,0,'0',0,0,0,-1,0,0,4950.13,-2801.76,1433.79,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701107); -- Wowhead 2482 54.1/58.5

-- 249223 Wormwing Fledgling (quests 92147). Wowhead Forever: level 55-56, normal, type humanoid (7), react A/H [-1, -1], 18 pins (Mount Hyjal 18), display 3022 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 46.0/57.8, 2482 54.5/58.6, 2482 50.1/56.4, 2482 50.6/59.6. EG Link: unit class 1, HealthModifier 0.8, build 71091.
--   faction 514 INFERRED: 514 = harpy faction. Model info: creature_model_info 3022 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249223,0,0,'Wormwing Fledgling',NULL,NULL,NULL,NULL,0,0,514,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249223);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249223,0,0,0,0,0,0.8,1,1,1,0,0,0,0,249223,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249223 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249223,0,3022,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249223);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249223,55,56 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249223);
--   6 spawn(s) of 18 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701108,249223,1,0,0,'0',0,0,0,-1,0,0,5008.00,-2659.38,1427.96,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701108); -- Wowhead 2482 50.0/56.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701109,249223,1,0,0,'0',0,0,0,-1,0,0,4887.64,-2850.39,1450.15,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701109); -- Wowhead 2482 55.5/61.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701110,249223,1,0,0,'0',0,0,0,-1,0,0,4915.42,-2728.83,1431.13,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701110); -- Wowhead 2482 52.0/60.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701111,249223,1,0,0,'0',0,0,0,-1,0,0,4991.80,-2833.02,1447.79,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701111); -- Wowhead 2482 55.0/56.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701112,249223,1,0,0,'0',0,0,0,-1,0,0,5008.00,-2749.67,1439.04,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701112); -- Wowhead 2482 52.6/56.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701113,249223,1,0,0,'0',0,0,0,-1,0,0,4933.93,-2798.29,1435.12,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701113); -- Wowhead 2482 54.0/59.2

-- 251199 Head Scratcher (quests 92446). Wowhead Forever: level 60-60, elite, type beast (1), family 4, react A/H [-1, 0], 9 pins (Mount Hyjal 9), display 136876 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 25.0/77.0, 2482 30.6/78.4, 2482 32.4/77.1, 2482 32.8/70.0. EG Link: unit class 1, HealthModifier 3.5, build 71091.
--   faction 14 INFERRED: 14 = hostile monster (Wowhead react: hostile Alliance, neutral Horde; EG Link Horde reactions 2 and 4). Model info: INFERRED from display 1082 (same model 83, 1.461/3) times scale 1.5/1.5.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 251199,0,0,'Head Scratcher',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,4,0,1,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=251199);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 251199,0,0,0,0,0,3.5,1,1,1,0,0,0,0,251199,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=251199 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 251199,0,136876,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=251199);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 136876,1.4605,3,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=136876);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 251199,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=251199);
--   1 spawn(s) of 9 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701114,251199,1,0,0,'0',0,0,0,-1,0,0,4621.46,-2162.75,1142.58,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701114); -- Wowhead 2482 35.7/72.7

-- 260148 Scourge Reanimator (quests 92591, 92592). Wowhead Forever: level 59-60, normal, type undead (6), react A/H [-1, -1], 6 pins (Mount Hyjal 6), display 16197 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 21.8/47.4, 2482 23.0/55.0, 2482 23.9/53.6, 2482 26.1/52.7. EG Link: unit class 2, HealthModifier 1.2, build 71091.
--   faction 14 INFERRED: 14 = hostile monster (react hostile/hostile). Model info: creature_model_info 16197 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260148,0,0,'Scourge Reanimator',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,6,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260148);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260148,0,0,0,0,0,1.2,1,1,1,0,0,0,0,260148,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260148 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260148,0,16197,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260148);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260148,59,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260148);
--   4 spawn(s) of 6 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701115,260148,1,0,0,'0',0,0,0,-1,0,0,5237.14,-1683.49,1358.06,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701115); -- Wowhead 2482 21.9/46.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701116,260148,1,0,0,'0',0,0,0,-1,0,0,4970.97,-1888.39,1331.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701116); -- Wowhead 2482 27.8/57.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701117,260148,1,0,0,'0',0,0,0,-1,0,0,4950.13,-1857.13,1319.49,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701117); -- Wowhead 2482 26.9/58.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701118,260148,1,0,0,'0',0,0,0,-1,0,0,4970.97,-1871.02,1323.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701118); -- Wowhead 2482 27.3/57.6

-- 222286 Namida Grimtotem (quests 92878). Wowhead Forever: level 43-43, elite, type humanoid (7), react A/H [-1, -1], 3 pins (Feralas 3), display 119063 (EG Link the same).
--   ForeverDB: seen in Forever, spot 1444 66.4/39.0. EG Link: unit class 2, HealthModifier 3.0, build 71037.
--   faction 16 INFERRED: 16 = the Grimtotem 7725/7726/7727 around her. Model info: INFERRED from display 2107 (same model 7576, 0.698/3) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 222286,0,0,'Namida Grimtotem',NULL,NULL,NULL,NULL,0,0,16,0,1,1.14286,1,1,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=222286);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 222286,0,0,0,0,0,3,1,1,1,0,0,0,0,222286,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=222286 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 222286,0,119063,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=222286);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 119063,0.698,3,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=119063);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 222286,43,43 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=222286);
--   1 spawn(s) of 3 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701119,222286,1,0,0,'0',0,0,0,-1,0,0,-4136.60,819.92,145.19,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701119); -- Wowhead 1444 66.5/38.2, own cr 7725 7 yd: z 146.09

-- 255669 Virulent Blood of Agamaggan (quests 93604). Wowhead Forever: level 42-42, elite, type not_specified (10), react A/H [-1, -1], 2 pins (Kalimdor 2), display 4754.
--   ForeverDB: seen in Forever, spot 1413 48.8/94.1. EG Link: no record (unit class 1 and HealthModifier 1 INFERRED).
--   faction 152 INFERRED: 152 = Razorfen 7873/7874 around it. Model info: creature_model_info 4754 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 255669,0,0,'Virulent Blood of Agamaggan',NULL,NULL,NULL,NULL,0,0,152,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,10,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=255669);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 255669,0,0,0,0,0,1,1,1,1,0,0,0,0,255669,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=255669 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 255669,0,4754,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=255669);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 255669,42,42 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=255669);
--   1 spawn(s) of 2 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701120,255669,1,0,0,'0',0,0,0,-1,0,0,-4667.74,-2363.70,89.04,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701120); -- Wowhead 1414 52.8/71.2

-- 260443 Dazka Shadowsleep (quests 95378). Wowhead Forever: level 58-58, normal, type humanoid (7), react A/H [-1, -1], 11 pins (Mount Hyjal 11), display 142442 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 43.0/70.7, 2482 46.4/70.2. EG Link: unit class 2, HealthModifier 1.4, build 71091.
--   faction 14 INFERRED: 14 = Ashen Acolyte 260422 next to it. Model info: INFERRED from display 1976 (same model 7778, 0.306/1.5) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260443,0,0,'Dazka Shadowsleep',NULL,'Leader of Alchemical Creations',NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260443);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260443,0,0,0,0,0,1.4,1,1,1,0,0,0,0,260443,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260443 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260443,0,142442,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260443);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 142442,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=142442);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260443,58,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260443);
--   1 spawn(s) of 11 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701121,260443,1,0,0,'0',0,0,0,-1,0,0,4697.85,-2516.99,1155.53,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701121); -- Wowhead 2482 45.9/69.4

-- 260444 Tyaeha Darkoath (quests 95378). Wowhead Forever: level 58-58, normal, type humanoid (7), react A/H [-1, -1], 9 pins (Mount Hyjal 9), display 142443 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 46.3/70.0, 2482 43.8/71.0, 2482 46.2/66.3. EG Link: unit class 2, HealthModifier 1.4, build 71091.
--   faction 14 INFERRED: 14 = Ashen Acolyte 260422 next to it. Model info: INFERRED from display 1029 (same model 7578, 0.383/1.5) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260444,0,0,'Tyaeha Darkoath',NULL,'Master of Diseases',NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260444);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260444,0,0,0,0,0,1.4,1,1,1,0,0,0,0,260444,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260444 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260444,0,142443,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260444);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 142443,0.383,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=142443);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260444,58,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260444);
--   1 spawn(s) of 9 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701122,260444,1,0,0,'0',0,0,0,-1,0,0,4718.68,-2548.24,1156.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701122); -- Wowhead 2482 46.8/68.5

-- 260818 Frezzlie Popwhiz (quests 95378). Wowhead Forever: level 58-58, normal, type humanoid (7), react A/H [-1, -1], 5 pins (Mount Hyjal 5), display 142673 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2482 42.8/70.5, 2482 40.8/75.9, 2482 41.8/72.9. EG Link: unit class 2, HealthModifier 1.4, build 71091.
--   faction 14 INFERRED: 14 = Ashen Acolyte 260422 next to it. Model info: INFERRED from display 1832 (same model 6837, 0.306/1.5) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260818,0,0,'Frezzlie Popwhiz',NULL,'Newly Promoted Overseer of Slime Experiments',NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260818);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260818,0,0,0,0,0,1.4,1,1,1,0,0,0,0,260818,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260818 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260818,0,142673,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260818);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 142673,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=142673);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260818,58,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260818);
--   1 spawn(s) of 5 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701123,260818,1,0,0,'0',0,0,0,-1,0,0,4635.35,-2398.91,1165.85,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701123); -- Wowhead 2482 42.5/72.1, own cr 260422 13 yd: z 1165.79

-- 263315 Ombassa (quests 95986, 96105). Wowhead Forever: level 41-41, elite, type beast (1), family 2, react A/H [-1, -1], 9 pins (Riverglades 9), display 4424 (EG Link the same).
--   ForeverDB: seen in Forever, spot 2548 58.8/52.0, 2548 58.9/54.6, 2548 59.4/50.0. EG Link: unit class 1, HealthModifier 3.2, build 71139.
--   faction 16 INFERRED: 16 = the Wildplains beasts 259054/259055 around it. Model info: creature_model_info 4424 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 263315,0,0,'Ombassa',NULL,NULL,NULL,NULL,0,0,16,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,2,0,1,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=263315);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 263315,0,0,0,0,0,3.2,1,1,1,0,0,0,0,263315,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=263315 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 263315,0,4424,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=263315);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 263315,41,41 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=263315);
--   1 spawn(s) of 9 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701124,263315,0,0,0,'0',0,0,0,-1,0,0,-8193.27,-4782.27,47.42,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701124); -- Wowhead 2548 59.6/53.4

-- 269213 Hailspite (quests 97490). Wowhead Forever: level 60-60, elite, type giant (5), react A/H [-1, -1], 10 pins (Winterspring 10), display 10317 (EG Link the same).
--   ForeverDB: seen in Forever, spot 1452 60.3/39.0, 1452 60.4/37.7, 1452 63.0/40.7, 1452 63.4/56.2. EG Link: unit class 1, HealthModifier 7.0, build 71037.
--   faction 778 INFERRED: 778 = Frostmaul giants (Winterspring giants). Model info: creature_model_info 10317 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 269213,0,0,'Hailspite',NULL,NULL,NULL,NULL,0,0,778,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,5,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=269213);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 269213,0,0,0,0,0,7,1,1,1,0,0,0,0,269213,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=269213 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 269213,0,10317,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=269213);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 269213,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=269213);
--   1 spawn(s) of 10 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701125,269213,1,0,0,'0',0,0,0,-1,0,0,5854.27,-5059.47,901.76,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701125); -- Wowhead 1452 66.8/56.6

-- 270772 Witch Doctor Ti'ik (quests 98203). Wowhead Forever: level 49-49, normal, type humanoid (7), react A/H [-1, -1], 5 pins (The Hinterlands 5), display 146443 (EG Link the same).
--   ForeverDB: seen in Forever, spot None. EG Link: unit class 8, HealthModifier 2.5, build 71091.
--   faction 654 INFERRED: 654 = Witherbark trolls 2653 next to him. Model info: INFERRED from display 1976 (same model 7778, 0.306/1.5) times scale 1/1.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 270772,0,0,'Witch Doctor Ti''ik',NULL,NULL,NULL,NULL,0,0,654,0,1,1.14286,1,0,0,2000,2000,1,1,8,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=270772);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 270772,0,0,0,0,0,2.5,1,1,1,0,0,0,0,270772,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=270772 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 270772,0,146443,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=270772);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 146443,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=146443);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 270772,49,49 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=270772);
--   1 spawn(s) of 5 pins:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701126,270772,0,0,0,'0',0,0,0,-1,0,0,-219.63,-2529.80,135.00,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47701126); -- Wowhead 1425 24.8/65.7

-- ======================================================== gameobjects
-- 668515 Diplomatic Satchel (quest 86615). Wowhead Forever: type 3, display 128615, 1 pins, contains 279171 494/494. ForeverDB: seen in Forever, spot 1425 13.5/42.6.
--   template from EG Link build 70959: lock 43 (Lock.db2), loot id 142577, size 1.0, quest items [279171].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 668515,3,128615,'Diplomatic Satchel','','','',1,43,142577,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,70959 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=668515);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 668515,0,279171,70959 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=668515 AND `Idx`=0);
--   1 spawn(s) of 1 pins:
--   height: INFERRED 131.57 = the Aerie Peak inn floor (Innkeeper Thulfram 7744 131.56, chairs 131.55-131.57 within 10-25 yd); the terrain above it is 204.02 and the hall has floors at 104/114/121/131: CHECK IN GAME
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701000,668515,0,0,0,'0',0,0,0,-1,373.27,-2094.75,131.57,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701000); -- Wowhead 1425 13.5/42.6, own go 180405 7 yd: z 132.37

-- 669115 Lost Gryphon Egg (quest 86620). Wowhead Forever: type 3, display 124000, 28 pins, contains 279229 3250/3250. ForeverDB: seen in Forever, spot 1425 13.2/51.4, 1425 14.5/49.5, 1425 15.2/54.7, 1425 18.3/47.2.
--   template from EG Link build 71139: lock 43 (Lock.db2), loot id 142637, size 0.75, quest items [279229].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 669115,3,124000,'Lost Gryphon Egg','','','',0.75,43,142637,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=669115);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 669115,0,279229,71139 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=669115 AND `Idx`=0);
--   12 spawn(s) of 28 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701001,669115,0,0,0,'0',0,0,0,-1,147.40,-2044.70,118.76,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701001); -- Wowhead 1425 12.2/51.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701002,669115,0,0,0,'0',0,0,0,-1,257.77,-2433.55,137.95,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701002); -- Wowhead 1425 22.3/47.1
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701003,669115,0,0,0,'0',0,0,0,-1,16.50,-2237.20,113.84,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701003); -- Wowhead 1425 17.2/56.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701004,669115,0,0,0,'0',0,0,0,-1,88.37,-2402.75,125.19,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701004); -- Wowhead 1425 21.5/53.7, own go 153239 11 yd: z 124.50
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701005,669115,0,0,0,'0',0,0,0,-1,203.87,-2283.40,103.71,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701005); -- Wowhead 1425 18.4/49.2, own cr 2923 8 yd: z 104.43
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701006,669115,0,0,0,'0',0,0,0,-1,206.43,-2160.20,107.45,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701006); -- Wowhead 1425 15.2/49.1, own cr 2657 3 yd: z 107.34
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701007,669115,0,0,0,'0',0,0,0,-1,119.17,-2241.05,100.02,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701007); -- Wowhead 1425 17.3/52.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701008,669115,0,0,0,'0',0,0,0,-1,62.70,-2160.20,106.13,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701008); -- Wowhead 1425 15.2/54.7, own cr 2923 14 yd: z 103.98
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701009,669115,0,0,0,'0',0,0,0,-1,144.83,-2117.85,101.63,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701009); -- Wowhead 1425 14.1/51.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701010,669115,0,0,0,'0',0,0,0,-1,255.20,-2306.50,112.53,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701010); -- Wowhead 1425 19.0/47.2, own cr 2923 10 yd: z 112.64
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701011,669115,0,0,0,'0',0,0,0,-1,244.93,-2379.65,121.49,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701011); -- Wowhead 1425 20.9/47.6
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701012,669115,0,0,0,'0',0,0,0,-1,72.97,-2214.10,102.11,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701012); -- Wowhead 1425 16.6/54.3, own cr 2923 14 yd: z 105.64

-- 672518 Damaged Blue Crystal (quest 87492). Wowhead Forever: type 3, display 2971, 1 pins, contains 280417 716/716. ForeverDB: seen in Forever, spot 1449 66.2/75.1.
--   template from EG Link build 71037: lock 43 (Lock.db2), loot id 142905, size 1.0, quest items [280417].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 672518,3,2971,'Damaged Blue Crystal','','','',1,43,142905,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,166471,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=672518);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 672518,0,280417,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=672518 AND `Idx`=0);
--   1 spawn(s) of 1 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701013,672518,1,0,0,'0',0,0,0,-1,-7821.60,-1919.77,-273.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701013); -- Wowhead 1449 66.3/75.2

-- 556367 Loose Sand (quest 91568). Wowhead Forever: type 3, display 108639, 50 pins, contains 246684 1652/1652. ForeverDB: seen in Forever, spot 1447 44.1/56.3, 1447 44.3/52.9, 1447 44.8/48.8, 1447 44.8/61.9.
--   template from EG Link build 71037: lock 4125 (Lock.db2), loot id 134143, size 0.5, quest items [246684].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 556367,3,108639,'Loose Sand','','','',0.5,4125,134143,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=556367);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 556367,0,246684,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=556367 AND `Idx`=0);
--   15 spawn(s) of 50 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701014,556367,1,0,0,'0',0,0,0,-1,3441.40,-5513.32,22.12,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701014); -- Wowhead 1447 44.1/56.2, own cr 6195 3 yd: z 22.68
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701015,556367,1,0,0,'0',0,0,0,-1,3908.02,-5645.16,22.51,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701015); -- Wowhead 1447 46.7/42.4, own go 179497 13 yd: z 23.75
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701016,556367,1,0,0,'0',0,0,0,-1,3154.00,-5777.00,10.15,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701016); -- Wowhead 1447 49.3/64.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701017,556367,1,0,0,'0',0,0,0,-1,3644.28,-5690.80,7.39,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701017); -- Wowhead 1447 47.6/50.2
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701018,556367,1,0,0,'0',0,0,0,-1,3350.11,-5690.80,7.94,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701018); -- Wowhead 1447 47.6/58.9, own cr 6195 3 yd: z 8.26
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701019,556367,1,0,0,'0',0,0,0,-1,3252.05,-5543.75,38.31,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701019); -- Wowhead 1447 44.7/61.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701020,556367,1,0,0,'0',0,0,0,-1,3745.72,-5553.89,16.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701020); -- Wowhead 1447 44.9/47.2
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701021,556367,1,0,0,'0',0,0,0,-1,3830.25,-5756.72,15.60,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701021); -- Wowhead 1447 48.9/44.7, own cr 6195 13 yd: z 10.22 CHECK
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701022,556367,1,0,0,'0',0,0,0,-1,3519.17,-5741.51,3.79,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701022); -- Wowhead 1447 48.6/53.9, own cr 16356 7 yd: z 4.13
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701023,556367,1,0,0,'0',0,0,0,-1,3552.99,-5528.53,20.93,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701023); -- Wowhead 1447 44.4/52.9
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701024,556367,1,0,0,'0',0,0,0,-1,3478.60,-5609.67,9.57,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701024); -- Wowhead 1447 46.0/55.1, own cr 6195 7 yd: z 9.45
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701025,556367,1,0,0,'0',0,0,0,-1,3225.00,-5640.09,20.50,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701025); -- Wowhead 1447 46.6/62.6
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701026,556367,1,0,0,'0',0,0,0,-1,3623.99,-5594.45,13.06,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701026); -- Wowhead 1447 45.7/50.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701027,556367,1,0,0,'0',0,0,0,-1,3745.72,-5711.08,4.96,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701027); -- Wowhead 1447 48.0/47.2, own cr 6195 17 yd: z 5.77
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701028,556367,1,0,0,'0',0,0,0,-1,3816.72,-5655.30,9.57,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701028); -- Wowhead 1447 46.9/45.1

-- 562377 Untainted Soil (quest 91754). Wowhead Forever: type 3, display 109815, 53 pins, contains 247889 2665/2665. ForeverDB: seen in Forever, spot 2482 61.2/79.4, 2482 51.6/88.5, 2482 51.9/85.9, 2482 54.2/88.8.
--   template from EG Link build 71091: lock 43 (Lock.db2), loot id 134456, size 0.75, quest items [247889].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 562377,3,109815,'Untainted Soil','','','',0.75,43,134456,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,151327,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=562377);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 562377,0,247889,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=562377 AND `Idx`=0);
--   12 spawn(s) of 53 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701029,562377,1,0,0,'0',0,0,0,-1,4255.76,-2711.47,1108.36,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701029); -- Wowhead 2482 51.5/88.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701030,562377,1,0,0,'0',0,0,0,-1,4406.21,-3426.89,1016.90,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701030); -- Wowhead 2482 72.1/82.0
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701031,562377,1,0,0,'0',0,0,0,-1,4373.80,-3058.76,1044.55,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701031); -- Wowhead 2482 61.5/83.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701032,562377,1,0,0,'0',0,0,0,-1,4209.47,-2912.90,1094.74,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701032); -- Wowhead 2482 57.3/90.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701033,562377,1,0,0,'0',0,0,0,-1,4489.53,-3221.99,1022.87,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701033); -- Wowhead 2482 66.2/78.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701034,562377,1,0,0,'0',0,0,0,-1,4399.26,-2874.70,1081.34,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701034); -- Wowhead 2482 56.2/82.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701035,562377,1,0,0,'0',0,0,0,-1,4357.60,-3221.99,1047.84,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701035); -- Wowhead 2482 66.2/84.1, own cr 249476 10 yd: z 1051.35
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701036,562377,1,0,0,'0',0,0,0,-1,4394.64,-3319.23,1026.73,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701036); -- Wowhead 2482 69.0/82.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701037,562377,1,0,0,'0',0,0,0,-1,4232.61,-2808.71,1109.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701037); -- Wowhead 2482 54.3/89.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701038,562377,1,0,0,'0',0,0,0,-1,4466.39,-3124.75,1036.81,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701038); -- Wowhead 2482 63.4/79.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701039,562377,1,0,0,'0',0,0,0,-1,4302.05,-2992.78,1064.99,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701039); -- Wowhead 2482 59.6/86.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701040,562377,1,0,0,'0',0,0,0,-1,4396.95,-2964.99,1033.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701040); -- Wowhead 2482 58.8/82.4, own go 626685 15 yd: z 1035.55

-- 571603 Tangle of Wire (quest 92011). Wowhead Forever: type 3, display 112418, 28 pins, contains 250775 1289/1289. ForeverDB: seen in Forever, spot 2482 49.4/36.8, 2482 49.4/32.3, 2482 51.0/39.8, 2482 52.6/31.4.
--   template from EG Link build 71091: lock 57 (Lock.db2), loot id 139854, size 0.5, quest items [250775].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 571603,3,112418,'Tangle of Wire','','','',0.5,57,139854,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5121,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=571603);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 571603,0,250775,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=571603 AND `Idx`=0);
--   10 spawn(s) of 28 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701041,571603,1,0,0,'0',0,0,0,-1,5463.97,-2610.75,1482.77,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701041); -- Wowhead 2482 48.6/36.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701042,571603,1,0,0,'0',0,0,0,-1,5408.42,-3152.53,1580.73,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701042); -- Wowhead 2482 64.2/38.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701043,571603,1,0,0,'0',0,0,0,-1,5278.81,-2895.53,1529.59,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701043); -- Wowhead 2482 56.8/44.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701044,571603,1,0,0,'0',0,0,0,-1,5623.68,-2798.29,1510.92,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701044); -- Wowhead 2482 54.0/29.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701045,571603,1,0,0,'0',0,0,0,-1,5505.63,-2923.32,1538.42,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701045); -- Wowhead 2482 57.6/34.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701046,571603,1,0,0,'0',0,0,0,-1,5271.86,-3076.13,1575.11,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701046); -- Wowhead 2482 62.0/44.6
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701047,571603,1,0,0,'0',0,0,0,-1,5605.16,-2655.90,1494.97,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701047); -- Wowhead 2482 49.9/30.2
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701048,571603,1,0,0,'0',0,0,0,-1,5299.64,-2780.93,1510.37,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701048); -- Wowhead 2482 53.5/43.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701049,571603,1,0,0,'0',0,0,0,-1,5385.28,-2694.10,1485.77,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701049); -- Wowhead 2482 51.0/39.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701050,571603,1,0,0,'0',0,0,0,-1,5519.52,-2767.04,1499.27,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701050); -- Wowhead 2482 53.1/33.9, own go 656604 2 yd: z 1499.50

-- 572028 Calcified Excrement (quest 92011). Wowhead Forever: type 3, display 112461, 30 pins, contains 269244 1334/1334. ForeverDB: seen in Forever, spot 2482 46.6/34.5, 2482 49.0/44.0, 2482 52.0/47.6, 2482 55.7/28.1.
--   template from EG Link build 71091: lock 57 (Lock.db2), loot id 135235, size 0.35, quest items [269244].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 572028,3,112461,'Calcified Excrement','','','',0.35,57,135235,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5121,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=572028);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 572028,0,269244,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=572028 AND `Idx`=0);
--   10 spawn(s) of 30 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701051,572028,1,0,0,'0',0,0,0,-1,5507.95,-2541.30,1499.00,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701051); -- Wowhead 2482 46.6/34.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701052,572028,1,0,0,'0',0,0,0,-1,5204.74,-3069.18,1576.57,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701052); -- Wowhead 2482 61.8/47.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701053,572028,1,0,0,'0',0,0,0,-1,5690.80,-2989.30,1551.13,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701053); -- Wowhead 2482 59.5/26.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701054,572028,1,0,0,'0',0,0,0,-1,5207.05,-2721.89,1543.88,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701054); -- Wowhead 2482 51.8/47.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701055,572028,1,0,0,'0',0,0,0,-1,5392.22,-3027.50,1570.85,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701055); -- Wowhead 2482 60.6/39.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701056,572028,1,0,0,'0',0,0,0,-1,5227.88,-2888.59,1547.97,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701056); -- Wowhead 2482 56.6/46.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701057,572028,1,0,0,'0',0,0,0,-1,5575.07,-3065.71,1561.53,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701057); -- Wowhead 2482 61.7/31.5, own cr 267439 12 yd: z 1559.48
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701058,572028,1,0,0,'0',0,0,0,-1,5656.08,-2857.33,1533.01,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701058); -- Wowhead 2482 55.7/28.0
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701059,572028,1,0,0,'0',0,0,0,-1,5288.06,-2624.65,1500.86,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701059); -- Wowhead 2482 49.0/43.9
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701060,572028,1,0,0,'0',0,0,0,-1,5373.70,-3131.69,1585.87,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701060); -- Wowhead 2482 63.6/40.2

-- 638767 Rusting Metal Chunk (quest 92011). Wowhead Forever: type 3, display 122976, 14 pins, contains 269246 366/366. ForeverDB: seen in Forever, spot 2482 49.6/40.8, 2482 48.2/31.3, 2482 49.2/35.4, 2482 51.2/30.3.
--   template from EG Link build 71091: lock 57 (Lock.db2), loot id 139855, size 1.0, quest items [269246].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 638767,3,122976,'Rusting Metal Chunk','','','',1,57,139855,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5121,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=638767);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 638767,0,269246,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=638767 AND `Idx`=0);
--   6 spawn(s) of 14 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701061,638767,1,0,0,'0',0,0,0,-1,5577.39,-2596.86,1488.41,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701061); -- Wowhead 2482 48.2/31.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701062,638767,1,0,0,'0',0,0,0,-1,5371.39,-2912.90,1532.44,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701062); -- Wowhead 2482 57.3/40.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701063,638767,1,0,0,'0',0,0,0,-1,5343.61,-2628.12,1487.41,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701063); -- Wowhead 2482 49.1/41.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701064,638767,1,0,0,'0',0,0,0,-1,5533.41,-2801.76,1500.10,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701064); -- Wowhead 2482 54.1/33.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701065,638767,1,0,0,'0',0,0,0,-1,5505.63,-2937.21,1537.56,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701065); -- Wowhead 2482 58.0/34.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701066,638767,1,0,0,'0',0,0,0,-1,5602.85,-2701.05,1497.99,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701066); -- Wowhead 2482 51.2/30.3

-- 572022 Tarnished Shield Dome (quest 92011). Wowhead Forever: type 3, display 112460, 18 pins, contains 269246 924/924. ForeverDB: seen in Forever, spot 2482 58.2/37.9, 2482 49.4/35.8, 2482 49.6/31.8, 2482 51.7/30.6.
--   template from EG Link build 71091: lock 57 (Lock.db2), loot id 139855, size 1.0, quest items [269246].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 572022,3,112460,'Tarnished Shield Dome','','','',1,57,139855,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5121,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=572022);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 572022,0,269246,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=572022 AND `Idx`=0);
--   8 spawn(s) of 18 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701067,572022,1,0,0,'0',0,0,0,-1,5570.44,-2638.54,1484.89,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701067); -- Wowhead 2482 49.4/31.7, own go 656604 3 yd: z 1485.43
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701068,572022,1,0,0,'0',0,0,0,-1,5540.35,-3051.81,1561.57,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701068); -- Wowhead 2482 61.3/33.0, own cr 267439 18 yd: z 1548.47 CHECK
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701069,572022,1,0,0,'0',0,0,0,-1,5292.69,-2864.28,1528.33,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701069); -- Wowhead 2482 55.9/43.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701070,572022,1,0,0,'0',0,0,0,-1,5420.00,-2787.87,1504.99,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701070); -- Wowhead 2482 53.7/38.2
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701071,572022,1,0,0,'0',0,0,0,-1,5653.77,-2964.99,1547.74,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701071); -- Wowhead 2482 58.8/28.1
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701072,572022,1,0,0,'0',0,0,0,-1,5426.94,-2964.99,1549.84,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701072); -- Wowhead 2482 58.8/37.9
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701073,572022,1,0,0,'0',0,0,0,-1,5512.58,-2767.04,1499.79,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701073); -- Wowhead 2482 53.1/34.2, own go 656604 5 yd: z 1499.50
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701074,572022,1,0,0,'0',0,0,0,-1,5477.86,-2642.01,1480.73,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701074); -- Wowhead 2482 49.5/35.7, own go 656604 11 yd: z 1481.30

-- 650227 Azgalor's Remains (quest 92335). Wowhead Forever: type 3, display 4173, 4 pins, contains 253239 259/259. ForeverDB: seen in Forever, spot 2482 49.4/34.5.
--   template from EG Link build 71091: lock 43 (Lock.db2), loot id 135888, size 6.0, quest items [253239].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 650227,3,4173,'Azgalor''s Remains','','','',6,43,135888,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=650227);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 650227,0,253239,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=650227 AND `Idx`=0);
--   1 spawn(s) of 4 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701075,650227,1,0,0,'0',0,0,0,-1,5505.63,-2642.01,1480.21,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701075); -- Wowhead 2482 49.5/34.5

-- 650219 The Jewel of the Horizon (quest 92500). Wowhead Forever: type 3, display 124707, 2 pins, contains 272974 275/275. ForeverDB: seen in Forever, spot 2482 47.8/59.5.
--   template from EG Link build 71091: lock 4506 (Lock.db2), loot id 140741, size 1.0, quest items [272974].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 650219,3,124707,'The Jewel of the Horizon','','','',1,4506,140741,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=650219);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 650219,0,272974,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=650219 AND `Idx`=0);
--   1 spawn(s) of 2 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701076,650219,1,0,0,'0',0,0,0,-1,4929.30,-2579.50,1428.70,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701076); -- Wowhead 2482 47.7/59.4

-- 617435 Thorn Bush (quest 93407). Wowhead Forever: type 3, display 122827, 32 pins, contains 263227 2963/2963. ForeverDB: seen in Forever, spot 2482 73.4/36.7, 2482 71.8/38.6, 2482 72.1/42.3, 2482 74.0/39.9.
--   template from EG Link build 71091: lock 43 (Lock.db2), loot id 137750, size 1.0, quest items [263227].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 617435,3,122827,'Thorn Bush','','','',1,43,137750,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=617435);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 617435,0,263227,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=617435 AND `Idx`=0);
--   20 spawn(s) of 32 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701077,617435,1,0,0,'0',0,0,0,-1,5408.42,-3419.94,1566.35,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701077); -- Wowhead 2482 71.9/38.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701078,617435,1,0,0,'0',0,0,0,-1,5463.97,-3683.89,1591.26,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701078); -- Wowhead 2482 79.5/36.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701079,617435,1,0,0,'0',0,0,0,-1,5251.03,-3499.82,1594.09,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701079); -- Wowhead 2482 74.2/45.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701080,617435,1,0,0,'0',0,0,0,-1,5348.24,-3600.54,1561.61,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701080); -- Wowhead 2482 77.1/41.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701081,617435,1,0,0,'0',0,0,0,-1,5385.28,-3517.19,1560.20,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701081); -- Wowhead 2482 74.7/39.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701082,617435,1,0,0,'0',0,0,0,-1,5320.47,-3426.89,1568.96,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701082); -- Wowhead 2482 72.1/42.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701083,617435,1,0,0,'0',0,0,0,-1,5450.08,-3607.48,1561.01,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701083); -- Wowhead 2482 77.3/36.9
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701084,617435,1,0,0,'0',0,0,0,-1,5399.16,-3576.23,1562.93,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701084); -- Wowhead 2482 76.4/39.1
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701085,617435,1,0,0,'0',0,0,0,-1,5267.23,-3437.31,1569.53,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701085); -- Wowhead 2482 72.4/44.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701086,617435,1,0,0,'0',0,0,0,-1,5299.64,-3485.93,1576.20,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701086); -- Wowhead 2482 73.8/43.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701087,617435,1,0,0,'0',0,0,0,-1,5438.51,-3454.67,1560.67,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701087); -- Wowhead 2482 72.9/37.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701088,617435,1,0,0,'0',0,0,0,-1,5366.76,-3475.51,1567.83,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701088); -- Wowhead 2482 73.5/40.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701089,617435,1,0,0,'0',0,0,0,-1,5359.82,-3555.39,1572.42,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701089); -- Wowhead 2482 75.8/40.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701090,617435,1,0,0,'0',0,0,0,-1,5369.07,-3635.26,1561.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701090); -- Wowhead 2482 78.1/40.4, own cr 249551 18 yd: z 1557.73
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701091,617435,1,0,0,'0',0,0,0,-1,5278.81,-3465.09,1572.26,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701091); -- Wowhead 2482 73.2/44.3
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701092,617435,1,0,0,'0',0,0,0,-1,5440.83,-3426.89,1562.84,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701092); -- Wowhead 2482 72.1/37.3, own cr 249493 4 yd: z 1562.35
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701093,617435,1,0,0,'0',0,0,0,-1,5276.49,-3510.24,1593.29,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701093); -- Wowhead 2482 74.5/44.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701094,617435,1,0,0,'0',0,0,0,-1,5357.50,-3451.20,1569.83,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701094); -- Wowhead 2482 72.8/40.9, own cr 275174 18 yd: z 1571.69
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701095,617435,1,0,0,'0',0,0,0,-1,5336.67,-3565.81,1577.01,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701095); -- Wowhead 2482 76.1/41.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701096,617435,1,0,0,'0',0,0,0,-1,5288.06,-3433.84,1570.26,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701096); -- Wowhead 2482 72.3/43.9

-- 625779 Track (quest 94615). Wowhead Forever: type 3, display 120800, 3 pins, contains 267223 1121/1121. ForeverDB: no record (Wowhead Forever only).
--   template exists (type 3, loot id 139105).
--   3 spawn(s) of 3 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701097,625779,0,0,0,'0',0,0,0,-1,-8982.20,-4525.22,26.53,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701097); -- Wowhead 2548 54.3/77.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701098,625779,0,0,0,'0',0,0,0,-1,-9004.83,-4549.47,26.52,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701098); -- Wowhead 2548 54.8/78.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701099,625779,0,0,0,'0',0,0,0,-1,-8988.67,-4549.47,26.34,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701099); -- Wowhead 2548 54.8/78.0

-- 656405 Anastasia's Stash (quest 96785). Wowhead Forever: type 3, display 41, 2 pins, contains 275709 112/112. ForeverDB: seen in Forever, spot 1417 29.5/65.0.
--   no EG Link record: type 3 and display from Wowhead; lock 43, Data20 4097 INFERRED from the EG Link rows of the other
--   single-item Forever quest chests (e.g. 668515); loot id = entry INFERRED; size 1 INFERRED; quest item from Wowhead contains.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 656405,3,41,'Anastasia''s Stash','','','',1,43,656405,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=656405);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 656405,0,275709,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=656405 AND `Idx`=0);
--   1 spawn(s) of 2 pins:
--   height: INFERRED 86.58 = our Syndicate spawn 2588 1 yd away (terrain 80.63, Stromgarde ruins)
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701100,656405,0,0,0,'0',0,0,0,-1,-1693.33,-1925.07,86.58,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701100); -- Wowhead 1417 29.4/65.0, own cr 2588 1 yd: z 86.58

-- 577731 Horde Flag (quest 91794). Wowhead Forever: type 3, display 5111, 4 pins, contains 253249 182/182. ForeverDB: seen in Forever, spot 2482 49.7/37.1, 2482 49.8/31.7, 2482 53.1/33.8, 2482 59.4/41.0.
--   template from EG Link build 71091: lock 93 (Lock.db2), loot id 135895, size 0.5, quest items [253249].
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 577731,3,5111,'Horde Flag','','','',0.5,93,135895,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,4105,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=577731);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 577731,0,253249,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=577731 AND `Idx`=0);
--   4 spawn(s) of 4 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701101,577731,1,0,0,'0',0,0,0,-1,5445.46,-2648.96,1485.39,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701101); -- Wowhead 2482 49.7/37.1, own go 656604 11 yd: z 1485.71
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701102,577731,1,0,0,'0',0,0,0,-1,5359.82,-2982.36,1541.56,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701102); -- Wowhead 2482 59.3/40.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701103,577731,1,0,0,'0',0,0,0,-1,5524.15,-2767.04,1498.80,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701103); -- Wowhead 2482 53.1/33.7, own go 656604 7 yd: z 1499.50
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47701104,577731,1,0,0,'0',0,0,0,-1,5568.13,-2652.43,1485.18,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47701104); -- Wowhead 2482 49.8/31.8, own go 656604 11 yd: z 1485.43

-- ======================================================== loot (quest items only, QuestRequired 1)
DELETE FROM `creature_loot_template` WHERE `Entry`=213795 AND `ItemType`=0 AND `Item`=211293;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (213795,0,211293,92.58,1,1,0,1,1,'quest 78830, Wowhead Forever 362/391 (npc page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=8956 AND `ItemType`=0 AND `Item`=277958;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (8956,0,277958,37.71,1,1,0,1,1,'quest 86577, Wowhead Forever 1791/4750 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=8957 AND `ItemType`=0 AND `Item`=277958;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (8957,0,277958,15.03,1,1,0,1,1,'quest 86577, Wowhead Forever 414/2754 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=8958 AND `ItemType`=0 AND `Item`=277958;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (8958,0,277958,22.9,1,1,0,1,1,'quest 86577, Wowhead Forever 1022/4463 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142577 AND `ItemType`=0 AND `Item`=279171;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142577,0,279171,100,1,1,0,1,1,'668515 Diplomatic Satchel - quest 86615, Wowhead Forever 494/494 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142637 AND `ItemType`=0 AND `Item`=279229;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142637,0,279229,100,1,1,0,1,1,'669115 Lost Gryphon Egg - quest 86620, Wowhead Forever 3250/3250 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=142905 AND `ItemType`=0 AND `Item`=280417;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (142905,0,280417,100,1,1,0,1,1,'672518 Damaged Blue Crystal - quest 87492, Wowhead Forever 716/716 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=239939 AND `ItemType`=0 AND `Item`=280610;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (239939,0,280610,61.4,1,1,0,1,1,'quest 88809, Wowhead Forever 140/228 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=236028 AND `ItemType`=0 AND `Item`=238503;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (236028,0,238503,64.13,1,1,0,1,1,'quest 89013, Wowhead Forever 1289/2010 (npc page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=239971 AND `ItemType`=0 AND `Item`=238385;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (239971,0,238385,87.6,1,1,0,1,1,'quest 89037, Wowhead Forever 106/121 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249237 AND `ItemType`=0 AND `Item`=273322;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249237,0,273322,70.11,1,1,0,1,1,'quest 90865, Wowhead Forever 1377/1964 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=247015 AND `ItemType`=0 AND `Item`=246780;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (247015,0,246780,100,1,1,0,1,1,'quest 91548, INFERRED 100 % (only this npc gives it; Wowhead 38/38 < 50 samples)');
DELETE FROM `creature_loot_template` WHERE `Entry`=247470 AND `ItemType`=0 AND `Item`=246684;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (247470,0,246684,41.85,1,1,0,1,1,'quest 91568, Wowhead Forever 308/736 (npc page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=134143 AND `ItemType`=0 AND `Item`=246684;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (134143,0,246684,100,1,1,0,1,1,'556367 Loose Sand - quest 91568, Wowhead Forever 1652/1652 (object page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=246920 AND `ItemType`=0 AND `Item`=246680;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (246920,0,246680,14.9,1,1,0,1,1,'quest 91569, Wowhead Forever 166/1114 (npc page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=247972 AND `ItemType`=0 AND `Item`=246938;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (247972,0,246938,96.4,1,1,0,1,1,'quest 91685, Wowhead Forever 107/111 (npc page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=259874 AND `ItemType`=0 AND `Item`=272936;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (259874,0,272936,34.31,1,1,0,1,1,'quest 91698, Wowhead Forever 94/274 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=134456 AND `ItemType`=0 AND `Item`=247889;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (134456,0,247889,100,1,1,0,1,1,'562377 Untainted Soil - quest 91754, Wowhead Forever 2665/2665 (object page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=248395 AND `ItemType`=0 AND `Item`=247892;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (248395,0,247892,57.61,1,1,0,1,1,'quest 91755, Wowhead Forever 4170/7238 (npc page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=135895 AND `ItemType`=0 AND `Item`=253249;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (135895,0,253249,100,1,1,0,1,1,'577731 Horde Flag - quest 91794, Wowhead Forever 182/182 (object page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249229 AND `ItemType`=0 AND `Item`=274949;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249229,0,274949,9,1,1,0,1,1,'quest 91794, Wowhead Forever 368/4088 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260826 AND `ItemType`=0 AND `Item`=268998;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260826,0,268998,56.02,1,1,0,1,1,'quest 91883, Wowhead Forever 298/532 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249051 AND `ItemType`=0 AND `Item`=282028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249051,0,282028,100,1,1,0,1,1,'quest 91923, Wowhead Forever 355/355 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139854 AND `ItemType`=0 AND `Item`=250775;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139854,0,250775,100,1,1,0,1,1,'571603 Tangle of Wire - quest 92011, Wowhead Forever 1289/1289 (object page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=135235 AND `ItemType`=0 AND `Item`=269244;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (135235,0,269244,100,1,1,0,1,1,'572028 Calcified Excrement - quest 92011, Wowhead Forever 1334/1334 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139855 AND `ItemType`=0 AND `Item`=269246;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139855,0,269246,100,1,1,0,1,1,'638767 Rusting Metal Chunk - quest 92011, Wowhead Forever 366/366 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139855 AND `ItemType`=0 AND `Item`=269246;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139855,0,269246,100,1,1,0,1,1,'572022 Tarnished Shield Dome - quest 92011, Wowhead Forever 924/924 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249491 AND `ItemType`=0 AND `Item`=274287;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249491,0,274287,43.07,1,1,0,1,1,'quest 92017, Wowhead Forever 839/1948 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249490 AND `ItemType`=0 AND `Item`=274288;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249490,0,274288,46.14,1,1,0,1,1,'quest 92017, Wowhead Forever 604/1309 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249220 AND `ItemType`=0 AND `Item`=268997;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249220,0,268997,53.53,1,1,0,1,1,'quest 92147, Wowhead Forever 1190/2223 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249221 AND `ItemType`=0 AND `Item`=268997;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249221,0,268997,56.37,1,1,0,1,1,'quest 92147, Wowhead Forever 1394/2473 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249222 AND `ItemType`=0 AND `Item`=268997;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249222,0,268997,54.75,1,1,0,1,1,'quest 92147, Wowhead Forever 490/895 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249223 AND `ItemType`=0 AND `Item`=268997;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249223,0,268997,72.93,1,1,0,1,1,'quest 92147, Wowhead Forever 264/362 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260826 AND `ItemType`=0 AND `Item`=268997;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260826,0,268997,46.05,1,1,0,1,1,'quest 92147, Wowhead Forever 245/532 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249228 AND `ItemType`=0 AND `Item`=272973;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249228,0,272973,3.01,1,1,0,1,1,'quest 92317, Wowhead Forever 143/4758 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249247 AND `ItemType`=0 AND `Item`=272973;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249247,0,272973,3.35,1,1,0,1,1,'quest 92317, Wowhead Forever 78/2327 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=135888 AND `ItemType`=0 AND `Item`=253239;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (135888,0,253239,100,1,1,0,1,1,'650227 Azgalor''s Remains - quest 92335, Wowhead Forever 259/259 (object page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=251199 AND `ItemType`=0 AND `Item`=251781;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (251199,0,251781,94.52,1,1,0,1,1,'quest 92446, Wowhead Forever 138/146 (npc page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=140741 AND `ItemType`=0 AND `Item`=272974;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (140741,0,272974,100,1,1,0,1,1,'650219 The Jewel of the Horizon - quest 92500, Wowhead Forever 275/275 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=249551 AND `ItemType`=0 AND `Item`=273832;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249551,0,273832,8.7,1,1,0,1,1,'quest 92533, Wowhead Forever 177/2034 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=275174 AND `ItemType`=0 AND `Item`=273828;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (275174,0,273828,18.18,1,1,0,1,1,'quest 92533, Wowhead Forever 10/55 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260148 AND `ItemType`=0 AND `Item`=268573;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260148,0,268573,91.29,1,1,0,1,1,'quest 92591, Wowhead Forever 262/287 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=222286 AND `ItemType`=0 AND `Item`=254877;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (222286,0,254877,84.31,1,1,0,1,1,'quest 92878, Wowhead Forever 317/376 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=7458 AND `ItemType`=0 AND `Item`=258323;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (7458,0,258323,9.67,1,1,0,1,1,'quest 93406, Wowhead Forever 753/7785 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=137750 AND `ItemType`=0 AND `Item`=263227;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (137750,0,263227,100,1,1,0,1,1,'617435 Thorn Bush - quest 93407, Wowhead Forever 2963/2963 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=255669 AND `ItemType`=0 AND `Item`=260237;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (255669,0,260237,100,1,1,0,1,1,'quest 93604, INFERRED 100 % (only this npc gives it; Wowhead 27/31 < 50 samples)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=139105 AND `ItemType`=0 AND `Item`=267223;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (139105,0,267223,100,1,1,0,1,1,'625779 Track - quest 94615, Wowhead Forever 1121/1121 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260444 AND `ItemType`=0 AND `Item`=273291;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260444,0,273291,70.08,1,1,0,1,1,'quest 95378, Wowhead Forever 253/361 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260443 AND `ItemType`=0 AND `Item`=273292;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260443,0,273292,67.24,1,1,0,1,1,'quest 95378, Wowhead Forever 273/406 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=260818 AND `ItemType`=0 AND `Item`=273290;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260818,0,273290,76.38,1,1,0,1,1,'quest 95378, Wowhead Forever 249/326 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=263315 AND `ItemType`=0 AND `Item`=281052;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (263315,0,281052,99.83,1,1,0,1,1,'quest 95986, Wowhead Forever 1712/1715 (item page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=656405 AND `ItemType`=0 AND `Item`=275709;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (656405,0,275709,100,1,1,0,1,1,'656405 Anastasia''s Stash - quest 96785, Wowhead Forever 112/112 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=269213 AND `ItemType`=0 AND `Item`=278091;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (269213,0,278091,92.96,1,1,0,1,1,'quest 97490, Wowhead Forever 132/142 (item page)');
DELETE FROM `creature_loot_template` WHERE `Entry`=270772 AND `ItemType`=0 AND `Item`=279913;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (270772,0,279913,99.57,1,1,0,1,1,'quest 98203, Wowhead Forever 232/233 (item page)');
-- existing spawned npcs that had LootID 0 (249229/249247 already had loot rows keyed by their entry that never dropped):
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (7458,8956,8957,8958,249228,249229,249247,249490,249551,275174);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: quest givers, enders, objective npcs and objects that had no template or no spawn,
-- so the quests of 2026_11_28_21 could not be added, plus their quest item drops. Built only from Forever data:
--   Data from ForeverDB.net, build 1.60.1.71139 (npc/object/item records: seen in Forever, map spots, quests, drop sources),
--   Wowhead Forever npc/object pages (www.wowhead.com/forever, crawl 2026-11-27/28: name, level, classification, type,
--   reaction/faction, map spots, displayId, loot counts), the client DB2 (UiMapAssignment for map % -> world,
--   CreatureDisplayInfo, GameObjectDisplayInfo, FactionTemplate checked) and the extracted terrain of 1.60.1.71139 (height).
-- Compared: names equal in ForeverDB and Wowhead for all; spots within 0.3 % where both have one; level/faction/display
-- only from Wowhead (ForeverDB has none labelled Forever). Rule: Forever source rule, drop chance = Wowhead
-- count/outof with >= 50 samples, otherwise 100 % quest-required for a "loot from this npc" item (marked INFERRED).
-- Spot -> world: inverse of UiMapAssignment; height: terrain height of the .map (GridMap::getHeight port), checked against
-- our nearest spawns. Orientation unknown (0). VerifiedBuild -1 marks estimated rows. Abilities are not scripted, the
-- non-quest Wowhead loot of the new mobs is not added (no quest needs it), deDE names are not added (no German npc pages).
-- Guids: creature 47701500-47701649, gameobject 47701500-47701505 (ranges per entity in the rows). Safe to run again: rows are only added
-- while missing, spawns and loot rows are replaced by key (guid range / Entry+Item).

-- Nami (Everlook, Winterspring; ender of 92008 Premiere Parts). Wowhead Forever: level 60, normal, humanoid, friendly to
-- Alliance and Horde (no faction named), displayId 121863. ForeverDB: quest 92008 handed in at 1452 61.3/37.0 (Wowhead spot
-- 61.2/37). faction 855 INFERRED from the Everlook goblins of ours next to her (Evie Whirlbrew 11188, Nixxrak 11182, both 855).
-- creature_model_info 0.306/1.5 INFERRED (humanoid default, the display has no row). Height: terrain 723.36 (our spawn 3.2 yd
-- away: 723.97).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 228216,0,0,'Nami',NULL,NULL,NULL,NULL,0,0,855,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=228216);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 228216,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=228216 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 228216,0,121863,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=228216);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 121863,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=121863);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 228216,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=228216);
-- spawns: guids 47701500-47701500
DELETE FROM `creature` WHERE `guid` BETWEEN 47701500 AND 47701500;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701500,228216,1,0,0,'0',0,0,0,-1,0,0,6782.0,-4668.97,723.23,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Tainted Shrubbery (Mount Hyjal, Tainted Foothills; objective of 92594 Kindling, Kinda: kill 15). Wowhead Forever: level
-- 55-56, normal, elemental, hostile to both, faction "Elemental" (Faction 74), displayId 8151 (creature_model_info exists),
-- 65 map spots on 2482; ForeverDB: seen in Forever, level 55-56, 6 spots in the same area. 30 spawns at the Wowhead spots
-- (spots closer than 10 yd merged, first 30 kept). faction 91 INFERRED (FactionTemplate of Faction 74, as 217305 in
-- an earlier section of this file). Respawn 300 s INFERRED.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 248395,0,0,'Tainted Shrubbery',NULL,NULL,NULL,NULL,0,0,91,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,4,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=248395);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 248395,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=248395 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 248395,0,8151,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=248395);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 248395,55,56 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=248395);
-- spawns: guids 47701501-47701530
DELETE FROM `creature` WHERE `guid` BETWEEN 47701501 AND 47701530;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701501,248395,1,0,0,'0',0,0,0,-1,0,0,4475.65,-2902.48,1080.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701502,248395,1,0,0,'0',0,0,0,-1,0,0,4558.97,-2912.9,1077.35,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701503,248395,1,0,0,'0',0,0,0,-1,0,0,4505.74,-2912.9,1076.95,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701504,248395,1,0,0,'0',0,0,0,-1,0,0,4517.31,-2916.37,1074.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701505,248395,1,0,0,'0',0,0,0,-1,0,0,4480.27,-2930.26,1066.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701506,248395,1,0,0,'0',0,0,0,-1,0,0,4454.81,-2930.26,1066.07,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701507,248395,1,0,0,'0',0,0,0,-1,0,0,4630.72,-2933.74,1077.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701508,248395,1,0,0,'0',0,0,0,-1,0,0,4563.6,-2940.68,1068.64,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701509,248395,1,0,0,'0',0,0,0,-1,0,0,4494.16,-2940.68,1063.26,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701510,248395,1,0,0,'0',0,0,0,-1,0,0,4582.12,-2947.63,1068.17,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701511,248395,1,0,0,'0',0,0,0,-1,0,0,4605.26,-2951.1,1068.87,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701512,248395,1,0,0,'0',0,0,0,-1,0,0,4670.07,-2958.05,1082.01,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701513,248395,1,0,0,'0',0,0,0,-1,0,0,4533.51,-2964.99,1059.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701514,248395,1,0,0,'0',0,0,0,-1,0,0,4628.41,-2982.36,1070.97,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701515,248395,1,0,0,'0',0,0,0,-1,0,0,4677.01,-2985.83,1078.52,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701516,248395,1,0,0,'0',0,0,0,-1,0,0,4660.81,-3003.19,1072.6,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701517,248395,1,0,0,'0',0,0,0,-1,0,0,4700.16,-3013.61,1076.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701518,248395,1,0,0,'0',0,0,0,-1,0,0,4727.93,-3017.09,1082.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701519,248395,1,0,0,'0',0,0,0,-1,0,0,4656.18,-3024.03,1065.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701520,248395,1,0,0,'0',0,0,0,-1,0,0,4695.53,-3037.92,1070.92,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701521,248395,1,0,0,'0',0,0,0,-1,0,0,4744.14,-3044.87,1079.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701522,248395,1,0,0,'0',0,0,0,-1,0,0,4716.36,-3072.65,1069.26,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701523,248395,1,0,0,'0',0,0,0,-1,0,0,4746.45,-3083.07,1077.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701524,248395,1,0,0,'0',0,0,0,-1,0,0,4744.14,-3093.49,1077.13,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701525,248395,1,0,0,'0',0,0,0,-1,0,0,4711.73,-3103.91,1063.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701526,248395,1,0,0,'0',0,0,0,-1,0,0,4737.19,-3145.58,1066.38,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701527,248395,1,0,0,'0',0,0,0,-1,0,0,4683.96,-3145.58,1051.49,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701528,248395,1,0,0,'0',0,0,0,-1,0,0,4718.68,-3159.48,1060.2,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701529,248395,1,0,0,'0',0,0,0,-1,0,0,4674.7,-3180.31,1045.86,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701530,248395,1,0,0,'0',0,0,0,-1,0,0,4660.81,-3187.26,1042.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Halea (Gelkis Village, Desolace; giver/ender of 92755). Wowhead Forever: level 37, humanoid, faction "Gelkis Clan
-- Centaur" (Faction 92), displayId 9412. ForeverDB spot 1443 35.5/92.1 (Wowhead 35.4/92.2, 35.6/92.2). faction 132 =
-- the only FactionTemplate of Faction 92 (client DB2; our Gelkis centaurs use it): friendly from Friendly reputation on,
-- which the quest asks for anyway.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 253096,0,0,'Halea',NULL,NULL,NULL,NULL,0,0,132,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=253096);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 253096,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=253096 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 253096,0,9412,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=253096);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 253096,37,37 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=253096);
-- spawns: guids 47701531-47701531
DELETE FROM `creature` WHERE `guid` BETWEEN 47701531 AND 47701531;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701531,253096,1,0,0,'0',0,0,0,-1,0,0,-2309.0,2637.31,60.26,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Talra (Gelkis Village, Desolace; giver/ender of 92817). Wowhead Forever: level 37, humanoid, Faction 92, displayId 9438.
-- ForeverDB spot 1443 34.5/87.0 (Wowhead 34.4/87, 34.6/87). faction 132 as Halea.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 253166,0,0,'Talra',NULL,NULL,NULL,NULL,0,0,132,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=253166);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 253166,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=253166 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 253166,0,9438,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=253166);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 253166,37,37 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=253166);
-- spawns: guids 47701532-47701532
DELETE FROM `creature` WHERE `guid` BETWEEN 47701532 AND 47701532;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701532,253166,1,0,0,'0',0,0,0,-1,0,0,-2156.1,2682.27,61.05,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Blackthorne Courier (Mount Hyjal; objective of 93422: kill 1, drops 273772). Wowhead Forever: level 60, elite, humanoid,
-- hostile to both, displayId 148284, 9 spots along 2482 69-72/25-48 (ForeverDB: 6 spots on the same line: she walks a
-- route). One static spawn at the first Wowhead spot; the route itself is not known (INFERRED). faction 14 INFERRED
-- (our Blackthorne Cultist 249551 nearby). creature_model_info 0.306/1.5 INFERRED. Respawn 300 s INFERRED.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 264508,0,0,'Blackthorne Courier',NULL,'Messenger of the Wild King',NULL,NULL,0,0,14,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=264508);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 264508,0,0,0,0,0,1,1,1,1,0,0,0,0,264508,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=264508 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 264508,0,148284,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=264508);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 148284,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=148284);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 264508,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=264508);
-- spawns: guids 47701533-47701533
DELETE FROM `creature` WHERE `guid` BETWEEN 47701533 AND 47701533;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701533,264508,1,0,0,'0',0,0,0,-1,0,0,5639.88,-3322.7,1599.34,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Blackthorne Adept (Mount Hyjal, Well of Eternity; objective of 93584: kill 10). Wowhead Forever: level 60, normal,
-- humanoid, hostile to both, displayId 145457 (creature_model_info exists), 117 spots on 2482; ForeverDB: seen, spot
-- 73.0/34.2. 30 spawns at the Wowhead spots (merged under 10 yd, first 30). faction 14 INFERRED as the Courier.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 264570,0,0,'Blackthorne Adept',NULL,'Blackthorne Pact',NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=264570);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 264570,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=264570 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 264570,0,145457,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=264570);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 264570,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=264570);
-- spawns: guids 47701534-47701563
DELETE FROM `creature` WHERE `guid` BETWEEN 47701534 AND 47701563;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701534,264570,1,0,0,'0',0,0,0,-1,0,0,5713.95,-3326.18,1594.7,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701535,264570,1,0,0,'0',0,0,0,-1,0,0,5762.55,-3329.65,1615.42,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701536,264570,1,0,0,'0',0,0,0,-1,0,0,5737.09,-3329.65,1601.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701537,264570,1,0,0,'0',0,0,0,-1,0,0,5676.91,-3329.65,1590.93,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701538,264570,1,0,0,'0',0,0,0,-1,0,0,5642.2,-3336.59,1594.48,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701539,264570,1,0,0,'0',0,0,0,-1,0,0,5748.67,-3350.49,1600.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701540,264570,1,0,0,'0',0,0,0,-1,0,0,5158.45,-3350.49,1634.81,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701541,264570,1,0,0,'0',0,0,0,-1,0,0,5693.12,-3360.9,1592.53,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701542,264570,1,0,0,'0',0,0,0,-1,0,0,5160.76,-3360.9,1632.7,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701543,264570,1,0,0,'0',0,0,0,-1,0,0,5653.77,-3364.38,1588.4,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701544,264570,1,0,0,'0',0,0,0,-1,0,0,5554.24,-3367.85,1577.02,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701545,264570,1,0,0,'0',0,0,0,-1,0,0,5688.49,-3371.32,1591.92,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701546,264570,1,0,0,'0',0,0,0,-1,0,0,5165.39,-3378.27,1629.44,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701547,264570,1,0,0,'0',0,0,0,-1,0,0,5153.82,-3388.69,1627.63,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701548,264570,1,0,0,'0',0,0,0,-1,0,0,5642.2,-3392.16,1586.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701549,264570,1,0,0,'0',0,0,0,-1,0,0,5202.42,-3399.11,1626.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701550,264570,1,0,0,'0',0,0,0,-1,0,0,5429.25,-3402.58,1572.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701551,264570,1,0,0,'0',0,0,0,-1,0,0,5686.17,-3413.0,1590.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701552,264570,1,0,0,'0',0,0,0,-1,0,0,5200.11,-3423.42,1616.13,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701553,264570,1,0,0,'0',0,0,0,-1,0,0,5362.13,-3426.89,1585.9,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701554,264570,1,0,0,'0',0,0,0,-1,0,0,5514.89,-3430.36,1562.78,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701555,264570,1,0,0,'0',0,0,0,-1,0,0,5632.94,-3433.84,1585.29,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701556,264570,1,0,0,'0',0,0,0,-1,0,0,5454.71,-3433.84,1563.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701557,264570,1,0,0,'0',0,0,0,-1,0,0,5207.05,-3433.84,1611.33,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701558,264570,1,0,0,'0',0,0,0,-1,0,0,5288.06,-3437.31,1570.26,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701559,264570,1,0,0,'0',0,0,0,-1,0,0,5376.02,-3440.78,1570.08,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701560,264570,1,0,0,'0',0,0,0,-1,0,0,5669.97,-3444.25,1587.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701561,264570,1,0,0,'0',0,0,0,-1,0,0,5457.03,-3444.25,1561.58,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701562,264570,1,0,0,'0',0,0,0,-1,0,0,5415.37,-3444.25,1559.57,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701563,264570,1,0,0,'0',0,0,0,-1,0,0,5623.68,-3447.73,1582.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Suma Mossmane (Barkskin Burrow, Mount Hyjal; giver/ender of 93825). Wowhead Forever: level 61, humanoid, faction
-- "Barkskin Burrow" (Faction 2747), displayId 6830. ForeverDB: 93825 offered and handed in at 2482 20.9/79.8 (Wowhead
-- 20.8/79.8). faction 3569 INFERRED: the FactionTemplate of Faction 2747 that our furbolg Dala Fairmaw 256629 (same den)
-- uses.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260661,0,0,'Suma Mossmane',NULL,NULL,NULL,NULL,0,0,3569,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260661);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260661,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260661 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260661,0,6830,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260661);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260661,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260661);
-- spawns: guids 47701564-47701564
DELETE FROM `creature` WHERE `guid` BETWEEN 47701564 AND 47701564;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701564,260661,1,0,0,'0',0,0,0,-1,0,0,4457.13,-1648.76,1368.46,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Osi Mistpaw (Barkskin Burrow; ender of 92111, giver/ender of 93831). Wowhead Forever: level 61, humanoid, Faction 2747,
-- displayId 6830, casts Healing Wave (unit_class 2 INFERRED). ForeverDB: 92111 and 93831 handed in at 2482 21.1/80.1
-- (Wowhead 21/80). faction 3569 as Suma.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 256646,0,0,'Osi Mistpaw',NULL,NULL,NULL,NULL,0,0,3569,2,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=256646);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 256646,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=256646 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 256646,0,6830,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=256646);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 256646,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=256646);
-- spawns: guids 47701565-47701565
DELETE FROM `creature` WHERE `guid` BETWEEN 47701565 AND 47701565;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701565,256646,1,0,0,'0',0,0,0,-1,0,0,4450.19,-1655.7,1380.66,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Thobon Sapclaw (Barkskin Burrow; giver/ender of 93827). Wowhead Forever: level 61, humanoid, Faction 2747, displayId
-- 6819. ForeverDB: 93827 offered at 2482 20.6/78.8 (Wowhead 20.4/78.8, 20.6/78.8). faction 3569 as Suma.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 256660,0,0,'Thobon Sapclaw',NULL,NULL,NULL,NULL,0,0,3569,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=256660);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 256660,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=256660 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 256660,0,6819,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=256660);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 256660,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=256660);
-- spawns: guids 47701566-47701566
DELETE FROM `creature` WHERE `guid` BETWEEN 47701566 AND 47701566;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701566,256660,1,0,0,'0',0,0,0,-1,0,0,4480.27,-1638.34,1376.42,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Wormwing Harpy (Mount Hyjal; drops 263028 for 93827). Wowhead Forever: level 57-58, humanoid, hostile to both,
-- displayId 10872, 37 spots on 2482; ForeverDB names it a drop source of 263028. Spawns at the Wowhead spots (merged under
-- 10 yd, at most 25). faction 14 INFERRED (hostile, no faction named). Respawn 300 s INFERRED.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249220,0,0,'Wormwing Harpy',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249220);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249220,0,0,0,0,0,1,1,1,1,0,0,0,0,249220,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249220 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249220,0,10872,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249220);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249220,57,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249220);
-- spawns: guids 47701567-47701591
DELETE FROM `creature` WHERE `guid` BETWEEN 47701567 AND 47701591;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701567,249220,1,0,0,'0',0,0,0,-1,0,0,4982.54,-2534.35,1428.5,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701568,249220,1,0,0,'0',0,0,0,-1,0,0,4968.65,-2534.35,1429.74,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701569,249220,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2541.3,1430.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701570,249220,1,0,0,'0',0,0,0,-1,0,0,4901.53,-2544.77,1443.33,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701571,249220,1,0,0,'0',0,0,0,-1,0,0,4975.6,-2562.13,1426.69,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701572,249220,1,0,0,'0',0,0,0,-1,0,0,4940.88,-2562.13,1429.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701573,249220,1,0,0,'0',0,0,0,-1,0,0,4950.13,-2579.5,1426.12,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701574,249220,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2589.92,1425.91,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701575,249220,1,0,0,'0',0,0,0,-1,0,0,4957.08,-2589.92,1424.44,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701576,249220,1,0,0,'0',0,0,0,-1,0,0,4989.48,-2596.86,1423.42,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701577,249220,1,0,0,'0',0,0,0,-1,0,0,5031.15,-2600.34,1427.4,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701578,249220,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2610.75,1425.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701579,249220,1,0,0,'0',0,0,0,-1,0,0,4980.22,-2631.59,1424.27,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701580,249220,1,0,0,'0',0,0,0,-1,0,0,4975.6,-2659.38,1424.47,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701581,249220,1,0,0,'0',0,0,0,-1,0,0,4998.74,-2669.79,1426.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701582,249220,1,0,0,'0',0,0,0,-1,0,0,4973.28,-2694.1,1428.1,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701583,249220,1,0,0,'0',0,0,0,-1,0,0,4910.79,-2701.05,1430.94,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701584,249220,1,0,0,'0',0,0,0,-1,0,0,5003.37,-2704.52,1428.75,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701585,249220,1,0,0,'0',0,0,0,-1,0,0,4899.21,-2708.0,1432.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701586,249220,1,0,0,'0',0,0,0,-1,0,0,4873.75,-2708.0,1437.1,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701587,249220,1,0,0,'0',0,0,0,-1,0,0,4910.79,-2711.47,1431.27,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701588,249220,1,0,0,'0',0,0,0,-1,0,0,5010.31,-2714.94,1430.67,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701589,249220,1,0,0,'0',0,0,0,-1,0,0,4966.34,-2718.41,1428.76,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701590,249220,1,0,0,'0',0,0,0,-1,0,0,4901.53,-2718.41,1432.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701591,249220,1,0,0,'0',0,0,0,-1,0,0,4929.3,-2721.89,1429.49,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Wormwing Windwitch: as 249220; level 57-59, displayId 10282, casts Lightning Bolt (unit_class 2 INFERRED), 23 spots.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249221,0,0,'Wormwing Windwitch',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249221);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249221,0,0,0,0,0,1,1,1,1,0,0,0,0,249221,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249221 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249221,0,10282,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249221);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249221,57,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249221);
-- spawns: guids 47701592-47701608
DELETE FROM `creature` WHERE `guid` BETWEEN 47701592 AND 47701608;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701592,249221,1,0,0,'0',0,0,0,-1,0,0,5019.57,-2565.61,1427.92,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701593,249221,1,0,0,'0',0,0,0,-1,0,0,4991.8,-2569.08,1425.95,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701594,249221,1,0,0,'0',0,0,0,-1,0,0,5014.94,-2631.59,1425.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701595,249221,1,0,0,'0',0,0,0,-1,0,0,4996.43,-2631.59,1424.64,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701596,249221,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2648.96,1427.2,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701597,249221,1,0,0,'0',0,0,0,-1,0,0,4996.43,-2697.58,1427.7,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701598,249221,1,0,0,'0',0,0,0,-1,0,0,5008.0,-2711.47,1429.68,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701599,249221,1,0,0,'0',0,0,0,-1,0,0,4968.65,-2714.94,1428.7,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701600,249221,1,0,0,'0',0,0,0,-1,0,0,4913.1,-2725.36,1431.35,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701601,249221,1,0,0,'0',0,0,0,-1,0,0,4977.91,-2728.83,1428.47,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701602,249221,1,0,0,'0',0,0,0,-1,0,0,5017.26,-2756.62,1447.65,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701603,249221,1,0,0,'0',0,0,0,-1,0,0,4977.91,-2763.56,1431.19,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701604,249221,1,0,0,'0',0,0,0,-1,0,0,4970.97,-2787.87,1434.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701605,249221,1,0,0,'0',0,0,0,-1,0,0,4913.1,-2791.35,1435.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701606,249221,1,0,0,'0',0,0,0,-1,0,0,4901.53,-2791.35,1437.61,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701607,249221,1,0,0,'0',0,0,0,-1,0,0,4908.47,-2839.97,1440.77,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701608,249221,1,0,0,'0',0,0,0,-1,0,0,4940.88,-2874.7,1458.42,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Wormwing Ambusher: as 249220; level 57-58, displayId 10282, 25 spots.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 249222,0,0,'Wormwing Ambusher',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=249222);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 249222,0,0,0,0,0,1,1,1,1,0,0,0,0,249222,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=249222 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 249222,0,10282,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=249222);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 249222,57,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=249222);
-- spawns: guids 47701609-47701630
DELETE FROM `creature` WHERE `guid` BETWEEN 47701609 AND 47701630;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701609,249222,1,0,0,'0',0,0,0,-1,0,0,4989.48,-2475.31,1457.18,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701610,249222,1,0,0,'0',0,0,0,-1,0,0,5072.81,-2482.26,1438.6,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701611,249222,1,0,0,'0',0,0,0,-1,0,0,4964.02,-2485.73,1439.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701612,249222,1,0,0,'0',0,0,0,-1,0,0,5063.55,-2503.09,1435.26,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701613,249222,1,0,0,'0',0,0,0,-1,0,0,4933.93,-2527.4,1434.97,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701614,249222,1,0,0,'0',0,0,0,-1,0,0,4966.34,-2530.88,1430.17,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701615,249222,1,0,0,'0',0,0,0,-1,0,0,4924.67,-2534.35,1434.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701616,249222,1,0,0,'0',0,0,0,-1,0,0,4929.3,-2544.77,1433.6,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701617,249222,1,0,0,'0',0,0,0,-1,0,0,4996.43,-2673.27,1426.6,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701618,249222,1,0,0,'0',0,0,0,-1,0,0,4989.48,-2694.1,1428.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701619,249222,1,0,0,'0',0,0,0,-1,0,0,4929.3,-2725.36,1429.56,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701620,249222,1,0,0,'0',0,0,0,-1,0,0,4915.42,-2732.31,1431.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701621,249222,1,0,0,'0',0,0,0,-1,0,0,4943.19,-2770.51,1430.63,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701622,249222,1,0,0,'0',0,0,0,-1,0,0,4957.08,-2798.29,1433.85,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701623,249222,1,0,0,'0',0,0,0,-1,0,0,4957.08,-2829.55,1440.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701624,249222,1,0,0,'0',0,0,0,-1,0,0,4910.79,-2839.97,1440.71,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701625,249222,1,0,0,'0',0,0,0,-1,0,0,4947.82,-2843.44,1442.28,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701626,249222,1,0,0,'0',0,0,0,-1,0,0,4994.11,-2846.91,1452.03,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701627,249222,1,0,0,'0',0,0,0,-1,0,0,4938.56,-2850.39,1442.96,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701628,249222,1,0,0,'0',0,0,0,-1,0,0,4878.38,-2850.39,1454.97,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701629,249222,1,0,0,'0',0,0,0,-1,0,0,4906.16,-2857.33,1446.41,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701630,249222,1,0,0,'0',0,0,0,-1,0,0,4894.58,-2857.33,1452.29,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Zarrat Wormwing: as 249220; level 59, displayId 3218, 18 spots.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 260826,0,0,'Zarrat Wormwing',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=260826);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 260826,0,0,0,0,0,1,1,1,1,0,0,0,0,260826,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=260826 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 260826,0,3218,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=260826);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 260826,59,59 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=260826);
-- spawns: guids 47701631-47701646
DELETE FROM `creature` WHERE `guid` BETWEEN 47701631 AND 47701646;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701631,260826,1,0,0,'0',0,0,0,-1,0,0,4998.74,-2576.02,1425.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701632,260826,1,0,0,'0',0,0,0,-1,0,0,4973.28,-2579.5,1423.89,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701633,260826,1,0,0,'0',0,0,0,-1,0,0,4947.82,-2582.97,1426.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701634,260826,1,0,0,'0',0,0,0,-1,0,0,4998.74,-2638.54,1424.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701635,260826,1,0,0,'0',0,0,0,-1,0,0,4950.13,-2655.9,1425.73,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701636,260826,1,0,0,'0',0,0,0,-1,0,0,4989.48,-2697.58,1428.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701637,260826,1,0,0,'0',0,0,0,-1,0,0,4894.58,-2721.89,1432.88,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701638,260826,1,0,0,'0',0,0,0,-1,0,0,4991.8,-2728.83,1429.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701639,260826,1,0,0,'0',0,0,0,-1,0,0,4973.28,-2749.67,1430.43,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701640,260826,1,0,0,'0',0,0,0,-1,0,0,4938.56,-2749.67,1429.47,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701641,260826,1,0,0,'0',0,0,0,-1,0,0,4982.54,-2791.35,1440.08,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701642,260826,1,0,0,'0',0,0,0,-1,0,0,4961.71,-2798.29,1434.48,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701643,260826,1,0,0,'0',0,0,0,-1,0,0,4975.6,-2826.08,1441.69,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701644,260826,1,0,0,'0',0,0,0,-1,0,0,4910.79,-2839.97,1440.71,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701645,260826,1,0,0,'0',0,0,0,-1,0,0,4931.62,-2843.44,1441.47,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1),
(47701646,260826,1,0,0,'0',0,0,0,-1,0,0,4954.76,-2871.22,1468.9,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Dunston Willis (Riverglades; giver/ender of 96126, ender of 96125). Wowhead Forever: level 44, humanoid, friendly to
-- Alliance, hostile to Horde, displayId 141307. ForeverDB: 96125 handed in and 96126 offered/handed in at 2548 68.7/12.6
-- (Wowhead has 17 spots from 66.1/23.5 to 68.6/12.6: the walk out after the quest, not scripted here). faction 11
-- INFERRED (Stormwind; our Farholde Watcher Cornelius 259352 uses 11). creature_model_info 0.306/1.5 INFERRED.
-- Height: terrain 115.92 (no spawn of ours within 50 yd; check in game).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 259057,0,0,'Dunston Willis',NULL,NULL,NULL,NULL,0,0,11,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=259057);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 259057,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=259057 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 259057,0,141307,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=259057);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 141307,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=141307);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 259057,44,44 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=259057);
-- spawns: guids 47701647-47701647
DELETE FROM `creature` WHERE `guid` BETWEEN 47701647 AND 47701647;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701647,259057,0,0,0,'0',0,0,0,-1,0,0,-6874.07,-5223.62,117.62,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Awakened Fel Ash Slime (Mount Hyjal; objective of 96255: kill 1). Wowhead Forever: level 58, elite, type not specified
-- (10), hostile to both, displayId 144098 (client: model 2221, scale 0.8), 14 spots around 2482 39-41/77-81. ForeverDB:
-- seen, spot 40.7/80.4: one spawn there. faction 14 INFERRED. creature_model_info 0.306/1.5 INFERRED. Respawn 300 s
-- INFERRED.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 264306,0,0,'Awakened Fel Ash Slime',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,10,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=264306);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 264306,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=264306 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 264306,0,144098,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=264306);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 144098,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=144098);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 264306,58,58 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=264306);
-- spawns: guids 47701648-47701648
DELETE FROM `creature` WHERE `guid` BETWEEN 47701648 AND 47701648;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701648,264306,1,0,0,'0',0,0,0,-1,0,0,4443.24,-2336.39,1117.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Gemmil (outside Grom'gol, Stranglethorn Vale; giver of 97453). Wowhead Forever: level 9, humanoid, friendly to Horde,
-- faction "Orgrimmar" (Faction 76), displayId 14589. ForeverDB: 97453 offered at 1434 32.8/28.4. faction 29 INFERRED (the
-- FactionTemplate of Faction 76 that his mother Nerrist 1148, the quest's ender, uses). Height: terrain 3.84.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 269166,0,0,'Gemmil',NULL,NULL,NULL,NULL,0,0,29,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=269166);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 269166,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=269166 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 269166,0,14589,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=269166);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 269166,9,9 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=269166);
-- spawns: guids 47701649-47701649
DELETE FROM `creature` WHERE `guid` BETWEEN 47701649 AND 47701649;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701649,269166,0,0,0,'0',0,0,0,-1,0,0,-12376.93,127.78,3.84,0,120,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1);

-- Argent Wayfinder (Eastern Plaguelands border; ender of 7790, giver of 8152). No template, not in the client GameObjects
-- DB2. Wowhead Forever object page: displayId 128669 (client GameObjectDisplayInfo has it), spot 1423 4/33.1; ForeverDB:
-- spots 1423 4.0/33.0 and 1422 70.1/44.1 (the same place across the zone border), starts 8152, ends 7790. type 2
-- (questgiver) and size 1 INFERRED (Wowhead only shows the category "Quest").
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 668183,2,128669,'Argent Wayfinder','','','',1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=668183);
-- spawns: guids 47701500-47701500
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47701500 AND 47701500;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701500,668183,0,0,0,'0',0,0,0,-1,2742.8,-2428.33,55.86,0,0,0,0,1,120,255,1,'',NULL,-1);

-- Weathered Etching (Searing Gorge; starts 81900 The Burning Beast). No template, not in the client GameObjects DB2.
-- Wowhead Forever: displayId 5 (client GameObjectDisplayInfo has it), spots 1427 14.4/36.3, 14.5/36.4, 14.5/36.5;
-- ForeverDB spot 14.6/36.4. type 2 and size 1 INFERRED. One spawn at Wowhead 14.5/36.4. Height: the terrain gives 305
-- but the spot is in the Twilight cave below: 241.7 = our Solid Chest 4149 and Twilight Geomancer 5862 within 10 yd.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 441061,2,5,'Weathered Etching','','','',1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=441061);
-- spawns: guids 47701501-47701501
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47701501 AND 47701501;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701501,441061,0,0,0,'0',0,0,0,-1,-6641.45,-646.45,241.7,0,0,0,0,1,120,255,1,'',NULL,-1);

-- Etched Stone 668003 (Badlands, Dustbowl; objective of 97663). Template exists (goober, Data1 = quest 97663), no spawn.
-- Wowhead Forever spot 1418 31.5/61 (one). Height: terrain.
-- spawns: guids 47701502-47701502
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47701502 AND 47701502;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701502,668003,0,0,0,'0',0,0,0,-1,-6901.17,-2862.73,241.89,0,0,0,0,1,120,255,1,'',NULL,-1);

-- Etched Stone 668004 (objective of 97663). Template exists (goober, Data1 = quest 97663), no spawn. Wowhead Forever
-- spots 1418 28.4/59.9, 28.6/59.9, 28.9/60.7: three spawns. Height: terrain.
-- spawns: guids 47701503-47701505
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47701503 AND 47701505;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47701503,668004,0,0,0,'0',0,0,0,-1,-6882.92,-2785.62,242.26,0,0,0,0,1,120,255,1,'',NULL,-1),
(47701504,668004,0,0,0,'0',0,0,0,-1,-6882.92,-2790.59,242.19,0,0,0,0,1,120,255,1,'',NULL,-1),
(47701505,668004,0,0,0,'0',0,0,0,-1,-6896.19,-2798.05,242.05,0,0,0,0,1,120,255,1,'',NULL,-1);

-- Quest item drops (QuestRequired 1). Rate source in each comment.
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `Entry`=263749 AND `DifficultyID`=0 AND `LootID`=0;
DELETE FROM `creature_loot_template` WHERE `Entry`=249220 AND `ItemType`=0 AND `Item`=263028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249220,0,263028,62.258,1,1,0,1,1,'quest item, Wowhead Forever 1384/2223');
DELETE FROM `creature_loot_template` WHERE `Entry`=249221 AND `ItemType`=0 AND `Item`=263028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249221,0,263028,58.957,1,1,0,1,1,'quest item, Wowhead Forever 1458/2473');
DELETE FROM `creature_loot_template` WHERE `Entry`=249222 AND `ItemType`=0 AND `Item`=263028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (249222,0,263028,58.101,1,1,0,1,1,'quest item, Wowhead Forever 520/895');
DELETE FROM `creature_loot_template` WHERE `Entry`=260826 AND `ItemType`=0 AND `Item`=263028;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (260826,0,263028,42.105,1,1,0,1,1,'quest item, Wowhead Forever 224/532');
DELETE FROM `creature_loot_template` WHERE `Entry`=264508 AND `ItemType`=0 AND `Item`=273772;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (264508,0,273772,76.768,1,1,0,1,1,'quest item, Wowhead Forever 76/99');
DELETE FROM `creature_loot_template` WHERE `Entry`=263749 AND `ItemType`=0 AND `Item`=272190;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (263749,0,272190,100,1,1,0,1,1,'quest item, INFERRED 100: no Wowhead count; ForeverDB 37 drops seen by 21 players, only source');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: npcs, objects, loot and a vendor row for the quests of 2026_11_28_21 that were held back for
-- missing Wowhead pages (now crawled) and 96321. New npcs and objects are built only from Forever data:
--  * Wowhead Forever npc/object/item/quest pages (www.wowhead.com/forever, local crawl ~/forever-data/wowhead/raw):
--    name, subname, level, classification, type, reaction, faction, map pins, displayId (model viewer), drop counts,
--    sold_by.
--  * Data from ForeverDB.net, build 1.60.1.71139: npc/object seen in Forever (questie records), spots, vendor lists.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/:
--    creature unit class, HealthModifier, display + display scale, levels, positions; object type/display/size/Data0-34
--    and quest items (compared with the Wowhead display: equal for all).
--  * Client DB2 of 1.60.1.71139: CreatureDisplayInfo (model info), Lock, FactionTemplate/Faction, ItemSparse
--    (253711 StartQuestID 92707).
--  * Height: terrain height of the extracted .map files at the pin (terrain only, no WMO/vmap), compared with our
--    nearest own spawn within 20 yd ("CHECK" when they differ by > 4 yd).
-- INFERRED (no Forever source has them): factions (named per npc), creature_model_info for a new display (scaled from a
-- display of the same model), respawn 300 s (npcs) / 180 s (objects), orientation 0, no wander, no abilities, no gold,
-- no normal loot (only the quest items). VerifiedBuild -1 marks estimated rows. Guids 47702100-47702299.
-- Safe to run again: templates/models/levels/spawns are only added while missing; loot and vendor rows are
-- DELETE+INSERT by key; npcflag UPDATEs only add a missing bit.

-- ======================================================== creatures
-- 218032 Witherbark Goliath (quests 92707 (start item 253711)). Wowhead Forever: level 35-35, elite, type humanoid (7), react A/H [-1, -1], 7 pins, display 7709.
--   no ForeverDB record. EG Link build 71037: unit class 1, HealthModifier 3, display 7709 scale 1.25, type 7, classification 1.
--   faction 654 INFERRED: 654 = the Witherbark trolls 2555/2556/2557 around the spawn (same tribe, Witherbark Village). Model info: creature_model_info 7709 exists.
--   Wowhead Forever pins 68.3-69.6/80.2-82.2 have terrain z 179-230 (the hill above the Witherbark caves); our
--   Witherbark trolls stand at z 41-67 there, so the spawn takes the first EG Link position (68.69/81.89) and the z of
--   the nearest Witherbark Shadow Hunter: CHECK IN GAME (cave).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 218032,0,0,'Witherbark Goliath',NULL,NULL,NULL,NULL,0,0,654,0,1,1.14286,1,1,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=218032);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 218032,0,0,0,0,0,3,1,1,1,0,0,0,0,218032,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=218032 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 218032,0,7709,1.25,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=218032);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 218032,35,35 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=218032);
--   1 spawn(s) (one):
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702100,218032,0,0,0,'0',0,0,0,-1,0,0,-2098.60,-3339.70,58.18,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702100); -- EG Link 1417 0.6869/0.8189 (world -2098.6/-3339.7); z INFERRED from own cr 2557 10 yd away, own cr 2557 10 yd: z 58.18

-- 254501 Tree Branch (quests 92064). Wowhead Forever: level 60-60, normal, type not_specified (10), react A/H [-1, None], 1 pins, display 138224.
--   ForeverDB: seen in Forever, spot 2482 25.3/76.3. EG Link build 71091: unit class 1, HealthModifier 0.1, display 138224 scale 0.3, type 10, classification 0.
--   faction 14 INFERRED: 14 = hostile monster (Wowhead react: hostile to Alliance; the quest 92064 is Alliance only). Model info: INFERRED default 1/1.5 (no display of model 16754 has model info).
--   EG Link: unit class 1, HealthModifier 0.1, display 138224 scale 0.3, type 10, build 71091. Wowhead level 60.
--   INFERRED: StaticFlags1 0x100 SESSILE (a branch does not walk) and flags_extra 2 CIVILIAN (does not aggro).
--   One Wowhead pin 25.2/75.8 (ForeverDB questie spot 25.3/76.3 agrees). The branch holds Fenwick 249549 (own spawn 4.6 yd
--   away, z 1244.07, in the tree; terrain 1217.72): z 1244.07 INFERRED from Fenwick, CHECK IN GAME.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 254501,0,0,'Tree Branch',NULL,NULL,NULL,NULL,0,0,14,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,10,0,'',0,1,0,0,0,0,1,0,2,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=254501);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 254501,0,0,0,0,0,0.1,1,1,1,0,0,0,0,0,0,0,0,0,256,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=254501 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 254501,0,138224,0.3,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=254501);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 138224,1,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=138224);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 254501,60,60 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=254501);
--   1 spawn(s) (one):
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702101,254501,1,0,0,'0',0,0,0,-1,0,0,4549.71,-1798.09,1244.07,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702101); -- Wowhead 2482 25.2/75.8, own cr 249549 5 yd: z 1244.07

-- 256627 Elder Mistpaw <The Wise> (quests 91697 (ender, talk-to), 93826 (giver), 94504 (giver/ender)). Wowhead Forever: level 61-61, normal, type humanoid (7), react A/H [0, 0], 2 pins, display 6826.
--   ForeverDB: seen in Forever, spot none. EG Link build 71091: unit class 2, HealthModifier 1.5, display 6826 scale 1, type 7, classification 0.
--   faction 3569 INFERRED: 3569 = Barkskin Burrow (Faction 2747), as our Osi Mistpaw 256646 and the burrow npcs 256629/256660/260661 around her (Wowhead has no faction for her, react neutral). Model info: creature_model_info 6826 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 256627,0,0,'Elder Mistpaw',NULL,'The Wise',NULL,NULL,0,0,3569,2,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=256627);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 256627,0,0,0,0,0,1.5,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=256627 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 256627,0,6826,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=256627);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 256627,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=256627);
--   1 spawn(s) (one):
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702102,256627,1,0,0,'0',0,0,0,-1,0,0,4474.30,-1675.60,1378.59,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702102); -- EG Link 2482 0.2167/0.7906 (world 4474.3/-1675.6); z INFERRED from own cr 256629 28 yd away

-- 256650 Elder Pinespeaker (quests 91697 (talk-to), 93826 (ender)). Wowhead Forever: level 61-61, normal, type humanoid (7), react A/H [-1, -1], faction 2747 Barkskin Burrow, 2 pins, display 6830.
--   ForeverDB: seen in Forever, spot 2482 21.8/79.4. EG Link build 71091: unit class 2, HealthModifier 1.5, display 6830 scale 1.15, type 7, classification 0.
--   faction 3569 INFERRED: 3569 = Barkskin Burrow; Wowhead Forever faction 2747 Barkskin Burrow (FactionTemplate 3569 is Faction 2747, as the burrow npcs around him). Model info: creature_model_info 6830 exists.
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 256650,0,0,'Elder Pinespeaker',NULL,NULL,NULL,NULL,0,0,3569,2,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=256650);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 256650,0,0,0,0,0,1.5,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=256650 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 256650,0,6830,1.15,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=256650);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 256650,61,61 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=256650);
--   1 spawn(s) (one):
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702103,256650,1,0,0,'0',0,0,0,-1,0,0,4465.60,-1676.50,1380.66,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702103); -- EG Link 2482 0.2170/0.7943 (world 4465.6/-1676.5); z INFERRED from own cr 256646 26 yd away

-- 252096 Deadwood Fel-Tender (quests 93826). Wowhead Forever: level 56-57, normal, type humanoid (7), react A/H [-1, -1], 121 pins, display 2000.
--   ForeverDB: seen in Forever, spot 2482 33.2/68.5. EG Link build 71139: unit class 8, HealthModifier 1.4, display 2000 scale 0.95, type 7, classification 0.
--   faction 82 INFERRED: 82 = Deadwood furbolgs (as 259874 Deadwood in 2026_11_28_20; Wowhead react hostile/hostile). Model info: creature_model_info 2000 exists.
--   EG Link: unit class 8, HealthModifier 1.4, display 2000 scale 0.95, levels 56 (15x) / 57 (24x).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 252096,0,0,'Deadwood Fel-Tender',NULL,NULL,NULL,NULL,0,0,82,0,1,1.14286,1,0,0,2000,2000,1,1,8,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=252096);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 252096,0,0,0,0,0,1.4,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=252096 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 252096,0,2000,0.95,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=252096);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 252096,56,57 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=252096);
--   16 spawn(s) (Wowhead pins thinned to at least 15 yd apart):
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702104,252096,1,0,0,'0',0,0,0,-1,0,0,4785.80,-1686.96,1148.02,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702104); -- Wowhead 2482 22.0/65.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702105,252096,1,0,0,'0',0,0,0,-1,0,0,4744.14,-2298.19,1200.02,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702105); -- Wowhead 2482 39.6/67.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702106,252096,1,0,0,'0',0,0,0,-1,0,0,4390.01,-2013.41,1222.31,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702106); -- Wowhead 2482 31.4/82.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702107,252096,1,0,0,'0',0,0,0,-1,0,0,4975.60,-2020.36,1397.13,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702107); -- Wowhead 2482 31.6/57.4, own cr 259874 10 yd: z 1399.75
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702108,252096,1,0,0,'0',0,0,0,-1,0,0,4714.05,-2048.14,1222.72,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702108); -- Wowhead 2482 32.4/68.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702109,252096,1,0,0,'0',0,0,0,-1,0,0,4577.49,-1846.71,1149.59,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702109); -- Wowhead 2482 26.6/74.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702110,252096,1,0,0,'0',0,0,0,-1,0,0,4545.08,-2173.17,1178.93,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702110); -- Wowhead 2482 36.0/76.0
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702111,252096,1,0,0,'0',0,0,0,-1,0,0,4924.67,-1836.29,1325.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702111); -- Wowhead 2482 26.3/59.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702112,252096,1,0,0,'0',0,0,0,-1,0,0,4579.80,-2020.36,1149.13,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702112); -- Wowhead 2482 31.6/74.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702113,252096,1,0,0,'0',0,0,0,-1,0,0,4672.38,-2183.59,1151.24,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702113); -- Wowhead 2482 36.3/70.5
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702114,252096,1,0,0,'0',0,0,0,-1,0,0,4862.18,-1947.43,1438.05,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702114); -- Wowhead 2482 29.5/62.3
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702115,252096,1,0,0,'0',0,0,0,-1,0,0,4686.27,-1756.42,1147.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702115); -- Wowhead 2482 24.0/69.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702116,252096,1,0,0,'0',0,0,0,-1,0,0,4767.28,-2134.96,1223.36,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702116); -- Wowhead 2482 34.9/66.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702117,252096,1,0,0,'0',0,0,0,-1,0,0,4966.34,-1923.12,1380.04,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702117); -- Wowhead 2482 28.8/57.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702118,252096,1,0,0,'0',0,0,0,-1,0,0,4839.03,-1749.47,1157.39,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702118); -- Wowhead 2482 23.8/63.3, own cr 244425 10 yd: z 1156.34
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702119,252096,1,0,0,'0',0,0,0,-1,0,0,4607.58,-2096.76,1237.09,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702119); -- Wowhead 2482 33.8/73.3

-- 252116 Deadwood Totemic (quest 93826 kill objective x8): our template, 1 spawn (guid 25211600). Wowhead Forever has no
--   npc page; the quest 93826 page shows 134 requirement pins for it (Mount Hyjal 2482), EG Link 6 positions in the same den
--   (levels 56/57). 14 more spawns from those pins (at least 15 yd apart and from our spawn), Wowhead Forever only:
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702120,252116,1,0,0,'0',0,0,0,-1,0,0,4804.32,-1666.12,1158.61,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702120); -- Wowhead 2482 21.4/64.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702121,252116,1,0,0,'0',0,0,0,-1,0,0,4704.79,-2270.41,1179.39,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702121); -- Wowhead 2482 38.8/69.1
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702122,252116,1,0,0,'0',0,0,0,-1,0,0,4457.13,-1947.43,1226.32,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702122); -- Wowhead 2482 29.5/79.8
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702123,252116,1,0,0,'0',0,0,0,-1,0,0,4984.85,-1989.10,1384.81,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702123); -- Wowhead 2482 30.7/57.0, own cr 259874 16 yd: z 1374.82 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702124,252116,1,0,0,'0',0,0,0,-1,0,0,4716.36,-2041.20,1225.63,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702124); -- Wowhead 2482 32.2/68.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702125,252116,1,0,0,'0',0,0,0,-1,0,0,4505.74,-2173.17,1180.57,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702125); -- Wowhead 2482 36.0/77.7
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702126,252116,1,0,0,'0',0,0,0,-1,0,0,4623.78,-1777.25,1147.35,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702126); -- Wowhead 2482 24.6/72.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702127,252116,1,0,0,'0',0,0,0,-1,0,0,4878.38,-1839.77,1311.55,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702127); -- Wowhead 2482 26.4/61.6
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702128,252116,1,0,0,'0',0,0,0,-1,0,0,4385.38,-2072.45,1207.88,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702128); -- Wowhead 2482 33.1/82.9
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702129,252116,1,0,0,'0',0,0,0,-1,0,0,4586.75,-1989.10,1147.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702129); -- Wowhead 2482 30.7/74.2
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702130,252116,1,0,0,'0',0,0,0,-1,0,0,4753.40,-1770.31,1145.85,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702130); -- Wowhead 2482 24.4/67.0, own cr 249053 5 yd: z 1150.67 CHECK
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702131,252116,1,0,0,'0',0,0,0,-1,0,0,4621.46,-2166.22,1141.86,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702131); -- Wowhead 2482 35.8/72.7, own cr 251199 3 yd: z 1142.58
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702132,252116,1,0,0,'0',0,0,0,-1,0,0,4859.87,-1947.43,1437.99,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702132); -- Wowhead 2482 29.5/62.4
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702133,252116,1,0,0,'0',0,0,0,-1,0,0,4579.80,-1881.44,1155.25,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702133); -- Wowhead 2482 27.6/74.5

-- ======================================================== gameobjects
-- 653120 Sturdy Tree Branch (quest 92702). Wowhead Forever: type 3, display 125420, 2 pins, contains 274617 175/175. no ForeverDB record.
--   EG Link build 71091: type 3, lock 43, loot id 141192, size 6, quest items [274617].
--   Wowhead pins 1.5 yd apart: one spawn.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 653120,3,125420,'Sturdy Tree Branch','','','',6,43,141192,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4097,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=653120);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 653120,0,274617,71091 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=653120 AND `Idx`=0);
--   1 spawn(s) of 2 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702100,653120,1,0,0,'0',0,0,0,-1,4508.05,-1787.67,1260.75,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702100); -- Wowhead 2482 24.9/77.6

-- 656398 Secret Shipment (quest 96786). Wowhead Forever: type 3, display 31, 2 pins, contains 275882 111/111. ForeverDB: seen in Forever, spot 1417 15.5/42.9.
--   EG Link build 71037: type 3, lock 93, loot id 141626, size 1, quest items [275882].
--   Wowhead pins 7 yd apart: one spawn.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 656398,3,31,'Secret Shipment','','','',1,93,141626,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,4098,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=656398);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 656398,0,275882,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=656398 AND `Idx`=0);
--   1 spawn(s) of 2 pins:
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702101,656398,0,0,0,'0',0,0,0,-1,-1162.93,-1428.27,59.05,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702101); -- Wowhead 1417 15.6/42.9

-- 582187 Petrified Tree (quest 92847). Wowhead Forever: type 3, display 114448, 12 pins, contains 254841 328/328. no ForeverDB record.
--   EG Link build 71139: type 3, lock 4088, loot id 136239, size 1.5, quest items [254841].
--   Our template matches EG Link (lock 4088 = spell 1236393 "Öffnen", loot 136239,
--   quest item 254841, size 1.5); it had no spawn and no loot rows.
--   9 spawn(s) of 12 pins (thinned to at least 8 yd apart):
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702102,582187,1,0,0,'0',0,0,0,-1,-2292.23,1176.30,98.86,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702102); -- Wowhead 2652 41.4/28.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702103,582187,1,0,0,'0',0,0,0,-1,-2412.50,938.50,171.96,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702103); -- Wowhead 2652 53.0/37.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702104,582187,1,0,0,'0',0,0,0,-1,-2210.23,1036.90,112.55,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702104); -- Wowhead 2652 48.2/22.7
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702105,582187,1,0,0,'0',0,0,0,-1,-2415.23,1100.45,130.50,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702105); -- Wowhead 2652 45.1/37.7, own cr 276401 8 yd: z 128.70
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702106,582187,1,0,0,'0',0,0,0,-1,-2342.80,991.80,143.30,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702106); -- Wowhead 2652 50.4/32.4
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702107,582187,1,0,0,'0',0,0,0,-1,-2279.93,1067.65,117.12,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702107); -- Wowhead 2652 46.7/27.8
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702108,582187,1,0,0,'0',0,0,0,-1,-2275.83,989.75,132.96,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702108); -- Wowhead 2652 50.5/27.5
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702109,582187,1,0,0,'0',0,0,0,-1,-2435.73,1038.95,138.07,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702109); -- Wowhead 2652 48.1/39.2
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702110,582187,1,0,0,'0',0,0,0,-1,-2296.33,1127.10,102.18,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702110); -- Wowhead 2652 43.8/29.0, own cr 252711 13 yd: z 97.78 CHECK

-- ======================================================== loot (quest items)
-- 218032 -> 253711 Goliath's Wristguards (starts quest 92707, ItemSparse StartQuestID 92707): Wowhead Forever npc page
-- 88/177; QuestRequired 0 (a start item drops without the quest).
DELETE FROM `creature_loot_template` WHERE `Entry`=218032 AND `ItemType`=0 AND `Item`=253711;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (218032,0,253711,49.72,0,1,0,1,1,'quest 92707 start item, Wowhead Forever 88/177');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141192 AND `ItemType`=0 AND `Item`=274617;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141192,0,274617,100,1,1,0,1,1,'653120 Sturdy Tree Branch - quest 92702, Wowhead Forever 175/175 (object page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141626 AND `ItemType`=0 AND `Item`=275882;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141626,0,275882,100,1,1,0,1,1,'656398 Secret Shipment - quest 96786, Wowhead Forever 111/111 (object page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=136239 AND `ItemType`=0 AND `Item`=254841;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (136239,0,254841,100,1,1,0,1,1,'582187 Petrified Tree - quest 92847, Wowhead Forever 328/328 (object page)');

-- ======================================================== vendor
-- 5398 Warug (Magram Village, Desolace) sells 254840 Imbued Tears (quest 92847 objective x3): Wowhead Forever item page sold_by
-- Warug (no price, ItemSparse BuyPrice 0); ForeverDB vendor record of Warug lists 1 item. No stock limit INFERRED.
DELETE FROM `npc_vendor` WHERE `entry`=5398 AND `item`=254840 AND `ExtendedCost`=0 AND `type`=1;
INSERT INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`incrtime`,`ExtendedCost`,`type`,`BonusListIDs`,`PlayerConditionID`,`IgnoreFiltering`,`VerifiedBuild`) VALUES (5398,0,254840,0,0,0,1,NULL,0,0,-1);
UPDATE `creature_template` SET `npcflag`=`npcflag`|128 WHERE `entry`=5398 AND (`npcflag`&128)=0;
-- 92702/92064 giver/ender Fenwick Togglespring 249549 had npcflag 0:
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=249549 AND (`npcflag`&2)=0;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: npcs, objects, spawns and quest-item loot for the missing Forever quests of
-- 2026_11_28_21 (95322, 96559, 92743, 96782, 96781). Built only from Forever data:
--  * Wowhead Forever npc/object/item/quest pages (www.wowhead.com/forever, local crawl ~/forever-data/wowhead/raw,
--    crawled 2026-11-27/28): name, level, classification, type, reaction, faction, map pins, "contained in" counts.
--  * Data from ForeverDB.net, build 1.60.1.71139: npc/object seen in Forever (questie records), quest objective
--    and hand-in spots, item drops_from.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/:
--    creature unit class, HealthModifier (hpMultiplier), display; object type/display/size/Data0-34 and quest items.
--  * Client DB2 of 1.60.1.71139: CreatureDisplayInfo (model of a display), GameObjectDisplayInfo.
--  * Height: terrain height of the extracted .map files at the pin (terrain only, no WMO/vmap), compared with our
--    nearest own spawn ("CHECK" where they differ).
-- INFERRED (no Forever source has them): factions (named per npc), creature_model_info of a new display (from a display
-- of the same model and scale), respawn 300 s (npcs) / 180 s (objects), orientation 0, no wander, no abilities, no gold,
-- no normal loot (only the quest items). VerifiedBuild -1 marks estimated rows. Guids 47702800-47702899.
-- Safe to run again: templates/models/levels/spawns are only added while missing; loot rows are DELETE+INSERT by key.

-- ======================================================== creatures
-- 254644 Personal Survival Pack (quest 96559 ender). Wowhead Forever: level 57, normal, type humanoid (7), react
--   Alliance friendly / Horde neutral, 4 pins 2482 25.4-25.6/74.4-74.6, no display on the page.
--   ForeverDB: seen in Forever (questie), 96559 handed in at 2482 25.5/74.7.
--   EG Link build 71091: unit class 2, hpMultiplier 5.05, display 144486 scale 1, type 7, classification 0.
--   faction 12 INFERRED: 12 = Stormwind, as the quest giver Fenwick Togglespring 249549 (the quest is Alliance only;
--   Wowhead shows it neutral to the Horde, 12 is hostile to them). Model info 0.5/1 INFERRED from display 11686 (same
--   model 1731, scale 1). StaticFlags1 0x100 SESSILE INFERRED (a pack does not walk).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 254644,0,0,'Personal Survival Pack',NULL,NULL,NULL,NULL,0,0,12,2,1,1.14286,1,0,0,2000,2000,1,1,2,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=254644);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 254644,0,0,0,0,0,5.05,1,1,1,0,0,0,0,0,0,0,0,0,256,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=254644 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 254644,0,144486,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=254644);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 144486,0.5,1,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=144486);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 254644,57,57 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=254644);
--   1 spawn: Wowhead 2482 25.5/74.5 (middle of the 4 pins; ForeverDB hand-in spot 25.5/74.7), terrain z 1145.11
--   (own Deadwood Fel-Tender 38 yd away at z 1149.59).
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702800,254644,1,0,0,'0',0,0,0,-1,0,0,4579.80,-1808.51,1145.11,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702800);

-- 266357 Barton (quest 96781: Barton's Scouting Report 275482). Wowhead Forever: level 36, normal, type humanoid (7),
--   react hostile to both, faction Syndicate, 8 pins 1416 60.0-63.5/44.1-46.8.
--   ForeverDB: seen in Forever (questie), spots 1416 61.0/46.3 and 62.3/42.7.
--   EG Link builds 71037/71091: unit class 1, hpMultiplier 1.15, display 144792 scale 1, type 7, classification 0.
--   faction 87 INFERRED: 87 = the Syndicate npcs of Alterac (Syndicate Footpad 2240, Thief 2241, Wizard 2319).
--   Model info 0.306/1.5 INFERRED from displays 1276/1288 (same model 7661, scale 1).
--   Pickpocket loot: 275482 "contained in" Barton 115/115 on Wowhead (pickpocketing), ForeverDB questie drops_from
--   npc 266357. The 3/423 kill drops on Wowhead are left out (below the bar: too few samples to set a rate).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 266357,0,0,'Barton',NULL,NULL,NULL,NULL,0,0,87,0,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=266357);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 266357,0,0,0,0,0,1.15,1,1,1,0,0,0,0,0,266357,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=266357 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 266357,0,144792,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=266357);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 144792,0.306,1.5,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=144792);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 266357,36,36 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=266357);
--   1 spawn (INFERRED: one, at the Wowhead pin nearest the ForeverDB spot 61.0/46.3): Wowhead 1416 60.4/46.7, terrain
--   z 164.45 (own Syndicate Spy 2242 14 yd away at z 163.71).
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702801,266357,0,0,0,'0',0,0,0,-1,0,0,628.27,-907.87,164.45,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47702801);
DELETE FROM `pickpocketing_loot_template` WHERE `Entry`=266357 AND `ItemType`=0 AND `Item`=275482;
INSERT INTO `pickpocketing_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (266357,0,275482,100,1,1,0,1,1,'266357 Barton - quest 96781, Wowhead Forever 115/115 (contained in)');

-- ======================================================== objects
-- 639870 Bloodsail Trunk (quest 95322 objective "Bloodsail Trunk examined"). Template exists (type 3, lock 4363, no
--   chest loot, Data8 quest 95322; EG Link object data 70888-71139 equal). The objective credit of a chest comes from
--   the Forever rule ChestOpenGivesQuestObjectiveCredit (Core/Rules commits of this change set).
--   Spawn: Wowhead 1434 29.9/71.1 (1 pin) = ForeverDB objective spot 29.9/71.1; EG Link positions 29.8/70.9-71.3.
--   Terrain z 47.14 (own Khadgar's Whisker 19 yd away at z 46.02).
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702800,639870,0,0,0,'0',0,0,0,-1,-14193.46,312.84,47.14,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702800);

-- 580100 Conqueror's Helm (quest 92743: Conqueror's Helm 254392). Wowhead Forever: 1 pin 1418 57.1/40.1, item 254392
--   contained in it 164/164. ForeverDB: 92743 objective spot 1418 57.1/40.1, item 254392 drops seen from an object.
--   Template from EG Link builds 70959/71037 (equal): type 3, display 114289 (in GameObjectDisplayInfo), size 1,
--   Data0 43, Data1 136084, Data20 4096, quest item 254392.
--   Spawn: the pin; terrain z 329.37 but our objects 4-10 yd away (Sword of the Barbarian King 144181 z 293.97,
--   Campfire 144180 z 292.77) stand 35 yd lower: z 293.97 INFERRED from 144181, CHECK IN GAME.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 580100,3,114289,'Conqueror''s Helm','','','',1,43,136084,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=580100);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 580100,0,254392,71037 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=580100 AND `Idx`=0);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702801,580100,0,0,0,'0',0,0,0,-1,-6554.57,-3499.53,293.97,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702801);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=136084 AND `ItemType`=0 AND `Item`=254392;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (136084,0,254392,100,1,1,0,1,1,'580100 Conqueror''s Helm - quest 92743, Wowhead Forever 164/164 (object page)');

-- 656100 Blade of House Perenolde / 656101 Royal Aegis of Perenolde (quest 96782). Templates and quest items exist.
--   Wowhead Forever: 656100 pins 1416 38.4-38.5/57.9, item 275635 contained 104/104; 656101 pins 41.4-41.5/40.2, item
--   275636 contained 101/101. ForeverDB: spots 38.5/57.9 and 41.4/40.2, items drop from these objects (questie).
--   Spawns at 38.45/57.9 (terrain z 160.72, own Crushridge Warmonger 3 yd at z 163.59) and 41.45/40.2 (terrain z 139.63,
--   own Solid Chest 3 yd at z 141.79).
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702802,656100,0,0,0,'0',0,0,0,-1,419.20,-293.27,160.72,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702802);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47702803,656101,0,0,0,'0',0,0,0,-1,749.60,-377.27,139.63,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47702803);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141437 AND `ItemType`=0 AND `Item`=275635;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141437,0,275635,100,1,1,0,1,1,'656100 Blade of House Perenolde - quest 96782, Wowhead Forever 104/104 (object page)');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=141438 AND `ItemType`=0 AND `Item`=275636;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (141438,0,275636,100,1,1,0,1,1,'656101 Royal Aegis of Perenolde - quest 96782, Wowhead Forever 101/101 (object page)');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever (Mount Hyjal): what the quests of 2026_11_28_21 need in our world besides the quest rows:
-- Defiling Hound spawns and the Felhound Spike drop (97009), Maerion's quest giver flag (97009) and the two
-- server-side area triggers of 92101 / 93510.
-- Sources:
--  * Data from ForeverDB.net, build 1.60.1.71139 (QuestQuestie.lua: Felhound Spike 276100 drops from Defiling Hound 249230,
--    hound spot 64.4/35.4; QuestForever.lua: Maerion Thaelemaches 267097 starts and ends 97009 at 63.2/25.9).
--  * Wowhead Forever quest page 97009 (www.wowhead.com/forever, crawl 2026-11-28): 139 Defiling Hound pins (uiMap 2482,
--    "source of the requirement"); item 276100: dropped by 249230, 2063 of 5837 = 35.34 %.
--  * Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/), github.com/JIVESCORP/eg-link-output-wowf, build 1.60.1.71139
--    (quests.enUS.json, the client's quest cache): objective 466710 of 92101 = area trigger 40396 "Tobin's spot visited",
--    objective 477683 of 93510 = area trigger 40407 "Tobin's spot on Lake Everstill visited" (type 19, entered).
--  * Client DB2 1.60.1.71139: UiMapAssignment 69032 (uiMap 2482 % -> world), the extracted terrain (data/maps) for z.
--  * QuestieDB Forever player traces: lookup only (confirm the hound spot 64.36/35.43), nothing copied.
-- Compared: the converted hound spots against our Doomguard Xarkul spawns next to them (terrain z equals their z within
--   0.01 yd); the Maerion spot of ForeverDB against our spawn 26709700 (7 yd).
-- Safe to run again: guid / SpawnId ranges are deleted and inserted again, loot rows by key, the update is guarded.
-- Ids: creature guids 47710000-47710015, area trigger SpawnIds 47710900-47710901.

-- 249230 Defiling Hound (template, LootID 249230 and one spawn 24923000 exist). Rule as in 2026_11_28_03: a Wowhead spot
-- is used when a ForeverDB spot or a player trace of the same npc lies in its cluster. ForeverDB and the traces have one
-- spot, 64.4/35.4: the Wowhead pins within 4 % of it are used (18 pins, 16 after merging pins closer than 10 yd). The
-- other 121 Wowhead pins (48-63 / 25-48) have no second source and are left out. Respawn 300 s, wander 5 yd
-- (MovementType 1) INFERRED: the values of our spawn 24923000. Orientation unknown (0).
-- spawns: guids 47710000-47710015 (60.8/35.4, 60.9/33.7, 62.6/38.3, 63.0/32.2, 63.1/32.8, 63.4/33.6, 63.8/32.0, 63.8/33.2, 63.8/34.3, 63.9/37.4, 64.0/34.8, 64.0/38.4, 64.3/35.9, 64.5/35.4, 64.5/37.2, 65.4/38.1)
DELETE FROM `creature` WHERE `guid` BETWEEN 47710000 AND 47710015;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47710000,249230,1,0,0,'0',0,0,0,-1,0,0,5484.80,-3034.45,1557.57,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710001,249230,1,0,0,'0',0,0,0,-1,0,0,5524.15,-3037.92,1552.63,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710002,249230,1,0,0,'0',0,0,0,-1,0,0,5417.68,-3096.96,1582.34,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710003,249230,1,0,0,'0',0,0,0,-1,0,0,5558.87,-3110.85,1565.35,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710004,249230,1,0,0,'0',0,0,0,-1,0,0,5544.98,-3114.33,1564.93,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710005,249230,1,0,0,'0',0,0,0,-1,0,0,5526.47,-3124.75,1561.14,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710006,249230,1,0,0,'0',0,0,0,-1,0,0,5563.50,-3138.64,1565.01,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710007,249230,1,0,0,'0',0,0,0,-1,0,0,5535.72,-3138.64,1561.64,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710008,249230,1,0,0,'0',0,0,0,-1,0,0,5510.26,-3138.64,1557.20,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710009,249230,1,0,0,'0',0,0,0,-1,0,0,5438.51,-3142.11,1578.48,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710010,249230,1,0,0,'0',0,0,0,-1,0,0,5498.69,-3145.58,1563.76,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710011,249230,1,0,0,'0',0,0,0,-1,0,0,5415.37,-3145.58,1580.06,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710012,249230,1,0,0,'0',0,0,0,-1,0,0,5473.23,-3156.00,1569.42,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710013,249230,1,0,0,'0',0,0,0,-1,0,0,5484.80,-3162.95,1577.50,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710014,249230,1,0,0,'0',0,0,0,-1,0,0,5443.14,-3162.95,1579.87,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47710015,249230,1,0,0,'0',0,0,0,-1,0,0,5422.31,-3194.20,1581.74,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1);

-- 276100 Felhound Spike (quest item of 97009): Wowhead Forever 2063/5837 = 35.34 % from 249230 (>= 50 samples), ForeverDB
-- names the same single npc. QuestRequired 1.
DELETE FROM `creature_loot_template` WHERE `Entry`=249230 AND `ItemType`=0 AND `Item`=276100;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(249230,0,276100,35.34,1,1,0,1,1,'Defiling Hound - quest 97009, Wowhead Forever 2063/5837 + ForeverDB questie');
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `Entry`=249230 AND `DifficultyID`=0 AND `LootID`=0;

-- 267097 Maerion Thaelemaches gives and takes 97009 (ForeverDB QuestForever.lua, Wowhead start/end): quest giver flag.
UPDATE `creature_template` SET `npcflag`=2 WHERE `entry`=267097 AND `npcflag`=0;

-- Area triggers 40396 / 40407 (objective type 19 of 92101 / 93510). The client has no record of them (AreaTrigger.db2)
-- and no source names a spot: placed as a 12 yd sphere on the quest's ender object, the spot the quest text sends the
-- player to (INFERRED, the layout of 2026_10_31_93): the Carving 652438 at the Great Lift (Thousand Needles, our spawn
-- 920013016, Wowhead 31.9/24.0) and the Weathered Anchor 654126 on Lake Everstill (Redridge, our spawn 920013019, Wowhead
-- 30.3/57.1). Server-side flag set, so the client is never sent a trigger it does not know. The core credits type 19
-- objectives with the trigger's own id on entry, no script needed. VerifiedBuild 0 in the two template tables (unsigned
-- column), -1 on the spawns.
DELETE FROM `areatrigger_template` WHERE `Id` IN (40396, 40407) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(40396, 1, 1, 0, 0, 0),
(40407, 1, 1, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (40396, 40407) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `AnimKitId`,
    `PositionalSoundKitId`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
    `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `ScriptName`, `VerifiedBuild`) VALUES
(40396, 0, 40396, 1, 0, -1, -1, 0, 0, 0, 12, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', 0),
(40407, 0, 40407, 1, 0, -1, -1, 0, 0, 0, 12, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` IN (47710900, 47710901);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`,
    `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(47710900, 40396, 0, 1, '0', -4671.25, -1838.25, 115.34, 0, 0, 0, 0, '', 'Thousand Needles - Carving on the Great Lift (quest 92101 Lifted by Legacy)', -1),
(47710901, 40407, 0, 0, '0', -9401.18, -2341.4, 56.94, 0, 0, 0, 0, '', 'Redridge Mountains - Weathered Anchor on Lake Everstill (quest 93510 Wake Memories)', -1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever (Riverglades): npcs, objects, spawns and quest-item mechanics for the missing Forever quests
-- of 2026_11_28_21 (94907, 95163, 95982, 96082, 96084; 94974, 94981, 95951 and 96026 need nothing new here).
-- Sources:
--  * Client DB2 1.60.1.71139 (ItemSparse, ItemXItemEffect/ItemEffect, SpellEffect, SpellMisc,
--    SpellCastingRequirements): what each provided quest item casts:
--      268646 Amberhall's Soulstone -> 1283133: dummy + INSTAKILL on the target (target 25), KILL_CREDIT2 271293 to
--             the caster (94907 objective 271293 "Twilight Thrall captured");
--      268521 Swineherd's Staff -> 1289718: dummy on the target only (target 25) (95163 objective 266883);
--      272126 Makeshift Bandages -> 1290242: removes aura 1290240 from a friendly target (target 21) (96082 objective
--             263614 "Wounded Soldier treated");
--      281229 Empty Phial -> 1310594: creates 281228 Filled Freshwater Phial, needs spell focus 2329 (96084).
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf
--    data/wowf/1.60.1.71139/: object 649370 Freshwater Spout (type 8, display 344, size 0.75, Data0 2329 = the focus
--    1310594 needs, Data1 10, Data14-16 1); objective positions of 96084 (-8286.1,-4897.9 = uiMap 2548 62.0/56.3) and
--    96082 (3 credits at -9034.1,-5059 / -9024.8,-5068.9 / -9017,-5060.5 = 2548 65.3/79.4, 65.5/79.1, 65.3/78.9).
--  * Data from ForeverDB.net, build 1.60.1.71139: 96084 objective spots 2548 61.9/56.2 and 62.0/56.4; Wounded Soldier
--    263614 seen at 2548 65.4/79.2; Young Paletusk 258331 and Twilight Thrall 258652 spots equal our spawns.
--  * Wowhead Forever quest pages (www.wowhead.com/forever, local crawl 2026-11-27/28): 96082 objective pins of
--    263614 at 65.2/79.5, 65.4/79.0, 65.5/79.4 (three soldiers), 95982 giver Jasper Geartoggle 260540, the
--    [DNT] Kill Credit: Twilight Thrall 271293 npc page (no location, uncategorized).
--  * Height: terrain / liquid height of the extracted .map files (port of GridMap::getHeight / getLiquidLevel, read
--    only), compared with our nearest own spawns.
-- INFERRED (no Forever source has them):
--  * 271293 template: an invisible kill-credit trigger like 266883 / 272603 (faction 35, display 11686, not
--    selectable, flags_extra 128 trigger, level 1). It needs to exist only because the quest objective points at it.
--  * The spell target conditions (CONDITION_SOURCE_TYPE_SPELL, explicit target entry): the client spells may target
--    any unit (1283133 even kills it), the quest items must only work on the quest npc.
--  * SmartAI of 258331 Young Paletusk and 263614 Wounded Soldier: the client spells 1289718 / 1290242 carry no credit
--    effect, so the hit gives the quest credit to the caster, then the npc despawns (the piglet "runs back", the
--    soldier is "treated") and respawns (normal respawn for the piglets, 30 s for the soldiers).
--  * 2 more Wounded Soldier spawns at the other two EG credit positions (Wowhead shows three pins, we had one), terrain
--    z 39.81 (our own soldier 26361400 4.5 yd from the first position stands at 39.84), orientation 0, faction from
--    the existing template.
--  * Freshwater Spout spawn: at the EG objective position, z 23.03 = water surface (terrain under it 18.01; our own
--    Wildplains Patriarch 3 yd away stands at 23.18), orientation 0, respawn 180 s.
--  * Questgiver flag on Jasper Geartoggle 260540 (npcflag 0 in our world; Wowhead shows him as giver and ender).
-- Guids 47711000-47711999 (used: creature 47711000-47711001, gameobject 47711000). VerifiedBuild -1 marks estimated rows.
-- Safe to run again: templates/spawns are only added while missing; smart_scripts and conditions are DELETE+INSERT by
-- key; the flag updates are guarded on the old value.

-- ======================================================== 94907 A Small Favor
-- 271293 [DNT] Kill Credit: Twilight Thrall (objective of 94907, credited by spell 1283133 effect 2 KILL_CREDIT2).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 271293,0,0,'[DNT] Kill Credit: Twilight Thrall',NULL,NULL,NULL,NULL,0,0,35,0,1,1.14286,1,0,0,2000,2000,1,1,1,33554432,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,128,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=271293);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 271293,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=271293 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 271293,0,11686,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=271293);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 271293,1,1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=271293);
-- Amberhall's Soulstone (1283133) only on the Twilight Thrall 258652 (our spawn 47702633 at 2548 26.5/47.8, the
-- Wowhead pin and ForeverDB spot of the objective).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=1283133;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,1283133,0,0,31,1,3,258652,0,'',0,0,0,'','Amberhall''s Soulstone (quest 94907) - explicit target must be Twilight Thrall 258652');

-- ======================================================== 95163 Drive Them Back
-- Swineherd's Staff (1289718) only on Young Paletusk 258331 (11 spawns in our world, at the ForeverDB objective spots).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=1289718;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,1289718,0,0,31,1,3,258331,0,'',0,0,0,'','Swineherd''s Staff (quest 95163) - explicit target must be Young Paletusk 258331');
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=258331 AND `AIName`='' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=258331 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(258331,0,0,1,'',8,0,100,0,1289718,0,0,0,0,'',33,266883,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Young Paletusk - On spellhit Swineherd''s Staff - Quest credit Drive Them Back (95163)'),
(258331,0,1,0,'',61,0,100,0,0,0,0,0,0,'',41,1500,0,0,0,0,0,0,'',1,0,0,0,0,'',0,0,0,0,'Young Paletusk - Linked - Despawn in 1.5 s (driven back)');

-- ======================================================== 95982 Not My Circus
UPDATE `creature_template` SET `npcflag`=2 WHERE `entry`=260540 AND `npcflag`=0;

-- ======================================================== 96082 Doctor's Orderly
-- Makeshift Bandages (1290242) only on the Wounded Soldier 263614.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=1290242;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,1290242,0,0,31,1,3,263614,0,'',0,0,0,'','Makeshift Bandages (quest 96082) - explicit target must be Wounded Soldier 263614');
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=263614 AND `AIName`='' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=263614 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(263614,0,0,1,'',8,0,100,0,1290242,0,0,0,0,'',33,263614,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Wounded Soldier - On spellhit Makeshift Bandages - Quest credit Doctor''s Orderly (96082)'),
(263614,0,1,0,'',61,0,100,0,0,0,0,0,0,'',41,2000,30,0,0,0,0,0,'',1,0,0,0,0,'',0,0,0,0,'Wounded Soldier - Linked - Despawn in 2 s, respawn in 30 s (treated)');
-- 2 more soldiers at the EG credit positions 2 and 3 (the first one is our spawn 26361400).
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47711000,263614,0,0,0,'0',0,0,0,-1,0,0,-9024.80,-5068.90,39.81,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47711000);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47711001,263614,0,0,0,'0',0,0,0,-1,0,0,-9017.00,-5060.50,39.81,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47711001);

-- ======================================================== 96084 Something's in the Water
-- 649370 Freshwater Spout: spell focus 2329 for the Empty Phial (1310594). Template from EG Link (not in our world).
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 649370,8,344,'Freshwater Spout','','','',0.75,2329,10,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=649370);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47711000,649370,0,0,0,'0',0,0,0,-1,-8286.10,-4897.90,23.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47711000);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: server-side area triggers for the "find the place" objectives of the Shen'dralas quests 92914 Strange
-- Pylons (Western / Eastern / Temple pylon found) and 93341 Forlorn Gardens (Pedestal examined). Both quests are added in
-- 2026_11_28_21. Their objectives are of type 19 (AREA_TRIGGER_ENTER) on the area trigger ids 39990, 39991, 39992 and
-- 40275, which neither the client nor our DB has, so the core needs its own triggers with these ids.
-- Sources:
--  * Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/), build 1.60.1.71139 (quests / objectives): objective ids, trigger ids,
--    and the spots where players got the credit: eastern -2214.8,529.8, temple -2953.6,1051, pedestal -2988.3,579.8
--    (one sample each). The western pylon has no credit spot (it is the pylon that starts the quest); quest 96018's
--    "Western pylon repaired" credit happened at -2384.0,1124.5.
--  * Data from ForeverDB.net, build 1.60.1.71139: the same spots on the Shen'dralas map 2652 (eastern 73.0/23.3,
--    temple 47.4/77.9, pedestal 70.4/79.8); 92914 offered at 43.6/34.4 (the western pylon).
--  * Our world DB (Forever spawns): Shen'dralar Pylon 577959 at -2381.75,1128.33,133.1 (and 108.16 below it), Shen'dralar
--    Pylon 577960 at -2217.2,520.3,175.0, Shard Guard 252696 at -2949.6,1049.2,141.1 at the temple pylon, Rowdy Rose
--    254566 at -2972.8,563.5,152.2 near the pedestal; those give the z values.
-- INFERRED: shape and size. Every trigger is a cylinder (radius 12, tall enough for the unknown exact height); the western
-- one sits on the pylon object 577959 and spans both of its spawns; the others on the credit spots above.
-- Server-side flag set (Flags 1), so the client is never sent a trigger it does not know (same as 2026_11_13_38).
-- Safe to run again: DELETE + INSERT by id.
DELETE FROM `areatrigger_template` WHERE `Id` IN (39990, 39991, 39992, 40275) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(39990, 1, 1, 0, 0, 0),
(39991, 1, 1, 0, 0, 0),
(39992, 1, 1, 0, 0, 0),
(40275, 1, 1, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (39990, 39991, 39992, 40275) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `AnimKitId`,
    `PositionalSoundKitId`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
    `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `ScriptName`, `VerifiedBuild`) VALUES
(39990, 1, 39990, 1, 0, -1, -1, 0, 0, 4, 12, 12, 60, 60, -35, -35, 0, 0, 0, 0, 0, '', 0),
(39991, 1, 39991, 1, 0, -1, -1, 0, 0, 4, 12, 12, 50, 50, -25, -25, 0, 0, 0, 0, 0, '', 0),
(39992, 1, 39992, 1, 0, -1, -1, 0, 0, 4, 12, 12, 50, 50, -25, -25, 0, 0, 0, 0, 0, '', 0),
(40275, 1, 40275, 1, 0, -1, -1, 0, 0, 4, 12, 12, 60, 60, -30, -30, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 47712000 AND 47712003;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`,
    `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(47712000, 39990, 1, 1, '0', -2381.75, 1128.33, 133.1, 0, 0, 0, 0, '', 'Shen''dralas - western pylon (quest 92914 Strange Pylons, Western pylon found)', -1),
(47712001, 39991, 1, 1, '0', -2214.8, 529.8, 175.0, 0, 0, 0, 0, '', 'Shen''dralas - eastern pylon (quest 92914 Strange Pylons, Eastern pylon found)', -1),
(47712002, 39992, 1, 1, '0', -2953.6, 1051.0, 141.1, 0, 0, 0, 0, '', 'Shen''dralas - temple pylon (quest 92914 Strange Pylons, Temple pylon found)', -1),
(47712003, 40275, 1, 1, '0', -2988.3, 579.8, 152.2, 0, 0, 0, 0, '', 'Forlorn Gardens - pedestal (quest 93341 Forlorn Gardens, Pedestal examined)', -1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: npcs, objects, spawns and quest-item loot for the missing Kalimdor Forever quests of
-- 2026_11_28_21 (91497, 97536, 98231) and the new ender of 3505. Built only from Forever data:
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.<build>/:
--    creature_details (type, unit class, hpMultiplier, display and scale), creatures (levels).
--  * Data from ForeverDB.net, build 1.60.1.71139: npc/object seen in Forever, seen spots, item drops (questie records).
--  * Wowhead Forever npc/item/quest pages (www.wowhead.com/forever, local crawl 2026-11-27/28): quest giver/ender,
--    "contained in" counts, the quest's source map points.
--  * Client DB2 1.60.1.71139: CreatureDisplayInfo (model of a display), ItemSparse (quest items), Spell/SpellEffect
--    1303853 (Crate of Radioactive Refuse 278194: summons Gnomish Garbage 666694, KILL_CREDIT 269319 to the party).
--  * Height: terrain height of the extracted .map files at the pin (terrain only, no WMO/vmap), compared with our
--    nearest own spawns.
-- INFERRED (no Forever source has them): factions, unit flags, creature_model_info of a new display, respawn 300 s
-- (npcs) / 180 s (objects), orientation 0, no wander, no gold, no normal loot (only the quest items), drop chance 100 %
-- of the seals (named single npcs, no counts). VerifiedBuild -1 marks estimated rows. Guids 47713000-47713999.
-- Safe to run again: templates/models/levels/spawns are only added while missing; loot rows are DELETE+INSERT by key,
-- LootID updates are guarded on the old value 0.

-- ======================================================== creatures
-- 247449 Sin'dorei Tome of Summoning (gives/takes 91497, gives 91500/91538, takes 3505).
--   EG Link build 70959: type 10, unit class 1, hpMultiplier 1.35, display 130536 scale 0.1, classification 0.
--   ForeverDB: seen in Forever, starts 91497/91500, ends 3505 (QuestForever), spot 1447 59.5/31.3.
--   Wowhead Forever: starts 91497, 91500, 91538, ends 3505 and 91497; no level, no pins.
--   faction 35 / npcflag 2 / unit_flags 768 (immune to players and npcs; flag 2 is not allowed in creature_template) / StaticFlags1 0x100
--   SESSILE INFERRED (a book that gives quests). Level 53 INFERRED (= the level of 3505 and 91497 on Wowhead).
--   Model info 0.5/1 INFERRED (no other display of model 16152 in the core).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 247449,0,0,'Sin''dorei Tome of Summoning',NULL,NULL,NULL,NULL,0,0,35,2,1,1.14286,1,0,0,2000,2000,1,1,1,768,2048,0,0,0,10,0,'',0,1,0,0,0,0,1,0,0,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=247449);
UPDATE `creature_template` SET `unit_flags`=768 WHERE `entry`=247449 AND `unit_flags`=770; -- a first version of this file inserted 770
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 247449,0,0,0,0,0,1.35,1,1,1,0,0,0,0,0,0,0,0,0,256,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=247449 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 247449,0,130536,0.1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=247449);
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 130536,0.5,1,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `DisplayID`=130536);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 247449,53,53 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=247449);
--   1 spawn: the ForeverDB spot 1447 59.5/31.3 is 4283.34/-6294.23, 0.5 yd from our Kaldorei Tome of Summoning 151286
--   (4283.19/-6294.65/96.52, guid 30048460, the classic ender of 3505): the npc stands at the tome's place; its z and
--   orientation are taken from that object (terrain z 95.58 there).
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713000,247449,1,0,0,'0',0,0,0,-1,0,0,4283.19,-6294.65,96.52,0.279253,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47713000);

-- 246991 Magister Hawkhelm (drops the Seal of the Warrior 246721 for 91497). Template, model and loot 246721 (64 %)
--   exist; no spawn and no level row so far.
--   EG Link 70790-70959: display 144436 scale 1.1, level 53 (creatures.json, 70959).
--   ForeverDB: seen in Forever, spots 1447 55.1/27.4 and 56.4/25.7, drops 246721.
--   Wowhead quest 91497: source pins of 246721 at 1447 56.3/29.5, 56.4/28.8, 56.7/27.2.
--   1 spawn (INFERRED: one, at the middle Wowhead pin 56.4/28.8, 1.9 yd from the ForeverDB-confirmed area): 4367.87/
--   -6137.03, terrain z 123.75 (own Blood Elf Surveyor 1.7 yd away at z 123.85). The classic Magister Hawkhelm 6647
--   (guid 20051855, 4297/-6241) stays: Forever's 3505 still asks for him.
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 246991,53,53 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=246991);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713001,246991,1,0,0,'0',0,0,0,-1,0,0,4367.87,-6137.03,123.75,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=47713001);

-- 247006 Lieutenant Suncrest -> Seal of the Warden 246725, 247013 Ranger Lydrea -> Seal of the Ranger 246722 (91497).
--   Templates and spawns exist (guids 47702700/47702701), no loot so far. ForeverDB: 246725 drops from 247006, 246722
--   from 247013 (questie); Wowhead quest 91497: the same npcs are the source pins of these seals. Chance 100 % INFERRED.
UPDATE `creature_template_difficulty` SET `LootID`=247006 WHERE `Entry`=247006 AND `DifficultyID`=0 AND `LootID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=247013 WHERE `Entry`=247013 AND `DifficultyID`=0 AND `LootID`=0;
DELETE FROM `creature_loot_template` WHERE `Entry`=247006 AND `ItemType`=0 AND `Item`=246725;
DELETE FROM `creature_loot_template` WHERE `Entry`=247013 AND `ItemType`=0 AND `Item`=246722;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(247006,0,246725,100,1,1,0,1,1,'247006 Lieutenant Suncrest - quest 91497, ForeverDB + Wowhead source pin, chance INFERRED'),
(247013,0,246722,100,1,1,0,1,1,'247013 Ranger Lydrea - quest 91497, ForeverDB + Wowhead source pin, chance INFERRED');

-- 269319 Experimental Refuse discarded: kill credit of 97536, given by spell 1303853 of the Crate of Radioactive
--   Refuse 278194 (client SpellEffect: KILL_CREDIT 269319, party within 23 yd). Never spawned; the quest objective
--   only needs the template. Not in EG Link / ForeverDB / Wowhead as an npc: the whole row is INFERRED as the credit
--   template 271182 of the core (invisible display 11686, faction 35, flags_extra 128 trigger).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 269319,0,0,'Experimental Refuse discarded',NULL,NULL,NULL,NULL,0,0,35,0,1,1.14286,1,0,0,2000,2000,1,1,1,33554432,2048,0,0,0,1,0,'',0,1,0,0,0,0,1,0,128,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=269319);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 269319,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=269319 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 269319,0,11686,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=269319);

-- ======================================================== objects
-- 671644 Wyrmtail (Wyrmtail 280092 for 98231, Dustwallow Marsh).
--   ForeverDB: seen in Forever, 280092 drops from it, spots 1445 49.4/69.8, 41.5/72.2, 42.3/72.9, 43.6/75.5, 44.8/78.1,
--   45.8/83.2 (questie). Wowhead item 280092: contained in 671644 2686/2686. Not in EG Link object_details.
--   Template INFERRED from the classic Wyrmtail 186463 of the core (type 3, display 391, "Collecting", lock 259,
--   consumable, quest-only interaction flag 4); loot id 671644 and Data8 (quest) 98231 as the Forever quest objects
--   (e.g. Ancient Sword 618822). 6 spawns at the ForeverDB spots, terrain z of the .map files.
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 671644,3,391,'Wyrmtail','','Collecting','',1,259,671644,0,1,0,0,0,0,98231,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=671644);
INSERT INTO `gameobject_template_addon` (`entry`,`faction`,`flags`,`mingold`,`maxgold`,`artkit0`,`artkit1`,`artkit2`,`artkit3`,`artkit4`,`WorldEffectID`,`AIAnimKitID`)
SELECT 671644,0,4,0,0,0,0,0,0,0,0,0 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template_addon` WHERE `entry`=671644);
INSERT INTO `gameobject_questitem` (`GameObjectEntry`,`Idx`,`ItemId`,`VerifiedBuild`) SELECT 671644,0,280092,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_questitem` WHERE `GameObjectEntry`=671644 AND `Idx`=0);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=671644 AND `ItemType`=0 AND `Item`=280092;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES (671644,0,280092,100,1,1,0,1,1,'671644 Wyrmtail - quest 98231, Wowhead Forever 2686/2686 (item page)');
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713002,671644,1,0,0,'0',0,0,0,-1,-4476.33,-3568.5,42.25,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713002);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713003,671644,1,0,0,'0',0,0,0,-1,-4560.33,-3153.75,32.46,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713003);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713004,671644,1,0,0,'0',0,0,0,-1,-4584.83,-3195.75,41.54,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713004);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713005,671644,1,0,0,'0',0,0,0,-1,-4675.83,-3264.0,30.78,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713005);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713006,671644,1,0,0,'0',0,0,0,-1,-4766.83,-3327.0,33.92,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713006);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 47713007,671644,1,0,0,'0',0,0,0,-1,-4945.33,-3379.5,39.03,0,0,0,0,1,180,255,1,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=47713007);
