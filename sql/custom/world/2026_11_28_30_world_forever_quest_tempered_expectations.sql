-- WoW Forever quest 96060 Tempered Expectations: sources, quest, German texts, chain, proxy credit, map markers.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 96060 Tempered Expectations (Shen'dralas, Vindael 254717): kill-credit npc, target restriction of
-- the quest item spell, the Prowler template and spawns of the three proxy creatures. The quest itself is in the next section.
-- Sources:
--  * Client DB2 1.60.1.71139: item 271992 Phantasmal Blade -> ItemXItemEffect 164165 -> ItemEffect 231983 -> spell
--    1289866 Phantasmal Blade: effect 0 INSTAKILL on the enemy target (target 6), effect 1 KILL_CREDIT2 263491 to the
--    caster (target 1), SpellAuraRestrictions TargetAuraState 6 (target below 25 % health, set natively by the core),
--    range index 2, cooldown 3 s. No hotfix rows override it. So the quest mechanic is native: bring the animal below
--    25 % health, use the blade, it dies and the caster gets credit 263491.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.71139/:
--    255174 Blind Screecher, 255207 Prowler and 263681 Bear all list proxyCreatureIds [263491] (the quest credit);
--    Prowler 255207: hostile (reaction 2), levels 41 (5x) and 43 (1x), family 2, display 599 scale 1.2,
--    creatureDifficultyId 336122, hpMultiplier 1.0; Blind Screecher / Bear levels 41-42, hostile.
--  * Wowhead Forever quest page 96060 (www.wowhead.com/forever, local crawl 2026-11-28): objective 263491 with the
--    members Blind Screecher 255174, Prowler 255207, Bear 263681 and the npc "[DNT] Kill Credit: Shen'dralas wildlife
--    slain with the blade" 263491; objective map pins (uiMap 2652 Shen'dralas): 148 Blind Screecher, 53 Prowler,
--    80 Bear.
--  * Data from ForeverDB.net, build 1.60.1.71139: 96060 objective seen spots (2652 46.6/50.8 .. 53.0/57.8, 9 spots),
--    inside the pinned area.
--  * QuestieDB Forever player traces of 255174 / 255207 / 263681 (lookup only, nothing copied): used only to confirm
--    that a Wowhead pin is a real Forever spawn place.
--  * Height: terrain height of the extracted .map files (port of GridMap::getHeight, read only), checked against the
--    navmesh (mmaps, Detour poly snap) and, on 91 of our own spawns in the area, against their z (median diff 0.0).
-- INFERRED (no Forever source has them):
--  * 263491 template: an invisible kill-credit trigger like 271293 (faction 35, display 11686, not selectable,
--    flags_extra 128 trigger, level 1). It must exist only because the quest objective points at it.
--  * The spell target condition (CONDITION_SOURCE_TYPE_SPELL, explicit target entry 255174 OR 255207 OR 263681): the
--    client spell may hit any enemy below 25 % health, and its KILL_CREDIT2 would credit the quest for any kill. The
--    quest text ("execute 8 wildlife in Shen'dralas") and the proxy list of EG and Wowhead name exactly these three.
--    263491 is deliberately not set as KillCredit1 of the three npcs: normal kills must not count.
--  * Prowler 255207 (AnoCore template: faction 35 friendly, level 60, family 0, scale 1): faction 16 (hostile monster,
--    like 255174 / 263681) from EG's hostile reaction, without it the blade (enemy target) can't hit it; level 41-43,
--    family 2, scale 1.2, CreatureDifficultyID 336122 from EG. Guarded on the old values.
--  * Spawns: Wowhead pins that a QuestieDB trace point of the same npc confirms within 20 yd, thinned to one spawn per
--    35 yd per species and 10 yd to any other species (and to our Prowler 25520700); x/y from uiMap 2652
--    (UiMapAssignment 69778: x -3266.666..-1900, y -25..2025), z = terrain height (every point within 2.5 yd of the
--    navmesh, all on it), orientation 0, respawn 300 s, wander 5 yd (random movement), like the Hyjal spawns of 2026_11_28_20.
--    42 Blind Screecher, 11 Prowler, 26 Bear.
-- Guids 47716000-47716999 (used: creature 47716000-47716078). VerifiedBuild -1 marks estimated rows.
-- Safe to run again: the template is added only while missing, the npc fixes are guarded on the old values, the
-- conditions and spawns are DELETE + INSERT by key / guid range.

-- 263491 [DNT] Kill Credit: Shen'dralas wildlife slain with the blade (objective of 96060, credited by spell 1289866
-- effect 1 KILL_CREDIT2).
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 263491,0,0,'[DNT] Kill Credit: Shen''dralas wildlife slain with the blade',NULL,NULL,NULL,NULL,0,0,35,0,1,1.14286,1,0,0,2000,2000,1,1,1,33554432,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,128,'',NULL,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=263491);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`)
SELECT 263491,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_difficulty` WHERE `Entry`=263491 AND `DifficultyID`=0);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`)
SELECT 263491,0,11686,1,1,-1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID`=263491);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`)
SELECT 263491,1,1 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `creature_classic_level` WHERE `entry`=263491);

-- Phantasmal Blade (1289866) only on the three Shen'dralas animals of the quest (OR: ElseGroup 0 / 1 / 2).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=1289866;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,1289866,0,0,31,1,3,255174,0,'',0,0,0,'','Phantasmal Blade (quest 96060) - explicit target must be Blind Screecher 255174'),
(17,0,1289866,0,1,31,1,3,255207,0,'',0,0,0,'','Phantasmal Blade (quest 96060) - or Prowler 255207'),
(17,0,1289866,0,2,31,1,3,263681,0,'',0,0,0,'','Phantasmal Blade (quest 96060) - or Bear 263681');

-- Prowler 255207: hostile level 41-43 cat as EG saw it (AnoCore template had a friendly level 60 placeholder).
UPDATE `creature_template` SET `faction`=16,`family`=2 WHERE `entry`=255207 AND `faction`=35 AND `family`=0;
UPDATE `creature_classic_level` SET `level_min`=41,`level_max`=43 WHERE `entry`=255207 AND `level_min`=60 AND `level_max`=60;
UPDATE `creature_template_difficulty` SET `CreatureDifficultyID`=336122 WHERE `Entry`=255207 AND `DifficultyID`=0 AND `CreatureDifficultyID`=0;
UPDATE `creature_template_model` SET `DisplayScale`=1.2 WHERE `CreatureID`=255207 AND `Idx`=0 AND `CreatureDisplayID`=599 AND `DisplayScale`=1;

-- Spawns: 47716000-47716041 Blind Screecher 255174, 47716042-47716052 Prowler 255207, 47716053-47716078 Bear 263681.
DELETE FROM `creature` WHERE `guid` BETWEEN 47716000 AND 47716078;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47716000,255174,1,0,0,'0',0,0,0,-1,0,0,-2795.17,1405.90,60.76,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716001,255174,1,0,0,'0',0,0,0,-1,0,0,-2602.47,1332.10,107.24,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716002,255174,1,0,0,'0',0,0,0,-1,0,0,-2601.10,1254.20,96.35,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716003,255174,1,0,0,'0',0,0,0,-1,0,0,-2531.40,1219.35,108.71,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716004,255174,1,0,0,'0',0,0,0,-1,0,0,-2629.80,1190.65,87.85,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716005,255174,1,0,0,'0',0,0,0,-1,0,0,-2558.73,1188.60,96.47,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716006,255174,1,0,0,'0',0,0,0,-1,0,0,-2590.17,1172.20,88.25,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716007,255174,1,0,0,'0',0,0,0,-1,0,0,-2532.77,1149.65,110.07,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716008,255174,1,0,0,'0',0,0,0,-1,0,0,-2579.23,1137.35,98.67,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716009,255174,1,0,0,'0',0,0,0,-1,0,0,-2648.93,1120.95,89.71,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716010,255174,1,0,0,'0',0,0,0,-1,0,0,-2751.43,1104.55,94.97,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716011,255174,1,0,0,'0',0,0,0,-1,0,0,-2531.40,1102.50,125.19,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716012,255174,1,0,0,'0',0,0,0,-1,0,0,-2568.30,1100.45,109.09,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716013,255174,1,0,0,'0',0,0,0,-1,0,0,-2618.87,1096.35,97.89,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716014,255174,1,0,0,'0',0,0,0,-1,0,0,-2663.97,1084.05,97.26,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716015,255174,1,0,0,'0',0,0,0,-1,0,0,-2704.97,1075.85,95.39,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716016,255174,1,0,0,'0',0,0,0,-1,0,0,-2588.80,1069.70,108.03,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716017,255174,1,0,0,'0',0,0,0,-1,0,0,-2530.03,1065.60,122.55,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716018,255174,1,0,0,'0',0,0,0,-1,0,0,-2778.77,1063.55,110.93,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716019,255174,1,0,0,'0',0,0,0,-1,0,0,-2635.27,1055.35,100.46,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716020,255174,1,0,0,'0',0,0,0,-1,0,0,-2739.13,1049.20,102.51,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716021,255174,1,0,0,'0',0,0,0,-1,0,0,-2687.20,1032.80,93.89,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716022,255174,1,0,0,'0',0,0,0,-1,0,0,-2620.23,1014.35,102.01,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716023,255174,1,0,0,'0',0,0,0,-1,0,0,-2755.53,1014.35,102.43,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716024,255174,1,0,0,'0',0,0,0,-1,0,0,-2717.27,1010.25,95.88,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716025,255174,1,0,0,'0',0,0,0,-1,0,0,-2650.30,991.80,90.92,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716026,255174,1,0,0,'0',0,0,0,-1,0,0,-2612.03,977.45,104.44,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716027,255174,1,0,0,'0',0,0,0,-1,0,0,-2696.77,975.40,88.58,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716028,255174,1,0,0,'0',0,0,0,-1,0,0,-2737.77,954.90,90.67,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716029,255174,1,0,0,'0',0,0,0,-1,0,0,-2644.83,952.85,88.85,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716030,255174,1,0,0,'0',0,0,0,-1,0,0,-2606.57,930.30,96.84,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716031,255174,1,0,0,'0',0,0,0,-1,0,0,-2709.07,926.20,82.77,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716032,255174,1,0,0,'0',0,0,0,-1,0,0,-2665.33,924.15,79.90,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716033,255174,1,0,0,'0',0,0,0,-1,0,0,-2747.33,903.65,85.09,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716034,255174,1,0,0,'0',0,0,0,-1,0,0,-2685.83,891.35,79.26,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716035,255174,1,0,0,'0',0,0,0,-1,0,0,-2609.30,889.30,92.94,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716036,255174,1,0,0,'0',0,0,0,-1,0,0,-2922.27,874.95,115.16,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716037,255174,1,0,0,'0',0,0,0,-1,0,0,-2717.27,870.85,76.18,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716038,255174,1,0,0,'0',0,0,0,-1,0,0,-2661.23,860.60,76.70,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716039,255174,1,0,0,'0',0,0,0,-1,0,0,-2629.80,836.00,77.47,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716040,255174,1,0,0,'0',0,0,0,-1,0,0,-2590.17,821.65,83.19,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716041,255174,1,0,0,'0',0,0,0,-1,0,0,-2914.07,817.55,100.88,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716042,255207,1,0,0,'0',0,0,0,-1,0,0,-2560.10,1118.90,109.87,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716043,255207,1,0,0,'0',0,0,0,-1,0,0,-2579.23,1088.15,108.93,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716044,255207,1,0,0,'0',0,0,0,-1,0,0,-2684.47,1084.05,94.87,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716045,255207,1,0,0,'0',0,0,0,-1,0,0,-2614.77,1071.75,101.62,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716046,255207,1,0,0,'0',0,0,0,-1,0,0,-2543.70,1065.60,119.56,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716047,255207,1,0,0,'0',0,0,0,-1,0,0,-2754.17,1032.80,101.99,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716048,255207,1,0,0,'0',0,0,0,-1,0,0,-2576.50,1030.75,114.63,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716049,255207,1,0,0,'0',0,0,0,-1,0,0,-2639.37,1012.30,94.43,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716050,255207,1,0,0,'0',0,0,0,-1,0,0,-2648.93,975.40,90.66,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716051,255207,1,0,0,'0',0,0,0,-1,0,0,-2726.83,920.05,83.77,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716052,255207,1,0,0,'0',0,0,0,-1,0,0,-2643.47,897.50,84.47,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716053,263681,1,0,0,'0',0,0,0,-1,0,0,-2769.20,1120.95,93.37,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716054,263681,1,0,0,'0',0,0,0,-1,0,0,-2741.87,1096.35,96.69,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716055,263681,1,0,0,'0',0,0,0,-1,0,0,-2761.00,1065.60,104.20,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716056,263681,1,0,0,'0',0,0,0,-1,0,0,-2655.77,1061.50,97.18,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716057,263681,1,0,0,'0',0,0,0,-1,0,0,-2717.27,1061.50,97.94,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716058,263681,1,0,0,'0',0,0,0,-1,0,0,-2807.47,1061.50,129.86,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716059,263681,1,0,0,'0',0,0,0,-1,0,0,-2584.70,1057.40,111.45,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716060,263681,1,0,0,'0',0,0,0,-1,0,0,-2629.80,1026.65,98.56,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716061,263681,1,0,0,'0',0,0,0,-1,0,0,-2674.90,1002.05,87.10,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716062,263681,1,0,0,'0',0,0,0,-1,0,0,-2730.93,1002.05,98.61,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716063,263681,1,0,0,'0',0,0,0,-1,0,0,-2674.90,963.10,82.50,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716064,263681,1,0,0,'0',0,0,0,-1,0,0,-2713.17,948.75,87.19,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716065,263681,1,0,0,'0',0,0,0,-1,0,0,-2646.20,940.55,87.35,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716066,263681,1,0,0,'0',0,0,0,-1,0,0,-2576.50,915.95,110.28,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716067,263681,1,0,0,'0',0,0,0,-1,0,0,-2743.23,915.95,84.26,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716068,263681,1,0,0,'0',0,0,0,-1,0,0,-2706.33,903.65,77.92,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716069,263681,1,0,0,'0',0,0,0,-1,0,0,-2666.70,899.55,79.38,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716070,263681,1,0,0,'0',0,0,0,-1,0,0,-2763.73,885.20,86.86,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716071,263681,1,0,0,'0',0,0,0,-1,0,0,-2950.97,883.15,124.74,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716072,263681,1,0,0,'0',0,0,0,-1,0,0,-2800.63,872.90,86.85,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716073,263681,1,0,0,'0',0,0,0,-1,0,0,-2695.40,860.60,77.76,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716074,263681,1,0,0,'0',0,0,0,-1,0,0,-2642.10,852.40,77.60,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716075,263681,1,0,0,'0',0,0,0,-1,0,0,-2747.33,836.00,83.99,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716076,263681,1,0,0,'0',0,0,0,-1,0,0,-2859.40,758.10,107.71,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716077,263681,1,0,0,'0',0,0,0,-1,0,0,-2978.30,756.05,119.22,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1),
(47716078,263681,1,0,0,'0',0,0,0,-1,0,0,-2888.10,737.60,111.37,0,300,5.0,0,100,1,NULL,NULL,NULL,NULL,'',NULL,-1);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 96060 Tempered Expectations (Shen'dralas, both sides): all its quest tables. The credit npc, the
-- blade's target restriction and the spawns of the three animals are in the section above, the link 93546 -> 96060 in the chain section.
-- Sources (giver/ender, level, objective and rewards confirmed by two Forever sources or stated by the client):
--  * Wowhead Forever quest page 96060 (www.wowhead.com/forever, local crawl 2026-11-28): title, objective, description,
--    progress and completion texts, level 42, requires level 35, side both, start/end Vindael 254717, provided item
--    271992 Phantasmal Blade, choice rewards 272181 / 272180 / 272179, xp 3450, objective 8x 263491.
--  * Data from ForeverDB.net, build 1.60.1.71139: quest new in Forever (QuestForever/Quests/QuestAtt), level 42, min
--    level 35, giver/ender 254717 (seen at 2652 42.1/78.9), reward_choice 272181 / 272180 / 272179.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), data/wowf/1.60.1.71139/quests.enUS.json: questType 2, flags
--    36700160, startItemId 271992, xpDifficulty 5, objective id 471880 (monster 263491, amount 8, storageIndex 1,
--    "Shen'dralas wildlife slain with the blade"), zone 16651, race mask all.
--  * Client DB2 1.60.1.71139: QuestV2 96060 present; QuestXP level 42 difficulty 5 = 3450 xp (= Wowhead); ItemSparse
--    271992, 272179-272181.
-- INFERRED / deliberate:
--  * FlagsEx 0 instead of Blizzard's 16384 (QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY): the blade's KILL_CREDIT2 effect gives
--    the credit with an empty victim guid, and Player::KilledMonsterCredit skips MONSTER objectives of quests with that
--    flag when the victim guid is empty, so with Blizzard's value the quest could never be completed in our core. The
--    only way to the credit is the blade (target condition in the sources section), so the flag is not needed here.
-- Safe to run again: every quest table is DELETE + INSERT by quest id.

-- 96060 Tempered Expectations (level 42, min level 35)
DELETE FROM `quest_template` WHERE `ID`=96060;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`) VALUES
(96060,2,0,0,16651,0,0,0,5,1,0,1,0,0,271992,36700160,0,0,18446744073709551615,7,7,7,7,7,890,878,-2,'Tempered Expectations','Use the Phantasmal Blade to execute 8 wildlife in Shen''dralas, then return to Vindael at the temple.','Let me be the first to share that I was a master swordsman in life. I forged weapons by day and wielded them by night.$B$BAs you are quite well aware, my relationship with this particular blade is now extraordinarily complicated. Though I think I could swing it around, I''m not convinced it would be of much use unless I was fighting other spirits. Is that really of any value to me in Shen''dralas?$B$BNonetheless, I would like its capabilities tested and I think our forests could use a gentle culling.','','',0,272181,1,272180,1,272179,1);
DELETE FROM `quest_objectives` WHERE `QuestID`=96060;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(471880,96060,0,0,1,263491,8,0,0,0,0,0,1,'Shen''dralas wildlife slain with the blade',0);
DELETE FROM `quest_template_addon` WHERE `ID`=96060;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (96060,0,0,0,1,0);
DELETE FROM `quest_request_items` WHERE `ID`=96060;
INSERT INTO `quest_request_items` (`ID`,`CompletionText`,`VerifiedBuild`) VALUES (96060,'How has that blade been working out for you?',0);
DELETE FROM `quest_offer_reward` WHERE `ID`=96060;
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (96060,'Marvelous! Spectacular even! After all these years, I am delighted to hear that this sword managed to shed blood at least once in its existence.$B$BAnd those ghosts you saw--what an unexpected, peculiar surprise. I am less enthusiastic about that, as it likely means we will need to eradicate those same creatures a second time if they have managed to entangle themselves in our spirit realm.$B$BNot a task I intend to bother you with, at least not today. Carry on with whatever it is you are doing here.',0);
DELETE FROM `quest_classic_money` WHERE `ID`=96060;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (96060,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=96060;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (96060,42,35,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=96060;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (96060,2,42);
DELETE FROM `creature_queststarter` WHERE `quest`=96060;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (254717,96060,0);
DELETE FROM `creature_questender` WHERE `quest`=96060;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (254717,96060,0);
DELETE FROM `gameobject_queststarter` WHERE `quest`=96060;
DELETE FROM `gameobject_questender` WHERE `quest`=96060;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 96060 Tempered Expectations: German (deDE) texts of the quest added in an earlier section of this file: title,
-- objective, description, objective text and completion text.
-- Source: de.wowhead.com/forever quest page 96060 (local crawl, page data of 2026-11-28 06:55 UTC), copied as shown
-- there; none is written or translated by hand. Wowhead shows no German progress text, so quest_request_items_locale
-- gets no row.
-- Safe to run again: DELETE + INSERT by quest / objective id and locale.

DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID`=96060;
DELETE FROM `quest_objectives_locale` WHERE `locale`='deDE' AND `ID`=471880;
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID`=96060;
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID`=96060;
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(96060,'deDE','Gestählte Erwartungen','Verwendet die geisterhafte Klinge, um 8 Wildtiere in Shen''dralas zu töten, und kehrt anschließend zu Vindael beim Tempel zurück.','Lasst mich der Erste sein, der Euch mitteilt, dass ich zu Lebzeiten ein meisterlicher Schwertkämpfer war. Ich schmiedete Waffen am Tag und führte sie in der Nacht.$B$BWie Ihr mittlerweile bestens wisst, ist meine Beziehung zu dieser Klinge besonders kompliziert. Auch wenn ich glaube, dass ich sie führen könnte, bin ich doch nicht überzeugt, dass sie mir etwas bringen würde, wenn ich nicht gerade gegen andere Geister kämpfe. Nützt mir das in Shen''dralas wirklich etwas?$B$BWie dem auch sei, ich würde gerne sehen, wie diese Klinge sich behauptet, und ich glaube, dass unsere Wälder etwas aufgeräumt werden könnten.','','','','','','',0);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES
(471880,'deDE',96060,1,'Wildtiere von Shen''dralas mit der Klinge getötet',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES
(96060,'deDE','Fabelhaft! Ja, Spektakulär! Nach all den Jahren bin ich froh, zu hören, dass dieses Schwert wenigstens einmal im Zuge seiner Existenz Blut kosten durfte.$B$BUnd diese Geister, denen Ihr begegnet seid... welch unerwartete, seltsame Überraschung. Diese Angelegenheit erfreut mich wiederum weniger, da das bedeutet, dass wir diese Kreaturen ein zweites Mal ausmerzen müssen, wenn sie es irgendwie geschafft haben, sich in unsere Geisterwelt zu verirren.$B$BDas ist jedoch keine Aufgabe, mit der ich Euch belasten möchte... zumindest nicht heute. Geht einfach dem nach, was auch immer Ihr hier eigentlich zu suchen habt.',0);

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever quest chain 93546 Spectral Iron Ore -> 96060 Tempered Expectations (Shen'dralas, Vindael 254717)
-- Sources, compared 29 Nov 2026:
--  * Data from ForeverDB.net, build 1.60.1.71139: 96060 quests_before 93546 (forever_link).
--  * Wowhead Forever quest page 96060: prev 93546, series 93450/93451 -> 93546 -> 96060.
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), data/wowf/1.60.1.71139/quests.enUS.json: 93546 nextQuestId 96060
--    (the quest's follow-up offered by the same npc, our RewardNextQuest).
-- Changes (guarded on the old value 0):
--  * 96060: PrevQuestID 93546 (ForeverDB + Wowhead).
--  * 93546: RewardNextQuest 96060 (EG + Wowhead series), so Vindael offers 96060 right after 93546 is turned in.
UPDATE `quest_template_addon` SET `PrevQuestID`=93546 WHERE `ID`=96060 AND `PrevQuestID`=0;
UPDATE `quest_template` SET `RewardNextQuest`=96060 WHERE `ID`=93546 AND `RewardNextQuest`=0;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 96060 Tempered Expectations (Shen'dralas): Blizzard's proxy-credit pattern. The three animals get
-- the quest credit 263491 as proxy (KillCredit1), the quest gets Blizzard's FlagsEx 16384
-- (QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY) so a normal kill does not count, and the Phantasmal Blade (spell 1289866) gives
-- the credit through the Classic spell script classic_spell_quest_phantasmal_blade with the killed animal as victim.
-- This replaces the deliberate FlagsEx 0 of the quest section (see there); the quest, the credit npc, the blade's target conditions and
-- the spawns stay as in the sections above.
-- Sources:
--  * EG Link live data (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), github.com/JIVESCORP/eg-link-output-wowf data/wowf/1.60.1.71139/
--    (client build 1.60.1.71139, collected 2026-11-25 .. 2026-11-28, from players' WDB caches = Blizzard's query replies):
--    quests.enUS.json 96060 "flagsEx": 16384, "flags": 36700160 (= ours); creature_details.enUS.json 255174 Blind
--    Screecher, 255207 Prowler and 263681 Bear "proxyCreatureIds": [263491], and no other creature lists 263491.
--  * Wowhead Forever quest page 96060 (www.wowhead.com/forever, local crawl 2026-11-27): objective 263491 "Shen'dralas
--    wildlife slain with the blade" with exactly the members Blind Screecher 255174, Prowler 255207, Bear 263681 (and the
--    credit npc itself); Wowhead builds these member lists from the proxy (KillCredit) links. Its wflags field is empty.
--  * Client DB2 1.60.1.71139: spell 1289866 effect 0 INSTAKILL target 6 (enemy), effect 1 KILL_CREDIT2 misc 263491 target
--    1 (caster).
-- Core reasoning: the creature query sends KillCredit[] as ProxyCreatureID, so with the proxy the client shows the quest
-- tooltip / highlight on the three animals. A normal kill calls KilledMonsterCredit(263491, empty guid) for the proxy,
-- which Player::UpdateQuestObjectiveProgress skips for MONSTER objectives of quests with flag 16384. The default
-- KILL_CREDIT2 effect credits with the caster as source (empty victim guid too), so the script prevents it and calls
-- RewardPlayerAndGroupAtEvent(263491, <killed animal>) after effect 0 killed the animal: the victim guid is set and the
-- objective (ObjectID 263491) counts once per blade kill.
-- Kept: the conditions of the sources section that allow the blade only on the three animals (no source says whether Blizzard lets it hit
-- other beasts; the script would give no credit there anyway, so the conditions only keep the quest item from killing
-- other wounded mobs instantly).
-- Safe to run again: the updates are guarded on the old values, spell_script_names is DELETE + INSERT by key.

-- 255174 Blind Screecher, 255207 Prowler, 263681 Bear: proxy 263491 (EG proxyCreatureIds)
UPDATE `creature_template` SET `KillCredit1`=263491 WHERE `entry` IN (255174,255207,263681) AND `KillCredit1`=0;

-- 96060 Tempered Expectations: Blizzard's FlagsEx (EG flagsEx 16384 = QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY)
UPDATE `quest_template` SET `FlagsEx`=16384 WHERE `ID`=96060 AND `FlagsEx`=0;

-- 1289866 Phantasmal Blade: credit 263491 with the killed animal as victim
DELETE FROM `spell_script_names` WHERE `spell_id`=1289866 AND `ScriptName`='classic_spell_quest_phantasmal_blade';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1289866,'classic_spell_quest_phantasmal_blade');

-- ---------------------------------------------------------------------------------------------------------------------
-- Quest map markers (quest_poi / quest_poi_points) for Forever quest 96060 Tempered Expectations (added in the sections above):
-- a turn-in area round Vindael 254717 and one objective area for obj 471880 (8x 263491 "Shen'dralas wildlife slain with
-- the blade"), uiMap 2652 Shen'dralas. Client QuestPOIBlob/QuestPOIPoint 1.60.1.71139 has no rows for 96060.
-- Cross-check (./trinity-cli data check sources quest 96060 --records, world positions converted with
-- tools/forever_data Core.ui_pos):
--  * ForeverDB seen spots (Data from ForeverDB.net, build 1.60.1.71139): all 9 objective spots lie inside the objective
--    area (spot centre 49.2/57.0, area centre 48.1/56.1); turn-in seen at 42.1/78.8, our turn-in centre 42.0/79.0.
--  * Wowhead Forever quest 96060 mapper points (uiMap 2652): 136/148 Blind Screecher 255174, 53/53 Prowler 255207 and
--    72/80 Bear 263681 pins inside the objective area (the rest are outlying spawns west/south-west); ender Vindael at
--    42.0/78.8 and 42.2/78.4.
--
-- INFERRED: every area is SELF-BUILT from our own world data, NOT Blizzard data (the real POI polygons only exist in
-- packet sniffs; the client QuestPOIBlob.db2 / QuestPOIPoint.db2 has none of these quests). Method as in
-- 2026_11_29_00: per objective the spawns of its target (creature + KillCredit creatures; item: creatures / objects
-- whose loot holds it, else skinning / pickpocket / container / vendor; gameobject; area trigger), clustered per map
-- (single linkage 80 yd, at most 3 areas per objective), each the convex hull widened by 15 yd, an octagon of 20 yd
-- round a single spawn; area triggers an octagon of their radius + 5 yd (at least 15 yd). Fallbacks new in version 1.1:
-- server-side area triggers (areatrigger spawns + areatrigger_create_properties), the creatures whose SmartAI or whose
-- KILL_CREDIT spell condition gives a never-spawned credit creature, the spell focus object (at most 10 spawns) of the
-- spell that makes an item. Turn-in: ObjectiveIndex -1, Flags 1, octagon round the ender spawn nearest to the
-- objective areas. UiMapID from the client UiMapAssignment by terrain area, Z the average spawn height.
-- Sources: world tables of s1_world (quest_objectives, quest_template, creature, gameobject, creature_template,
-- creature_template_difficulty, gameobject_template, *_loot_template, npc_vendor, creature/gameobject_questender,
-- areatrigger, areatrigger_create_properties, smart_scripts, conditions); client UiMap.db2, UiMapAssignment.db2,
-- AreaTable.db2, AreaTrigger.db2, SpellEffect.db2, SpellCastingRequirements.db2 and maps/*.map (client data folder dbc/enUS).
-- Generator: tools/quest_poi_gen/quest_poi_gen.py version 1.1 --replace. VerifiedBuild 0.
-- Safe to run again: DELETE by QuestID, then INSERT.
--
-- Per quest (Idx1 0 = turn-in when present, then the objective areas in objective order):
--   96060 Tempered Expectations: turn-in npc 254717 Vindael; obj 1 (monster 263491) 1 area (credit from 255174 Blind Screecher, 255207 Prowler, 263681 Bear)

DELETE FROM `quest_poi_points` WHERE `QuestID` IN (96060);
DELETE FROM `quest_poi` WHERE `QuestID` IN (96060);

INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`Idx1`,`ObjectiveIndex`,`QuestObjectiveID`,`QuestObjectID`,`MapID`,`UiMapID`,`Priority`,`Flags`,`WorldEffectID`,`PlayerConditionID`,`NavigationPlayerConditionID`,`SpawnTrackingID`,`AlwaysAllowMergingBlobs`,`VerifiedBuild`) VALUES
(96060,0,0,-1,0,0,1,2652,0,1,0,0,0,0,0,0),
(96060,0,1,1,471880,263491,1,2652,0,0,0,0,0,0,0,0);
INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`Z`,`VerifiedBuild`) VALUES
(96060,0,0,-3000,1164,111,0),
(96060,0,1,-2994,1150,111,0),
(96060,0,2,-2980,1144,111,0),
(96060,0,3,-2966,1150,111,0),
(96060,0,4,-2960,1164,111,0),
(96060,0,5,-2966,1178,111,0),
(96060,0,6,-2980,1184,111,0),
(96060,0,7,-2994,1178,111,0),
(96060,1,0,-2822,1062,95,0),
(96060,1,1,-2816,873,95,0),
(96060,1,2,-2811,862,95,0),
(96060,1,3,-2758,825,95,0),
(96060,1,4,-2747,821,95,0),
(96060,1,5,-2590,807,95,0),
(96060,1,6,-2580,811,95,0),
(96060,1,7,-2575,822,95,0),
(96060,1,8,-2515,1066,95,0),
(96060,1,9,-2516,1219,95,0),
(96060,1,10,-2521,1230,95,0),
(96060,1,11,-2592,1343,95,0),
(96060,1,12,-2602,1347,95,0),
(96060,1,13,-2613,1343,95,0),
(96060,1,14,-2780,1132,95,0),
(96060,1,15,-2818,1072,95,0);
