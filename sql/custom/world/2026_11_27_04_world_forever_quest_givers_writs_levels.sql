-- WoW Forever 71139: quest giver gaps, five Craftsman's Writs and Forever quest levels.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever 1.60.1.71139: five more Craftsman's Writ quests (after 2026_11_21_97 and 2026_11_21_98; same rows and rules).
-- The 71139 client (ItemSparse.StartQuestID) has 150 writ items 264004-264160 for quests 94004-94360; 134 of those quests
-- were in our world, 16 were not. These five now have a customer on record who stands in our world:
--   94321 Craftsman's Writ: Flask of Chromatic Resistance (writ 264121, asks 13513) -> Earthcaller Franzahl (14348). Turn-in: Everlake 2026_11_23_14 (seen live: Icy Veins capture via the addon).
--   94337 Craftsman's Writ: Gnomish Alarm-O-Bot (writ 264137, asks 18645) -> Hastings (257743). Turn-in: Wowhead Forever quest page, QuestieDB foreverQuestTraces, Everlake (Icy Veins).
--   94338 Craftsman's Writ: Goblin Jumper Cables XL (writ 264138, asks 18587) -> Caretaker Alen (11038). Turn-in: Everlake (Icy Veins).
--   94339 Craftsman's Writ: Field Repair Bot 74A (writ 264139, asks 18232) -> Kaylaena Springwhisper (249235). Turn-in: QuestieDB foreverQuestTraces.
--   94351 Craftsman's Writ: Frostsaber Boots (writ 264151, asks 15071) -> Blixxrak (11183). Turn-in: QuestieDB foreverQuestTraces, Everlake (Icy Veins).
-- Quest record, rewards, levels and objectives: built exactly like the Artisan writs of 2026_11_21_98 (94352): EG Link quest
-- record shape (CC BY 4.0), Artisan tier (200 reputation with 2586 and 2587, treasure picker 4819, no item), level 60,
-- min level 1, daily. All five are Artisan writs (Wowhead Forever and Everlake: 200 reputation with both trade factions).
-- Objective ids: the client's QuestObjective.db2 is empty; ids follow the live numbering of the other writs
-- (468311 + 2 * (quest - 94300) for the writ, +1 for the crafted item), as Everlake records them; all ten are unused.
-- Turn-in and progress words: Everlake's Forge exports (Icy Veins) for 94321, 94337 and 94351; none on record for 94338 and
-- 94339 (they get none, as 2026_11_21_98 did for 94352).
-- Still open (11): 94325, 94330, 94331, 94332, 94342, 94343, 94344, 94345, 94349, 94357 have no customer in any source
-- (Wowhead Forever lists none, Everlake: "no source records them"); 94359's customer is the object 642497 "An Old Tombstone"
-- (QuestieDB traces, Western Plaguelands), which is in neither our world nor the 71139 client's GameObjects.db2.
-- No new spawns, so no GUIDs are used. Safe to run again: every row of these five quests is deleted first and written again.

DELETE FROM `quest_template` WHERE `ID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_objectives` WHERE `QuestID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_classic_level` WHERE `ID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_template_classic_level` WHERE `ID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_treasure_pickers` WHERE `QuestID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_offer_reward` WHERE `ID` IN (94321,94337,94338,94339,94351);
DELETE FROM `quest_request_items` WHERE `ID` IN (94321,94337,94338,94339,94351);
DELETE FROM `creature_questender` WHERE `quest` IN (94321,94337,94338,94339,94351);
DELETE FROM `gameobject_questender` WHERE `quest` IN (94321,94337,94338,94339,94351);
DELETE FROM `creature_queststarter` WHERE `quest` IN (94321,94337,94338,94339,94351);
DELETE FROM `reference_loot_template` WHERE `Entry`=9500003 AND `ItemType`=0 AND `Item` IN (264121,264137,264138,264139,264151);

