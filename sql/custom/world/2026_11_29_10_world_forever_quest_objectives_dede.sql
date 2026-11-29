-- Forever: German (deDE) quest objective texts for objectives that had none (quest_objectives_locale).
--
-- Scope: objectives with an English quest_objectives.Description and no deDE row, in quests that have a quest
-- starter (creature_queststarter / gameobject_queststarter) and are not disabled (disables sourceType 1).
--
-- Sources (no hand translation):
--  page     (75): Wowhead Forever, de.wowhead.com/forever quest pages, fetched 2026-11-27, 2026-11-28
--             (crawl ~/forever-data/wowhead/raw/quest_de, parsed with tools/forever_data/wowhead_pages.py
--             parse_quest). The page objective row is taken without its " (N)" count; N was checked against
--             quest_objectives.Amount. A row is used only when it maps unambiguously to our objective (NPC/object
--             id, or same count and order) and its meaning fits the English text and the German LogDescription.
--             Not used: rows that show an item name instead of the objective text, English fallback pages, pages
--             without the row, and the noise row "Suche nach dem Jägerlager" on the Camping 101 pages.
--  derived  (22): the same English Description already has exactly one distinct deDE text in another
--             objective of this DB; the comment names that objective and quest.
--  INFERRED (18): sister quest page: identical English Description in a sister quest whose
--             de.wowhead.com/forever page has a mapped row (e.g. The Great Outdoors 95998/96101/96604/96605/96607
--             from 96606/96608). 96605 "Use the /sit emote near the campfire" has its own English text and no
--             source, so it stays without a German text.
-- VerifiedBuild 0 like the other deDE objective rows.

