-- WoW Forever: server-side spell rows that Blizzard's DBCache spell pushes made stale or changed.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Thunderclap 15588 and Stormbolt 19136 (NPC spells: BRD, AQ20, ZG, Shaper's Terrace, AV Vanndar): follow Blizzard's push.
-- Source: official DBCache (deDE, build 71139), imported in hotfixes 2026_11_27_21:
--   15588 SpellEffect 691817: EffectBasePoints 75 -> 40, EffectRealPointsPerLevel 3 -> 0, EffectBonusCoefficient 1 -> 0
--         (Variance 0.106667 unchanged); SpellLevels 101866: SpellLevel 20 -> 0.
--   19136 SpellEffect 697651: EffectBasePoints 165 -> 40 (no per level, no variance).
-- The vanilla rows in classic_spell_value (2026_10_10_01 / _21: 15588 bp 70 + 1d9, 3 per level, coeff 1; 19136 bp 164 + 1d1)
-- override effect 0 on the server, so the server kept the vanilla damage while the client tooltip shows 40. User decision
-- (28 Nov 2026): follow Blizzard's data. The rows go, so the server uses the pushed client values (damage = tooltip), as
-- 2026_11_27_02 did for Healing Wave / Revitalize. Effect 1/2 of both spells have no classic_spell_value row (unchanged).
-- Safe to run again.
DELETE FROM `classic_spell_value` WHERE (`spell_id`, `effect_index`) IN ((15588, 0), (19136, 0));

-- ---------------------------------------------------------------------------------------------------------------------
-- Alterac Valley reputation 23529 (Horde, faction 729) and 23534 (Alliance, faction 730).
-- The world serverside_spell rows (upstream TrinityCore 9.x world data, EffectBasePoints 23) are never used: both spells are in
-- the client Spell.db2 (71139, SpellEffect 701706 / 701708: EffectBasePoints 24), so SpellMgr::LoadSpellInfoServerside skips
-- them with "Serverside spell ... is already loaded from file" (DBErrors.log). Blizzard's push (official DBCache deDE 71139,
-- imported in hotfixes 2026_11_27_21) sets EffectBasePoints 24 -> 48 for both and removes their SpellAuraOptions rows
-- (status 2). The value that takes effect is Blizzard's 48 from the hotfix data; the stale rows with 23 go, so no second,
-- wrong value of these spells is left in the Forever world DB. Safe to run again.
DELETE FROM `serverside_spell_effect` WHERE `SpellID` IN (23529, 23534);
DELETE FROM `serverside_spell` WHERE `Id` IN (23529, 23534);

-- ---------------------------------------------------------------------------------------------------------------------
-- Rogue trainer list 26: Mutilate rank 1 (399956) required spell 1310707 (official trainer sniffs 70124 / 70374), a spell that
-- does not exist in the 71139 client (no Spell / SpellName row) nor in our hotfixes: Blizzard's push removed its last row
-- (SpellMisc 857295, status 2, hotfixes 2026_11_27_21). ObjectMgr::LoadTrainers drops such a row ("references non-existing
-- spell (ReqAbility1: 1310707) ... ignoring"), so the row did nothing.
-- Client data 71139: the Assassination talent Mutilate (TraitNodeEntry 130438 -> TraitDefinition 135239) teaches 399956 itself;
-- SkillLineAbility 49379 (399956) supersedes nothing, 54140 (1241582) supersedes 399956, 54141 (1241584) supersedes 1241582.
-- So rank 1 comes from the talent and the trainer sells ranks 2 and 3 (1241582 requires 399956, unchanged). The rank 1 trainer
-- row goes (removing only the requirement would let every rogue buy Mutilate without the talent). Safe to run again.
DELETE FROM `trainer_spell` WHERE `TrainerId` = 26 AND `SpellId` = 399956 AND `ReqAbility1` = 1310707;
