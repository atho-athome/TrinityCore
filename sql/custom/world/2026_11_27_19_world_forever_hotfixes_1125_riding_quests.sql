-- WoW Forever hotfixes, 25 November 2026, the riding quest items. Sources: Blizzard forum post
-- "WoW Forever Hotfixes - November 25, 2026" (us.forums.blizzard.com/en/wow/t/.../2403040/16) and the ForeverDB.net
-- article wow-forever-hotfixes-november-25-2026 (both fetched 2026-11-27); client data build 71139 (deDE extraction);
-- Data from ForeverDB.net, build 71139 (QuestQuestie/QuestRates, compared only). Safe to run again.

-- ---------------------------------------------------------------------------------------------------------------------
-- Journeyman Riding for Paladins and Warlocks who already finished their class mount quest.
-- The 71139 client already teaches it on completion: the reward spells of "Dreadsteed of Xoroth" (7631, spell 23160) and
-- "Judgment and Redemption" (7647, spell 23215) and the Forsaken Charger spell 1296537 have a second LEARN_SPELL effect
-- for Journeyman Riding 33391 (SpellEffect 1375507-1375509), the same spell the Forever riding trainers teach
-- (trainer_spell 33391, skill 762). So new completions need nothing here.
-- Blizzard: "Any player who has already completed these quests can speak with the following NPCs to get a special gossip
-- option to allow them to learn Journeyman Riding for free." The option shows for a player who has the quest rewarded and
-- does not know 33391; picking it makes the trainer cast 33392 (the client's "teach Journeyman Riding" spell: learn
-- 33391 + skill step 2 of Riding) on the player, the same way a trainer teaches it.
-- The option text is not given by Blizzard or ForeverDB: our own English wording, no deDE (no source).
-- Danitha Morr (246378, "Justice and Retribution" 97185) is left out: quest 97185 is not in our world DB, and a
-- condition on a missing quest is dropped at load, which would show the option to everyone.
-- GossipOptionID block 95250000 + MenuID (free, next to the dual spec block 95000000 + MenuID).
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (4471,2384,4505) AND `OptionID` = 3;
DELETE FROM `gossip_menu_option` WHERE `GossipOptionID` IN (95254471,95252384,95254505);
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(4471,95254471,3,0,'I would like to learn Journeyman Riding.',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0), -- Lord Grayson Shadowbreaker
(2384,95252384,3,0,'I would like to learn Journeyman Riding.',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0), -- Zevrost
(4505,95254505,3,0,'I would like to learn Journeyman Riding.',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0); -- Ursula Deline

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (4471,2384,4505) AND `SourceEntry` = 3;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,4471,3,0,0,8,0,7647,0,0,'',0,0,0,'','Lord Grayson Shadowbreaker - Journeyman Riding option: Judgment and Redemption rewarded'),
(15,4471,3,0,0,25,0,33391,0,0,'',1,0,0,'','Lord Grayson Shadowbreaker - Journeyman Riding option: does not know Journeyman Riding'),
(15,2384,3,0,0,8,0,7631,0,0,'',0,0,0,'','Zevrost - Journeyman Riding option: Dreadsteed of Xoroth rewarded'),
(15,2384,3,0,0,25,0,33391,0,0,'',1,0,0,'','Zevrost - Journeyman Riding option: does not know Journeyman Riding'),
(15,4505,3,0,0,8,0,7631,0,0,'',0,0,0,'','Ursula Deline - Journeyman Riding option: Dreadsteed of Xoroth rewarded'),
(15,4505,3,0,0,25,0,33391,0,0,'',1,0,0,'','Ursula Deline - Journeyman Riding option: does not know Journeyman Riding');

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (3326,5495) AND `AIName` = '' AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (928,3326,5495) AND `id` IN (1125,1126);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(928,0,1125,0,62,0,100,0,4471,3,0,0,0,11,33392,2,0,0,0,0,7,0,0,0,0,0,0,0,'Lord Grayson Shadowbreaker - On gossip option 3 selected - Cast Journeyman Riding (33392) on invoker'),
(928,0,1126,0,62,0,100,0,4471,3,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Lord Grayson Shadowbreaker - On gossip option 3 selected - Close gossip'),
(3326,0,1125,0,62,0,100,0,2384,3,0,0,0,11,33392,2,0,0,0,0,7,0,0,0,0,0,0,0,'Zevrost - On gossip option 3 selected - Cast Journeyman Riding (33392) on invoker'),
(3326,0,1126,0,62,0,100,0,2384,3,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Zevrost - On gossip option 3 selected - Close gossip'),
(5495,0,1125,0,62,0,100,0,4505,3,0,0,0,11,33392,2,0,0,0,0,7,0,0,0,0,0,0,0,'Ursula Deline - On gossip option 3 selected - Cast Journeyman Riding (33392) on invoker'),
(5495,0,1126,0,62,0,100,0,4505,3,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ursula Deline - On gossip option 3 selected - Close gossip');

-- ---------------------------------------------------------------------------------------------------------------------
-- Silithus: "Fixed a bug that prevented Encrypted Twilight Texts from dropping in Silithus for the quests "Secret
-- Communication", "True Believers", and "Still Believing"." Our Twilight cultists already drop 20404 (25 %, Twilight
-- Prophet 100 %; ForeverDB measured 24.24 % from Twilight Avenger over 33 corpses, too few to change the rate), but to
-- everyone. Build 71139 made 20404 a quest item (ItemSparse Bonding 4), so it now drops only for players who still
-- need it for one of their quests (8318, 8323, 8324).
UPDATE `creature_loot_template` SET `QuestRequired` = 1 WHERE `Item` = 20404 AND `QuestRequired` = 0;

-- Cenarion Circle: "The repeatable "Encrypted Twilight Texts" for Cenarion Circle reputation is intentionally unavailable,
-- but you can do "Still Believing" ..." -> repeatable quest 8319 disabled; 8324 Still Believing is untouched.
DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` = 8319;
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
(1,8319,0,'','','Forever 2026-11-25 hotfix: repeatable Encrypted Twilight Texts intentionally unavailable');

-- ---------------------------------------------------------------------------------------------------------------------
-- Western Plaguelands: "The Scarlet Illusion granted during the quest "Scarlet Subterfuge" now lasts an hour (was 30
-- minutes)." Scarlet Illusion 17961 (cast by the quest's gossip, smart_scripts 950000430) has DurationIndex 30 (30 min)
-- in the 71139 client. Server-side duration override (classic_spell_info, Forever ruleset only), no hotfix push: the
-- client shows the aura's remaining time from the server.
DELETE FROM `classic_spell_info` WHERE `spell_id` = 17961;
INSERT INTO `classic_spell_info` (`spell_id`,`cast_ms`,`recovery_ms`,`category_recovery_ms`,`duration_ms`,`range_max`,`radius1`,`radius2`,`radius3`,`spell_name`) VALUES
(17961,NULL,NULL,NULL,3600000,NULL,NULL,NULL,NULL,'Scarlet Illusion');