DELETE FROM `quest_objectives_locale` WHERE `locale`='deDE' AND `ID` IN (8881202,8881203,8881204,9169700,9169701,468024,468023,466733,475072,475073,466998,467060,467061,479025,467567,469088,469212,471841,471934,9603100,9604400,9604500,9604600,9604700,9605000,9605500,9605600,9605800,9605900,472122,472272,472273,91500102,473136,473689,473690,473694,473697,473698,473701,473702,473705,473706,473835,473847,474663,474664,474665,474683,474684,474685,474740,474689,474690,474691,9701800,9707400,9719400,9720400,9720500,9790100,9790200,9790300,9790400,9790700,9790800,9791500,9791600,9791900,9792000,476525,9792200,476529,9792700,9792800,9792900,9793100,476547,9793300,9793400,9793800,9793900,9794000,9794100,9794200,9794300,9794400,9794900,9795100,9795200,476596,9795400,476601,476603,476605,476611,476620,476624,476626,476628,476630,476632,476634,476636,476662,476663,477266,91500104,91500103,479615,479617,479619,479620,479623,9847033);
INSERT INTO `quest_objectives_locale` (`ID`,`locale`,`QuestId`,`StorageIndex`,`Description`,`VerifiedBuild`) VALUES
(8881202,'deDE',88812,2,'Erster Kraftstein',0), -- First Power Stone | de.wowhead.com/forever/quest=88812, row 3, matched by same count and order (5/5, kill rows match NPC ids)
(8881203,'deDE',88812,3,'Zweiter Kraftstein',0), -- Second Power Stone | de.wowhead.com/forever/quest=88812, row 4, matched by same count and order (5/5, kill rows match NPC ids)
(8881204,'deDE',88812,4,'Dritter Kraftstein',0), -- Third Power Stone | de.wowhead.com/forever/quest=88812, row 5, matched by same count and order (5/5, kill rows match NPC ids)
(9169700,'deDE',91697,0,'Mit dem Ältesten Pinespeaker gesprochen',0), -- Elder Pinespeaker met | de.wowhead.com/forever/quest=91697, row 1, matched by NPC id
(9169701,'deDE',91697,1,'Mit der Ältesten Mistpaw gesprochen',0), -- Elder Mistpaw met | de.wowhead.com/forever/quest=91697, row 2, matched by NPC id
(468024,'deDE',92514,0,'Sprecht mit der Gastwirtin',0), -- Speak with the Innkeeper | derived from objective 333727 of quest 50740
(468023,'deDE',93461,0,'Sprecht mit der Gastwirtin',0), -- Speak with the Innkeeper | derived from objective 333727 of quest 50740
(466733,'deDE',93547,0,'Dornensamen in der Nähe des Gasthauses gepflanzt',0), -- Thorn seed planted near inn | de.wowhead.com/forever/quest=93547, row 1, matched by object id
(475072,'deDE',93547,1,'Dornensamen in der Nähe des Lagerturms gepflanzt',0), -- Thorn seed planted near storage tower | de.wowhead.com/forever/quest=93547, row 2, matched by object id
(475073,'deDE',93547,2,'Dornensamen in der Nähe der Baumgruppe gepflanzt',0), -- Thorn seed planted near group of trees | de.wowhead.com/forever/quest=93547, row 3, matched by object id
(466998,'deDE',93615,0,'Solstice gefunden',0), -- Solstice found | de.wowhead.com/forever/quest=93615, row 1, matched by NPC id
(467060,'deDE',93615,1,'Flüsterfell gefunden',0), -- Whisperfur found | de.wowhead.com/forever/quest=93615, row 2, matched by NPC id
(467061,'deDE',93615,2,'Brie gefunden',0), -- Brie found | de.wowhead.com/forever/quest=93615, row 3, matched by NPC id
(479025,'deDE',93739,1,'Sprecht mit Vol''jin',0), -- Speak with Vol'jin | derived from objective 397003 of quest 59805
(467567,'deDE',93836,3,'Sprecht mit Talaanis Shadowsong',0), -- Speak with Talaanis Shadowsong | derived from objective 468449 of quest 94369
(469088,'deDE',94727,0,'Twilight-Minenarbeiter überzeugt',0), -- Twilight miner convinced | de.wowhead.com/forever/quest=94727, row 1, matched by NPC id
(469212,'deDE',94829,0,'Andenken vergraben',0), -- Mementos buried | de.wowhead.com/forever/quest=94829, row 2, matched by object id
(471841,'deDE',95998,0,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473697), quest=96608 (objective 473705)
(471934,'deDE',95998,1,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473698), quest=96608 (objective 473706)
(9603100,'deDE',96031,0,'Erhöht Eure Lederverarbeitungsfertigkeit auf 20',0), -- Raise your leatherworking skill to 20 | de.wowhead.com/forever/quest=96031, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9604400,'deDE',96044,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | derived from objective 9790000 of quest 97900
(9604500,'deDE',96045,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | de.wowhead.com/forever/quest=96045, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9604600,'deDE',96046,0,'Erhöht Eure Bergbaufertigkeit auf 20',0), -- Raise your mining skill to 20 | derived from objective 9793500 of quest 97935 (3 objectives with this text, all the same)
(9604700,'deDE',96047,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | de.wowhead.com/forever/quest=96047, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9605000,'deDE',96050,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | de.wowhead.com/forever/quest=96050, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9605500,'deDE',96055,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | de.wowhead.com/forever/quest=96055, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9605600,'deDE',96056,0,'Erhöht Eure Kürschnerfertigkeit auf 20',0), -- Raise your skinning skill to 20 | derived from objective 9792400 of quest 97924 (2 objectives with this text, all the same)
(9605800,'deDE',96058,0,'Erhöht Eure Ingenieursfertigkeit auf 20',0), -- Raise your engineering skill to 20 | de.wowhead.com/forever/quest=96058, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9605900,'deDE',96059,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | de.wowhead.com/forever/quest=96059, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(472122,'deDE',96085,1,'Verunreinigung beseitigt',0), -- Contaminant eliminated | de.wowhead.com/forever/quest=96085, row 1, matched by NPC id
(472272,'deDE',96101,0,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473697), quest=96608 (objective 473705)
(472273,'deDE',96101,1,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473698), quest=96608 (objective 473706)
(91500102,'deDE',96204,0,'Bringt Lumina Windsinger in Sicherheit.',0), -- Escort Lumina Windsinger to safety | de.wowhead.com/forever/quest=96204, row 1, matched by single row
(473136,'deDE',96392,0,'Benutzt Farsens Fernsicht',0), -- Use Farsen's Far Sight | de.wowhead.com/forever/quest=96392, row 1, matched by NPC id
(473689,'deDE',96604,2,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473697), quest=96608 (objective 473705)
(473690,'deDE',96604,3,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473698), quest=96608 (objective 473706)
(473694,'deDE',96605,3,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473698), quest=96608 (objective 473706)
(473697,'deDE',96606,2,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | de.wowhead.com/forever/quest=96606, row 1, matched by same order; trailing row "Suche nach dem Jaegerlager" is page noise
(473698,'deDE',96606,3,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | de.wowhead.com/forever/quest=96606, row 2, matched by same order; trailing row "Suche nach dem Jaegerlager" is page noise
(473701,'deDE',96607,2,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473697), quest=96608 (objective 473705)
(473702,'deDE',96607,3,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | INFERRED (sister quest page): de.wowhead.com/forever quest=96606 (objective 473698), quest=96608 (objective 473706)
(473705,'deDE',96608,2,'Setzt Euch in die Nähe des Lagerfeuers',0), -- Sit near the campfire | de.wowhead.com/forever/quest=96608, row 1, matched by same order; trailing row "Suche nach dem Jaegerlager" is page noise
(473706,'deDE',96608,3,'Erhaltet den verbesserten Ruhebonus',0), -- Gain the Boosted Rest buff | de.wowhead.com/forever/quest=96608, row 2, matched by same order; trailing row "Suche nach dem Jaegerlager" is page noise
(473835,'deDE',96655,0,'Lasst Euch bei Koch Torka in Klingenhügel im Kochen ausbilden',0), -- Learn cooking from Cook Torka in Razor Hill | de.wowhead.com/forever/quest=96655, row 1, matched by first row; trailing noise row
(473847,'deDE',96661,0,'Lasst Euch bei Pyall Silentstride im Dorf der Bloodhoof im Kochen ausbilden',0), -- Learn cooking from Pyall Silentstride in Bloodhoof Village | de.wowhead.com/forever/quest=96661, row 1, matched by first row; trailing noise row
(474663,'deDE',96989,4,'Smaragdgrüner Reitraptor',0), -- Emerald Riding Raptor | de.wowhead.com/forever/quest=96989, row 1, matched by NPC id
(474664,'deDE',96989,5,'Türkisfarbener Reitraptor',0), -- Turquoise Riding Raptor | de.wowhead.com/forever/quest=96989, row 2, matched by NPC id
(474665,'deDE',96989,6,'Violetter Reitraptor',0), -- Violet Riding Raptor | de.wowhead.com/forever/quest=96989, row 3, matched by NPC id
(474683,'deDE',96996,4,'Himmelswindschreiter',0), -- Empyrean Galestrider | de.wowhead.com/forever/quest=96996, row 1, matched by NPC id
(474684,'deDE',96996,5,'Stürmischer Windschreiter',0), -- Stormy Galestrider | de.wowhead.com/forever/quest=96996, row 2, matched by NPC id
(474685,'deDE',96996,6,'Umbrabrauner Windschreiter',0), -- Umber Galestrider | de.wowhead.com/forever/quest=96996, row 3, matched by NPC id
(474740,'deDE',96997,0,'Schwarzes Skelettpferd',0), -- Black Skeletal Horse | de.wowhead.com/forever/quest=96997, row 4, matched by NPC id
(474689,'deDE',96997,4,'Rotes Skelettpferd',0), -- Red Skeletal Horse | de.wowhead.com/forever/quest=96997, row 1, matched by NPC id
(474690,'deDE',96997,5,'Braunes Skelettpferd',0), -- Brown Skeletal Horse | de.wowhead.com/forever/quest=96997, row 2, matched by NPC id
(474691,'deDE',96997,6,'Blaues Skelettpferd',0), -- Blue Skeletal Horse | de.wowhead.com/forever/quest=96997, row 3, matched by NPC id
(9701800,'deDE',97018,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0), -- Learn: Apprentice Riding | de.wowhead.com/forever/quest=97018, row 1, matched by single row
(9707400,'deDE',97074,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0), -- Learn: Apprentice Riding | de.wowhead.com/forever/quest=97074, row 1, matched by single row
(9719400,'deDE',97194,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0), -- Learn: Apprentice Riding | de.wowhead.com/forever/quest=97194, row 1, matched by single row
(9720400,'deDE',97204,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0), -- Learn: Apprentice Riding | de.wowhead.com/forever/quest=97204, row 1, matched by single row
(9720500,'deDE',97205,0,'Erlernt die Fähigkeit ''Unerfahrener Reiter''',0), -- Learn: Apprentice Riding | de.wowhead.com/forever/quest=97205, row 1, matched by single row
(9790100,'deDE',97901,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | de.wowhead.com/forever/quest=97901, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9790200,'deDE',97902,0,'Erhöht Eure Ingenieursfertigkeit auf 20',0), -- Raise your engineering skill to 20 | de.wowhead.com/forever/quest=97902, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9790300,'deDE',97903,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | de.wowhead.com/forever/quest=97903, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9790400,'deDE',97904,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | de.wowhead.com/forever/quest=97904, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9790700,'deDE',97907,0,'Erhöht Eure Bergbaufertigkeit auf 20',0), -- Raise your mining skill to 20 | de.wowhead.com/forever/quest=97907, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9790800,'deDE',97908,0,'Erhöht Eure Kürschnerfertigkeit auf 20',0), -- Raise your skinning skill to 20 | de.wowhead.com/forever/quest=97908, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9791500,'deDE',97915,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | de.wowhead.com/forever/quest=97915, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9791600,'deDE',97916,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | de.wowhead.com/forever/quest=97916, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9791900,'deDE',97919,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | de.wowhead.com/forever/quest=97919, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9792000,'deDE',97920,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | de.wowhead.com/forever/quest=97920, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476525,'deDE',97921,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | de.wowhead.com/forever/quest=97921, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9792200,'deDE',97922,0,'Erhöht Eure Lederverarbeitungsfertigkeit auf 20',0), -- Raise your leatherworking skill to 20 | de.wowhead.com/forever/quest=97922, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476529,'deDE',97923,0,'Erhöht Eure Bergbaufertigkeit auf 20',0), -- Raise your mining skill to 20 | derived from objective 9793500 of quest 97935 (3 objectives with this text, all the same)
(9792700,'deDE',97927,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | de.wowhead.com/forever/quest=97927, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9792800,'deDE',97928,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | de.wowhead.com/forever/quest=97928, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9792900,'deDE',97929,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | derived from objective 477268 of quest 98286 (2 objectives with this text, all the same)
(9793100,'deDE',97931,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | de.wowhead.com/forever/quest=97931, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476547,'deDE',97932,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | INFERRED (sister quest page): de.wowhead.com/forever quest=96050 (objective 9605000), quest=97904 (objective 9790400), quest=97920 (objective 9792000), quest=97943 (objective 9794300)
(9793300,'deDE',97933,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | de.wowhead.com/forever/quest=97933, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9793400,'deDE',97934,0,'Erhöht Eure Lederverarbeitungsfertigkeit auf 20',0), -- Raise your leatherworking skill to 20 | derived from objective 9790600 of quest 97906 (3 objectives with this text, all the same)
(9793800,'deDE',97938,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | de.wowhead.com/forever/quest=97938, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9793900,'deDE',97939,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | derived from objective 9790000 of quest 97900
(9794000,'deDE',97940,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | derived from objective 477268 of quest 98286 (2 objectives with this text, all the same)
(9794100,'deDE',97941,0,'Erhöht Eure Ingenieursfertigkeit auf 20',0), -- Raise your engineering skill to 20 | derived from objective 9791800 of quest 97918 (2 objectives with this text, all the same)
(9794200,'deDE',97942,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | de.wowhead.com/forever/quest=97942, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9794300,'deDE',97943,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | de.wowhead.com/forever/quest=97943, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9794400,'deDE',97944,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | de.wowhead.com/forever/quest=97944, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9794900,'deDE',97949,0,'Erhöht Eure Kürschnerfertigkeit auf 20',0), -- Raise your skinning skill to 20 | de.wowhead.com/forever/quest=97949, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9795100,'deDE',97951,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | de.wowhead.com/forever/quest=97951, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(9795200,'deDE',97952,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | de.wowhead.com/forever/quest=97952, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476596,'deDE',97953,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | derived from objective 477268 of quest 98286 (2 objectives with this text, all the same)
(9795400,'deDE',97954,0,'Erhöht Eure Ingenieursfertigkeit auf 20',0), -- Raise your engineering skill to 20 | de.wowhead.com/forever/quest=97954, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476601,'deDE',97955,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | INFERRED (sister quest page): de.wowhead.com/forever quest=96047 (objective 9604700), quest=97903 (objective 9790300), quest=97919 (objective 9791900), quest=97931 (objective 9793100), quest=97942 (objective 9794200)
(476603,'deDE',97956,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | INFERRED (sister quest page): de.wowhead.com/forever quest=96050 (objective 9605000), quest=97904 (objective 9790400), quest=97920 (objective 9792000), quest=97943 (objective 9794300)
(476605,'deDE',97957,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | derived from objective 9790500 of quest 97905
(476611,'deDE',97960,0,'Erhöht Eure Kürschnerfertigkeit auf 20',0), -- Raise your skinning skill to 20 | de.wowhead.com/forever/quest=97960, row 1, matched by first row; trailing row "Suche nach dem Jaegerlager" is page noise
(476620,'deDE',97963,1,'Erhöht Eure Alchimiefertigkeit auf 20',0), -- Raise your alchemy skill to 20 | derived from objective 9789900 of quest 97899
(476624,'deDE',97964,0,'Erhöht Eure Schmiedefertigkeit auf 20',0), -- Raise your blacksmithing skill to 20 | derived from objective 9790000 of quest 97900
(476626,'deDE',97965,0,'Erhöht Eure Erste-Hilfe-Fertigkeit auf 20',0), -- Raise your first aid skill to 20 | INFERRED (sister quest page): de.wowhead.com/forever quest=96047 (objective 9604700), quest=97903 (objective 9790300), quest=97919 (objective 9791900), quest=97931 (objective 9793100), quest=97942 (objective 9794200)
(476628,'deDE',97967,0,'Erhöht Eure Angelfertigkeit auf 20',0), -- Raise your fishing skill to 20 | INFERRED (sister quest page): de.wowhead.com/forever quest=96050 (objective 9605000), quest=97904 (objective 9790400), quest=97920 (objective 9792000), quest=97943 (objective 9794300)
(476630,'deDE',97968,0,'Erhöht Eure Kräuterkundefertigkeit auf 20',0), -- Raise your herbalism skill to 20 | derived from objective 9790500 of quest 97905
(476632,'deDE',97969,0,'Erhöht Eure Lederverarbeitungsfertigkeit auf 20',0), -- Raise your leatherworking skill to 20 | derived from objective 9790600 of quest 97906 (3 objectives with this text, all the same)
(476634,'deDE',97970,0,'Erhöht Eure Bergbaufertigkeit auf 20',0), -- Raise your mining skill to 20 | derived from objective 9793500 of quest 97935 (3 objectives with this text, all the same)
(476636,'deDE',97971,0,'Erhöht Eure Kürschnerfertigkeit auf 20',0), -- Raise your skinning skill to 20 | derived from objective 9792400 of quest 97924 (2 objectives with this text, all the same)
(476662,'deDE',97979,0,'Elunes Licht gewirkt',0), -- Use Light of Elune | de.wowhead.com/forever/quest=97979, row 1, matched by same count and order (2/2)
(476663,'deDE',97979,1,'Schattenhaftigkeit gewirkt',0), -- Use your Shadowmeld ability | de.wowhead.com/forever/quest=97979, row 2, matched by same count and order (2/2)
(477266,'deDE',98284,0,'Erhöht Eure Verzauberfertigkeit auf 20',0), -- Raise your enchanting skill to 20 | derived from objective 477268 of quest 98286 (2 objectives with this text, all the same)
(91500104,'deDE',98430,0,'Geleitet Perith Stormhoof aus dem Bleichmähnenfels.',0), -- Escort Perith Stormhoof out of Palemane Rock | de.wowhead.com/forever/quest=98430, row 1, matched by single row
(91500103,'deDE',99123,0,'Eskortiert Pal''juh aus der Kolkarklippe.',0), -- Escort Pal'juh out of Kolkar Crag. | de.wowhead.com/forever/quest=99123, row 1, matched by single row
(479615,'deDE',99201,1,'Erlernt: Geübtes Reiten',0), -- Learn: Journeyman Riding | de.wowhead.com/forever/quest=99201, row 1, matched by single row
(479617,'deDE',99202,1,'Erlernt: Geübtes Reiten',0), -- Learn: Journeyman Riding | INFERRED (sister quest page): de.wowhead.com/forever quest=99201 (objective 479615)
(479619,'deDE',99204,1,'Erlernt: Geübtes Reiten',0), -- Learn: Journeyman Riding | INFERRED (sister quest page): de.wowhead.com/forever quest=99201 (objective 479615)
(479620,'deDE',99205,1,'Erlernt: Geübtes Reiten',0), -- Learn: Journeyman Riding | INFERRED (sister quest page): de.wowhead.com/forever quest=99201 (objective 479615)
(479623,'deDE',99208,1,'Erlernt: Geübtes Reiten',0), -- Learn: Journeyman Riding | INFERRED (sister quest page): de.wowhead.com/forever quest=99201 (objective 479615)
(9847033,'deDE',99411,0,'Kyle gefüttert',0); -- Kyle Fed | de.wowhead.com/forever/quest=99411, row 1, matched by NPC id 277154 (extra item row 287505 is not one of our objectives)
