-- Classic 1.60: level bands of the untranslated mage scroll world drop (2026_11_01_42_world_classic_mage_scroll_deciphering.sql)
-- from Wowhead Forever instead of the inferred ones.
-- Source: Wowhead Forever item pages, "Dropped by" tab (www.wowhead.com/forever/item=211780, =211784, =213543, =281015, fetched
-- 2026-11-27), creature levels of the listed droppers and the drops at each level (sums of the "count" column, top 200 droppers):
--   level 12-14: KWYJIBO 211780 (band 255) only; 15: 211780 17, WUBBA WUBBA 211784 8
--   level 16-30: 211784 (band 261) only, 69..568 a level
--   level 31-49: UPDOG 213543 (band 262) only, 20..155 a level; 50: 213543 7, DOST OREM 281015 10
--   level 51-59: 281015 (band 263) only, 23..107 a level
-- so the edges are 15 / 30 / 49, not the inferred 15 / 25 / 40. ForeverDB.net (addon data Items.lua, build 71139) names the main
-- dropper of each; all lie in the same band: Harvest Watcher 114 (14-15) 211780, Skeletal Horror 202 (23-24) 211784, Bloodscalp Shaman 697 (33-34) 213543,
-- Deadwood Shaman 7158 (53-54) 281015.
-- Not changed, still INFERRED: the 1.5 % per kill (Wowhead pooled 0.35 / 0.39 / 0.30 / 0.21 % per scroll over all kills; our 1.5 %
-- for 4 or 5 scrolls of a band is 0.3 to 0.375 % per scroll for mages only; Wowhead's "out of" does not say whether it counts only
-- mages), what a scroll deciphers into, and the chest drops Wowhead also lists (Battered Chest 106318/106319/2849, Solid Chest 2850,
-- Dented Chest 626752, Alliance Chest 3715/111095: about 4 % a scroll; not added, one source).
-- Safe to run again.

DELETE FROM `creature_loot_template` WHERE `ItemType` = 1 AND `Item` IN (9302550,9302610,9302620,9302630);
INSERT IGNORE INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT DISTINCT ctd.`LootID`, 1,
       CASE WHEN l.`level_min` <= 15 THEN 9302550 WHEN l.`level_min` <= 30 THEN 9302610 WHEN l.`level_min` <= 49 THEN 9302620 ELSE 9302630 END,
       1.5, 0, 1, 0, 1, 1, 'Untranslated mage scroll (world drop, bands from Wowhead Forever, rate INFERRED)'
FROM `creature_template_difficulty` ctd
JOIN `creature_classic_level` l ON l.`entry` = ctd.`Entry`
WHERE ctd.`DifficultyID` = 0 AND ctd.`LootID` <> 0
  AND EXISTS (SELECT 1 FROM `creature_loot_template` c WHERE c.`Entry` = ctd.`LootID`)
  AND NOT EXISTS (SELECT 1 FROM `creature_loot_template` c WHERE c.`Entry` = ctd.`LootID` AND c.`ItemType` = 0
                  AND c.`Item` IN (211780,211785,211786,211787,211784,211853,211854,211855,213543,213544,213545,213546,213547,281015,281016,281017,281018));
