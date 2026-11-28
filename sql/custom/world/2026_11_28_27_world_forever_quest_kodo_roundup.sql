-- WoW Forever quest 5561 Kodo Roundup (Desolace): "Kodos Tamed" 0/5 could never advance.
--
-- The objective 90055610 (ObjectID 11627 Tamed Kodo, Amount 5) comes from our own baseline import
-- (2026_09_27_00_world_forever_baseline_01.sql, id block 9xxxxxxx, not a Blizzard objective id) as type 0 (MONSTER).
-- The bound script npc_aged_dying_ancient_kodo (src/server/scripts/Kalimdor/zone_desolace.cpp) turns the kodo into
-- 11627 (UpdateEntry) and credits the player on gossip with Player::TalkedToCreature, which only updates
-- QUEST_OBJECTIVE_TALKTO (type 3) objectives (Player.cpp). Nothing kills or kill-credits 11627, so the type 0 objective
-- stays at 0/5. Type 3 is derived from that script (self-derived, no Blizzard objective row exists for it); amount,
-- object and text stay as they are.
-- Forever evidence that the quest is completable: ForeverDB.net quest 5561 "seen in Forever" (41 players, completed
-- from level 31; data from ForeverDB.net, build 1.60.1.71139). Found by tools/quest_health (variant matrix row "offen").
-- Idempotent: guarded on the old type.

UPDATE `quest_objectives` SET `Type` = 3 WHERE `ID` = 90055610 AND `QuestID` = 5561 AND `ObjectID` = 11627 AND `Type` = 0;
