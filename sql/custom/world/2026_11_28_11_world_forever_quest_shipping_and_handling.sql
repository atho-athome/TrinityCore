-- WoW Forever quest 95296 "Shipping and Handling" (Friz Frazzlespark -> Wharfmaster Steamfizzle, Tanaris), left out by
-- 2026_11_28_21 because of its money objective.
-- Sources: ForeverDB.net, build 71139 (GPL-3.0): QuestForever/QuestGuide (seen in Forever, giver 255897, ender 260405,
-- previous quest 95294, next 95383, xp 320 at 41). de.wowhead.com/forever/quest=95296 (fetched 2026-11-27): level 40,
-- min level 36, both factions, xp 315, Steamwheedle Cartel (2827) +10, provided item 268811 Friz' Geheimvorrat (1),
-- "Benötigtes Geld: 10 Silber" = a money objective (QUEST_OBJECTIVE_MONEY, 1000 copper). On the Forever ruleset the
-- money is paid on turn-in (ForeverProgressionRules::QuestMoneyObjectiveSpentOnTurnIn, as quest 97179); the completion
-- text (the wharfmaster checks the freight for customs) fits that. The English Wowhead page was not crawled, so the
-- English row has only the ForeverDB title and objective text; the German texts are the de.wowhead page's.
-- Format as 2026_11_28_21. Safe to run again.

-- 95296 Shipping and Handling (level 40, min level 36)
DELETE FROM `quest_template` WHERE `ID`=95296;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(95296,2,0,0,16591,0,0,0,1,1,0,1,0,0,268811,0,0,0,18446744073709551615,7,7,7,7,7,890,878,-2,'Shipping and Handling','Speak with Wharfmaster Steamfizzle at Steamwheedle Port in Tanaris.','','','',0,2827,1000);
DELETE FROM `quest_objectives` WHERE `QuestID`=95296;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9529600,95296,8,0,0,0,1000,0,0,0,0,0,1,'',0);
DELETE FROM `quest_template_addon` WHERE `ID`=95296;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (95296,0,0,95294,1,0);
DELETE FROM `quest_request_items` WHERE `ID`=95296;
DELETE FROM `quest_offer_reward` WHERE `ID`=95296;
DELETE FROM `quest_classic_money` WHERE `ID`=95296;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (95296,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=95296;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (95296,40,36,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=95296;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (95296,2,40);
DELETE FROM `creature_queststarter` WHERE `quest`=95296;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (255897,95296,0);
DELETE FROM `creature_questender` WHERE `quest`=95296;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (260405,95296,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=255897;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=260405;
DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID`=95296;
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID`=95296;
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID`=95296;
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES (95296,'deDE','Versand & Logistik','Sprecht mit Werftmeister Steamfizzle in Steamwheedle in Tanaris.','Ihr scheint mir für die nächste Lektion bereit, $gmein Guter:meine Gute;. Ich muss hier im Ort Verhandlungen führen, also müsstet Ihr derweil ein paar Erledigungen für mich tätigen.$B$BIhr müsst nur das nächste Schiff dort am Dock nehmen und diese Kiste zu meinem Geschäftspartner in Steamwheedle bringen.$B$BJetzt guckt nicht so. Das wird bestimmt aufregend genug werden. Einen Goblin zum Zahlen zu bringen, ist viel schwerer, als den gemeinen Pöbel zu vermöbeln. Vom Zoll mal ganz abgesehen. Aber Ihr macht das schon.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_request_items_locale` (`ID`,`locale`,`CompletionText`,`VerifiedBuild`) VALUES (95296,'deDE','Eine Lieferung aus dem Hafen von Powderfuse, hm? Und von Friz auch noch. Ja, viel Glück damit. Da müsst Ihr schon früher aufstehen, um mir die unterzujubeln!',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES (95296,'deDE','Ich lasse Euch auf keinen Fall in die Stadt, ohne Eure Fracht zu überprüfen.$B$B<Der Werftmeister räuspert sich und hält dabei den Blickkontakt aufrecht.>$B$BAuf. Gar. Keinen. Fall.',0);
