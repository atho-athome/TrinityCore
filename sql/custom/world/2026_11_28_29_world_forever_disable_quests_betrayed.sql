-- WoW Forever disables the Classic quests 3506 and 3507 Betrayed.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever: Classic quest 3506 "Betrayed" (Magus Rimtori, Azshara) is no longer obtainable (user decision 2026-11-29).
--
-- Sources (compared 2026-11-29):
-- - Wowhead Forever quest 3505 (page data, series): 3504 -> 3505 Betrayed -> 91497 Seals of the Sin'dorei -> 91500 ->
--   91531; next of 3505 is 91497. 3506 (and its follow-up 3507) are not part of the Forever chain.
-- - Data from ForeverDB.net, build 1.60.1.71139: quest 3506 flagged likely_not_in_forever (its other fields are
--   CMaNGOS-labelled Classic data, not Forever evidence); QuestieDB Forever traces (lookup only) have no 3506.
-- - Our world DB already sends 3505 to 91497 (RewardNextQuest 3506 -> 91497, 2026_11_28_22).
-- The client QuestV2 still ships record 3506, so the quest is disabled like the other removed quests (disables
-- sourceType 1, see 2026_10_25_32 and 2026_11_27_19): the Kaldorei Tome 151286 no longer offers it.
-- Links checked in s1_world: 3506 is referenced only by 3507 (PrevQuestID 3506, and 3506's RewardNextQuest 3507);
-- no ExclusiveGroup, breadcrumb, conditions, SmartAI or RewardNextQuest of another quest point at it.
-- 3507 "Betrayed" (Ag'tor Bloodfist) is left enabled here; without 3506 it is reachable only by characters that
-- already completed 3506.
-- Safe to run again.

DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` = 3506;
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
(1,3506,0,'','','Forever: Classic quest Betrayed (Magus Rimtori) not in Forever, chain 3505 -> 91497');

-- ---------------------------------------------------------------------------------------------------------------------
-- Forever: Classic quest 3507 "Betrayed" (Ag'tor Bloodfist, Azshara) is no longer obtainable (user decision 2026-11-29).
--
-- Sources (compared 2026-11-29):
-- - Data from ForeverDB.net, build 1.60.1.71139: quest 3507 flagged likely_not_in_forever; its other fields
--   (giver 8576, ender 4485, level 56, objective item 10597) are CMaNGOS-labelled Classic data, not Forever evidence.
-- - Wowhead Forever quest 3505 (page data, series): 3504 -> 3505 -> 91497 -> 91500 -> 91531; neither 3506 nor 3507
--   is part of the Forever chain. QuestieDB Forever traces (lookup only) have no 3507.
-- - 3507 follows only 3506 (PrevQuestID 3506, 3506's RewardNextQuest 3507), which an earlier section of this file already disables.
-- Links checked in s1_world: no other quest, ExclusiveGroup, breadcrumb or quest condition points at 3507.
-- The client QuestV2 ships the record, so the quest is disabled (disables sourceType 1) like 3506.
-- Safe to run again.

DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` = 3507;
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
(1,3507,0,'','','Forever: Classic quest Betrayed (Ag''tor Bloodfist) not in Forever, follows the disabled 3506');
