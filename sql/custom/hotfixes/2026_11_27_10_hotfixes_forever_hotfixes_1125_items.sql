-- WoW Forever hotfixes of 25 November 2026 (build 71139): item records.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever 1.60.1.71139 record changes that are not in the 71139 client DB2, sent the way Blizzard sends them: as
-- hotfix pushes with status 1 (Valid), never 3. Sources: "Data from ForeverDB.net, build 71139" (article "Build 1.60.1.71139:
-- Oath of Light five minutes, Don bands no longer unique", the 1.60.1.71139 changelog and the item/spell pages, and
-- "WoW Forever Hotfixes November 25, 2026"), compared with our deDE 71139 extraction and s1_hotfixes (2026-11-27).
-- Every row below is the 71139 client record field for field, with only the listed field changed.
-- * Oath of Light (1328548), SpellMisc 873851: DurationIndex 5 (300000 ms, the client file) -> 42 (3600000 ms).
--   Blizzard hotfix 25 Nov 2026: "Oath of Light now lasts 60 minutes".
-- * Don Julio's Band (19325): MaxCount 1 -> 0 (no longer unique).
-- * Don Rodrigo's Band (21563): MaxCount 1 -> 0, AllowableClass -1136 (Priest/Mage/Warlock) -> -1 (any class).
-- * Unforged Rune Covered Breastplate (12806): Bonding 1 (Bind on Pickup) -> 4 (Quest item).
-- * Magician's Cord (272393, ItemSparse not readable in the client, row from sniff 70124): AllowableClass 128 (Mage) ->
--   400 (Priest 16 + Mage 128 + Warlock 256). New hotfix_data id so clients that cached the 70124 row fetch it again.
-- Already right in the 71139 client, nothing pushed: Blinding Powder (5530) and the 22 Rogue poisons are Bind on Pickup,
-- Encrypted Twilight Text (20404) is a quest item, Totem of the Maelstrom (272432) has its new name.
-- hotfix_data ids 2172900-2172904 (block 2172900-2172999, UniqueId = Id + 1395720000). Safe to run again.
DELETE FROM `spell_misc` WHERE `ID` = 873851;
INSERT INTO `spell_misc` (`ID`,`Attributes1`,`Attributes2`,`Attributes3`,`Attributes4`,`Attributes5`,`Attributes6`,`Attributes7`,`Attributes8`,`Attributes9`,`Attributes10`,`Attributes11`,`Attributes12`,`Attributes13`,`Attributes14`,`Attributes15`,`Attributes16`,`Attributes17`,`DifficultyID`,`CastingTimeIndex`,`DurationIndex`,`PvPDurationIndex`,`RangeIndex`,`SchoolMask`,`Speed`,`LaunchDelay`,`MinDuration`,`SpellIconFileDataID`,`ActiveIconFileDataID`,`ContentTuningID`,`ShowFutureSpellPlayerConditionID`,`SpellVisualScript`,`ActiveSpellVisualScript`,`SpellID`,`VerifiedBuild`) VALUES
(873851,327680,0,0,0,0,32,0,0,0,0,0,0,0,0,0,8192,0,0,1,42,0,5,2,0,0,0,135909,0,0,0,0,0,1328548,71139);
DELETE FROM `item_sparse` WHERE `ID` IN (19325,21563,12806);
DELETE FROM `item_sparse_locale` WHERE `ID` IN (19325,21563,12806);
INSERT INTO `item_sparse` (`ID`,`Description`,`Display3`,`Display2`,`Display1`,`Display`,`ExpansionID`,`DmgVariance`,`LimitCategory`,`DurationInInventory`,`QualityModifier`,`BagFamily`,`StartQuestID`,`LanguageID`,`ItemRange`,`StatPercentageOfSocket1`,`StatPercentageOfSocket2`,`StatPercentageOfSocket3`,`StatPercentageOfSocket4`,`StatPercentageOfSocket5`,`StatPercentageOfSocket6`,`StatPercentageOfSocket7`,`StatPercentageOfSocket8`,`StatPercentageOfSocket9`,`StatPercentageOfSocket10`,`StatPercentEditor1`,`StatPercentEditor2`,`StatPercentEditor3`,`StatPercentEditor4`,`StatPercentEditor5`,`StatPercentEditor6`,`StatPercentEditor7`,`StatPercentEditor8`,`StatPercentEditor9`,`StatPercentEditor10`,`StatModifierBonusStat1`,`StatModifierBonusStat2`,`StatModifierBonusStat3`,`StatModifierBonusStat4`,`StatModifierBonusStat5`,`StatModifierBonusStat6`,`StatModifierBonusStat7`,`StatModifierBonusStat8`,`StatModifierBonusStat9`,`StatModifierBonusStat10`,`Stackable`,`MaxCount`,`MinReputation`,`RequiredAbility`,`AllowableRace1`,`AllowableRace2`,`SellPrice`,`BuyPrice`,`VendorStackCount`,`PriceVariance`,`PriceRandomValue`,`Flags1`,`Flags2`,`Flags3`,`Flags4`,`Flags5`,`FactionRelated`,`ModifiedCraftingReagentItemID`,`ContentTuningID`,`PlayerLevelToItemLevelCurveID`,`ItemLevelOffsetCurveID`,`ItemLevelOffsetItemLevel`,`ItemSquishEraID`,`ItemNameDescriptionID`,`RequiredTransmogHoliday`,`RequiredHoliday`,`GemProperties`,`SocketMatchEnchantmentId`,`TotemCategoryID`,`InstanceBound`,`ZoneBound1`,`ZoneBound2`,`ItemSet`,`LockID`,`PageID`,`ItemDelay`,`MinFactionID`,`RequiredSkillRank`,`RequiredSkill`,`ItemLevel`,`AllowableClass`,`ArtifactID`,`SpellWeight`,`SpellWeightCategory`,`SocketType1`,`SocketType2`,`SocketType3`,`SheatheType`,`Material`,`PageMaterialID`,`Bonding`,`DamageDamageType`,`ContainerSlots`,`RequiredPVPMedal`,`RequiredPVPRank`,`RequiredLevel`,`InventoryType`,`OverallQualityID`,`AmmunitionType`,`VerifiedBuild`) VALUES
(19325,'','','','','Don Julio''s Band',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4000,5600,4000,5600,0,0,0,0,0,0,7,32,31,38,-1,-1,-1,-1,-1,-1,1,0,0,0,-1,-1,188888,755555,1,1,1,32768,24580,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,60,-1,0,0,0,0,0,0,0,3,0,1,0,0,0,0,55,11,4,0,71139),
(21563,'','','','','Don Rodrigo''s Band',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2593,5600,2000,0,0,0,0,0,0,0,7,32,47,-1,-1,-1,-1,-1,-1,-1,1,0,0,0,-1,-1,188888,755555,1,1,1,32768,24580,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,60,-1,0,0,0,0,0,0,0,4,0,1,0,0,0,0,60,11,4,0,71139),
(12806,'Covered in demonic runes.','','','','Unforged Rune Covered Breastplate',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,1,0,0,-1,-1,0,0,1,1,1,0,24580,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,60,-1,0,0,0,0,0,0,0,1,0,4,0,0,0,0,0,0,3,0,71139);
INSERT INTO `item_sparse_locale` (`ID`,`locale`,`Description_lang`,`Display3_lang`,`Display2_lang`,`Display1_lang`,`Display_lang`,`VerifiedBuild`) VALUES
(19325,'deDE','','','','','Don Julios Band',71139),
(21563,'deDE','','','','','Don Rodrigos Band',71139),
(12806,'deDE','Bedeckt mit dämonischen Runen.','','','','Ungeschmiedete runenbedeckte Brustplatte',71139);
UPDATE `item_sparse` SET `AllowableClass` = 400 WHERE `ID` = 272393;
DELETE FROM `hotfix_data` WHERE `Id` BETWEEN 2172900 AND 2172904;
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(2172900,1397892900,3322146344,873851,1,71139),
(2172901,1397892901,2442913102,19325,1,71139),
(2172902,1397892902,2442913102,21563,1,71139),
(2172903,1397892903,2442913102,12806,1,71139),
(2172904,1397892904,2442913102,272393,1,71139);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever hotfixes 25 Nov 2026: "Unerring Purpose now sells to vendors for more than 2 copper" (Blizzard gave no new price;
-- ForeverDB.net article: "Our copy of the game files still lists 2 copper").
-- Unerring Purpose (274517) is not in the 71139 ItemSparse.db2; the client gets it only from Blizzard's 70124 hotfix push
-- (hotfix_data 1004522) with SellPrice 2. New price 33799 (3g 37s 99c) from Wowhead Forever (wowhead.com/forever/item=274517,
-- read by the user 2026-11-27). Only one source; it fits Blizzard's price curve for Uncommon one-hand weapons in the 71139
-- client (ilvl 55 axe 12773: 33079, ilvl 57 swords 15705/236760: 33830). Taken on the user's decision.
-- Sent as a status 1 (Valid) push with a new hotfix_data id so clients that cached the 70124 row fetch it again (never 3).
-- hotfix_data id 2172905 (block 2172900-2172999, UniqueId = Id + 1395720000). Safe to run again.
UPDATE `item_sparse` SET `SellPrice` = 33799 WHERE `ID` = 274517;
DELETE FROM `hotfix_data` WHERE `Id` = 2172905;
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(2172905,1397892905,2442913102,274517,1,71139);
