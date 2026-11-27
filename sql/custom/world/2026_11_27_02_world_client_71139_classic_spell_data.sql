-- WoW Forever client 1.60.1.71139: classic_spell_cost / classic_spell_value / classic_spell_info aligned with the client.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- Source: client 71139 diff (tools/client_diff --old 71037 --new 71139, 2026-11-27) against classic_spell_info / _cost / _value.
-- Mana costs and effect values the client ships, decided for the client value:
--   classic_spell_cost: the 14 rows whose vanilla mana cost differs from the 71139 SpellPower (Holy Shield 195/240 -> 150/195,
--   Holy Shock, Mind Flay, Lightning Bolt, Healing Touch, Shadow Bolt and Sleep twins, Curse of Tongues, Earth Shield). The row
--   goes, so the client's cost applies, as in 2026_10_25_50.
--   classic_spell_value: Healing Wave 11986 and Revitalize 23864 effect 0, whose base points 71139 changed (1502 -> 75, 30 -> 18).
-- None of the cost rows changed between 71037 and 71139; they were older differences. Safe to run again.
DELETE FROM `classic_spell_cost` WHERE `spell_id` IN (
974, -- zzDONOTREUSE: mana server 12, client 0 (15%)
20802, -- Lightning Bolt: mana server 90, client 35
20927, -- Holy Shield: mana server 195, client 150
20928, -- Holy Shield: mana server 240, client 195
402790, -- Shadow Bolt: mana server 110, client 0 (5%)
402794, -- Curse of Tongues: mana server 110, client 0 (20%)
426821, -- Healing Touch: mana server 185, client 145
444894, -- Holy Shock: mana server 0, client 325
446361, -- Shadow Bolt: mana server 110, client 90
450659, -- Shadow Bolt: mana server 110, client 9
450662, -- Sleep: mana server 90, client 9
462585, -- Healing Touch: mana server 185, client 145
466740, -- Lightning Bolt: mana server 75, client 90
474204 -- Mind Flay: mana server 205, client 60
);
DELETE FROM `classic_spell_value` WHERE (`spell_id`, `effect_index`) IN ((11986, 0), (23864, 0));

