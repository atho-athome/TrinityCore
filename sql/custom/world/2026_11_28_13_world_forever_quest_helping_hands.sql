-- WoW Forever quest 94861 "Helping Hands" (Riverglades, Alliance): walk with Hurley (258963) from the lumber camp to
-- his brother Curly (258935), who is stuck at the river, and fight off the Hungry Crocolisks (258922) while Hurley cuts
-- him out; then report to Halligan Turner (256438). Left out by 2026_11_28_21 because its objective ("Go with Hurley
-- and save Curly.") has no link.
-- Quest rows: ForeverDB.net build 71139 (GPL-3.0; seen in Forever, giver 258963, ender 256438, previous quest 94857)
-- and www.wowhead.com/forever/quest=94861 (fetched 2026-11-27: level 39, min level 36, Alliance, not sharable,
-- Stormwind lumber faction 2826 +100, choice of 274928/274929, texts); deDE from de.wowhead.com/forever/quest=94861.
-- Made like our other escorts: QUEST_FLAGS_COMPLETION_EVENT, SpecialFlags 2, no objective row; SmartAI gives the
-- completion event (action 152) when the last crocolisk is dead.
-- How it runs on Forever (Wowhead Forever quest comments): Hurley walks to Curly, frees him, and 4 Hungry Crocolisks
-- come in 2 waves of 2; killing both waves completes the quest.
-- Route: the spots at which Wowhead Forever saw Hurley on the quest page (map 2548) from his camp spot (41.4,64.6)
-- towards Curly: 41.5,65 / 42.4,68 / 42.6,68.4 / 46,71 (= Curly's spot). Converted with UiMapAssignment 2548 and moved
-- by the same +9.7 yd in Y that puts the 41.4,64.6 and 46,71 points onto our Hurley and Curly spawns (whose z equals
-- the client terrain there); z from the client terrain. The last node stops 3 yd short of Curly. Left out: 40.7,63.1 and
-- 41.4,64.4 (behind his camp spot, not on the way to Curly).
-- Say lines: verbatim quotes from www.wowhead.com/forever/npc=258963 and npc=258935 (English only; the 1.60 client data
-- has no BroadcastText rows for them, so BroadcastTextId 0 and no deDE text). Left out: Hurley's long "He'll need a
-- while to recover..." line (not available in full) and Curly's calls for help before the quest.
-- Our own choices, no source decides them: the order of the lines, the crocolisks appear
-- 10 yd from the escorting player and attack them, 6 s after arrival / when wave 1 is dead; if the fight is not over 5
-- minutes after arrival, or Hurley dies, or the player falls 60 yd behind on the walk, the quest fails and Hurley
-- respawns at his camp.
-- Safe to run again.

-- 94861 Helping Hands (level 39, min level 36)
DELETE FROM `quest_template` WHERE `ID`=94861;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(94861,2,0,0,16591,0,0,0,5,1,0,1,0,0,0,2,0,0,4294967373,7,7,7,7,7,890,878,-2,'Helping Hands','Go with Hurley to save Curly.','Well, I guess that explains why Curly didn''t come back for lunch break. Looks like I have to bail him out again -- typical. The way he makes me worry, I swear, I''ll be gray in a year.$B$BCome on, we''ll have to save him ourselves, and it sounds like we don''t have much time.','','',0,274928,1,274929,1,2826,10000);
DELETE FROM `quest_objectives` WHERE `QuestID`=94861;
DELETE FROM `quest_template_addon` WHERE `ID`=94861;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (94861,0,0,94857,0,2);
DELETE FROM `quest_request_items` WHERE `ID`=94861;
DELETE FROM `quest_offer_reward` WHERE `ID`=94861;
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (94861,'That damn kid...$B$BEven if he is a knucklehead, Curly''s a good worker. Hopefully he heals up fine and learns some sense. Things could''ve gone a lot worse if you hadn''t been there. Thanks for looking out for him.',0);
DELETE FROM `quest_classic_money` WHERE `ID`=94861;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (94861,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=94861;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (94861,39,36,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=94861;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (94861,2,39);
DELETE FROM `creature_queststarter` WHERE `quest`=94861;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (258963,94861,0);
DELETE FROM `creature_questender` WHERE `quest`=94861;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (256438,94861,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=258963;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=256438;
DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID`=94861;
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID`=94861;
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID`=94861;
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES (94861,'deDE','Helfende Hände','Geht mit Hurley und rettet Curly.','Nun, das erklärt wohl, warum Curly nicht zur Mittagspause gekommen ist. Anscheinend muss ich ihn mal wieder aus der Patsche helfen. Typisch. Ich schwöre, bei den ganzen Sorgen, die er mir bereitet, bekomme ich noch graue Haare.$B$BNa kommt, gehen wir ihn selbst retten. Es klingt, als hätten wir nicht viel Zeit.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (94861,'deDE','Dieser verdammte Kindskopf...$B$BEr mag ein Trottel sein, aber Curly ist ein guter Arbeiter. Hoffentlich erholt er sich gut und lernt seine Lektion. Die Sache hätte schlimm ausgehen können, wärt Ihr nicht gewesen. Danke, dass Ihr Euch um ihn gekümmert habt.',0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=258963;

DELETE FROM `waypoint_path` WHERE `PathId`=1100258963;
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES
(1100258963,0,0,NULL,'Hurley, Helping Hands 94861 escort to Curly (Wowhead Forever seen-at points)');
DELETE FROM `waypoint_path_node` WHERE `PathId`=1100258963;
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(1100258963,1,-8568.33,-3894.72,11.63,NULL,0),
(1100258963,2,-8665.33,-3938.37,15.09,NULL,0),
(1100258963,3,-8678.27,-3948.07,14.68,NULL,0),
(1100258963,4,-8760.97,-4110.30,13.40,NULL,0);

DELETE FROM `creature_text` WHERE `CreatureID` IN (258963,258935);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(258963,0,0,'Let''s go, before the crocs get him.',12,0,100,0,0,0,0,0,0,'Hurley - Helping Hands accepted (Wowhead Forever quote)'),
(258963,1,0,'Stay still, I''m going to cut you out. Hopefully, you''ll still have your feet.',12,0,100,0,0,0,0,0,0,'Hurley - at Curly (Wowhead Forever quote)'),
(258963,2,0,'There, see if you can get out now.',12,0,100,0,0,0,0,0,0,'Hurley - crocolisks dead (Wowhead Forever quote)'),
(258963,3,0,'Curly, you''ve really outdone yourself this time.',12,0,100,0,0,0,0,0,0,'Hurley - after the rescue (Wowhead Forever quote)'),
(258935,0,0,'Look out! Crocs!',12,0,100,0,0,0,0,0,0,'Curly - wave 1 (Wowhead Forever quote)'),
(258935,1,0,'More coming!',12,0,100,0,0,0,0,0,0,'Curly - wave 2 (Wowhead Forever quote)'),
(258935,2,0,'Uhf! Thought I was a goner for sure.',12,0,100,0,0,0,0,0,0,'Curly - freed (Wowhead Forever quote)');

-- Stored target list 1 = the player who took the quest. Counter 1 = dead crocolisks. Timed events: 1 wave 1,
-- 2 Curly's thanks, 3 time out, 4 Hurley's last line.
DELETE FROM `smart_scripts` WHERE `entryorguid`=258963 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`target_type`,`target_param1`,`target_param2`,`target_x`,`target_y`,`target_z`,`comment`) VALUES
(258963,0,0,1,19,100,94861,0,0,0,64,1,0,0,0,0,7,0,0,0,0,0,'Hurley - On quest 94861 accepted - Store the player'),
(258963,0,1,2,61,100,0,0,0,0,53,0,1100258963,0,0,0,7,0,0,0,0,0,'Hurley - Linked - Walk to Curly (escort, no quest end at the path end)'),
(258963,0,2,0,61,100,0,0,0,0,1,0,0,0,0,0,7,0,0,0,0,0,'Hurley - Linked - Say \'Let\'s go, before the crocs get him.\''),
(258963,0,3,4,58,100,4294967295,1100258963,0,0,101,0,0,0,0,0,1,0,0,0,0,0,'Hurley - At Curly - Set home position here'),
(258963,0,4,5,61,100,0,0,0,0,81,0,0,0,0,0,1,0,0,0,0,0,'Hurley - Linked - No quest giver while the fight lasts'),
(258963,0,5,6,61,100,0,0,0,0,1,1,0,0,0,0,1,0,0,0,0,0,'Hurley - Linked - Say \'Stay still, I\'m going to cut you out...\''),
(258963,0,6,7,61,100,0,0,0,0,67,1,6000,6000,0,0,1,0,0,0,0,0,'Hurley - Linked - Wave 1 in 6 s'),
(258963,0,7,0,61,100,0,0,0,0,67,3,300000,300000,0,0,1,0,0,0,0,0,'Hurley - Linked - Time out in 5 min'),
(258963,0,8,9,59,100,1,0,0,0,12,258922,1,300000,0,4,12,1,0,10,6,0,'Hurley - Wave 1 - Summon Hungry Crocolisk, attacks the player'),
(258963,0,9,10,61,100,0,0,0,0,12,258922,1,300000,0,4,12,1,0,-6,10,0,'Hurley - Linked - Summon Hungry Crocolisk, attacks the player'),
(258963,0,10,0,61,100,0,0,0,0,1,0,0,0,0,0,19,258935,40,0,0,0,'Hurley - Linked - Curly says \'Look out! Crocs!\''),
(258963,0,11,0,82,100,258922,0,0,0,63,1,1,0,0,0,1,0,0,0,0,0,'Hurley - Hungry Crocolisk died - Counter 1 +1'),
(258963,0,12,13,77,100,1,2,0,0,1,1,0,0,0,0,19,258935,40,0,0,0,'Hurley - 2 crocolisks dead - Curly says \'More coming!\''),
(258963,0,13,14,61,100,0,0,0,0,12,258922,1,300000,0,4,12,1,0,-10,-6,0,'Hurley - Wave 2 - Summon Hungry Crocolisk, attacks the player'),
(258963,0,14,0,61,100,0,0,0,0,12,258922,1,300000,0,4,12,1,0,6,-10,0,'Hurley - Linked - Summon Hungry Crocolisk, attacks the player'),
(258963,0,15,16,77,100,1,4,0,0,74,3,0,0,0,0,1,0,0,0,0,0,'Hurley - 4 crocolisks dead - Stop the time out'),
(258963,0,16,17,61,100,0,0,0,0,1,2,0,0,0,0,1,0,0,0,0,0,'Hurley - Linked - Say \'There, see if you can get out now.\''),
(258963,0,17,18,61,100,0,0,0,0,152,94861,0,0,0,0,17,0,40,0,0,0,'Hurley - Linked - Complete Helping Hands for the players within 40 yd'),
(258963,0,18,19,61,100,0,0,0,0,67,2,4000,4000,0,0,1,0,0,0,0,0,'Hurley - Linked - Curly''s line in 4 s'),
(258963,0,19,20,61,100,0,0,0,0,67,4,8000,8000,0,0,1,0,0,0,0,0,'Hurley - Linked - Hurley''s line in 8 s'),
(258963,0,20,0,61,100,0,0,0,0,41,20000,30,0,0,0,1,0,0,0,0,0,'Hurley - Linked - Despawn in 20 s, back at the camp 30 s later'),
(258963,0,21,0,59,100,2,0,0,0,1,2,0,0,0,0,19,258935,40,0,0,0,'Hurley - Timed event 2 - Curly says \'Uhf! Thought I was a goner for sure.\''),
(258963,0,22,0,59,100,4,0,0,0,1,3,0,0,0,0,1,0,0,0,0,0,'Hurley - Timed event 4 - Say \'Curly, you\'ve really outdone yourself this time.\''),
(258963,0,23,24,59,100,3,0,0,0,6,94861,0,0,0,0,12,1,0,0,0,0,'Hurley - Time out - Fail Helping Hands'),
(258963,0,24,0,61,100,0,0,0,0,41,1000,30,0,0,0,1,0,0,0,0,0,'Hurley - Linked - Despawn, back at the camp 30 s later'),
(258963,0,25,0,6,100,0,0,0,0,6,94861,0,0,0,0,12,1,0,0,0,0,'Hurley - On death (or player out of range on the walk) - Fail Helping Hands');
