-- Blizzard hotfixes 25 November 2026 (druid, hunter), the server side. Safe to run again.
-- The druid Balance rework (Moonkin Form, Moon and Stars, Dreamstate) comes from Blizzard's data now, see
-- 2026_11_27_15_world_forever_balance_rework_dbcache.sql.

-- Hunter: Summon Hawk - the dive (1312639) summons the hawk; Dismiss Pet (2641) also dismisses the hawks (Classic spell data only)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
    (1312639, 'classic_spell_hun_summon_hawk_dive'), (2641, 'classic_spell_hun_dismiss_pet_hawks'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1312639, 'classic_spell_hun_summon_hawk_dive'),
(2641, 'classic_spell_hun_dismiss_pet_hawks');

-- Hunter: the Hawk (264850) attacks the target it was summoned on even with the pet on Passive, then the owner's target. Its SmartAI only
-- cast its avoidance aura 415431 on reset; the script does that now.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'classic_npc_hun_summoned_hawk' WHERE `entry` = 264850;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 264850 AND `source_type` = 0;
