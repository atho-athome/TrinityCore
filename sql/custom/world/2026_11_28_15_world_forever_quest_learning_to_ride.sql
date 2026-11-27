-- WoW Forever "Learning to Ride" quests for humans (97170), gnomes (97188), trolls (97200) and the Forsaken (97203).
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 97170 "Learning to Ride" (Human, level 40): learn Apprentice Riding from Randal Hunter, then go to Katie Hunter.
-- The objective needs no script: it is a QUEST_OBJECTIVE_CRITERIA_TREE (type 14) objective on the client's CriteriaTree
-- 231898 "Player Learns or Knows Apprentice Riding [Human]" (71139 CriteriaTree.db2, Operator 4, Flags 0x1000 IsForQuest;
-- child 231899 -> Criteria with Type 34 LearnOrKnowSpell, Asset 33388 Apprentice Riding, no modifier tree). The core
-- credits it when the trainer teaches 33388 (Player::AddSpell -> LearnOrKnowSpell) and, because LearnOrKnowSpell is
-- retroactive, on accept for a character that already knows it (QuestObjectiveCriteriaMgr::ResetCriteriaTree).
-- Sources: Wowhead Forever (https://de.wowhead.com/forever/quest=97170, crawled 2026-11-27): level 40, needs level 40,
-- race mask 1, category 12, starts 4732 Randal Hunter, ends 384 Katie Hunter, not sharable, 25 reputation with faction 72
-- (Stormwind), no XP or money, added in 1.60.1.70790; all German texts (Blizzard's, not translated by hand).
-- Data from ForeverDB.net, build 1.60.1.71139: QuestForever (new in Forever, starts n4732, ends n384, players saw it
-- offered and handed in), QuestQuestie (title "Learning to Ride"), QuestXP (one objective).
-- Written from the sibling quests (not from a source for this quest; English Wowhead page behind a CAPTCHA,
-- https://www.wowhead.com/forever/quest=97170): the English LogDescription follows 97188's game-cache text "Learn the
-- Apprentice Riding skill from Binjy Featherwhistle." and the Journeyman "Swift as the Wind" quests (99201, 99208);
-- the English objective text follows their "Learn: Journeyman Riding"; reputation as RewardFactionValue1 2
-- (QuestFactionReward 25) like 99201/99208; objective Flags 32 / Amount 1 like every sniffed Forever type 14 objective.
-- English QuestDescription and completion text: no source, left empty (the deDE client shows the German texts).
-- Objective id 9717000 (quest id * 100, free). Safe to run more than once.

DELETE FROM `quest_template` WHERE `ID`=97170;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`Flags`,`FlagsEx`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97170,2,12,0,0,1,1,0,0,1,72,2,0,7,7,7,7,7,0,0,0,0,890,878,-2,'Learning to Ride','Learn the Apprentice Riding skill from Randal Hunter.','','','',0);
DELETE FROM `quest_objectives` WHERE `QuestID`=97170;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9717000,97170,14,0,0,231898,1,0,32,0,0,0,1,'Learn: Apprentice Riding',0); -- QUEST_OBJECTIVE_CRITERIA_TREE, CriteriaTree 231898
DELETE FROM `quest_template_addon` WHERE `ID`=97170;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (97170,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=97170;
DELETE FROM `quest_offer_reward` WHERE `ID`=97170;
DELETE FROM `quest_classic_money` WHERE `ID`=97170;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (97170,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=97170;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (97170,40,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=97170;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (97170,2,40);
DELETE FROM `creature_queststarter` WHERE `quest`=97170;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (4732,97170,0);
DELETE FROM `creature_questender` WHERE `quest`=97170;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (384,97170,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=4732 AND (`npcflag`&2)=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=384 AND (`npcflag`&2)=0;
DELETE FROM `quest_template_locale` WHERE `ID`=97170 AND `locale`='deDE';
DELETE FROM `quest_objectives_locale` WHERE `ID`=9717000 AND `locale`='deDE';
DELETE FROM `quest_request_items_locale` WHERE `ID`=97170 AND `locale`='deDE';
DELETE FROM `quest_offer_reward_locale` WHERE `ID`=97170 AND `locale`='deDE';
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97170,'deDE','Reiten lernen','Erlernt die Fähigkeit "Unerfahrener Reiter" von Randal Hunter.','Hallo $C! Es scheint mir ganz, als hättet Ihr inzwischen genügend Abenteuererfahrung gesammelt, sodass ich Euch gegen eine entsprechende Gebühr nun das Reiten eines Pferdes beibringen kann.$B$BKatie wird Euch nach Eurer Ausbildung bei mir kostenlos ein Reittier überlassen. Weitere Reittiere könnt Ihr anschließend erwerben. In der Welt gibt es viele verschiedene Reittiere, und für jede Art benötigt Ihr die entsprechende Reitfertigkeit. Die passenden Lehrmeister müsst Ihr jedoch selbst finden.$B$BKommt zu mir, sobald Ihr genug Münzen beisammenhabt, dann lehre ich Euch alles, was ich über das Reiten weiß.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES (9717000,'deDE',97170,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (97170,'deDE','Hallo, $C! Freut mich, dass Ihr Eure Ausbildung bei Randal abgeschlossen habt. Gut, dass er Euch zu mir geschickt hat!',0);
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (97170,'',0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 97188 "Learning to Ride" (Gnome, level 40): learn Apprentice Riding from Binjy Featherwhistle, then go to Milli Featherwhistle.
-- The objective needs no script: it is a QUEST_OBJECTIVE_CRITERIA_TREE (type 14) objective on the client's CriteriaTree
-- 231900 "Player Learns or Knows Apprentice Riding [Gnome]" (71139 CriteriaTree.db2, Operator 4, Flags 0x1000 IsForQuest;
-- child 231901 -> Criteria with Type 34 LearnOrKnowSpell, Asset 33388 Apprentice Riding, no modifier tree). The core
-- credits it when the trainer teaches 33388 (Player::AddSpell -> LearnOrKnowSpell) and, because LearnOrKnowSpell is
-- retroactive, on accept for a character that already knows it (QuestObjectiveCriteriaMgr::ResetCriteriaTree).
-- Sources: Wowhead Forever (https://de.wowhead.com/forever/quest=97188, crawled 2026-11-27): level 40, needs level 40,
-- race mask 64, category 1, starts 7954 Binjy Featherwhistle, ends 7955 Milli Featherwhistle, not sharable, 25 reputation with faction 54
-- (Gnomeregan Exiles), no XP or money, added in 1.60.1.70790; all German texts (Blizzard's, not translated by hand).
-- Data from ForeverDB.net, build 1.60.1.71139: QuestForever (new in Forever, starts n7954, ends n7955, players saw it
-- offered and handed in), QuestQuestie (title "Learning to Ride"), QuestXP (one objective).
-- Written from the sibling quests (not from a source for this quest; English Wowhead page behind a CAPTCHA,
-- https://www.wowhead.com/forever/quest=97188): the English LogDescription follows 97188's game-cache text "Learn the
-- Apprentice Riding skill from Binjy Featherwhistle." and the Journeyman "Swift as the Wind" quests (99201, 99208);
-- the English objective text follows their "Learn: Journeyman Riding"; reputation as RewardFactionValue1 2
-- (QuestFactionReward 25) like 99201/99208; objective Flags 32 / Amount 1 like every sniffed Forever type 14 objective.
-- English QuestDescription and completion text: no source, left empty (the deDE client shows the German texts).
-- Objective id 9718800 (quest id * 100, free). Safe to run more than once.

DELETE FROM `quest_template` WHERE `ID`=97188;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`Flags`,`FlagsEx`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97188,2,1,0,0,1,1,0,0,64,54,2,0,7,7,7,7,7,0,0,0,0,890,878,-2,'Learning to Ride','Learn the Apprentice Riding skill from Binjy Featherwhistle.','','','',0);
DELETE FROM `quest_objectives` WHERE `QuestID`=97188;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9718800,97188,14,0,0,231900,1,0,32,0,0,0,1,'Learn: Apprentice Riding',0); -- QUEST_OBJECTIVE_CRITERIA_TREE, CriteriaTree 231900
DELETE FROM `quest_template_addon` WHERE `ID`=97188;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (97188,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=97188;
DELETE FROM `quest_offer_reward` WHERE `ID`=97188;
DELETE FROM `quest_classic_money` WHERE `ID`=97188;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (97188,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=97188;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (97188,40,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=97188;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (97188,2,40);
DELETE FROM `creature_queststarter` WHERE `quest`=97188;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (7954,97188,0);
DELETE FROM `creature_questender` WHERE `quest`=97188;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (7955,97188,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=7954 AND (`npcflag`&2)=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=7955 AND (`npcflag`&2)=0;
DELETE FROM `quest_template_locale` WHERE `ID`=97188 AND `locale`='deDE';
DELETE FROM `quest_objectives_locale` WHERE `ID`=9718800 AND `locale`='deDE';
DELETE FROM `quest_request_items_locale` WHERE `ID`=97188 AND `locale`='deDE';
DELETE FROM `quest_offer_reward_locale` WHERE `ID`=97188 AND `locale`='deDE';
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97188,'deDE','Reiten lernen','Erlernt die Fähigkeit "Unerfahrener Reiter" von Binjy Featherwhistle.','Hallöchen, $C! Ihr habt in Sachen Abenteuer inzwischen genug Erfahrung, damit ich Euch das Steuern eines Roboschreiters beibringen kann, gegen eine entsprechende Gebühr, versteht sich.$B$BMilli wird Euch nach Eurer Ausbildung kostenlos einen Roboschreiter überlassen. Wenn Ihr noch weitere Reittiere wollt, könnt Ihr sie anschließend erwerben. In der Welt gibt es viele verschiedene Reittiere, und für jede Art benötigt Ihr die entsprechende Reitfertigkeit. Die passenden Lehrmeister müsst Ihr selbst finden!$B$BKommt zu mir, sobald Ihr genug Gold habt, dann bringe ich Euch alles über Roboschreiter bei!',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES (9718800,'deDE',97188,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (97188,'deDE','Hallo, $C! Wie ich sehe, habt Ihr Eure Ausbildung bei meinem Bruder Binjy abgeschlossen. Gut, dass er Euch zu mir geschickt hat!',0);
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (97188,'',0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 97200 "Learning to Ride" (Troll, level 40): learn Apprentice Riding from Xar'Ti, then go to Zjolnir.
-- The objective needs no script: it is a QUEST_OBJECTIVE_CRITERIA_TREE (type 14) objective on the client's CriteriaTree
-- 231904 "Player Learns or Knows Apprentice Riding [Troll]" (71139 CriteriaTree.db2, Operator 4, Flags 0x1000 IsForQuest;
-- child 231905 -> Criteria with Type 34 LearnOrKnowSpell, Asset 33388 Apprentice Riding, no modifier tree). The core
-- credits it when the trainer teaches 33388 (Player::AddSpell -> LearnOrKnowSpell) and, because LearnOrKnowSpell is
-- retroactive, on accept for a character that already knows it (QuestObjectiveCriteriaMgr::ResetCriteriaTree).
-- Sources: Wowhead Forever (https://de.wowhead.com/forever/quest=97200, crawled 2026-11-27): level 40, needs level 40,
-- race mask 128, category 1637, starts 7953 Xar'Ti, ends 7952 Zjolnir, not sharable, 25 reputation with faction 530
-- (Darkspear Trolls), no XP or money, added in 1.60.1.70790; all German texts (Blizzard's, not translated by hand).
-- Data from ForeverDB.net, build 1.60.1.71139: QuestForever (new in Forever, starts n7953, ends n7952, players saw it
-- offered and handed in), QuestQuestie (title "Learning to Ride"), QuestXP (one objective).
-- Written from the sibling quests (not from a source for this quest; English Wowhead page behind a CAPTCHA,
-- https://www.wowhead.com/forever/quest=97200): the English LogDescription follows 97188's game-cache text "Learn the
-- Apprentice Riding skill from Binjy Featherwhistle." and the Journeyman "Swift as the Wind" quests (99201, 99208);
-- the English objective text follows their "Learn: Journeyman Riding"; reputation as RewardFactionValue1 2
-- (QuestFactionReward 25) like 99201/99208; objective Flags 32 / Amount 1 like every sniffed Forever type 14 objective.
-- English QuestDescription and completion text: no source, left empty (the deDE client shows the German texts).
-- Objective id 9720000 (quest id * 100, free). Safe to run more than once.

DELETE FROM `quest_template` WHERE `ID`=97200;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`Flags`,`FlagsEx`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97200,2,1637,0,0,1,1,0,0,128,530,2,0,7,7,7,7,7,0,0,0,0,890,878,-2,'Learning to Ride','Learn the Apprentice Riding skill from Xar''Ti.','','','',0);
DELETE FROM `quest_objectives` WHERE `QuestID`=97200;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9720000,97200,14,0,0,231904,1,0,32,0,0,0,1,'Learn: Apprentice Riding',0); -- QUEST_OBJECTIVE_CRITERIA_TREE, CriteriaTree 231904
DELETE FROM `quest_template_addon` WHERE `ID`=97200;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (97200,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=97200;
DELETE FROM `quest_offer_reward` WHERE `ID`=97200;
DELETE FROM `quest_classic_money` WHERE `ID`=97200;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (97200,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=97200;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (97200,40,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=97200;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (97200,2,40);
DELETE FROM `creature_queststarter` WHERE `quest`=97200;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (7953,97200,0);
DELETE FROM `creature_questender` WHERE `quest`=97200;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (7952,97200,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=7953 AND (`npcflag`&2)=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=7952 AND (`npcflag`&2)=0;
DELETE FROM `quest_template_locale` WHERE `ID`=97200 AND `locale`='deDE';
DELETE FROM `quest_objectives_locale` WHERE `ID`=9720000 AND `locale`='deDE';
DELETE FROM `quest_request_items_locale` WHERE `ID`=97200 AND `locale`='deDE';
DELETE FROM `quest_offer_reward_locale` WHERE `ID`=97200 AND `locale`='deDE';
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97200,'deDE','Reiten lernen','Erlernt die Fähigkeit "Unerfahrener Reiter" von Xar''Ti.','Hey, $C! Ihr habt jetz'' viel Erfahrung gesammelt, genug, dass ich Euch geg''n ''ne entsprechende Gebühr das Reiten auf unser''n Raptoren beibring''n kann.$B$BZjolnir wird Euch nach Eurer Ausbildung kostenlos ''n Reittier überlass''n. Weitere Reittiere könnt Ihr anschließend erwerb''n. In der Welt gibt es viele verschied''ne Reittiere, und für jede Art benötigt Ihr ''ne entsprechende Reitfertigkeit. Die passend''n Lehrmeister müsst Ihr aber selbst find''n.$B$BKommt wieder, wenn Ihr genug Gold habt. Dann bring ich Euch alles bei, was Ihr übers Raptorreiten wissen müsst.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES (9720000,'deDE',97200,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0);
INSERT INTO `quest_request_items_locale` (`ID`,`locale`,`CompletionText`,`VerifiedBuild`) VALUES (97200,'deDE','Sobald Ihr das Raptorreiten beherrscht, könnt Ihr mit Eurem Reittier die Welt bereis''n!$B$BEs gibt kaum ein größeres Gefühl von Freiheit, als auf dem Rück''n eines Raptors über Stock un'' Stein zu jagen.$B$BUn'' außerdem is'' es allemal schneller, als überall zu Fuß hinzulauf''n. Aber wenn''s Euch so lieber is'', halt ich Euch nicht davon ab.',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (97200,'deDE','Mög''n die Geister mit Euch sein, $C. Freut mich zu seh''n, dass Ihr Eure Ausbildung bei Xar''Ti abgeschloss''n habt.$B$BSie versteht es meisterhaft, mit Raptoren umzugeh''n un'' ihr''n Schülern das Band zwischen Reiter un'' Raptor nahezubring''n. Einen dieser prächtigen Jäger zu reit''n, is'' nix für schwache Nerven.',0);
INSERT INTO `quest_request_items` (`ID`,`CompletionText`,`VerifiedBuild`) VALUES (97200,'',0);
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (97200,'',0);

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever quest 97203 "Learning to Ride" (Forsaken, level 40): learn Apprentice Riding from Velma Warnam, then go to Zachariah Post.
-- The objective needs no script: it is a QUEST_OBJECTIVE_CRITERIA_TREE (type 14) objective on the client's CriteriaTree
-- 231906 "Player Learns or Knows Apprentice Riding [Forsaken]" (71139 CriteriaTree.db2, Operator 4, Flags 0x1000 IsForQuest;
-- child 231907 -> Criteria with Type 34 LearnOrKnowSpell, Asset 33388 Apprentice Riding, no modifier tree). The core
-- credits it when the trainer teaches 33388 (Player::AddSpell -> LearnOrKnowSpell) and, because LearnOrKnowSpell is
-- retroactive, on accept for a character that already knows it (QuestObjectiveCriteriaMgr::ResetCriteriaTree).
-- Sources: Wowhead Forever (https://de.wowhead.com/forever/quest=97203, crawled 2026-11-27): level 40, needs level 40,
-- race mask 16, category 85, starts 4773 Velma Warnam, ends 4731 Zachariah Post, not sharable, 25 reputation with faction 68
-- (Undercity), no XP or money, added in 1.60.1.70790; all German texts (Blizzard's, not translated by hand).
-- Data from ForeverDB.net, build 1.60.1.71139: QuestForever (new in Forever, starts n4773, ends n4731, players saw it
-- offered and handed in), QuestQuestie (title "Learning to Ride"), QuestXP (one objective).
-- Written from the sibling quests (not from a source for this quest; English Wowhead page behind a CAPTCHA,
-- https://www.wowhead.com/forever/quest=97203): the English LogDescription follows 97188's game-cache text "Learn the
-- Apprentice Riding skill from Binjy Featherwhistle." and the Journeyman "Swift as the Wind" quests (99201, 99208);
-- the English objective text follows their "Learn: Journeyman Riding"; reputation as RewardFactionValue1 2
-- (QuestFactionReward 25) like 99201/99208; objective Flags 32 / Amount 1 like every sniffed Forever type 14 objective.
-- English QuestDescription and completion text: no source, left empty (the deDE client shows the German texts).
-- Objective id 9720300 (quest id * 100, free). Safe to run more than once.

DELETE FROM `quest_template` WHERE `ID`=97203;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`Flags`,`FlagsEx`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97203,2,85,0,0,1,1,0,0,16,68,2,0,7,7,7,7,7,0,0,0,0,890,878,-2,'Learning to Ride','Learn the Apprentice Riding skill from Velma Warnam.','','','',0);
DELETE FROM `quest_objectives` WHERE `QuestID`=97203;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9720300,97203,14,0,0,231906,1,0,32,0,0,0,1,'Learn: Apprentice Riding',0); -- QUEST_OBJECTIVE_CRITERIA_TREE, CriteriaTree 231906
DELETE FROM `quest_template_addon` WHERE `ID`=97203;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (97203,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=97203;
DELETE FROM `quest_offer_reward` WHERE `ID`=97203;
DELETE FROM `quest_classic_money` WHERE `ID`=97203;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (97203,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=97203;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (97203,40,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=97203;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (97203,2,40);
DELETE FROM `creature_queststarter` WHERE `quest`=97203;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (4773,97203,0);
DELETE FROM `creature_questender` WHERE `quest`=97203;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (4731,97203,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=4773 AND (`npcflag`&2)=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=4731 AND (`npcflag`&2)=0;
DELETE FROM `quest_template_locale` WHERE `ID`=97203 AND `locale`='deDE';
DELETE FROM `quest_objectives_locale` WHERE `ID`=9720300 AND `locale`='deDE';
DELETE FROM `quest_request_items_locale` WHERE `ID`=97203 AND `locale`='deDE';
DELETE FROM `quest_offer_reward_locale` WHERE `ID`=97203 AND `locale`='deDE';
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(97203,'deDE','Reiten lernen','Erlernt die Fähigkeit "Unerfahrener Reiter" von Velma Warnam.','Seid gegrüßt, $C. Es scheint, als hättet Ihr inzwischen genügend Erfahrung bei Euren Abenteuern gesammelt, dass ich Euch gegen eine entsprechende Gebühr nun das Reiten eines Skelettrosses beibringen kann.$B$BZachariah wird Euch nach Eurer Ausbildung kostenlos ein Reittier überlassen. Weitere könnt Ihr anschließend erwerben. In der Welt gibt es viele verschiedene Reittiere, und für jede Art benötigt Ihr die entsprechende Reitfertigkeit. Die passenden Lehrmeister müsst Ihr jedoch selbst finden.$B$BKommt zu mir, sobald Ihr genug Münzen beisammenhabt, dann lehre ich Euch alles über das Reiten von Skelettrössern.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES (9720300,'deDE',97203,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (97203,'deDE','Ah, hallo $C. Freut mich zu sehen, dass Ihr Eure Ausbildung bei Velma abgeschlossen habt.$B$BNur wenige verstehen sich so gut auf diese Kreaturen wie sie. Wenn Ihr bei ihr gelernt habt, werdet Ihr mit keinem unserer Reittiere hier in Brill Schwierigkeiten haben.',0);
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (97203,'',0);