DROP TEMPORARY TABLE IF EXISTS `forever_writ_e`;
CREATE TEMPORARY TABLE `forever_writ_e` SELECT `id`,`quest` FROM `creature_questender` WHERE 0;
INSERT INTO `forever_writ_e` (`id`,`quest`) VALUES
(14348,94321),
(257743,94337),
(11038,94338),
(249235,94339),
(11183,94351);
-- Only writs whose customer stands in our world (else the quest could never be handed in).
DROP TEMPORARY TABLE IF EXISTS `forever_writ_ok`;
CREATE TEMPORARY TABLE `forever_writ_ok` (`quest` INT UNSIGNED NOT NULL PRIMARY KEY);
INSERT IGNORE INTO `forever_writ_ok` (`quest`) SELECT `e`.`quest` FROM `forever_writ_e` `e` WHERE EXISTS (SELECT 1 FROM `creature` `c` WHERE `c`.`id`=`e`.`id`);

-- The writ quests (Artisan rows as 94352).
DROP TEMPORARY TABLE IF EXISTS `forever_writ_q`;
CREATE TEMPORARY TABLE `forever_writ_q` SELECT `ID`,`RewardItem1`,`RewardAmount1`,`ItemDrop1`,`ItemDropQuantity1`,`RewardItem2`,`RewardAmount2`,`ItemDrop2`,`ItemDropQuantity2`,`RewardItem3`,`RewardAmount3`,`ItemDrop3`,`ItemDropQuantity3`,`RewardItem4`,`RewardAmount4`,`ItemDrop4`,`ItemDropQuantity4`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`,`RewardChoiceItemID4`,`RewardChoiceItemQuantity4`,`RewardChoiceItemID5`,`RewardChoiceItemQuantity5`,`RewardChoiceItemID6`,`RewardChoiceItemQuantity6`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionID2`,`RewardFactionValue2`,`RewardFactionOverride2`,`RewardFactionCapIn2`,`RewardFactionID3`,`RewardFactionValue3`,`RewardFactionOverride3`,`RewardFactionCapIn3`,`RewardFactionID4`,`RewardFactionValue4`,`RewardFactionOverride4`,`RewardFactionCapIn4`,`RewardFactionID5`,`RewardFactionValue5`,`RewardFactionOverride5`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`RewardCurrencyID3`,`RewardCurrencyQty3`,`RewardCurrencyID4`,`RewardCurrencyQty4`,`QuestType`,`QuestInfoID`,`RewardNextQuest`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`TimeAllowed`,`QuestSortID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardSpell`,`AllowableRaces`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog` FROM `quest_template` WHERE 0;
INSERT INTO `forever_writ_q` (`ID`,`RewardItem1`,`RewardAmount1`,`ItemDrop1`,`ItemDropQuantity1`,`RewardItem2`,`RewardAmount2`,`ItemDrop2`,`ItemDropQuantity2`,`RewardItem3`,`RewardAmount3`,`ItemDrop3`,`ItemDropQuantity3`,`RewardItem4`,`RewardAmount4`,`ItemDrop4`,`ItemDropQuantity4`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`,`RewardChoiceItemID4`,`RewardChoiceItemQuantity4`,`RewardChoiceItemID5`,`RewardChoiceItemQuantity5`,`RewardChoiceItemID6`,`RewardChoiceItemQuantity6`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionID2`,`RewardFactionValue2`,`RewardFactionOverride2`,`RewardFactionCapIn2`,`RewardFactionID3`,`RewardFactionValue3`,`RewardFactionOverride3`,`RewardFactionCapIn3`,`RewardFactionID4`,`RewardFactionValue4`,`RewardFactionOverride4`,`RewardFactionCapIn4`,`RewardFactionID5`,`RewardFactionValue5`,`RewardFactionOverride5`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`RewardCurrencyID3`,`RewardCurrencyQty3`,`RewardCurrencyID4`,`RewardCurrencyQty4`,`QuestType`,`QuestInfoID`,`RewardNextQuest`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`TimeAllowed`,`QuestSortID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardSpell`,`AllowableRaces`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`) VALUES
(94321,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2586,0,20000,7,2587,0,20000,7,0,0,0,7,0,0,0,7,0,0,0,7,0,0,0,0,0,0,0,0,2,0,0,0,3149824,33281,268435456,0,16941,0,1.0,0,18446744073709551615,890,878,-2,'Craftsman''s Writ: Flask of Chromatic Resistance','Acquire the items requested by the customer and deliver them to the location marked on your map. This writ must be in your possession to complete the transaction.','<Penned in faded ink, the note is requesting $2oa Flask of Chromatic Resistance, along with information about delivery location and payment. At the bottom appears text denoting this writ is transferable.>','',''),
(94337,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2586,0,20000,7,2587,0,20000,7,0,0,0,7,0,0,0,7,0,0,0,7,0,0,0,0,0,0,0,0,2,0,0,0,3149824,33281,268435456,0,16941,0,1.0,0,18446744073709551615,890,878,-2,'Craftsman''s Writ: Gnomish Alarm-O-Bot','Acquire the items requested by the customer and deliver them to the location marked on your map. This writ must be in your possession to complete the transaction.','<Penned in faded ink, the note is requesting $2oa Gnomish Alarm-O-Bot, along with information about delivery location and payment. At the bottom appears text denoting this writ is transferable.>','',''),
(94338,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2586,0,20000,7,2587,0,20000,7,0,0,0,7,0,0,0,7,0,0,0,7,0,0,0,0,0,0,0,0,2,0,0,0,3149824,33281,268435456,0,16941,0,1.0,0,18446744073709551615,890,878,-2,'Craftsman''s Writ: Goblin Jumper Cables XL','Acquire the items requested by the customer and deliver them to the location marked on your map. This writ must be in your possession to complete the transaction.','<Penned in faded ink, the note is requesting $2oa Goblin Jumper Cables XL, along with information about delivery location and payment. At the bottom appears text denoting this writ is transferable.>','',''),
(94339,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2586,0,20000,7,2587,0,20000,7,0,0,0,7,0,0,0,7,0,0,0,7,0,0,0,0,0,0,0,0,2,0,0,0,3149824,33281,268435456,0,16941,0,1.0,0,18446744073709551615,890,878,-2,'Craftsman''s Writ: Field Repair Bot 74A','Acquire the items requested by the customer and deliver them to the location marked on your map. This writ must be in your possession to complete the transaction.','<Penned in faded ink, the note is requesting $2oa Field Repair Bot 74A, along with information about delivery location and payment. At the bottom appears text denoting this writ is transferable.>','',''),
(94351,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2586,0,20000,7,2587,0,20000,7,0,0,0,7,0,0,0,7,0,0,0,7,0,0,0,0,0,0,0,0,2,0,0,0,3149824,33281,268435456,0,16941,0,1.0,0,18446744073709551615,890,878,-2,'Craftsman''s Writ: Frostsaber Boots','Acquire the items requested by the customer and deliver them to the location marked on your map. This writ must be in your possession to complete the transaction.','<Penned in faded ink, the note is requesting $2oa Frostsaber Boots, along with information about delivery location and payment. At the bottom appears text denoting this writ is transferable.>','','');
INSERT INTO `quest_template` (`ID`,`RewardItem1`,`RewardAmount1`,`ItemDrop1`,`ItemDropQuantity1`,`RewardItem2`,`RewardAmount2`,`ItemDrop2`,`ItemDropQuantity2`,`RewardItem3`,`RewardAmount3`,`ItemDrop3`,`ItemDropQuantity3`,`RewardItem4`,`RewardAmount4`,`ItemDrop4`,`ItemDropQuantity4`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`,`RewardChoiceItemID4`,`RewardChoiceItemQuantity4`,`RewardChoiceItemID5`,`RewardChoiceItemQuantity5`,`RewardChoiceItemID6`,`RewardChoiceItemQuantity6`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionID2`,`RewardFactionValue2`,`RewardFactionOverride2`,`RewardFactionCapIn2`,`RewardFactionID3`,`RewardFactionValue3`,`RewardFactionOverride3`,`RewardFactionCapIn3`,`RewardFactionID4`,`RewardFactionValue4`,`RewardFactionOverride4`,`RewardFactionCapIn4`,`RewardFactionID5`,`RewardFactionValue5`,`RewardFactionOverride5`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`RewardCurrencyID3`,`RewardCurrencyQty3`,`RewardCurrencyID4`,`RewardCurrencyQty4`,`QuestType`,`QuestInfoID`,`RewardNextQuest`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`TimeAllowed`,`QuestSortID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardSpell`,`AllowableRaces`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`) SELECT `s`.`ID`,`s`.`RewardItem1`,`s`.`RewardAmount1`,`s`.`ItemDrop1`,`s`.`ItemDropQuantity1`,`s`.`RewardItem2`,`s`.`RewardAmount2`,`s`.`ItemDrop2`,`s`.`ItemDropQuantity2`,`s`.`RewardItem3`,`s`.`RewardAmount3`,`s`.`ItemDrop3`,`s`.`ItemDropQuantity3`,`s`.`RewardItem4`,`s`.`RewardAmount4`,`s`.`ItemDrop4`,`s`.`ItemDropQuantity4`,`s`.`RewardChoiceItemID1`,`s`.`RewardChoiceItemQuantity1`,`s`.`RewardChoiceItemID2`,`s`.`RewardChoiceItemQuantity2`,`s`.`RewardChoiceItemID3`,`s`.`RewardChoiceItemQuantity3`,`s`.`RewardChoiceItemID4`,`s`.`RewardChoiceItemQuantity4`,`s`.`RewardChoiceItemID5`,`s`.`RewardChoiceItemQuantity5`,`s`.`RewardChoiceItemID6`,`s`.`RewardChoiceItemQuantity6`,`s`.`RewardFactionID1`,`s`.`RewardFactionValue1`,`s`.`RewardFactionOverride1`,`s`.`RewardFactionCapIn1`,`s`.`RewardFactionID2`,`s`.`RewardFactionValue2`,`s`.`RewardFactionOverride2`,`s`.`RewardFactionCapIn2`,`s`.`RewardFactionID3`,`s`.`RewardFactionValue3`,`s`.`RewardFactionOverride3`,`s`.`RewardFactionCapIn3`,`s`.`RewardFactionID4`,`s`.`RewardFactionValue4`,`s`.`RewardFactionOverride4`,`s`.`RewardFactionCapIn4`,`s`.`RewardFactionID5`,`s`.`RewardFactionValue5`,`s`.`RewardFactionOverride5`,`s`.`RewardFactionCapIn5`,`s`.`RewardCurrencyID1`,`s`.`RewardCurrencyQty1`,`s`.`RewardCurrencyID2`,`s`.`RewardCurrencyQty2`,`s`.`RewardCurrencyID3`,`s`.`RewardCurrencyQty3`,`s`.`RewardCurrencyID4`,`s`.`RewardCurrencyQty4`,`s`.`QuestType`,`s`.`QuestInfoID`,`s`.`RewardNextQuest`,`s`.`StartItem`,`s`.`Flags`,`s`.`FlagsEx`,`s`.`FlagsEx2`,`s`.`TimeAllowed`,`s`.`QuestSortID`,`s`.`RewardXPDifficulty`,`s`.`RewardXPMultiplier`,`s`.`RewardSpell`,`s`.`AllowableRaces`,`s`.`AcceptedSoundKitID`,`s`.`CompleteSoundKitID`,`s`.`Expansion`,`s`.`LogTitle`,`s`.`LogDescription`,`s`.`QuestDescription`,`s`.`AreaDescription`,`s`.`QuestCompletionLog` FROM `forever_writ_q` `s` WHERE `s`.`ID` IN (SELECT `quest` FROM `forever_writ_ok`) AND NOT EXISTS (SELECT 1 FROM `quest_template` `x` WHERE `x`.`ID`=`s`.`ID`);
DROP TEMPORARY TABLE IF EXISTS `forever_writ_q`;

-- Their objectives: the writ itself and the crafted item it asks for.
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Description`) SELECT `s`.* FROM (
  SELECT 468353 AS `ID`,94321 AS `QuestID`,1 AS `Type`,0 AS `Order`,0 AS `StorageIndex`,264121 AS `ObjectID`,1 AS `Amount`,32 AS `Flags`,'' AS `Description` UNION ALL
  SELECT 468354,94321,1,1,1,13513,1,32,'' UNION ALL
  SELECT 468385 AS `ID`,94337 AS `QuestID`,1 AS `Type`,0 AS `Order`,0 AS `StorageIndex`,264137 AS `ObjectID`,1 AS `Amount`,32 AS `Flags`,'' AS `Description` UNION ALL
  SELECT 468386,94337,1,1,1,18645,1,32,'' UNION ALL
  SELECT 468387 AS `ID`,94338 AS `QuestID`,1 AS `Type`,0 AS `Order`,0 AS `StorageIndex`,264138 AS `ObjectID`,1 AS `Amount`,32 AS `Flags`,'' AS `Description` UNION ALL
  SELECT 468388,94338,1,1,1,18587,1,32,'' UNION ALL
  SELECT 468389 AS `ID`,94339 AS `QuestID`,1 AS `Type`,0 AS `Order`,0 AS `StorageIndex`,264139 AS `ObjectID`,1 AS `Amount`,32 AS `Flags`,'' AS `Description` UNION ALL
  SELECT 468390,94339,1,1,1,18232,1,32,'' UNION ALL
  SELECT 468413 AS `ID`,94351 AS `QuestID`,1 AS `Type`,0 AS `Order`,0 AS `StorageIndex`,264151 AS `ObjectID`,1 AS `Amount`,32 AS `Flags`,'' AS `Description` UNION ALL
  SELECT 468414,94351,1,1,1,15071,1,32,''
) `s` WHERE `s`.`QuestID` IN (SELECT `quest` FROM `forever_writ_ok`);

INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) SELECT `quest`,60,1,0 FROM `forever_writ_ok`;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) SELECT `quest`,2,60 FROM `forever_writ_ok`;
INSERT INTO `quest_treasure_pickers` (`QuestID`,`TreasurePickerID`,`OrderIndex`) SELECT `quest`,4819,0 FROM `forever_writ_ok`;

-- What the customer says on hand-in and while you still lack the item (Everlake Forge exports, Icy Veins).
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`) SELECT `s`.* FROM (
  SELECT 94321 AS `ID`,'Flasks of Chromatic Resistance are a vital tool when tampering with various elements at once.$B$BDespite my years of practice, I still find myself overwhelmed by these forces when I take my power for granted.$B$BA little boost will go a long way in my research. Should you ever decide to follow in my footsteps, I advise seeking many out long before your trials begin.$B$BThank you for bringing this to me.' AS `RewardText` UNION ALL
  SELECT 94337 AS `ID`,'Oh thank goodness, you ARE beeping! I was beginning to think my time in the tower was starting to take its toll on me.$B$BYou say that this is the security device I requested? And it is, indeed, called an Alarm-O-Bot? A fun name, but not particularly imaginative if a simple servant came up with it too, hah.$B$BIn any case, this will be a fun trial run. I trust it won''t explode?' AS `RewardText` UNION ALL
  SELECT 94351 AS `ID`,'Yep, those are the boots I ordered. I had a pair of wonderful snow-trudging shoes that got swapped for some of my usual armor that I tend to have on hand to sell. Didn''t even notice what I sold off until the buyer brought them back and asked for a repair!$B$BEver since then, I''ve been on the hunt for an extra warm, cozy pair of boots for those chilly nights.$B$BAnd now, here they are! Thanks, pal.' AS `RewardText`
) `s` WHERE `s`.`ID` IN (SELECT `quest` FROM `forever_writ_ok`);
INSERT INTO `quest_request_items` (`ID`,`CompletionText`) SELECT `s`.* FROM (
  SELECT 94321 AS `ID`,'Yes?' AS `CompletionText` UNION ALL
  SELECT 94337 AS `ID`,'Greetings, I am afraid that unless--$B$B<Hastings pauses and examines your equipment curiously.>$B$BPardon my asking, but are you beeping?' AS `CompletionText` UNION ALL
  SELECT 94351 AS `ID`,'Hey there, I bet you''ve got that delivery I have been waiting for!' AS `CompletionText`
) `s` WHERE `s`.`ID` IN (SELECT `quest` FROM `forever_writ_ok`);

-- Who takes the writ in.
INSERT INTO `creature_questender` (`id`,`quest`) SELECT `s`.`id`,`s`.`quest` FROM `forever_writ_e` `s` WHERE `s`.`quest` IN (SELECT `quest` FROM `forever_writ_ok`);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (14348,257743,11038,249235,11183) AND (`npcflag`&2)=0;
DROP TEMPORARY TABLE IF EXISTS `forever_writ_e`;

-- The writs join the Artisan world drop list (reference loot 9500003, every writ of a tier equally likely).
INSERT INTO `reference_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) SELECT `s`.* FROM (
  SELECT 9500003 AS `Entry`,0 AS `ItemType`,264121 AS `Item`,0 AS `Chance`,0 AS `QuestRequired`,1 AS `LootMode`,1 AS `GroupId`,1 AS `MinCount`,1 AS `MaxCount`,'Craftsman''s Writ, Artisan (quest 94321)' AS `Comment` UNION ALL
  SELECT 9500003 AS `Entry`,0 AS `ItemType`,264137 AS `Item`,0 AS `Chance`,0 AS `QuestRequired`,1 AS `LootMode`,1 AS `GroupId`,1 AS `MinCount`,1 AS `MaxCount`,'Craftsman''s Writ, Artisan (quest 94337)' AS `Comment` UNION ALL
  SELECT 9500003 AS `Entry`,0 AS `ItemType`,264138 AS `Item`,0 AS `Chance`,0 AS `QuestRequired`,1 AS `LootMode`,1 AS `GroupId`,1 AS `MinCount`,1 AS `MaxCount`,'Craftsman''s Writ, Artisan (quest 94338)' AS `Comment` UNION ALL
  SELECT 9500003 AS `Entry`,0 AS `ItemType`,264139 AS `Item`,0 AS `Chance`,0 AS `QuestRequired`,1 AS `LootMode`,1 AS `GroupId`,1 AS `MinCount`,1 AS `MaxCount`,'Craftsman''s Writ, Artisan (quest 94339)' AS `Comment` UNION ALL
  SELECT 9500003 AS `Entry`,0 AS `ItemType`,264151 AS `Item`,0 AS `Chance`,0 AS `QuestRequired`,1 AS `LootMode`,1 AS `GroupId`,1 AS `MinCount`,1 AS `MaxCount`,'Craftsman''s Writ, Artisan (quest 94351)' AS `Comment`
) `s` WHERE CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(`s`.`Comment`,'quest ',-1),')',1) AS UNSIGNED) IN (SELECT `quest` FROM `forever_writ_ok`);
DROP TEMPORARY TABLE IF EXISTS `forever_writ_ok`;

