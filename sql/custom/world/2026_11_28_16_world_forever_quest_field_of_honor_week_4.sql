-- WoW Forever quest 96915 "[Field of Honor: Week 4]" (level 60, Wizzik Dustfizz in Gadgetzan): complete 3 Arathi Basin battles.
-- The objective needs no script: it is a QUEST_OBJECTIVE_CRITERIA_TREE (type 14) objective on the client's CriteriaTree
-- 229468 "Complete Arathi Basin Battlegrounds" (71139 CriteriaTree.db2: Amount 3, Operator 5 sum, Flags 0x1800; child
-- 229469 -> Criteria 115137, Type 15 ParticipateInBattleground, Asset 529 Arathi Basin, no modifier tree). The core counts
-- it at the end of every Arathi Basin battle the player took part in, won or lost (Battleground::EndBattleground ->
-- UpdateCriteria(ParticipateInBattleground, map id)), the same way Week 2 (96913, tree 229051 Warsong Gulch) already works.
-- Sources: Wowhead Forever (https://de.wowhead.com/forever/quest=96915, crawled 2026-11-27): title, log text, objective
-- and description (Blizzard's English placeholder texts in brackets, shown the same in the German client, so no deDE
-- row), level 60, needs level 60, both sides, category 3358, starts 267525 Wizzik Dustfizz, not sharable, rewards 300
-- Honor Points (1792) and 750 Rank Points (3468), added in 1.60.1.71091. Rank Points have CurrencyTypes flag 0x8
-- (_100_Scaler), so 750 is stored as 75000, as Weeks 1 and 2 store Wowhead's 500 as 50000.
-- Ender 267525: Wowhead lists none; QuestieDB (Data from ForeverDB.net, build 1.60.1.71139, QuestQuestie: starts and ends
-- n267525) and the Forever client's quest map points (ForeverDB QuestForever: end spot = start spot, the spot of Weeks
-- 1 and 2, which Wowhead has ending at 267525).
-- Not decided by any source: no player has recorded the quest yet (ForeverDB), Week 3 (96914) is missing from our world,
-- so no PrevQuestID (Weeks 1 and 2 have none either); flags, XP and the completion text have no source (Flags 0, no XP).
-- Objective id 9691500 (quest id * 100, free). Safe to run more than once.

DELETE FROM `quest_template` WHERE `ID`=96915;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`Flags`,`FlagsEx`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,`RewardFactionOverride1`,`RewardFactionCapIn1`,`RewardFactionCapIn2`,`RewardFactionCapIn3`,`RewardFactionCapIn4`,`RewardFactionCapIn5`,`RewardCurrencyID1`,`RewardCurrencyQty1`,`RewardCurrencyID2`,`RewardCurrencyQty2`,`AcceptedSoundKitID`,`CompleteSoundKitID`,`Expansion`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(96915,2,3358,0,0,1,1,0,0,18446744073709551615,0,0,0,7,7,7,7,7,1792,300,3468,75000,890,878,-2,'[Field of Honor: Week 4]','[Complete 3 Arathi Basin battles.]','[How hard you can swing a blade or hurl a spell isn''t the only measure of a fighter. Their ability to take in the battlefield and change tactics on the fly is just as important. $B$BYou''ll need that and more for this next challenge. Do you have that in you?]','','',0);
DELETE FROM `quest_objectives` WHERE `QuestID`=96915;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`ConditionalAmount`,`Flags`,`Flags2`,`ProgressBarWeight`,`ParentObjectiveID`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(9691500,96915,14,0,0,229468,1,0,32,0,0,0,1,'[Complete 3 Arathi Basin Battlegrounds]',0); -- QUEST_OBJECTIVE_CRITERIA_TREE, CriteriaTree 229468
DELETE FROM `quest_template_addon` WHERE `ID`=96915;
INSERT INTO `quest_template_addon` (`ID`,`MaxLevel`,`AllowableClasses`,`PrevQuestID`,`ProvidedItemCount`,`SpecialFlags`) VALUES (96915,0,0,0,0,0);
DELETE FROM `quest_request_items` WHERE `ID`=96915;
DELETE FROM `quest_offer_reward` WHERE `ID`=96915;
DELETE FROM `quest_classic_money` WHERE `ID`=96915;
INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (96915,0,0);
DELETE FROM `quest_classic_level` WHERE `ID`=96915;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (96915,60,60,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=96915;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (96915,2,60);
DELETE FROM `creature_queststarter` WHERE `quest`=96915;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (267525,96915,0);
DELETE FROM `creature_questender` WHERE `quest`=96915;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (267525,96915,0);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=267525 AND (`npcflag`&2)=0;
DELETE FROM `quest_template_locale` WHERE `ID`=96915 AND `locale`='deDE';
DELETE FROM `quest_objectives_locale` WHERE `ID`=9691500 AND `locale`='deDE';
DELETE FROM `quest_request_items_locale` WHERE `ID`=96915 AND `locale`='deDE';
DELETE FROM `quest_offer_reward_locale` WHERE `ID`=96915 AND `locale`='deDE';
