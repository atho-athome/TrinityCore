-- The server now reads the five 12.1.5 hotfix columns under the upstream names (HotfixDatabase.cpp, DB2LoadInfo.h). The fork had added
-- the same columns earlier under generated names (2026_09_26_00_hotfixes_classic_70009_layouts.sql: Field_12_1_5_69594_xxx), filled them
-- (TDB rows, 2026_11_07_40_..._70840.sql, 2026_11_10_80_..._70888.sql), and upstream adds its own (sql/updates/hotfixes/master/
-- 2026_10_14_00_hotfixes.sql, which sorts before this file). This copies the values into the upstream columns. The layouts the Classic
-- client loads do not change: same fields, same order, only the column names.
-- The old columns stay: the earlier custom files write them by name, and the updater re-applies a changed custom file and every later
-- one (this one included, so the copy is repeated after them). Only when both columns exist; safe to run again.

-- player_data_element_account.Field_12_1_5_69594_004 -> Unknown1215
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'player_data_element_account' AND COLUMN_NAME = 'Field_12_1_5_69594_004') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'player_data_element_account' AND COLUMN_NAME = 'Unknown1215') = 1, 'UPDATE `player_data_element_account` SET `Unknown1215` = `Field_12_1_5_69594_004`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- player_data_element_character.Field_12_1_5_69594_004 -> Unknown1215
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'player_data_element_character' AND COLUMN_NAME = 'Field_12_1_5_69594_004') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'player_data_element_character' AND COLUMN_NAME = 'Unknown1215') = 1, 'UPDATE `player_data_element_character` SET `Unknown1215` = `Field_12_1_5_69594_004`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_item_enchantment.Field_12_1_5_69594_021 -> ItemSquishEraID
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_item_enchantment' AND COLUMN_NAME = 'Field_12_1_5_69594_021') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_item_enchantment' AND COLUMN_NAME = 'ItemSquishEraID') = 1, 'UPDATE `spell_item_enchantment` SET `ItemSquishEraID` = `Field_12_1_5_69594_021`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_procs_per_minute_mod.Field_12_1_5_69594_003 -> PlayerConditionID
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_procs_per_minute_mod' AND COLUMN_NAME = 'Field_12_1_5_69594_003') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_procs_per_minute_mod' AND COLUMN_NAME = 'PlayerConditionID') = 1, 'UPDATE `spell_procs_per_minute_mod` SET `PlayerConditionID` = `Field_12_1_5_69594_003`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_visual_missile.Field_12_1_5_69594_018 -> MinimumSpellVisualDensityFilterType
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'Field_12_1_5_69594_018') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'MinimumSpellVisualDensityFilterType') = 1, 'UPDATE `spell_visual_missile` SET `MinimumSpellVisualDensityFilterType` = `Field_12_1_5_69594_018`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_visual_missile.Field_12_1_5_69594_019 -> MinimumSpellVisualDensityFilterParam
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'Field_12_1_5_69594_019') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'MinimumSpellVisualDensityFilterParam') = 1, 'UPDATE `spell_visual_missile` SET `MinimumSpellVisualDensityFilterParam` = `Field_12_1_5_69594_019`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_visual_missile.Field_12_1_5_69594_020 -> ReducedSpellVisualDensityFilterType
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'Field_12_1_5_69594_020') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'ReducedSpellVisualDensityFilterType') = 1, 'UPDATE `spell_visual_missile` SET `ReducedSpellVisualDensityFilterType` = `Field_12_1_5_69594_020`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- spell_visual_missile.Field_12_1_5_69594_021 -> ReducedSpellVisualDensityFilterParam
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'Field_12_1_5_69594_021') = 1 AND (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'spell_visual_missile' AND COLUMN_NAME = 'ReducedSpellVisualDensityFilterParam') = 1, 'UPDATE `spell_visual_missile` SET `ReducedSpellVisualDensityFilterParam` = `Field_12_1_5_69594_021`', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
