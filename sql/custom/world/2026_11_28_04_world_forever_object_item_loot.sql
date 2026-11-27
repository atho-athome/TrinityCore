-- WoW Forever loot of quest objects and containers: the Black Tome, The Lost Magic of the Ancients, the mage's Bundle of Scrolls.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: loot for the two Forever-only book objects whose templates we already have (from live EG Link query data,
-- 2026_11_11_12 / 2026_11_14_75) but whose chest loot tables were empty:
--   659376 "Black Tome" (Shadowfang Keep, Arugal)             chestLoot 141991 -> item 276561 Black Tome
--   650929 "The Lost Magic of the Runemasters" (SM Library)    chestLoot 140820 -> item 273169 (quest item, Bonding 4)
-- Sources:
--   Wowhead Forever (wowhead.com/forever, fetched 2026-11-27): object=659376 "Contains" 276561 in 2258 of 2258 openings,
--   object=650929 "Contains" 273169 in 1023 of 1023 openings (100 %, stack 1).
--   Data from ForeverDB.net, build 71139: QuestQuestie.lua maps item 273169 to object o650929 and makes it the item
--   objective of quest 96800 "Past Due"; Items.lua names "an object" as the source of both items; SpecialQuests.lua
--   ("Lyn the Ignored") says the Black Tome is taken from the room behind Arugal.
--   Client 71139 ItemSparse: 273169 Bonding 4 (quest item) -> QuestRequired 1; 276561 Bonding 1 -> QuestRequired 0.
-- Compared: our gameobject_loot_template had no rows for 140820/141991.
-- Not done here: no spawns (no Forever source gives coordinates for either object), and quest 96800
-- "Past Due" (giver Magus Olvek 264265) is not in our quest_template, so 273169 cannot drop until that quest is added.
-- Safe to run again.

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (140820,141991);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(141991,0,276561,100,0,1,0,1,1,'Black Tome - Black Tome (Wowhead Forever 2258/2258)'),
(140820,0,273169,100,1,1,0,1,1,'The Lost Magic of the Runemasters - The Lost Magic of the Runemasters (Wowhead Forever 1023/1023)');

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever: contents of the mage's Bundle of Scrolls (277651).
-- Sources:
--   * WoW Forever client 1.60.1.71139: Study (1302508, skill line 3012 Comprehension, mages only, reagent Light Feather 17056,
--     needs spell focus 2309 "The Library", 1 h cooldown) creates the Bundle of Scrolls (SpellEffect 24 -> item 277651);
--     ItemSparse 277651 has ITEM_FLAG_HAS_LOOT (Flags1 0x4), so the client opens it as a container. Quest Research Access 97286
--     (already in our DB) teaches Study through 1302696. Our DB had no item_loot_template rows for 277651: opening it gave nothing.
--   * Wowhead Forever (wowhead.com/forever, fetched 2026-11-27), item=277651 "contains" listview: 4785 bundles opened,
--     23 different scrolls, 10942 scrolls in all (2.29 per bundle on average, so not one item per opening).
--   * Data from ForeverDB.net, build 71139 (GPL-3.0): Items.lua marks 277651 as a new Forever item and 16 of the 23 scrolls as
--     seen in Forever (drops seen / players); it has no counts of bundles opened, so it cannot check the chances.
-- Each scroll rolls on its own (GroupId 0) at the share of bundles Wowhead saw it in (count / 4785, all >= 17 hits): this
-- reproduces the measured per-bundle rate of every scroll and the 2.29 scrolls per bundle. Not modelled (no per-level data):
-- the scrolls fall into item level tiers 15/25/40/55 (required level -/5, 16, 25, 46) whose per-bundle totals
-- (1.06, 0.83, 0.39, 0.004) look like one scroll per tier the opener's level allows.
-- Safe to run again.
DELETE FROM `item_loot_template` WHERE `Entry` = 277651;
INSERT INTO `item_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(277651,0,213564,35.72,0,1,0,1,1,'Bundle of Scrolls: Scroll of Minor Evocation (WH 1709/4785)'),
(277651,0,274947,27.5,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Lesser Flame (WH 1316/4785)'),
(277651,0,275069,26.94,0,1,0,1,1,'Bundle of Scrolls: Scroll of Rat Familiar (WH 1289/4785)'),
(277651,0,275067,16.2,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Chillknife (WH 775/4785)'),
(277651,0,217495,15.69,0,1,0,1,1,'Bundle of Scrolls: Scroll of Cryoblast (WH 751/4785)'),
(277651,0,213550,14.4,0,1,0,1,1,'Bundle of Scrolls: Scroll of Polymorph: Odd Melon (WH 689/4785)'),
(277651,0,277483,11.89,0,1,0,1,1,'Bundle of Scrolls: Scroll of Frog Familiar (WH 569/4785)'),
(277651,0,277484,11.08,0,1,0,1,1,'Bundle of Scrolls: Scroll of Confuse Beast (WH 530/4785)'),
(277651,0,277489,6.75,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Spark (WH 323/4785)'),
(277651,0,277493,6.31,0,1,0,1,1,'Bundle of Scrolls: Scroll of Cat Familiar (WH 302/4785)'),
(277651,0,277485,6.23,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Frost (WH 298/4785)'),
(277651,0,277491,6.14,0,1,0,1,1,'Bundle of Scrolls: Scroll of Rebuke Elemental (WH 294/4785)'),
(277651,0,213548,5.98,0,1,0,1,1,'Bundle of Scrolls: Scroll of Liminal Passage (WH 286/4785)'),
(277651,0,277488,5.96,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Iceknife (WH 285/4785)'),
(277651,0,277486,5.91,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Striking (WH 283/4785)'),
(277651,0,277487,5.39,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Baleflame (WH 258/4785)'),
(277651,0,277492,3.62,0,1,0,1,1,'Bundle of Scrolls: Scroll of Khadgar''s Unlocking (WH 173/4785)'),
(277651,0,277498,3.55,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Manablade (WH 170/4785)'),
(277651,0,277496,3.36,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Balefrost (WH 161/4785)'),
(277651,0,277494,3.28,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Accuracy (WH 157/4785)'),
(277651,0,277497,3.28,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Flame (WH 157/4785)'),
(277651,0,277495,3.13,0,1,0,1,1,'Bundle of Scrolls: Scroll of Imbue Quickening (WH 150/4785)'),
(277651,0,277499,0.36,0,1,0,1,1,'Bundle of Scrolls: Scroll of Greater Cryoblast (WH 17/4785)');
