-- Forever: Camping 101: Cooking objective texts of 96629 (Dun Morogh) and 96634 (Teldrassil).
--
-- Both quests were built in 2026_10_26_28_world_forever_camping_101_quests.sql (96629; 96634 is restored by
-- 2026_11_05_99_world_forever_restore_forever_quest_data.sql) by copying the Elwynn quest 96626, and the objective
-- kept 96626's text "Learn cooking from Tomas in Goldshire". Their own LogDescription, quest ender and the sources
-- below name another trainer:
--  96629 objective 9662900: Gremlock Pilsnor (creature 1699, Cooking Trainer) in Kharanos (AreaTable 131).
--    ForeverDB.net, build 1.60.1.71139 (data from ForeverDB.net): QuestForever.lua text "Speak with Gremlock Pilsnor in
--    Kharanos to learn to become a cook.", ender n1699; SpecialQuests.lua step "Learn Cooking from Gremlock Pilsnor in
--    Kharanos." (seen = true). Quest ender 1699 also in the Wowhead Forever and QuestieDB trace data (lookup only).
--  96634 objective 9663400: Zarrin (creature 6286, Cook) in Dolanaar (AreaTable 186).
--    de.wowhead.com/forever/quest=96634 (crawl 2026-11-28, tools/forever_data/wowhead_pages.py parse_quest) objective
--    row "Lasst Euch bei Zarrin in Dolanaar im Kochen ausbilden (1)"; ForeverDB.net build 1.60.1.71139 QuestForever.lua
--    "Speak with Zarrin in Dolanaar to learn to become a cook.", ender n6286, SpecialQuests.lua "Learn Cooking from
--    Zarrin in Dolanaar." (seen = true).
-- INFERRED (English wording only): no source has the literal English objective string (no English Wowhead page
-- crawled, the client CriteriaTree 227854/227868 only says "1.60.0 - Camp Training - Learn cooking"). The text follows
-- the pattern of the five other Cooking variants (96626, 96646, 96655, 96658, 96661: "Learn cooking from <Trainer> in
-- <Place>"), with trainer and place exactly as the quest's own LogDescription spells them. The German pages of 96655
-- and 96661 show the same row ("Lasst Euch bei <Trainer> in <Ort> im Kochen ausbilden") for that English text.
-- The other five Cooking variants name the trainer of their own LogDescription and are not changed.
--
-- deDE: 9663400 gets the objective row of its de.wowhead.com/forever page (without the " (N)" count, Amount 1), as
-- 2026_11_29_10_world_forever_quest_objectives_dede.sql does for 96655/96661 (the page's second row "Suche nach dem
-- Jägerlager" is the Camping 101 noise row and not used). 9662900 has no German source (no de.wowhead page crawled),
-- so it stays without a deDE text.

UPDATE `quest_objectives` SET `Description`='Learn cooking from Gremlock Pilsnor in Kharanos'
WHERE `ID`=9662900 AND `QuestID`=96629 AND `Description`='Learn cooking from Tomas in Goldshire';

UPDATE `quest_objectives` SET `Description`='Learn cooking from Zarrin in Dolanaar'
WHERE `ID`=9663400 AND `QuestID`=96634 AND `Description`='Learn cooking from Tomas in Goldshire';

DELETE FROM `quest_objectives_locale` WHERE `ID`=9663400 AND `locale`='deDE';
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES
(9663400,'deDE',96634,1,'Lasst Euch bei Zarrin in Dolanaar im Kochen ausbilden',0); -- de.wowhead.com/forever/quest=96634, row 1
