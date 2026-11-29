-- WoW Forever quest chain links (PrevQuestID / NextQuestID) between the added quests and their neighbours.
-- Sources: Data from ForeverDB.net, build 1.60.1.71139 (prev_quest_confirmed, players seen in Forever) and Wowhead
-- Forever quest pages (series); each section names what it compared.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Previous-quest links between quests that were added in separate steps (Forever ruleset only).
-- They were left at 0 because the previous quest was not in our world yet; 94983 was added
-- in 2026_11_28_21, and 94734 too.
-- Source: ForeverDB QuestForever prev_quest_confirmed (players seen in Forever), Data from ForeverDB.net, build 1.60.1.71139.
-- Guarded on the old value 0, so it is idempotent and never overwrites a later decision.
UPDATE `quest_template_addon` SET `PrevQuestID`=94734 WHERE `ID`=94737 AND `PrevQuestID`=0 AND EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=94734);
UPDATE `quest_template_addon` SET `PrevQuestID`=94983 WHERE `ID`=94997 AND `PrevQuestID`=0 AND EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=94983);
-- 95955 follows 95951 "Fetch 'n' Fletch", which is not in our world yet: a PrevQuestID to a missing quest makes
-- 95955 unobtainable, so it stays 0 until 95951 exists (same handling as 96010 -> 92914 in 2026_11_28_21).
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=95955 AND `PrevQuestID`=95951 AND NOT EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=95951);

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever quest chain 92894 Bone Raising -> 93066 Bristleback Retreat (Shen'dralas, Orgrul 253136)
-- Sources, compared 28 Nov 2026:
--  * Data from ForeverDB.net, build 1.60.1.71139: 93066 prev_quest_confirmed 92894 (4 players), 92894 quests_after 93066.
--  * Wowhead Forever quest pages 92894 / 93066: 92894 next 93066, 93066 prev 92893 + 92894. No race requirement on
--    any quest of the Orgrul chain (no reqrace); its "Horde" side label sits exactly on the quests that Orgrul starts
--    (his npc page: reaction Alliance -1, Horde 1), Hagiak's 93072/93129 are "both". It is the npc's reaction, not a
--    quest race mask. QuestieDB's Horde race mask is generated from Wowhead (not independent).
--  * The quest itself is gated by Magram reputation (objective type 6, faction 93, 9000 = friendly), which both
--    factions can earn.
-- Changes:
--  * 92894: race mask Horde (8589934770, set in 2026_11_28_21 from Wowhead's side label) -> all races, like its parallel quest
--    92893 and its follow-up 93066 from the same giver.
--  * 93066: PrevQuestID 92894 (two sources). 92893 as a second prerequisite comes from Wowhead only: not set.
UPDATE `quest_template` SET `AllowableRaces`=18446744073709551615 WHERE `ID`=92894 AND `AllowableRaces`=8589934770;
DELETE FROM `quest_template_addon` WHERE `ID`=93066;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (93066,0,0,92894,0,0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever (Riverglades): chain links of the neighbours of the quests added in 2026_11_28_21.
-- Sources: Wowhead Forever quest pages (series, local crawl 2026-11-27/28) and Data from ForeverDB.net, build
-- 1.60.1.71139 (prev_quest_confirmed); a link is set only where both agree.
--  * 94984 prev 94907 A Small Favor; 95955 prev 95951 Fetch 'n' Fletch (an earlier file reset it to 0 while 95951 was
--    missing).
--  * 94974 prev 94973, 94981 prev 94980 and 96026 prev 95183 are set in the quest_template_addon rows of
--    2026_11_28_21 (the "next" side of 94973 / 94980 / 95183 needs no column of its own).
-- Not changed (their target quests are not added): 94669 -> 94670, 94733 prev 94964,
-- 94737 -> 94965, 95433 prev 95432.
-- Safe to run again: guarded on the old value.

UPDATE `quest_template_addon` SET `PrevQuestID`=94907 WHERE `ID`=94984 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=95951 WHERE `ID`=95955 AND `PrevQuestID`=0;

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: chain links of the quests added in 2026_11_28_21.
-- Sources, compared 29 Nov 2026:
--  * EG Link quest records (Data from Efficient Games (https://efficient.games), licensed under CC BY 4.0
--    (https://creativecommons.org/licenses/by/4.0/)), quests.enUS.json 1.60.1.70959-71139: 3505 nextQuestId 91497,
--    95194 nextQuestId 95196.
--  * Wowhead Forever quest pages: 3505 Betrayed is ended by the Sin'dorei Tome of Summoning 247449 and leads to 91497
--    (91497: previous quest 3505); 95196 previous quest 95194.
--  * Data from ForeverDB.net, build 1.60.1.71139: 247449 ends 3505 (QuestForever), starts 91497.
-- Changes:
--  * 3505 Betrayed: ender npc 247449 added (the Kaldorei Tome of Summoning 151286 stays an ender), RewardNextQuest
--    3506 -> 91497. The classic follow-up 3506 (Betrayed, object 151286 -> 8576) is not in EG Link's Forever data and
--    stays untouched; Forever replaced it with 91497.
--  * 95196 (Shaw's agent chain, Theramore): PrevQuestID 95194; it has no addon row so far.
-- Safe to run again: ender DELETE+INSERT by key, UPDATE guarded on the old value, addon only added while missing.
DELETE FROM `creature_questender` WHERE `id`=247449 AND `quest`=3505;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (247449,3505,0);
UPDATE `quest_template` SET `RewardNextQuest`=91497 WHERE `ID`=3505 AND `RewardNextQuest`=3506;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`)
SELECT 95196,0,0,95194,0,0 FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID`=95196);
