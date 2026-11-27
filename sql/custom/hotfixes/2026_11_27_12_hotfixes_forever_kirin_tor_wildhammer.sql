-- WoW Forever hotfixes of 25 November 2026: peaceful Kirin Tor and Wildhammer Clan, Silithus texts, Scarlet Illusion.
-- The sections below run in this order; each one can run again (idempotent).

-- ---------------------------------------------------------------------------------------------------------------------
-- WoW Forever hotfixes, 25 November 2026 (Blizzard forum post "WoW Forever Hotfixes - November 25, 2026", also
-- ForeverDB.net article wow-forever-hotfixes-november-25-2026, fetched 2026-11-27): "Gnomes, Humans, Night Elves, and
-- Dwarves can no longer go to war with the Kirin Tor." and "Dwarves can no longer go to war with the Wildhammer Clan."
-- Client data (71139 Faction.db2): Kirin Tor 2740 race set 1 (mask 77 = Human, Dwarf, Night Elf, Gnome) has
-- ReputationFlags 0, Wildhammer Clan 471 race set 3 (mask 4 = Dwarf) has ReputationFlags 0. Both get
-- ReputationFlags::Peaceful (0x10), as the other race sets of these factions already have. ReputationMgr builds a
-- character's faction flags from these defaults on every load and SetAtWar refuses AtWar on a Peaceful faction above
-- Hated, so characters already at war are taken out of war at their next login; the client greys out the at-war box
-- from the faction flags the server sends (SMSG_INITIALIZE_FACTIONS).
-- Server only (no hotfix_data): the client needs no new Faction record for this, and we have only the deDE client
-- strings (Name/Description below are the 71139 deDE strings, the server's DB2 locale), which must not be pushed to
-- clients of other locales. All other values are the 71139 record unchanged. Safe to run again.
DELETE FROM `faction` WHERE `ID` IN (471,2740);
INSERT INTO `faction` (`ID`,`Name`,`Description`,`ReputationIndex`,`ParentFactionID`,`Expansion`,`FriendshipRepID`,`Flags`,`ParagonFactionID`,`RenownFactionID`,`RenownCurrencyID`,`RenownThresholdCurveID`,`ReputationClassMask1`,`ReputationClassMask2`,`ReputationClassMask3`,`ReputationClassMask4`,`ReputationFlags1`,`ReputationFlags2`,`ReputationFlags3`,`ReputationFlags4`,`ReputationBase1`,`ReputationBase2`,`ReputationBase3`,`ReputationBase4`,`ReputationMax1`,`ReputationMax2`,`ReputationMax3`,`ReputationMax4`,`ParentFactionMod1`,`ParentFactionMod2`,`ParentFactionCap1`,`ParentFactionCap2`,`ReputationRaceMask11`,`ReputationRaceMask12`,`ReputationRaceMask21`,`ReputationRaceMask22`,`ReputationRaceMask31`,`ReputationRaceMask32`,`ReputationRaceMask41`,`ReputationRaceMask42`,`VerifiedBuild`) VALUES
(471,'Wildhammerklan','Obgleich sie der Allianz nicht angehören, haben die Zwerge von Aerie Peak ihr die Tore geöffnet und sehen die Horde als den Feind an.',8,0,0,0,0,0,0,0,0,0,0,0,0,20,22,16,0,150,-42000,500,0,3000,-42000,3000,0,1.0,1.0,5,5,73,0,1309324210,-1440044374,4,0,0,0,71139),
(2740,'Kirin Tor','Ein elitärer Kreis der mächtigsten Zauberer der Welt und das herrschende Magierkonklave, das die magische Nation Dalaran regiert.',58,0,0,0,0,0,0,0,0,0,0,0,0,16,6,17,0,0,-42000,3000,0,42999,-42000,42999,0,1.0,1.0,7,5,77,0,1309324210,-1440044374,0,1,0,0,71139);

-- ---------------------------------------------------------------------------------------------------------------------
-- Wildhammer Clan (471) and Kirin Tor (2740): Blizzard's Faction pushes for the 25 November 2026 hotfixes.
-- An earlier section of this file set ReputationFlags Peaceful on these factions server-side only, because only the deDE client
-- strings were known: the `faction` main row (which is the enUS row) carries the German name and description.
-- Sources: the official 71139 DBCaches, enUS DBCache-enUS-20261127-2035.bin and deDE DBCache-deDE-20261127-2037.bin.
-- Blizzard pushes both records with status 1: Faction 471 in push 114382, Faction 2740 in push 114388.
-- The numbers are exactly the values of the section above: 471 ReputationFlags 20/22/16/0, 2740 ReputationFlags 16/6/17/0. All other fields are
-- the 71139 client record, and every non-string field is equal in both caches.
-- Strings:
--   enUS (main row): "Wildhammer Clan" / "Though not a part of the Alliance, ...", and "Kirin Tor" / "An elite cadre ...".
--   deDE (faction_locale): "Wildhammerklan" / "Obgleich sie ...", and "Kirin Tor" / "Ein elitärer Kreis ...".
--   Both are Blizzard's own pushed strings and the same as the 71139 client strings of that locale.
-- Following Blizzard, these records are now pushed to clients too (status 1). Clients of other locales get the enUS
-- strings: we have no cache of theirs.
-- hotfix_data block 2320000-2320999 (UniqueId = Id + 1395720000), ids 2320010/2320011. Safe to run again.
DELETE FROM `faction` WHERE `ID` IN (471,2740);
DELETE FROM `faction_locale` WHERE `ID` IN (471,2740);
INSERT INTO `faction` (`ID`,`Name`,`Description`,`ReputationIndex`,`ParentFactionID`,`Expansion`,`FriendshipRepID`,`Flags`,`ParagonFactionID`,`RenownFactionID`,`RenownCurrencyID`,`RenownThresholdCurveID`,`ReputationClassMask1`,`ReputationClassMask2`,`ReputationClassMask3`,`ReputationClassMask4`,`ReputationFlags1`,`ReputationFlags2`,`ReputationFlags3`,`ReputationFlags4`,`ReputationBase1`,`ReputationBase2`,`ReputationBase3`,`ReputationBase4`,`ReputationMax1`,`ReputationMax2`,`ReputationMax3`,`ReputationMax4`,`ParentFactionMod1`,`ParentFactionMod2`,`ParentFactionCap1`,`ParentFactionCap2`,`ReputationRaceMask11`,`ReputationRaceMask12`,`ReputationRaceMask21`,`ReputationRaceMask22`,`ReputationRaceMask31`,`ReputationRaceMask32`,`ReputationRaceMask41`,`ReputationRaceMask42`,`VerifiedBuild`) VALUES
(471,'Wildhammer Clan','Though not a part of the Alliance, the dwarves of Aerie Peak have opened their doors to it and hold the Horde as enemies.',8,0,0,0,0,0,0,0,0,0,0,0,0,20,22,16,0,150,-42000,500,0,3000,-42000,3000,0,1.0,1.0,5,5,73,0,1309324210,-1440044374,4,0,0,0,71139);
INSERT INTO `faction_locale` (`ID`,`locale`,`Name_lang`,`Description_lang`,`VerifiedBuild`) VALUES
(471,'deDE','Wildhammerklan','Obgleich sie der Allianz nicht angehören, haben die Zwerge von Aerie Peak ihr die Tore geöffnet und sehen die Horde als den Feind an.',71139);
INSERT INTO `faction` (`ID`,`Name`,`Description`,`ReputationIndex`,`ParentFactionID`,`Expansion`,`FriendshipRepID`,`Flags`,`ParagonFactionID`,`RenownFactionID`,`RenownCurrencyID`,`RenownThresholdCurveID`,`ReputationClassMask1`,`ReputationClassMask2`,`ReputationClassMask3`,`ReputationClassMask4`,`ReputationFlags1`,`ReputationFlags2`,`ReputationFlags3`,`ReputationFlags4`,`ReputationBase1`,`ReputationBase2`,`ReputationBase3`,`ReputationBase4`,`ReputationMax1`,`ReputationMax2`,`ReputationMax3`,`ReputationMax4`,`ParentFactionMod1`,`ParentFactionMod2`,`ParentFactionCap1`,`ParentFactionCap2`,`ReputationRaceMask11`,`ReputationRaceMask12`,`ReputationRaceMask21`,`ReputationRaceMask22`,`ReputationRaceMask31`,`ReputationRaceMask32`,`ReputationRaceMask41`,`ReputationRaceMask42`,`VerifiedBuild`) VALUES
(2740,'Kirin Tor','An elite cadre of the most powerful wizards in the world and the ruling conclave of magi that leads the magical nation of Dalaran.',58,0,0,0,0,0,0,0,0,0,0,0,0,16,6,17,0,0,-42000,3000,0,42999,-42000,42999,0,1.0,1.0,7,5,77,0,1309324210,-1440044374,0,1,0,0,71139);
INSERT INTO `faction_locale` (`ID`,`locale`,`Name_lang`,`Description_lang`,`VerifiedBuild`) VALUES
(2740,'deDE','Kirin Tor','Ein elitärer Kreis der mächtigsten Zauberer der Welt und das herrschende Magierkonklave, das die magische Nation Dalaran regiert.',71139);

DELETE FROM `hotfix_data` WHERE `Id` IN (2320010,2320011);
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(2320010,3715720010,116794583,471,1,71139),
(2320011,3715720011,116794583,2740,1,71139);
