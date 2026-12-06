-- Summon Hawk after merging Karrz1/TrinityCore forever again (6 Dec 2026): 2026_11_30_90 binds classic_spell_hun_summon_hawk_assault
-- to the second hawk summon 1312637, but the core keeps classic_spell_hun_summon_hawk_dive / classic_npc_hun_summoned_hawk
-- (2026_11_29_90), which already uses both summon slots; Karrz's retargeting (nearest enemy of the group, Auto Shot target) is ported into
-- classic_npc_hun_summoned_hawk. The missile / assault bindings go again. Safe to run again.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('classic_spell_hun_summon_hawk_missile', 'classic_spell_hun_summon_hawk_assault');
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'classic_npc_hun_summoned_hawk' WHERE `entry` = 264850 AND `ScriptName` = 'classic_npc_hunter_hawk';
