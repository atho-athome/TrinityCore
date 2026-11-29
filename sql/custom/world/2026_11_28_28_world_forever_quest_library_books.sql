-- WoW Forever: five library book quests of Owen Thadd 211022 / Garion Wendell 211033 had no
-- objective and no book object, so they could be handed in without the book:
--   78146 Goaz Scrolls (item 209848), 78148 Runes of the Sorcerer-Kings (209850), 79535 Basilisks: Should Petrification
--   be Feared? (213165), 81952 Everyday Etiquette (220348), 81953 Stonewrought Design (220349).
-- Sources:
--  * Data from ForeverDB.net, build 1.60.1.71139: quest objective "1 x <book>" (QuestQuestie.lua), item drops_from the
--    book object (questie), drop_summary "an object" seen in Forever, object spots.
--  * Wowhead Forever quest/item/object pages (www.wowhead.com/forever, crawl 2026-11-28): required item, "contained in".
--  * EG Link live data: Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/), github.com/JIVESCORP/eg-link-output-wowf object_details of
--    421526 (71037), 441250 (70959), 441251 (71037): type 3, display, size, Data0/Data1/Data20.
--  * Client DB2 1.60.1.71139: ItemSparse (all five books exist, bind on pickup), UiMapAssignment, extracted terrain.
--  * QuestieDB Forever player traces: lookup only (they confirm the object spots; nothing copied).
-- Compared: the objective of ForeverDB and Wowhead (equal for all five), the book objects of ForeverDB and Wowhead.
-- Built like the other library books (2026_11_05_99 / 2026_11_06_80 / 2026_11_14_08): the object drops the book (not
-- quest-bound), the quest needs it (objective type 1, amount 1), is offered only while the book is in the bags
-- (conditions 19 / has item) and the object is hidden once the quest is turned in (conditions 32 / group 8).
-- INFERRED: templates of 409717 and 409731 (no EG record): display 164, size 2, Data0 93, Data20 4096 as the sibling
-- "Scrolls" library books 409496/409692 (EG and ours), Data1 = own loot id = the entry. Respawn 180 s, orientation 0 as
-- the other library books. Heights see each spawn ("CHECK" = terrain is not the floor there).
-- Objective ids 47715100-47715104, gameobject guids 47715010-47715014. VerifiedBuild -1 marks estimated rows.
-- Safe to run again: templates only added while missing, spawns/loot/objectives/conditions DELETE+INSERT by key.

INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 409717,3,164,'Scrolls','','','',2,93,409717,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=409717);
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 409731,3,164,'Scrolls','','','',2,93,409731,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=409731);
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 421526,3,164,'Research Notes','','','',2,43,121587,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=421526);
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 441250,3,105,'Book','','','',1,93,123807,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,70959
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=441250);
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data2`,`Data3`,`Data4`,`Data5`,`Data6`,`Data7`,`Data8`,`Data9`,`Data10`,`Data11`,`Data12`,`Data13`,`Data14`,`Data15`,`Data16`,`Data17`,`Data18`,`Data19`,`Data20`,`Data21`,`Data22`,`Data23`,`Data24`,`Data25`,`Data26`,`Data27`,`Data28`,`Data29`,`Data30`,`Data31`,`Data32`,`Data33`,`Data34`,`ContentTuningId`,`RequiredLevel`,`VerifiedBuild`)
SELECT 441251,3,184,'Book','','','',1,93,123808,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4096,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,71037
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=441251);

-- Spawns (ForeverDB / QuestieDB spot -> world):
--  409717 Scrolls       1437 33.63/47.85 -> map 0 -3466.78/-1780.32, z 16.38 terrain (our Bruiseweed 10 yd at 16.24)
--  409731 Scrolls       1432 77.41/14.03 -> map 0 -4745.59/-4128.98, z 307.38 CHECK: terrain says 397.51 (rock above the
--                       Mo'grosh cave), our Mo'grosh Mystic/Brute 2.8 yd away stand at 307.38
--  421526 Research Notes 1434 41.52/50.84 -> map 0 -13331.57/-428.66, z 16.84 terrain (our Thrashtail Basilisk 16 yd at 14.75)
--  441250 Book          1447 20.75/62.0  -> map 1 3245.29/-4329.28, z 131.0 CHECK: terrain 127.38, our Sentinel Keldara
--                       Sunblade 8 yd at 132.4 and our objects 14-19 yd at 131.01
--  441251 Book          1428 29.05/28.83 -> map 0 -7594.04/-1117.59, z 252.79 CHECK: terrain 686.79 (mountain above
--                       Blackrock Mountain), our Franclorn Forgewright 2.8 yd away stands at 252.79
DELETE FROM `gameobject` WHERE `guid` BETWEEN 47715010 AND 47715014;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(47715010,409717,0,0,0,'0',0,0,0,-1,-3466.78,-1780.32,16.38,0,0,0,0,1,180,255,1,'',NULL,-1),
(47715011,409731,0,0,0,'0',0,0,0,-1,-4745.59,-4128.98,307.38,0,0,0,0,1,180,255,1,'',NULL,-1),
(47715012,421526,0,0,0,'0',0,0,0,-1,-13331.57,-428.66,16.84,0,0,0,0,1,180,255,1,'',NULL,-1),
(47715013,441250,1,0,0,'0',0,0,0,-1,3245.29,-4329.28,131.0,0,0,0,0,1,180,255,1,'',NULL,-1),
(47715014,441251,0,0,0,'0',0,0,0,-1,-7594.04,-1117.59,252.79,0,0,0,0,1,180,255,1,'',NULL,-1);

-- Loot: the book, 100 % (Wowhead "contained in" / ForeverDB drops_from), not quest-bound (as the other library books).
DELETE FROM `gameobject_loot_template` WHERE `ItemType`=0 AND ((`Entry`=409717 AND `Item`=209848) OR (`Entry`=409731 AND `Item`=209850)
  OR (`Entry`=121587 AND `Item`=213165) OR (`Entry`=123807 AND `Item`=220348) OR (`Entry`=123808 AND `Item`=220349));
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(409717,0,209848,100,0,1,0,1,1,'409717 Scrolls - library book Goaz Scrolls (quest 78146)'),
(409731,0,209850,100,0,1,0,1,1,'409731 Scrolls - library book Runes of the Sorcerer-Kings (quest 78148)'),
(121587,0,213165,100,0,1,0,1,1,'421526 Research Notes - library book Basilisks: Should Petrification be Feared? (quest 79535)'),
(123807,0,220348,100,0,1,0,1,1,'441250 Book - library book Everyday Etiquette (quest 81952)'),
(123808,0,220349,100,0,1,0,1,1,'441251 Book - library book Stonewrought Design (quest 81953)');

-- Objectives: 1 x the book (ForeverDB and Wowhead).
DELETE FROM `quest_objectives` WHERE `ID` BETWEEN 47715100 AND 47715104;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(47715100,78146,1,0,0,209848,1,0,0,0,0,0,1,'',-1),
(47715101,78148,1,0,0,209850,1,0,0,0,0,0,1,'',-1),
(47715102,79535,1,0,0,213165,1,0,0,0,0,0,1,'',-1),
(47715103,81952,1,0,0,220348,1,0,0,0,0,0,1,'',-1),
(47715104,81953,1,0,0,220349,1,0,0,0,0,0,1,'',-1);

-- Offered only with the book; book object hidden once the quest is turned in.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry` IN (78146,78148,79535,81952,81953) AND `ConditionTypeOrReference`=2;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (409717,409731,421526,441250,441251) AND `ConditionTypeOrReference`=8;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(19,0,78146,0,0,2,0,209848,1,0,0,'Goaz Scrolls: only with the book'),
(19,0,78148,0,0,2,0,209850,1,0,0,'Runes of the Sorcerer-Kings: only with the book'),
(19,0,79535,0,0,2,0,213165,1,0,0,'Basilisks: Should Petrification be Feared?: only with the book'),
(19,0,81952,0,0,2,0,220348,1,0,0,'Everyday Etiquette: only with the book'),
(19,0,81953,0,0,2,0,220349,1,0,0,'Stonewrought Design: only with the book'),
(32,8,409717,0,0,8,0,78146,0,0,1,'Library book object 409717: hidden once its book quest 78146 is turned in'),
(32,8,409731,0,0,8,0,78148,0,0,1,'Library book object 409731: hidden once its book quest 78148 is turned in'),
(32,8,421526,0,0,8,0,79535,0,0,1,'Library book object 421526: hidden once its book quest 79535 is turned in'),
(32,8,441250,0,0,8,0,81952,0,0,1,'Library book object 441250: hidden once its book quest 81952 is turned in'),
(32,8,441251,0,0,8,0,81953,0,0,1,'Library book object 441251: hidden once its book quest 81953 is turned in');
