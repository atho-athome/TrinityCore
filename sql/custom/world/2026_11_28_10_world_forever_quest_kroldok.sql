-- WoW Forever: the Krol'dok Stronghold quests Eye of Mugg (94968 Horde, 94982 Alliance) and Tome of Twilight (94972 Horde,
-- 94984 Alliance). Data from ForeverDB.net, build 71139 (addon data QuestForever/QuestXP/Quests.lua) and Wowhead Forever
-- (www.wowhead.com/forever and de.wowhead.com/forever quest pages, fetched 2026-11-27); both agree on giver/ender, level, objective,
-- rewards and reputation.
-- They were held back first only for "XP differs": the first comparison it compared ForeverDB's XP with Wowhead's bare QuestXP cell. Wowhead's
-- setupScalingRewards gives the multiplier as well, 2.375 for all four: 4850 x 2.375 = 11519 (ForeverDB 11845, level 45) and
-- 4650 x 2.375 = 11044 (ForeverDB 11381, level 44), 3 % apart, as for the 3,300 quests of our world (ForeverDB within 0.85-1.06
-- of QuestXP x our RewardXPMultiplier). So RewardXPMultiplier = 2.375 here.
-- The givers are spawned, the quest items drop from the Krol'dok bosses Overlord Mugg 258968 and Nar'gurk 258964
-- (2026_11_11_33). PrevQuestID: 94968 keeps 95278 (in our world); 94892 (for 94982) and 94907 (for 94984) are not in our world
-- and are left 0. deDE texts from de.wowhead.com/forever (the same token mapping as 2026_11_28_23), objective descriptions left out.
-- Not added: Twilight Mementos 94983 (8 x Twilight Hammer cultist bracers 267234; only Twilight Commander Zarmok drops them here,
-- 2.5 %, the Twilight trash drop is not measured anywhere: ForeverDB names five droppers without rates).
-- Safe to run again.