-- ---------------------------------------------------------------------------------------------------------------------
-- Source: client 71139 diff (tools/client_diff --old 71037 --new 71139, 2026-11-27) against classic_spell_info / _cost / _value.
-- classic_spell_info rows of spells players cast whose vanilla value differs from the 71139 client: companions (cast 1 s -> 0 s,
-- 1.5 s cooldown), the Black Qiraji Battle Tank (3 s cooldown -> none), pet Demoralizing Screech (10 s cooldown) and Furious
-- Howl (10 s -> 30 s), Transmute: Iron to Gold / Mithril to Truesilver (24 h / 48 h -> 1 h) and Spell Reflection 23920
-- (10 s cooldown, 5 s duration). The column goes to NULL so the client value applies; a row with nothing left goes, as in
-- 2026_10_25_50. Creature, item and consumable rows are left as they are (none of them changed between 71037 and 71139).
-- Safe to run again.
-- cast
UPDATE `classic_spell_info` SET `cast_ms` = NULL WHERE `spell_id` IN (
4055, -- Mechanical Squirrel
10673, -- Summon Bombay
10674, -- Summon Cornish Rex
10675, -- Summon Maine Coon
10677, -- Summon Siamese
10678, -- Summon Silver Tabby
10679, -- Summon White Kitten
10680, -- Summon Cockatiel
10681, -- Summon Cockatoo
10682, -- Summon Hyacinth Macaw
10683, -- Summon Green Wing Macaw
10684, -- Summon Senegal
10685, -- Summon Ancona
10695, -- Summon Dark Whelpling
10696, -- Summon Azure Whelpling
10697, -- Summon Crimson Whelpling
10698, -- Summon Emerald Whelpling
10699, -- Summon Bronze Whelpling
10703, -- Summon Wood Frog
10704, -- Summon Tree Frog
10705, -- Summon Eagle Owl
10706, -- Summon Hawk Owl
10708, -- Summon Snowy Owl
10712, -- Summon Spotted Rabbit
10713, -- Summon Albino Snake
10716, -- Summon Brown Snake
10717, -- Summon Crimson Snake
10718, -- Summon Green Water Snake
10719, -- Summon Ribbon Snake
10720, -- Summon Scarlet Snake
10721, -- Summon Elven Wisp
12243, -- Summon Mechanical Chicken
13548, -- Summon Farm Chicken
15048, -- Summon Bomb
15049, -- Summon Robot
15067, -- Summon Sprite Darter Hatchling
15999, -- Summon Worg Pup
16450, -- Summon Smolderweb
17707, -- Summon Panda
17708, -- Summon Diablo
17709, -- Summon Zergling
19772, -- Summon Lifelike Toad
23530, -- Summon Tiny Red Dragon
23531, -- Summon Tiny Green Dragon
23811, -- Summon Jubling
24696, -- Summon Murky
25162, -- Summon Disgusting Oozeling
26010, -- Summon Tranquil Mechanical Yeti
27241, -- Summon Gurky
28487, -- Summon Terky
28505, -- Summon Poley
28738, -- Summon Speedy
28739, -- Summon Mr. Wiggles
28740, -- Summon Whiskers
30152, -- Summon White Tiger Cub
30156 -- Summon Hippogryph Hatchling
);
-- cooldown
UPDATE `classic_spell_info` SET `recovery_ms` = NULL, `category_recovery_ms` = NULL WHERE `spell_id` IN (
4055, -- Mechanical Squirrel
10673, -- Summon Bombay
10674, -- Summon Cornish Rex
10675, -- Summon Maine Coon
10677, -- Summon Siamese
10678, -- Summon Silver Tabby
10679, -- Summon White Kitten
10680, -- Summon Cockatiel
10681, -- Summon Cockatoo
10682, -- Summon Hyacinth Macaw
10683, -- Summon Green Wing Macaw
10684, -- Summon Senegal
10685, -- Summon Ancona
10695, -- Summon Dark Whelpling
10696, -- Summon Azure Whelpling
10697, -- Summon Crimson Whelpling
10698, -- Summon Emerald Whelpling
10699, -- Summon Bronze Whelpling
10703, -- Summon Wood Frog
10704, -- Summon Tree Frog
10706, -- Summon Hawk Owl
10708, -- Summon Snowy Owl
10712, -- Summon Spotted Rabbit
10713, -- Summon Albino Snake
10716, -- Summon Brown Snake
10717, -- Summon Crimson Snake
10718, -- Summon Green Water Snake
10719, -- Summon Ribbon Snake
10720, -- Summon Scarlet Snake
10721, -- Summon Elven Wisp
11479, -- Transmute: Iron to Gold
11480, -- Transmute: Mithril to Truesilver
12243, -- Summon Mechanical Chicken
15048, -- Summon Bomb
15049, -- Summon Robot
15067, -- Summon Sprite Darter Hatchling
15999, -- Summon Worg Pup
16450, -- Summon Smolderweb
17707, -- Summon Panda
17708, -- Summon Diablo
17709, -- Summon Zergling
19772, -- Summon Lifelike Toad
23530, -- Summon Tiny Red Dragon
23531, -- Summon Tiny Green Dragon
23811, -- Summon Jubling
23920, -- Shield Reflection
24423, -- Screech
24577, -- Screech
24578, -- Screech
24579, -- Screech
24597, -- Furious Howl
24603, -- Furious Howl
24604, -- Furious Howl
24605, -- Furious Howl
24696, -- Summon Murky
24987, -- Summon Baby Murloc (Orange)
24988, -- Summon Baby Murloc (White)
25162, -- Summon Disgusting Oozeling
25863, -- Summon Black Qiraji Battle Tank
26010, -- Summon Tranquil Mechanical Yeti
26529, -- Summon Reindeer
26533, -- Summon Helper
26655, -- Summon Black Qiraji Battle Tank
27241, -- Summon Gurky
27570, -- Summon Peddlefeet
28487, -- Summon Terky
28505, -- Summon Poley
28738, -- Summon Speedy
28739, -- Summon Mr. Wiggles
28740, -- Summon Whiskers
28871, -- Summon Spirit of Summer
30152, -- Summon White Tiger Cub
30156, -- Summon Hippogryph Hatchling
31700 -- Summon Black Qiraji Battle Tank
);
-- duration
UPDATE `classic_spell_info` SET `duration_ms` = NULL WHERE `spell_id` IN (
23920 -- Shield Reflection
);
DELETE FROM `classic_spell_info` WHERE `duration_ms` IS NULL AND `cast_ms` IS NULL AND `recovery_ms` IS NULL AND `category_recovery_ms` IS NULL
    AND `range_max` IS NULL AND `radius1` IS NULL AND `radius2` IS NULL AND `radius3` IS NULL;
