-- Naxxramas, Instructor Razuvious: spell list of Death Knight Understudy 16803, the bar a mind controlling priest gets.
-- 1.12 (VMaNGOS creature_template spell1/spell2, Classic encounter notes): Taunt 29060 (20s, 1 min cooldown) and
-- Shield Wall 29061 (-75% damage taken for 20s, 30s cooldown; the WotLK "Bone Barrier"). Both are in the 71139 client.
-- Removes 61696 (WotLK Blood Strike), which is not 1.12 and not in the client. Safe to run again.
DELETE FROM `creature_template_spell` WHERE `CreatureID`=16803;
INSERT INTO `creature_template_spell` (`CreatureID`,`Index`,`Spell`,`VerifiedBuild`) VALUES
(16803,0,29060,0),
(16803,1,29061,0);
