-- Forever: German (deDE) quest objective texts from the second de.wowhead.com/forever crawl.
--
-- Follow-up of 2026_11_29_10: the 80 quests whose objectives had no German source there were crawled again
-- (de.wowhead.com/forever quest pages, fetched 2026-11-29 through a browser session, CAPTCHAs solved by a person;
-- store ~/forever-data/wowhead/raw/quest_de, parsed with tools/forever_data/wowhead_pages.py parse_quest).
-- Each row below is a de_objective_missing_in_ours finding of `forever_data check texts-de` (map_de_objectives:
-- the page lists exactly as many rows as we have objectives with English text, linked rows match our type and
-- ObjectID, the trailing " (N)" count is dropped and was checked against quest_objectives.Amount).
-- Mount choice rows (Type 3) are the credit NPCs' names; they equal our English text (creature_template name).
-- "Schneller Schattensäbler" (Swift Mistsaber) also matches the deDE client ItemSparse item
-- "Zügel des schnellen Schattensäblers".
--
-- Not used (reasons in the commit message): quest 1149 (page row "Gebiet erkunden" is Wowhead's generic exploration
-- text, not "Leap from the planks overlooking Thousand Needles"), the Pinto Horse rows of 97171 / 98166 (page row
-- "Schecke" only shows the linked NPC "Pinto", whose name is not our English text).
-- Confirmed by this crawl and therefore not repeated here: 479025 (93739 Vol'jin, derived in 2026_11_29_10),
-- 479617 / 479619 / 479620 / 479623 (Journeyman Riding, INFERRED in 2026_11_29_10), 9889600 (98896, client
-- ItemSparse in 2026_11_29_20): each own quest page has exactly that text.
-- VerifiedBuild 0 like the other deDE objective rows.

DELETE FROM `quest_objectives_locale` WHERE `locale`='deDE' AND `ID` IN (90000620,9000273,90009440,465190,465193,479026,468541,475272,475273,475274,476910,476911,91500101,479625,479626,479627,479628,479629,479630,479641,479642,479643,479644,479645,479646);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES
(90000620,'deDE',62,0,'Ausspähen der Tiefenschachtmine',0), -- Scout through the Fargodeep Mine | de.wowhead.com/forever/quest=62, row 1, matched by same count and order (1/1)
(9000273,'deDE',273,0,'Findet Huldar, Miran und Saean',0), -- Find Huldar, Miran, and Saean | de.wowhead.com/forever/quest=273, row 1, matched by same count and order (1/1)
(90009440,'deDE',944,0,'Betretet die Meistergleve.',0), -- Enter the Master's Glaive | de.wowhead.com/forever/quest=944, row 1, matched by same count and order (1/1)
(465190,'deDE',92597,0,'Benutzt Eure Fähigkeit ''Leylinie lesen'' in der Nähe der Leylinie des Thendalhains',0), -- Use your Read Leyline ability near the Thendal Grove Leyline | de.wowhead.com/forever/quest=92597, row 1, matched by same count and order (1/1)
(465193,'deDE',92598,0,'Setzt ''Himmelssicht'' in der Nähe der Elementarkonvergenz ein',0), -- Use Skysight near the Elemental Convergence | de.wowhead.com/forever/quest=92598, row 1, matched by same count and order (1/1)
(479026,'deDE',93739,2,'Sprecht mit Cairne Bloodhoof',0), -- Speak with Cairne Bloodhoof | de.wowhead.com/forever/quest=93739, row 3, matched by NPC id
(468541,'deDE',94414,1,'Seht Euch den Ankerpylonen an',0), -- View the Anchor Pylon | de.wowhead.com/forever/quest=94414, row 1, matched by same count and order (1/1)
(475272,'deDE',97171,4,'Braunes Pferd',0), -- Brown Horse | de.wowhead.com/forever/quest=97171, row 2, matched by NPC id
(475273,'deDE',97171,5,'Kastanienbraune Stute',0), -- Chestnut Mare | de.wowhead.com/forever/quest=97171, row 3, matched by NPC id
(475274,'deDE',97171,6,'Rappe',0), -- Black Stallion | de.wowhead.com/forever/quest=97171, row 4, matched by NPC id
(476910,'deDE',98166,1,'Braunes Pferd',0), -- Brown Horse | de.wowhead.com/forever/quest=98166, row 2, matched by NPC id
(476911,'deDE',98166,2,'Kastanienbraune Stute',0), -- Chestnut Mare | de.wowhead.com/forever/quest=98166, row 3, matched by NPC id
(91500101,'deDE',99144,0,'Eskortiert Bareth Dämmerstein aus dem Außenposten der Kreuzzügler.',0), -- Escort Bareth Dawnstone out of Crusader's Outpost | de.wowhead.com/forever/quest=99144, row 1, matched by same count and order (1/1)
(479625,'deDE',99210,0,'Schneller grauer Widder',0), -- Swift Gray Ram | de.wowhead.com/forever/quest=99210, row 1, matched by NPC id
(479626,'deDE',99210,1,'Schneller brauner Widder',0), -- Swift Brown Ram | de.wowhead.com/forever/quest=99210, row 2, matched by NPC id
(479627,'deDE',99210,2,'Schneller weißer Widder',0), -- Swift White Ram | de.wowhead.com/forever/quest=99210, row 3, matched by NPC id
(479628,'deDE',99211,1,'Ockerfarbenes Skelettschlachtross',0), -- Ochre Skeletal Warhorse | de.wowhead.com/forever/quest=99211, row 1, matched by NPC id
(479629,'deDE',99211,2,'Purpurnes Skelettschlachtross',0), -- Purple Skeletal Warhorse | de.wowhead.com/forever/quest=99211, row 2, matched by NPC id
(479630,'deDE',99211,3,'Grünes Skelettschlachtross',0), -- Green Skeletal Warhorse | de.wowhead.com/forever/quest=99211, row 3, matched by NPC id
(479641,'deDE',99214,4,'Schneller Sturmsäbler',0), -- Swift Stormsaber | de.wowhead.com/forever/quest=99214, row 1, matched by NPC id
(479642,'deDE',99214,5,'Schneller Schattensäbler',0), -- Swift Mistsaber | de.wowhead.com/forever/quest=99214, row 2, matched by NPC id
(479643,'deDE',99214,6,'Schneller Frostsäbler',0), -- Swift Frostsaber | de.wowhead.com/forever/quest=99214, row 3, matched by NPC id
(479644,'deDE',99215,1,'Schneller brauner Wolf',0), -- Swift Brown Wolf | de.wowhead.com/forever/quest=99215, row 1, matched by NPC id
(479645,'deDE',99215,2,'Schneller grauer Wolf',0), -- Swift Gray Wolf | de.wowhead.com/forever/quest=99215, row 2, matched by NPC id
(479646,'deDE',99215,3,'Schneller Waldwolf',0); -- Swift Timber Wolf | de.wowhead.com/forever/quest=99215, row 3, matched by NPC id
