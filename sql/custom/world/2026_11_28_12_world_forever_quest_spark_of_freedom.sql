-- WoW Forever quest 87491 "Spark of Freedom" (Wetlands, Alliance, elite): free the Captive Fire Elemental (271481) at the
-- Dark Iron forge in Dun Modr and escort it out of the camp to Roggo Harlbarrow (1072). Left out by 2026_11_28_21
-- because its objective ("Escort the fire elemental out of Dun Modr") has no link.
-- Quest rows: ForeverDB.net build 71139 (GPL-3.0; QuestForever/QuestGuide: seen in Forever, giver 271481, ender 1072,
-- money 2500, xp 2450) and www.wowhead.com/forever/quest=87491 (fetched 2026-11-27: level 30, min level 25, Alliance,
-- elite, Ironforge (47) +100, texts). An escort quest as our other ones (309, 863, 1222): QUEST_FLAGS_COMPLETION_EVENT,
-- SpecialFlags 2, no objective row; the SmartAI escort gives the completion event at the end of the walk
-- (SmartAI::EndPath -> GroupEventHappens) and fails the quest when the elemental dies or the player falls 60 yd behind.
-- Route: the six spots at which Wowhead Forever saw the elemental ("seen at" points of the quest page, map 1437,
-- converted with UiMapAssignment 1437 of the client), in order from its cage spot (45.6,16.6) south along the camp road
-- down to the dwarves' camp: 46.4,16.2 / 47.3,16.5 / 47.4,16.4 / 47.9,16.7 / 48.5,16.7 / 49.5,17.0. z from the client
-- terrain (.map), within 0.3 yd of the Dark Iron spawns next to each spot. Left out: 46.7,14.9 (on the hill to the east,
-- z 104), 47.5,15.7 and 48.0,17.5 (25 yd off the road, z 84 / 92): spots where it chased a Dark Iron in combat.
-- Wowhead comments: it fights every Dark Iron near the road and is attacked about halfway out; the completion text says
-- it "ran outta steam" at the end. So: escortee faction 231 (Alliance escortee, attacks hostile mobs and is attacked
-- by them; the Dark Irons along the road are the fights), walk, despawn 3 s after the end. No extra ambush (no source
-- names one). Say lines: the two quotes on www.wowhead.com/forever/npc=271481 (verbatim, English only; no
-- BroadcastText row in the 1.60 client data, so BroadcastTextId 0 and no deDE text). Wowhead does not say when each
-- line is spoken: "Freedom! Yes." on release, "Fire. FIRE! BUUURN!" on its first fight are our placement.
-- Safe to run again.

-- 87491 Spark of Freedom (level 30, min level 25)
DELETE FROM `quest_template` WHERE `ID`=87491;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(87491,2,0,0,11,1,0,0,5,1,0,1,0,0,0,2,0,0,4294967373,7,7,7,7,7,890,878,-2,'Spark of Freedom','Escort the captive fire elemental out of Dun Modr and to its freedom.','Sss! The foul Dark Irons have summoned me and kept me caged next to their petty fire pit!$B$BFire must run wild, run free! Release me! Must escape! Must BURN!$B$BNo Dark Iron is safe! Burn them to the ground! Burn their black powder! Burn their fortress, their fuses, their folly!$B$BLet me out and I will BURN THEM ALL!','','',0,47,10000);
DELETE FROM `quest_objectives` WHERE `QuestID`=87491;
DELETE FROM `quest_template_addon` WHERE `ID`=87491;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (87491,0,0,0,0,2);
DELETE FROM `quest_request_items` WHERE `ID`=87491;
DELETE FROM `quest_offer_reward` WHERE `ID`=87491;
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (87491,'That was quite a pyrotechnic display! I don''t think I''ve seen anything quite like it!$B$BGlad the fire elemental, uh, ran outta steam, as it were. Coulda been bad if it had decided to go after the rest of us instead of those Dark Irons!',0);
DELETE FROM `quest_classic_money` WHERE `ID`=87491;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (87491,2500,0);
DELETE FROM `quest_classic_level` WHERE `ID`=87491;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (87491,30,25,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=87491;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (87491,2,30);
DELETE FROM `creature_queststarter` WHERE `quest`=87491;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (271481,87491,0);
DELETE FROM `creature_questender` WHERE `quest`=87491;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (1072,87491,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=271481;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=1072;
DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID`=87491;
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID`=87491;
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID`=87491;

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=271481;

DELETE FROM `waypoint_path` WHERE `PathId`=1100271481;
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES
(1100271481,0,0,NULL,'Captive Fire Elemental, Spark of Freedom 87491 escort (Wowhead Forever seen-at points)');
DELETE FROM `waypoint_path_node` WHERE `PathId`=1100271481;
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(1100271481,1,-2594.43,-2308.42,90.41,NULL,0),
(1100271481,2,-2602.70,-2345.64,83.02,NULL,0),
(1100271481,3,-2599.94,-2349.77,83.11,NULL,0),
(1100271481,4,-2608.21,-2370.45,80.50,NULL,0),
(1100271481,5,-2608.21,-2395.26,79.35,NULL,0),
(1100271481,6,-2616.48,-2436.61,79.44,NULL,0);

DELETE FROM `smart_scripts` WHERE `entryorguid`=271481 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`target_type`,`comment`) VALUES
(271481,0,0,1,19,100,87491,0,2,231,0,0,0,1,'Captive Fire Elemental - On quest 87491 accepted - Escortee faction'),
(271481,0,1,3,61,100,0,0,53,0,1100271481,0,87491,7,'Captive Fire Elemental - Linked - Start the escort out of Dun Modr (Spark of Freedom 87491)'),
(271481,0,2,0,58,100,4294967295,1100271481,41,3000,0,0,0,1,'Captive Fire Elemental - Escort ended - Despawn (ran out of steam)'),
(271481,0,3,0,61,100,0,0,1,0,0,0,0,7,'Captive Fire Elemental - Linked - Say \'Freedom! Yes.\'');
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_flags`,`event_chance`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(271481,0,4,0,4,1,100,1,1,1,'Captive Fire Elemental - On first aggro (once per spawn) - Say \'Fire. FIRE! BUUURN!\'');

DELETE FROM `creature_text` WHERE `CreatureID`=271481;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(271481,0,0,'Freedom! Yes.',12,0,100,0,0,0,0,0,0,'Captive Fire Elemental - released (Wowhead Forever quote)'),
(271481,1,0,'Fire. FIRE! BUUURN!',12,0,100,0,0,0,0,0,0,'Captive Fire Elemental - first fight (Wowhead Forever quote)');
