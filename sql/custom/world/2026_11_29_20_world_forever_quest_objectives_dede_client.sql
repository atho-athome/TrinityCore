-- WoW Forever: German (deDE) quest objective text taken from the deDE client data, for an objective that has no crawled
-- de.wowhead.com/forever quest page and no identical English objective with a deDE row in our world DB.
-- Source: deDE client DB2 ItemSparse build 1.60.1.71139 (Display_lang of item 274895; no hotfixes row and no DBCache
-- push overrides it). The objective (quest 98896, Type 1 ITEM, ObjectID 274895) has the English text
-- "Darkspear Islands Mark of Honor", which is exactly the enUS ItemSparse Display of the same item.
-- Pattern proof: of the item objectives (Type 1) in our DB with a Blizzard deDE row from a de.wowhead.com/forever quest
-- page whose English text equals the enUS ItemSparse name of the item, all 40 have the deDE ItemSparse name as their
-- German text (e.g. 92434 Grimy Key -> Schmutziger Schlüssel, 76160 Pine Salve -> Piniensalbe).
-- Not taken from the client (no pattern proven, see the report): mount choice objectives (Type 3, credit npcs without
-- deDE names), "Learn: Journeyman Riding" (Blizzard's deDE for "Learn: Apprentice Riding" is
-- "Erlernt die Fähigkeit 'Unerfahrener Reiter'", not the spell name), criteria tree texts that differ from the English
-- objective (e.g. CriteriaTree "Gain Boosted Rest" for "Gain the Boosted Rest buff").
DELETE FROM `quest_objectives_locale` WHERE `locale`='deDE' AND `ID` IN (9889600);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES
(9889600,'deDE',98896,0,'Ehrenabzeichen der Darkspear-Inseln',0);
