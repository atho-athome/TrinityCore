-- WoW Forever 1.60: two player spells the client casts instantly had a vanilla cast time in classic_spell_info, so the server
-- refused them while moving (Spell::CheckMovement: cast time above 0 and InterruptFlags Movement, SPELL_FAILED_MOVING) and showed
-- a cast bar, while the client sends them as instant spells, also while running or snared.
--   Escape Artist 20589 (gnome racial): row 500 ms cast, 60 s cooldown (VMaNGOS 1.12, 2026_10_11_05). Client 1.60.1.71139:
--     SpellMisc cast time 0, SpellCooldowns RecoveryTime 120000, no hotfix row; Wowhead Forever (www.wowhead.com/forever/spell=20589,
--     2026-11-29): "Instant", cooldown "2 minutes"; ForeverDB build 71139: "Instantly escape the effects of any movement impairing
--     effect". The row goes, so the client cast time and cooldown apply. Gnomes use it while snared and moving, as it is made for.
--   Summon Prairie Chicken 10686 (companion): row 1000 ms cast. Client 71139: cast time 0; Wowhead Forever (spell=10686): "Instant".
--     2026_10_25_50 cleared the cast time of the other companion summons and missed this one; its other columns stay.
-- Safe to run again.
DELETE FROM `classic_spell_info` WHERE `spell_id` = 20589;
UPDATE `classic_spell_info` SET `cast_ms` = NULL WHERE `spell_id` = 10686 AND `cast_ms` = 1000;