-- ---------------------------------------------------------------------------------------------------------------------
-- Classic 1.60: the world event quests had no quest giver at all (63 quests: Love is in the Air, Children's Week, Hallow's End,
-- the Stranglethorn Fishing Extravaganza, Feast of Winter Veil, New Year's Eve and the AQ war effort rewards).
-- Cause: 2026_10_17_50 empties game_event_creature_quest and game_event_gameobject_quest (the retail event rows), and the
-- vanilla starters never came back: 2026_11_13_35 moves a seasonal quest's starter from creature_queststarter /
-- gameobject_queststarter into the event tables, but by then those quests had no starter row left to move (s1 world:
-- both event tables empty, no starter for any of these quests). Their enders are all there.
-- Fix: each quest's giver goes into game_event_creature_quest / game_event_gameobject_quest under the event it already has in
-- game_event_seasonal_questrelation (2026_10_17_51, VMaNGOS game_event_quest), so it is offered only while the event runs,
-- exactly as 2026_11_13_35 intended.
-- Source of the givers: QuestieDB Classic (Questie/QuestieDB ed772a8, GPL-3.0, data/Classic startedBy); 8228/8229 from
-- Questie's classicQuestFixes, which swap the Classic base (8228: Grinkle 15116, 8229: Barrus 15119; they also take them in,
-- as our enders already have). The 71139 client carries none of this (its QuestV2 has no giver data). Every giver is spawned
-- in our world: the fishing, Hallow's End and Winter Veil NPCs by their own events, the rest always.
-- No spawns, no GUIDs. Safe to run again: the rows of these quests are deleted first.
DELETE FROM `game_event_creature_quest` WHERE `quest` IN (172,1468,1657,1658,8193,8194,8221,8224,8225,8228,8229,8311,8312,8322,8353,8354,8355,8356,8357,8358,8359,8360,8373,8409,8507,8556,8557,8558,8689,8690,8691,8692,8693,8694,8695,8696,8697,8698,8699,8700,8701,8702,8703,8704,8705,8706,8707,8708,8709,8710,8711,8712,8731,8743,8800,8827,8828,8860,8861,8980,8983,9025,9027);
DELETE FROM `game_event_gameobject_quest` WHERE `quest` IN (172,1468,1657,1658,8193,8194,8221,8224,8225,8228,8229,8311,8312,8322,8353,8354,8355,8356,8357,8358,8359,8360,8373,8409,8507,8556,8557,8558,8689,8690,8691,8692,8693,8694,8695,8696,8697,8698,8699,8700,8701,8702,8703,8704,8705,8706,8707,8708,8709,8710,8711,8712,8731,8743,8800,8827,8828,8860,8861,8980,8983,9025,9027);
INSERT INTO `game_event_creature_quest` (`eventEntry`,`id`,`quest`) VALUES
(8,279,9025),
(8,5204,8980),
(8,6740,9027),
(8,6741,8983),
(10,14450,1468),
(10,14451,172),
(12,5111,8353),
(12,6735,8357),
(12,6740,8356),
(12,6741,8354),
(12,6746,8360),
(12,6826,8355),
(12,6929,8359),
(12,11814,8358),
(12,15197,1657),
(12,15197,8322),
(12,15199,1658),
(12,15199,8373),
(12,15309,8312),
(12,15310,8311),
(14,15116,8228),
(14,15119,8229),
(15,15077,8193),
(21,15732,8827),
(21,15732,8828),
(34,15732,8860),
(34,15732,8861),
(40,15078,8194),
(40,15079,8221),
(40,15079,8224),
(40,15079,8225),
(86,15498,8556),
(86,15498,8697),
(86,15498,8698),
(86,15498,8699),
(86,15498,8700),
(86,15498,8701),
(86,15498,8702),
(86,15498,8703),
(86,15498,8704),
(86,15499,8558),
(86,15499,8705),
(86,15499,8706),
(86,15499,8707),
(86,15499,8708),
(86,15499,8709),
(86,15499,8710),
(86,15499,8711),
(86,15499,8712),
(86,15500,8557),
(86,15500,8689),
(86,15500,8690),
(86,15500,8691),
(86,15500,8692),
(86,15500,8693),
(86,15500,8694),
(86,15500,8695),
(86,15500,8696),
(86,15540,8507),
(86,15540,8731),
(86,15540,8800);
INSERT INTO `game_event_gameobject_quest` (`eventEntry`,`id`,`quest`) VALUES
(12,180570,8409),
(85,180717,8743);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (279,5111,5204,6735,6740,6741,6746,6826,6929,11814,14450,14451,15077,15078,15079,15116,15119,15197,15199,15309,15310,15498,15499,15500,15540,15732) AND (`npcflag`&2)=0;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: four Forever quests had a turn-in but nobody to offer them. Each giver is a quest-giver object (type 2) that is
-- already spawned in our world.
--   93443 Lost Shipping Crate (Stranglethorn Vale, level 36) <- object 658116 "Lost Shipping Crate" (spawned there)
--   94895 Lost Shipping Crate (Desolace, level 38)           <- object 658115 "Lost Shipping Crate" (spawned there)
--         Both are taken in by Friz Frazzlespark (255897), as 2026_11_20_71 already set.
--         Source: QuestieDB Forever (Questie/QuestieDB ed772a8, GPL-3.0): src/corrections/Forever/generated/foreverBaseQuest
--         and traces/foreverQuestTraces (startedBy {nil,{658116}} / {nil,{658115}}).
--   78307 The Horn of Xelthos (payment) and 78699 The Eye of Bhossca (payment) <- object 410369 "Dead Drop" near Pyrewood,
--         which already takes them in (2026_11_21_86) and offers the jobs before them (78261, 78676, PrevQuestID set there).
--         Source: QuestieDB Forever foreverQuestFixes (startedBy {nil,{410369}}).
-- The 71139 client has all four quests in QuestV2 (no giver data in it). No spawns, no GUIDs. Safe to run again.
DELETE FROM `gameobject_queststarter` WHERE (`id`,`quest`) IN ((658116,93443),(658115,94895),(410369,78307),(410369,78699));
INSERT INTO `gameobject_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(658116,93443,0),
(658115,94895,0),
(410369,78307,0),
(410369,78699,0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: quest levels that differ from the live game. The 71139 client carries no level per quest (QuestV2 has only the
-- id, QuestXP.db2 only the experience per level, which the server reads directly), so the levels come from the two Forever
-- sources that agree with each other:
--   Wowhead Forever quest pages (https://www.wowhead.com/forever/quest=ID, read 2026-11-27: the level of the "Gains" experience
--   link) and QuestieDB Forever (Questie/QuestieDB ed772a8, GPL-3.0, src/corrections/Forever/generated/foreverBaseQuest and
--   traces/foreverQuestTraces questLevel). Both give the same value for every quest below.
-- Our values were VMaNGOS 1.12 levels (2026_10_01_05 / baseline) or AnoCore / page-tool guesses (2026_11_05_99, 2026_10_27_08);
-- none of these quests is in the official sniff of 2026_10_06_03, whose levels stay as they are (79358, 79361, 96261, 99156
-- differ from QuestieDB but the sniff ranks higher).
-- quest_template_classic_level.QuestLevel is the level the server uses (quest log, experience); quest_classic_level.QuestLevel
-- is kept equal. Minimum levels are not changed: Wowhead's pages do not show them and QuestieDB alone is not enough.
-- Experience follows from the level (QuestXP.db2 with each quest's RewardXPDifficulty), so it aligns with this change.
--   299 Uncovering the Past 28->27, 472 Fall of Dun Modr 25->30, 544 Prison Break In 34->33, 556 Stone Tokens 32->33,
--   557 Bracers of Binding 34->33, 932 Twisted Hatred 7->8, 952 Grove of the Ancients 11->17, 968 The Powers Below 20->18,
--   1132 Fiora Longears 20->30, 96139 The Valor Family 22->23, 98156 Packaged Pristine Pelts 31->29, 98251 Never Coming Back 22->23.
-- Safe to run again (plain updates to fixed values).
DROP TEMPORARY TABLE IF EXISTS `forever_qlvl`;
CREATE TEMPORARY TABLE `forever_qlvl` (`ID` INT UNSIGNED NOT NULL PRIMARY KEY, `QuestLevel` INT NOT NULL);
INSERT INTO `forever_qlvl` (`ID`,`QuestLevel`) VALUES
(299,27),(472,30),(544,33),(556,33),(557,33),(932,8),(952,17),(968,18),(1132,30),(96139,23),(98156,29),(98251,23);
UPDATE `quest_template_classic_level` t JOIN `forever_qlvl` l ON l.`ID`=t.`ID` SET t.`QuestLevel`=l.`QuestLevel`;
UPDATE `quest_classic_level` t JOIN `forever_qlvl` l ON l.`ID`=t.`ID` SET t.`QuestLevel`=l.`QuestLevel`;
DROP TEMPORARY TABLE IF EXISTS `forever_qlvl`;
