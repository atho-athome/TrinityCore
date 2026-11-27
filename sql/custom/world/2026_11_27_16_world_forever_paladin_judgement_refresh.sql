-- WoW Forever hotfix 25 Nov 2026 (Paladin): "Fixed an issue where Judgements on enemies failed to refresh from attacks if they dropped
-- below a 20 second duration." The paladin's landed swings keep each judgement debuff on the target: the judgement puts a proc aura on
-- the paladin (client data, ProcTypeMask 4) whose trigger casts the judgement again (script classic_spell_pal_judgement_refresh, which
-- also renews the proc aura, so the refresh no longer stops 40 seconds after the judgement). Only the Crusader pair (25942 / 25943) was
-- set up; Light (25752 / 25753), Wisdom (25757 / 25758) and Justice (25945 / 25944) get the same. Safe to run again.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('classic_spell_pal_judgement_of_the_crusader_refresh', 'classic_spell_pal_judgement_refresh');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(25943, 'classic_spell_pal_judgement_refresh'),
(25753, 'classic_spell_pal_judgement_refresh'),
(25758, 'classic_spell_pal_judgement_refresh'),
(25944, 'classic_spell_pal_judgement_refresh');
DELETE FROM `spell_proc` WHERE `SpellId` IN (25942, 25752, 25757, 25945);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
`ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(25942, 0, 0, 0, 0, 0, 0, 0x4, 0, 0, 0, 0x3, 0, 0, 0, 100, 0, 0),
(25752, 0, 0, 0, 0, 0, 0, 0x4, 0, 0, 0, 0x3, 0, 0, 0, 100, 0, 0),
(25757, 0, 0, 0, 0, 0, 0, 0x4, 0, 0, 0, 0x3, 0, 0, 0, 100, 0, 0),
(25945, 0, 0, 0, 0, 0, 0, 0x4, 0, 0, 0, 0x3, 0, 0, 0, 100, 0, 0);
