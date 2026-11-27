-- Forever druid Balance rework (Blizzard, Balance talent adjustments 25 November 2026), the server side. Safe to run again.
-- Source: Blizzard hotfix push 114344 (WoW Forever 25 Nov 2026), read from an official 71139 client DBCache.bin, deDE
-- (hotfix rows: sql/custom/hotfixes/2026_11_27_11_hotfixes_forever_balance_rework_dbcache.sql).

-- Moonkin Form: Blizzard's data gives the 10% Arcane and Nature damage as effect 3 of 24905 (SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, school
-- mask 72), so the serverside spell 9977501 that did it before is gone.
DELETE FROM `serverside_spell_effect` WHERE `SpellID` = 9977501;
DELETE FROM `serverside_spell` WHERE `Id` = 9977501;

-- Moon and Stars (16821): Blizzard's data gives Starfire's pushback resistance as effect 3 (SPELL_AURA_ADD_PCT_MODIFIER, ResistPushback,
-- 50/100% by rank); the script that did it before is gone.
DELETE FROM `spell_script_names` WHERE `spell_id` = 16821 AND `ScriptName` = 'classic_talent_dru_moon_and_stars';

-- Dreamstate (408258, replaces Moonfury): "When you cast Innervate on a target other than yourself, you are also granted $s1% of its
-- effect." The talent is a dummy now (no proc); classic_talent_dru_dreamstate is an Innervate (29166) spell script.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'classic_talent_dru_dreamstate';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(29166, 'classic_talent_dru_dreamstate');
