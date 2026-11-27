-- WoW Forever: Blizzard's remaining hotfix pushes for curves / traits / skills / criteria / content tuning.
-- Source: official 71139 client DBCache.bin (deDE, logged in on the official servers, 27 Nov 2026), parsed with
-- tools/client_diff/dbcache.py; every status-1 record below was decoded from Blizzard's raw bytes and checked
-- field by field (ContentTuning 7569, ContentTuningXExpected 3657/3658, ExpectedStatMod 536, WorldStateExpression 55278,
-- TraitCurrencySource 38875). None of these records is in the 71139 client DB2 except TraitCurrencySource 38875 (client row = cache row).
--
-- 1. ModifierTree 471779: Blizzard removed it (push 113327, status 2). Our row came from the Oct 2026 sniff import
--    (2026_10_01_02_hotfixes_forever_sniff.sql, build 70124) and was pushed with status 1 (hotfix id 1004926). Nothing references it
--    (no ModifierTree child, PlayerCondition, Criteria in client or hotfixes DB; no world `conditions` row). Row and its old status-1
--    push deleted, status 2 sent.
-- 2. Dead rows: TraitEdge 136735, 136736 and TraitNodeGroupXTraitNode 269681 still sit in the hotfix tables (sniff import) although
--    2026_11_04_40_hotfixes_forever_live_class_pushes_70755.sql already mirrors Blizzard's status 2 for them (hotfix ids 2020033,
--    2020034, 2020052; that is the newest hotfix_data row of each record, so the server erases them at load). Only the dead rows go;
--    the existing status-2 pushes stay, no new id.
-- 3. New level-60 content tuning (push 114357/114435, status 1): ContentTuning 7569 (60-60, flags 256) with ContentTuningXExpected
--    3657 (ExpectedStatMod 489, in the client) and 3658 (ExpectedStatMod 536, new: creature health x1.3, auto attack and spell damage
--    x1.15). WorldStateExpression 55278 (push 114435). No creature, quest or condition of ours uses them yet.
-- 4. TraitCurrencySource 38875 ("Played in the WoW: Forever Beta" legacy points): deDE text from the cache (= 71139 client DB2);
--    the enUS main row stays as it is.
-- The other 282 status-2 records of the group (CurvePoint 147, TraitNodeGroupXTraitNode 97, TraitDefinitionEffectPoints 10, Curve 8,
-- TraitEdge 6, SkillLineAbility 5, TraitNode 4, TraitNodeXTraitNodeEntry 4) are already mirrored with status 2 by older live push
-- files and have no row: nothing to do.
-- hotfix_data ids 2250000-2250006 (block 2250000-2259999), UniqueId = Id + 1395720000, VerifiedBuild 71139. Safe to run again.

-- 1. ModifierTree 471779 removed by Blizzard
DELETE FROM `modifier_tree` WHERE `ID` = 471779;
DELETE FROM `hotfix_data` WHERE `Id` = 1004926 AND `TableHash` = 2120822102 AND `RecordId` = 471779; -- its old status-1 push (sniff)

-- 2. dead rows of records that already get status 2
DELETE FROM `trait_edge` WHERE `ID` IN (136735,136736);
DELETE FROM `trait_node_group_x_trait_node` WHERE `ID` = 269681;

-- 3. new content tuning records
DELETE FROM `content_tuning` WHERE `ID` = 7569;
INSERT INTO `content_tuning` (`ID`,`Flags`,`ExpansionID`,`HealthItemLevelCurveID`,`DamageItemLevelCurveID`,`HealthPrimaryStatCurveID`,`DamagePrimaryStatCurveID`,`PrimaryStatScalingModPlayerDataElementCharacterID`,`PrimaryStatScalingModPlayerDataElementCharacterMultiplier`,`MinLevel`,`MaxLevel`,`MinLevelType`,`MaxLevelType`,`TargetLevelDelta`,`TargetLevelMaxDelta`,`TargetLevelMin`,`TargetLevelMax`,`MinItemLevel`,`QuestXpMultiplier`,`VerifiedBuild`) VALUES
(7569,256,0,0,0,0,0,0,0,60,60,0,0,0,0,0,0,0,1,71139);

DELETE FROM `content_tuning_x_expected` WHERE `ID` IN (3657,3658);
INSERT INTO `content_tuning_x_expected` (`ID`,`ExpectedStatModID`,`MinMythicPlusSeasonID`,`MaxMythicPlusSeasonID`,`ContentTuningID`,`VerifiedBuild`) VALUES
(3657,489,0,0,7569,71139),
(3658,536,0,0,7569,71139);

DELETE FROM `expected_stat_mod` WHERE `ID` = 536;
INSERT INTO `expected_stat_mod` (`ID`,`CreatureHealthMod`,`PlayerHealthMod`,`CreatureAutoAttackDPSMod`,`CreatureArmorMod`,`PlayerManaMod`,`PlayerPrimaryStatMod`,`PlayerSecondaryStatMod`,`ArmorConstantMod`,`CreatureSpellDamageMod`,`VerifiedBuild`) VALUES
(536,1.3,1,1.15,1,1,1,1,1,1.15,71139);

DELETE FROM `world_state_expression` WHERE `ID` = 55278;
INSERT INTO `world_state_expression` (`ID`,`Expression`,`VerifiedBuild`) VALUES
(55278,'010276080000000501000000000000',71139);

-- 4. deDE text of TraitCurrencySource 38875
DELETE FROM `trait_currency_source_locale` WHERE `ID` = 38875 AND `locale` = 'deDE';
INSERT INTO `trait_currency_source_locale` (`ID`,`locale`,`Requirement_lang`,`VerifiedBuild`) VALUES
(38875,'deDE','Spielt die Beta von WoW: Forever',71139);

DELETE FROM `hotfix_data` WHERE `Id` BETWEEN 2250000 AND 2250006;
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(2250000,1397970000,2120822102,471779,2,71139), -- ModifierTree 471779 removed (Blizzard push 113327)
(2250001,1397970001,3174446591,7569,1,71139),   -- ContentTuning (push 114357)
(2250002,1397970002,3797052681,3657,1,71139),   -- ContentTuningXExpected (push 114357)
(2250003,1397970003,3797052681,3658,1,71139),   -- ContentTuningXExpected (push 114357)
(2250004,1397970004,671633915,536,1,71139),     -- ExpectedStatMod (push 114435)
(2250005,1397970005,492039028,55278,1,71139),   -- WorldStateExpression (push 114435)
(2250006,1397970006,2493836603,38875,1,71139);  -- TraitCurrencySource deDE (push 113496)
