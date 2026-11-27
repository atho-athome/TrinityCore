-- WoW Forever hotfixes of 25 November 2026: Shahram's haste for its wielder and Libram of Law.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever hotfix 2025-11-25 (patch notes 71139): the Blackblade of Shahram's haste buff affects only the wielder.
-- Sources:
--   * WoW Forever client 1.60.1.71139: Will of Shahram (16598, stats) and Fist of Shahram (16601, the haste) have one effect each,
--     target 27 (TARGET_UNIT_MASTER), cast by Shahram (10718, a temporary summon without an owner). The master target was empty,
--     so the aura missed the wielder. classic_spell_item_shahram_master_target (classic_spell_scripts.cpp) aims it at the summoner.
--   * Data from ForeverDB.net, build 71139: spells 16598 / 16601.
-- Only this Forever world DB binds the script, so the retail ruleset is not affected. Safe to run again.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (16598, 16601) AND `ScriptName` = 'classic_spell_item_shahram_master_target';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(16598, 'classic_spell_item_shahram_master_target'),
(16601, 'classic_spell_item_shahram_master_target');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever hotfix 2025-11-25 (patch notes 71139): Libram of Law also raises the damage of Judgement of Command.
-- Sources:
--   * WoW Forever client 1.60.1.71139: the Libram's effect 1291086 (aura 108 ADD_PCT_MODIFIER, misc 0 = damage, +5%) has
--     family masks 1024 / 8 / 64 (Judgement of Righteousness, Retribution Aura, Judgement of Fury). The Judgement of Command
--     damage spells 20467, 20963-20966 carry paladin mask 512 in the second word, and no other paladin spell has that bit.
--   * Data from ForeverDB.net, build 71139: spell 1291086 / item Libram of Law.
-- classic_spell_effect is read only by the Classic ruleset (SpellMgr::LoadClassicSpellEffects), so retail is not affected.
-- Safe to run again.
DELETE FROM `classic_spell_effect` WHERE `spell_id` = 1291086 AND `effect_index` = 0;
INSERT INTO `classic_spell_effect` (`spell_id`, `effect_index`, `apply_aura`, `misc_value`, `class_mask0`, `class_mask1`, `class_mask2`, `class_mask3`, `spell_name`) VALUES
(1291086, 0, 108, 0, 1024, 8 | 512, 64, 0, 'Judgement Increased Damage (Libram of Law): + Judgement of Command');
