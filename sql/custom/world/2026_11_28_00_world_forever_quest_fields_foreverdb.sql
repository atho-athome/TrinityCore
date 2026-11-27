-- WoW Forever quest levels, min levels, XP, sides and givers from ForeverDB (and Wowhead Forever).
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quests compared with ForeverDB's Forever-sourced quest data. Data from ForeverDB.net, build 71139
-- (addon data files of 2026-11-27, GPL-3.0): QuestForever.lua (the Forever game cache and what players' Companion addons
-- recorded: level, min level, giver, turn-in, side, lowest level players were offered it at, players who saw it), QuestAtt.lua
-- (AllTheThings' Forever givers and min levels), QuestXP.lua (players' measured quest XP), Quests.lua, SpecialQuests.lua and
-- QuestOffers.lua. Compared: quest_template_classic_level / quest_classic_level (level and min level the server uses),
-- creature_/gameobject_queststarter/questender, AllowableRaces, and the XP the server computes (QuestXP.db2 at the quest level,
-- column RewardXPDifficulty, times RewardXPMultiplier). Almost everything already agrees; only rows with two Forever sources in
-- agreement (or a solid player measurement against an estimate) change.
-- Safe to run again (plain updates to fixed values, delete-then-insert).

-- 1. Quest levels: the Forever 71139 game cache level AND the players' measured XP (which is exactly QuestXP.db2 at that level
--    and our difficulty) agree, and QuestieDB too (2026_11_27_04 noted these three differ from QuestieDB). Ours came from an
--    older official beta sniff.
--    79358 Storm, Earth, and Fire 40->43 (10 players, measured 3600 XP = level 43), 79361 the same quest for the other side
--    40->43 (8 players, measured 3672), 96261 The Broodmother 31->30 (22 players, measured 3050 = level 30; ours gave 3150).
--    Not changed: 11 other quests where the cached level differs but the measured XP matches our level.
DROP TEMPORARY TABLE IF EXISTS `fdb_qlvl`;
CREATE TEMPORARY TABLE `fdb_qlvl` (`ID` INT UNSIGNED NOT NULL PRIMARY KEY, `QuestLevel` INT NOT NULL);
INSERT INTO `fdb_qlvl` (`ID`,`QuestLevel`) VALUES (79358,43),(79361,43),(96261,30);
UPDATE `quest_template_classic_level` t JOIN `fdb_qlvl` l ON l.`ID`=t.`ID` SET t.`QuestLevel`=l.`QuestLevel`;
UPDATE `quest_classic_level` t JOIN `fdb_qlvl` l ON l.`ID`=t.`ID` SET t.`QuestLevel`=l.`QuestLevel`;
DROP TEMPORARY TABLE IF EXISTS `fdb_qlvl`;

-- 2. Minimum level: The Thandol Span 632 and 633 are offered from 27 (game cache min level 27 and lowest level players were
--    offered it at 27, 51 and 68 players); the first part 631 stays at 26 (cache 26, offered at 26). Ours was 26 for all three
--    (Wowhead Forever list of build 70532, 2026_10_26_25).
UPDATE `quest_classic_level` SET `MinLevel`=27 WHERE `ID` IN (632,633);

-- 3. Experience
--    98313 For Further Study gave no experience (RewardXPDifficulty 0, from the Wowhead page import 2026_10_26_39); 34 players
--    measured 260 XP: level 32, difficulty 1 = 255 (captures run up to ~3% high across the board).
UPDATE `quest_template` SET `RewardXPDifficulty`=1 WHERE `ID`=98313;
--    78699 The Eye of Bhossca: our experience was an estimate (2026_11_21_86: copied from 78307, multiplier 3 = 10350 XP);
--    players measured 3450 = level 35, difficulty 6 without multiplier.
UPDATE `quest_template` SET `RewardXPMultiplier`=1 WHERE `ID`=78699;

-- 4. Side: Grant's Shield 79362 and Silvia's Sword 79363 (Duskwood Valor family) still carried the Horde races of the old shaman
--    quest they reuse (162 = orc, tauren, troll), so Alliance players could not take them. Forever: Alliance (43 and 20 players,
--    giver and turn-in Sirra Von'Indi in Darkshire; the live record in 2026_11_21_73 says Alliance races too). Same mask as the
--    other Valor quests 96137/96138/96139.
UPDATE `quest_template` SET `AllowableRaces`=4294967373 WHERE `ID` IN (79362,79363);

-- 5. Givers and turn-ins players recorded
--    96381 A Bit of Wet Work: giver and turn-in is the Sully McCleary on Alcaz Island (260271, 14 players, the same spot where
--    95196 ends and 95198 starts), not the Theramore one (260146), which 2026_11_14_42 inferred from the quest text.
DELETE FROM `creature_queststarter` WHERE `quest`=96381;
DELETE FROM `creature_questender` WHERE `quest`=96381;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (260271,96381,71139);
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (260271,96381,71139);
--    1798 Seeking Strahad (warlock): players were also offered it by Lago Blackwrench in Ironforge (6120, 5 players);
--    Gakin the Darkbinder in Stormwind keeps it.
DELETE FROM `creature_queststarter` WHERE `id`=6120 AND `quest`=1798;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (6120,1798,71139);

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever: Ironforge cloth donations 7802 "A Donation of Wool" and 7803 "A Donation of Silk" are level 60 quests, as all the
-- other cloth donations already are (7791-7837 except these two). Ours had the VMaNGOS 1.12 levels 15 / 30, so they paid
-- 105 / 610 XP instead of 660 / 1650 and turned grey for players above level 20 / 35.
-- Sources (they agree):
--  * Wowhead Forever (wowhead.com/forever, fetched 2026-11-27): quest 7802 "Level: 60", xp {"60":660}, reqlevel 12;
--    quest 7803 "Level: 60", xp {"60":1650}, reqlevel 26.
--  * Data from ForeverDB.net, build 71139 (QuestXP.lua ns.qxp.q, players' captures converted to full XP): 7802 = 669 (8 players),
--    7803 = 1699 (7 players); QuestXP.db2 level 60 Difficulty 1 / 2 = 660 / 1650 (+1.4 % / +3.0 %, the ~3 % capture bias seen on
--    all quests). The same captures for the other cloth donations (7791/7792/7807 = 669, 7793/7798/7808 = 1699, 7794 = 3399,
--    7795 = 6798) match their level 60 rows here.
-- The ForeverDB quest level 0 for these quests is not "scales with the player": QuestForever.lua has level 0 on 192 quests,
-- 96 of them without a title either (no cache record), including ordinary quests such as 16 Give Gerard a Drink. A player
-- level quest would also pay a level 52 player (lowest completer) 510, not 660+. So no core change for scaling quests.
UPDATE `quest_template_classic_level` SET `QuestLevel`=60 WHERE `ID` IN (7802,7803);