-- 94968 Eye of Mugg (level 45, min level 40)
DELETE FROM `quest_template` WHERE `ID`=94968;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`) VALUES
(94968,2,0,0,16842,81,0,0,6,2.375,0,1,0,0,0,8,0,0,8589934770,7,7,7,7,7,890,878,-2,'Eye of Mugg','Infiltrate Krol''dok Stronghold and return to Krom''rosh with proof of their leader''s demise.','','','',0,279852,1,279480,1,279853,1);
DELETE FROM `quest_objectives` WHERE `QuestID`=94968;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9496800,94968,1,0,0,267086,1,0,0,0,0,0,1,'',0);
DELETE FROM `quest_template_addon` WHERE `ID`=94968;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (94968,0,0,95278,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=94968;
DELETE FROM `quest_offer_reward` WHERE `ID`=94968;
DELETE FROM `quest_classic_money` WHERE `ID`=94968;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (94968,13000,0);
DELETE FROM `quest_classic_level` WHERE `ID`=94968;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (94968,45,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=94968;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (94968,2,45);
DELETE FROM `creature_queststarter` WHERE `quest`=94968;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (256418,94968,0);
DELETE FROM `creature_questender` WHERE `quest`=94968;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (256418,94968,0);
DELETE FROM `gameobject_queststarter` WHERE `quest`=94968;
DELETE FROM `gameobject_questender` WHERE `quest`=94968;

-- 94972 Tome of Twilight (level 44, min level 39)
DELETE FROM `quest_template` WHERE `ID`=94972;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`) VALUES
(94972,2,0,0,16842,81,0,0,6,2.375,0,1,0,0,0,8,0,0,8589934770,7,7,7,7,7,890,878,-2,'Tome of Twilight','Recover the Tome of Twilight from Krol''dok Stronghold.','','','',0,279859,1,279860,1);
DELETE FROM `quest_objectives` WHERE `QuestID`=94972;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9497200,94972,1,0,0,267104,1,0,0,0,0,0,1,'',0);
DELETE FROM `quest_template_addon` WHERE `ID`=94972;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (94972,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=94972;
DELETE FROM `quest_offer_reward` WHERE `ID`=94972;
DELETE FROM `quest_classic_money` WHERE `ID`=94972;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (94972,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=94972;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (94972,44,39,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=94972;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (94972,2,44);
DELETE FROM `creature_queststarter` WHERE `quest`=94972;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (256710,94972,0);
DELETE FROM `creature_questender` WHERE `quest`=94972;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (256710,94972,0);
DELETE FROM `gameobject_queststarter` WHERE `quest`=94972;
DELETE FROM `gameobject_questender` WHERE `quest`=94972;

-- 94982 Eye of Mugg (level 45, min level 40)
DELETE FROM `quest_template` WHERE `ID`=94982;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardChoiceItemID3`,`RewardChoiceItemQuantity3`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(94982,2,0,0,16842,81,0,0,6,2.375,0,1,0,0,0,8,0,0,4294967373,7,7,7,7,7,890,878,-2,'Eye of Mugg','Infiltrate Krol''dok Stronghold and return to Commander Brant with proof of their leader''s demise.','','','',0,279852,1,279853,1,279480,1,2826,15000);
DELETE FROM `quest_objectives` WHERE `QuestID`=94982;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9498200,94982,1,0,0,267086,1,0,0,0,0,0,1,'',0);
DELETE FROM `quest_template_addon` WHERE `ID`=94982;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (94982,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=94982;
DELETE FROM `quest_offer_reward` WHERE `ID`=94982;
DELETE FROM `quest_classic_money` WHERE `ID`=94982;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (94982,13000,0);
DELETE FROM `quest_classic_level` WHERE `ID`=94982;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (94982,45,40,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=94982;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (94982,2,45);
DELETE FROM `creature_queststarter` WHERE `quest`=94982;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (257558,94982,0);
DELETE FROM `creature_questender` WHERE `quest`=94982;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (257558,94982,0);
DELETE FROM `gameobject_queststarter` WHERE `quest`=94982;
DELETE FROM `gameobject_questender` WHERE `quest`=94982;

-- 94984 Tome of Twilight (level 44, min level 39)
DELETE FROM `quest_template` WHERE `ID`=94984;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestPackageID`,`ContentTuningID`,`QuestSortID`,`QuestInfoID`,`SuggestedGroupNum`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,`RewardMoneyMultiplier`,`RewardBonusMoney`,`RewardSpell`,`StartItem`,`Flags`,`FlagsEx`,`FlagsEx2`,`AllowableRaces`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`,`RewardChoiceItemID1`,`RewardChoiceItemQuantity1`,`RewardChoiceItemID2`,`RewardChoiceItemQuantity2`,`RewardFactionID1`,`RewardFactionOverride1`) VALUES
(94984,2,0,0,16842,81,0,0,6,2.375,0,1,0,0,0,8,0,0,4294967373,7,7,7,7,7,890,878,-2,'Tome of Twilight','Kill Nar''gurk within Krol''dok Stronghold and recover any valuable information.','','','',0,279854,1,279855,1,2826,15000);
DELETE FROM `quest_objectives` WHERE `QuestID`=94984;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9498400,94984,1,0,0,267104,1,0,0,0,0,0,1,'',0);
DELETE FROM `quest_template_addon` WHERE `ID`=94984;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (94984,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=94984;
DELETE FROM `quest_offer_reward` WHERE `ID`=94984;
DELETE FROM `quest_classic_money` WHERE `ID`=94984;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (94984,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=94984;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (94984,44,39,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=94984;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (94984,2,44);
DELETE FROM `creature_queststarter` WHERE `quest`=94984;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (257591,94984,0);
DELETE FROM `creature_questender` WHERE `quest`=94984;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (257591,94984,0);
DELETE FROM `gameobject_queststarter` WHERE `quest`=94984;
DELETE FROM `gameobject_questender` WHERE `quest`=94984;
DELETE FROM `quest_template_locale` WHERE `locale`='deDE' AND `ID` IN (94968,94972,94982,94984);
DELETE FROM `quest_request_items_locale` WHERE `locale`='deDE' AND `ID` IN (94968,94972,94982,94984);
DELETE FROM `quest_offer_reward_locale` WHERE `locale`='deDE' AND `ID` IN (94968,94972,94982,94984);
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(94968,'deDE','Auge von Mugg','Dringt in die Feste Krol\'dok ein und bringt Krom\'rosh einen Beweis vom Ableben ihres Anführers.','Von den wenigen, denen es gelungen ist, in die Höhle einzudringen, sind die meisten umgekommen. Diese Twilight-Hammer scheinen ein viel stärkeres Standbein zu besitzen, als wir dachten. Wir werden nicht tatenlos zusehen, wie diese Kultisten das Land verwüsten und unsere Verbündeten zu Opfergaben machen. Wir machen dem jetzt ein Ende, $N.$B$BInfiltriert diese Festung, schlachtet ihre Truppen ab und bringt mir einen Beweis für den Tod ihres Anführers.',NULL,NULL,NULL,NULL,NULL,NULL,0),
(94972,'deDE','Twilightfoliant','Bergt den Twilightfolianten in der Feste Krol\'dok.','Nun, da wir ihre Position aufgedeckt haben, gibt es in dieser Festung höchstwahrscheinlich Geheimnisse, die denen vorenthalten sind, die wir bisher getroffen haben. Es wäre weise, jegliche Informationen aufzuspüren und zu sammeln, die uns im Kampf gegen diese Kultisten helfen könnten.$B$BSeht, was Ihr finden könnt, $N. Ich warte auf Eure Rückkehr.',NULL,NULL,NULL,NULL,NULL,NULL,0),
(94982,'deDE','Auge von Mugg','Dringt in die Feste Krol\'dok ein und bringt Hauptmann Brant einen Beweis vom Ableben ihres Anführers.','Die Späher haben von einem Höhlensystem in den Bergen im Nordwesten berichtet, versteckt in der natürlichen Umgebung. Die meisten, die tief im Inneren nach Informationen suchten, sind nicht zurückgekehrt. Ich mache mir Sorgen, dass sie sich verirrt haben könnten.$B$BAndere, die alles aus der Ferne beobachten, sprechen von Mitgliedern der Twilight-Hammer, die bei den Höhlen ein und aus gehen, oft in der Dunkelheit.$B$BSpürt diese Festung auf. Wenn es das ist, was ich denke, dann müssen wir ihrem Anführer den Todesstoß versetzen. Nur dann können wir damit fortfahren, sie aus diesem Land zu vertreiben.',NULL,NULL,NULL,NULL,NULL,NULL,0),
(94984,'deDE','Twilightfoliant','Tötet Nar\'gurk in der Feste Krol\'dok und erbeutet jegliche nützlichen Informationen.','All unseren Mühen zum Trotz besteht der Twilight-Hammer weiter. Wir haben eruiert, dass sie von irgendwo anders kommen müssen.$B$BEs ist mir gelungen, das neue Haustier, das Ihr mir gebracht habt, freundlich darüber auszufragen, was es über den Verbleib seiner früheren Herren weiß. Interessant war die Erwähnung von Schattenmagie und einem Oger namens Nar\'gurk in einer verborgenen Festung nördlich von Sonnengrund.$B$BFindet ihn. Tötet ihn und erbeutet soviel Ihr könnt. Es muss etwas geben, was wir von diesen Anstrengungen lernen können.',NULL,NULL,NULL,NULL,NULL,NULL,0);
INSERT INTO `quest_request_items_locale` (`ID`,`locale`,`CompletionText`,`VerifiedBuild`) VALUES
(94968,'deDE','Habt Ihr den Anführer aufgespürt?',0),
(94972,'deDE','Habt Ihr etwas Interessantes gefunden?',0),
(94982,'deDE','Wurde die Bedrohung eliminiert?',0),
(94984,'deDE','Habt Ihr etwas Interessantes gefunden?',0);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES
(94968,'deDE','Lasst ihnen das eine Warnung sein.$B$BLok\'tar!',0),
(94972,'deDE','Wie ich vermutete. Magische Bindungen und eine Schattenchiffre. Es wird Wochen dauern, deren Geheimnisse zu entziffern.$B$BJedenfalls war Eure Arbeit eine große Hilfe, $N. Ich werde sofort beginnen.',0),
(94982,'deDE','Das ist ziemlich übel, $N. Unsere Verbündeten werden zufrieden mit Euren Taten sein.',0),
(94984,'deDE','Wie ich vermutete. Magische Bindungen und eine Schattenchiffre. Es könnte Wochen dauern, den Inhalt zu entziffern.$B$BJedenfalls war Eure Arbeit eine erfreuliche Hilfe, $N. Ich werde sofort beginnen.',0);
