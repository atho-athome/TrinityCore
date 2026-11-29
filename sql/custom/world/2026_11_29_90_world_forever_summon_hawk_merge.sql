-- Summon Hawk after merging Karrz1/TrinityCore forever: the hawk is classic_spell_hun_summon_hawk_dive on 1312639 and
-- classic_npc_hun_summoned_hawk on 264850 (2026_11_27_14, Blizzard hotfixes 25 November 2026: summon slots, Passive pet, dismiss).
-- Karrz's earlier missile / assault scripts (2026_11_22_31) did the same job and are not in the core, so their bindings go. Safe to run again.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('classic_spell_hun_summon_hawk_missile', 'classic_spell_hun_summon_hawk_assault');
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'classic_npc_hun_summoned_hawk' WHERE `entry` = 264850 AND `ScriptName` = 'classic_npc_hunter_hawk';
