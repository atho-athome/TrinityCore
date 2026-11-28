-- WoW Forever: quest XP multipliers (quest_template.RewardXPMultiplier) from the XP players saw at several levels.
-- Data from ForeverDB.net, build 1.60.1.71139: the quest pages' "Experience ... (seen at level N)" and "Seen at several levels"
-- lines (foreverdb.net/quest/<id>, fetched 2026-11-28; QuestGuide.lua xp_seen holds one of those levels).
-- Compared with: client QuestXP.db2 (1.60.1.71139) [quest_template_classic_level.QuestLevel][RewardXPDifficulty] and our
-- RewardXPMultiplier (ContentTuning.QuestXpMultiplier is 1 on every Classic row).
-- Rules:
--  * Only captures at player levels at most 5 above the quest (no gray reduction) and below 60 count.
--  * A capture 3 % above another one (floor/round(x * 1.03) +-1) is a bonus capture, not the base.
--  * Base XP = the most common capture on the 5/10/25/50 rounding grid; confirmed = seen at 2 or more such levels and
--    no contradicting value. Forever = round(QuestXP * multiplier) to steps of 5 (<=100) / 10 (<=500) / 25 (<=1000) / 50.
--  * Multiplier = the step in use (1, 1.25, 1.5, 1.75, 1.8 ... 2.675, 3) nearest base / QuestXP that reproduces the base,
--    else the nearest value on a 0.025 grid.
--  * Not changed : classic quests without confirmed data, values that came from an earlier source
--    (e.g. Wowhead's scaling multiplier), quests whose ForeverDB level differs from ours, bases that equal our value x 1.03.
--  * (b) Forever quests (id > 78000, multiplier still 1) with no or too little data, in this order: one unreduced
--    ForeverDB capture that gives a step multiplier; else the multiplier of the faction twin (same title, level and
--    difficulty); else model "kind+new+zone" (most common fitted multiplier of the confirmed quests with the same quest kind
--    (QuestInfoID dungeon/raid, group, pvp, other), old/new id and QuestSortID, falling back to kind+new, kind, global),
--    10-fold cross-validated on 2670 confirmed quests: 96.0 % exact (97.1 % on the 802 new Forever quests). Min level 60
--    quests are left alone (no quest XP at the level cap). Each is marked "self-derived, unconfirmed".
-- Our core rounds up (ceil) instead of rounding to steps (no C++ change here), so the server gives base +- the step
-- rounding for some rows. Every UPDATE is guarded on the old multiplier and difficulty; safe to run again.

-- (a) measured: ForeverDB captures disagree with our multiplier (confirmed by ForeverDB)
-- 95663 Dragonmaw Rumors: level 31 difficulty 1, QuestXP 250; ForeverDB base 550 (8 levels: L26 550, L27 550, L28 550, L30 550, L31 550, L32 550, L33 550, L34 566); was 1 (250)
UPDATE `quest_template` SET `RewardXPMultiplier`=2.2 WHERE `ID`=95663 AND `RewardXPDifficulty`=1 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 95682 Open the Maw: level 31 difficulty 6, QuestXP 3150; ForeverDB base 6950 (4 levels: L26 7158, L28 6950, L30 6950, L34 7158); was 1 (3150)
UPDATE `quest_template` SET `RewardXPMultiplier`=2.2 WHERE `ID`=95682 AND `RewardXPDifficulty`=6 AND ABS(`RewardXPMultiplier`-1)<0.0001;

-- (b) no or too little ForeverDB data: single capture, faction twin or model value
-- 84156 An Earnest Proposition: level 60 difficulty 5, QuestXP 6600 -> 2 (13200), was 1 (6600); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84156 AND `RewardXPDifficulty`=5 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84159 An Earnest Proposition: level 60 difficulty 5, QuestXP 6600 -> 2 (13200), was 1 (6600); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84159 AND `RewardXPDifficulty`=5 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84171 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84171 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84172 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84172 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84173 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84173 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84174 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84174 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84175 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84175 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84176 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84176 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84177 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84177 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84178 Just Compensation: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84178 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84187 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84187 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84188 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84188 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84189 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84189 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84190 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84190 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84191 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84191 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84192 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84192 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84193 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84193 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84194 Anthion's Parting Words: level 60 difficulty 7, QuestXP 9950 -> 2 (19900), was 1 (9950); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84194 AND `RewardXPDifficulty`=7 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84208 Saving the Best for Last: level 60 difficulty 2, QuestXP 1650 -> 2 (3300), was 1 (1650); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84208 AND `RewardXPDifficulty`=2 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 84210 Saving the Best for Last: level 60 difficulty 2, QuestXP 1650 -> 2 (3300), was 1 (1650); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=84210 AND `RewardXPDifficulty`=2 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 92343 Get to the Roots of It: level 55 difficulty 5, QuestXP 5650 -> 2 (11300), was 1 (5650); no XP capture
-- XP multiplier: self-derived (model kind+new+zone, cell ('dungeon', True, 16554)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=92343 AND `RewardXPDifficulty`=5 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 92344 Get to the Roots of It: level 55 difficulty 5, QuestXP 5650 -> 2 (11300), was 1 (5650); no XP capture
-- XP multiplier: self-derived (model kind+new+zone, cell ('dungeon', True, 16554)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=92344 AND `RewardXPDifficulty`=5 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 96603 Unstable Magic: level 60 difficulty 6, QuestXP 8300 -> 1.75 (14550), was 1 (8300); no XP capture
-- XP multiplier: self-derived (model twin quest (same title, level, difficulty)), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=1.75 WHERE `ID`=96603 AND `RewardXPDifficulty`=6 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 97173 Blackmaw Magic: level 59 difficulty 5, QuestXP 6400 -> 2 (12800), was 1 (6400); one unreduced ForeverDB capture L59 13184 (a value 3 % above the base is the bonus)
-- XP multiplier: self-derived (model single capture), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=97173 AND `RewardXPDifficulty`=5 AND ABS(`RewardXPMultiplier`-1)<0.0001;
-- 97198 Blackmaw Magic: level 59 difficulty 6, QuestXP 8050 -> 2 (16100), was 1 (8050); one unreduced ForeverDB capture L56 16100 (a value 3 % above the base is the bonus)
-- XP multiplier: self-derived (model single capture), unconfirmed
UPDATE `quest_template` SET `RewardXPMultiplier`=2 WHERE `ID`=97198 AND `RewardXPDifficulty`=6 AND ABS(`RewardXPMultiplier`-1)<0.0001;
