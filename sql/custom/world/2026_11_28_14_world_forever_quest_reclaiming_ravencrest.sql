-- WoW Forever quest 88812 "Reclaiming Ravencrest" (Azshara, Alliance): Commander Truesong (239822) at Talrendis Point
-- sends the player to the Ravencrest Monument to kill 5 Spitelash Battlemasters (7885), 5 Spitelash Enchantresses
-- (7886) and nullify the 3 Naga Power Stones with the Nullifying Ward (238449). Left out by 2026_11_28_21 because its
-- giver was not in our world DB and the 3 stone objectives have no link.
-- Quest rows: ForeverDB.net build 71139 (GPL-3.0; seen in Forever, giver/ender 239822, objectives "First/Second/Third
-- Power Stone (1)", money 16783) and www.wowhead.com/forever/quest=88812 (fetched 2026-11-27: level 55, min level 47,
-- Alliance, Darnassus +100, provided item 238449, texts). No deDE texts (the de.wowhead page was not available).
-- Commander Truesong: www.wowhead.com/forever/npc=239822 (level 45, humanoid, Darnassus, friendly to Alliance and
-- hostile to Horde, display 127408, map point 11.8,78.2 of Azshara (UiMapAssignment 1447) = between the two Azshara
-- Sentinels of Talrendis Point, z from the client terrain). FactionTemplate 80 (Darnassus, Alliance group, Horde
-- enemies) as Jarrodenus and Brinna Valanaar next to her. Orientation 0 and no equipment: no source.
-- Display 127408 (client model 7300, night elf female) gets the model info of display 1543 (same model) if it has none.
-- The other quests her Wowhead page lists (88807, 88809, 88813, 88821, 98096) are not in our quest_template.
-- Power stones: item 238449 casts 1225291 "Nullify", a client dummy on the caster with no spell focus; the 1.60 client
-- has no power stone object or area trigger. The stones are objectives StorageIndex 2-4 of type area trigger with
-- ObjectID -1 (no area trigger is linked to 88812 in areatrigger_involvedrelation, so only the spell script credits
-- them); classic_spell_nullify_naga_power_stone fills the stone the player stands within 15 yd of. Stone spots from the
-- Wowhead Forever quest comments ("Update: Fixed" coordinates 66.1,77.2 / 70.6,81.4 / 66.0,91.0, UiMapAssignment 1447,
-- z from the client terrain); each lies 5-13 yd from a Spitelash Battlemaster/Enchantress group of our world DB.
-- The 15 yd radius is our choice (the coordinates are rounded to 0.1 %, about 4 yd).
-- guid 23982200 (entry * 100, ours). Safe to run again.

DELETE FROM `creature_template` WHERE `entry`=239822;
INSERT INTO `creature_template` (`entry`,`KillCredit1`,`KillCredit2`,`name`,`femaleName`,`subname`,`TitleAlt`,`IconName`,`RequiredExpansion`,`VignetteID`,`faction`,`npcflag`,`speed_walk`,`speed_run`,`scale`,`Classification`,`dmgschool`,`BaseAttackTime`,`RangeAttackTime`,`BaseVariance`,`RangeVariance`,`unit_class`,`unit_flags`,`unit_flags2`,`unit_flags3`,`family`,`trainer_class`,`type`,`VehicleId`,`AIName`,`MovementType`,`ExperienceModifier`,`RacialLeader`,`movementId`,`WidgetSetID`,`WidgetSetUnitConditionID`,`RegenHealth`,`CreatureImmunitiesId`,`flags_extra`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(239822,0,0,'Commander Truesong',NULL,NULL,NULL,NULL,0,0,80,2,1,1.14286,1,0,0,2000,2000,1,1,1,0,2048,0,0,0,7,0,'',0,1,0,0,0,0,1,0,0,'',NULL,0);

DELETE FROM `creature_template_difficulty` WHERE `Entry`=239822;
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`VerifiedBuild`) VALUES
(239822,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0);

DELETE FROM `creature_template_model` WHERE `CreatureID`=239822;
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`) VALUES
(239822,0,127408,1,1,0);
INSERT IGNORE INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`)
SELECT 127408,`BoundingRadius`,`CombatReach`,0,0 FROM `creature_model_info` WHERE `DisplayID`=1543;

DELETE FROM `creature_classic_level` WHERE `entry`=239822;
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`) VALUES (239822,45,45);

DELETE FROM `creature` WHERE `guid`=23982200;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(23982200,239822,1,0,0,'0',0,0,0,-1,0,0,2697.53,-3875.44,106.66,0.0,300,0.0,0,100,0,0,0,0,0,'',NULL,0);

-- 88812 Reclaiming Ravencrest (level 55, min level 47)
DELETE FROM `quest_template` WHERE `ID`=88812;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(88812,2,0,0,16,0,0,0,5,1,0,1,0,0,238449,0,0,0,4294967373,7,7,7,7,7,890,878,-2,'Reclaiming Ravencrest','Kill 5 Spitelash Battlemasters, 5 Spitelash Enchantresses, and nullify the 3 Naga Power Stones near Ravencrest Monument for Commander Truesong in Azshara.','I fear time may soon forget the Kaldorei house of Ravencrest. A lone, crumbling, monument is the only surviving proof of their presence here.$B$BThe monument can be found atop the cliffs at the very tip of the southern peninsula. Spitelash enchantresses there have a set of power stones which they use to channel their magic. Take this ward, and nullify them. This will cripple the Spitelash''s magic, and give us an upper hand in driving them out.$B$BWhile you''re at it, be sure to take out a few naga yourself.','','',0,69,10000);
DELETE FROM `quest_objectives` WHERE `QuestID`=88812;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(8881200,88812,0,0,0,7885,5,0,0,0,0,0,1,'',0),
(8881201,88812,0,1,1,7886,5,0,0,0,0,0,1,'',0),
(8881202,88812,10,2,2,-1,1,0,0,0,0,0,1,'First Power Stone',0),
(8881203,88812,10,3,3,-1,1,0,0,0,0,0,1,'Second Power Stone',0),
(8881204,88812,10,4,4,-1,1,0,0,0,0,0,1,'Third Power Stone',0);
DELETE FROM `quest_template_addon` WHERE `ID`=88812;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (88812,0,0,0,1,0);
DELETE FROM `quest_request_items` WHERE `ID`=88812;
DELETE FROM `quest_offer_reward` WHERE `ID`=88812;
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (88812,'Excellent work. With the power stones nullified, the Spitelash''s magic should be far less potent.',0);
DELETE FROM `quest_classic_money` WHERE `ID`=88812;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (88812,16783,0);
DELETE FROM `quest_classic_level` WHERE `ID`=88812;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (88812,55,47,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=88812;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (88812,2,55);
DELETE FROM `creature_queststarter` WHERE `quest`=88812;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (239822,88812,0);
DELETE FROM `creature_questender` WHERE `quest`=88812;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (239822,88812,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=239822;
DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID`=88812;
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID`=88812;
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID`=88812;

DELETE FROM `spell_script_names` WHERE `spell_id`=1225291;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1225291,'classic_spell_nullify_naga_power_stone');
