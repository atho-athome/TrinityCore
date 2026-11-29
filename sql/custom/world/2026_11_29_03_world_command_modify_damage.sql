-- .modify damage help (cs_modify.cpp). Safe to run again.
DELETE FROM `command` WHERE `name` = 'modify damage';
INSERT INTO `command` (`name`, `help`) VALUES
('modify damage', 'Syntax: .modify damage [percent]\r\n\r\nThe selected player (or you) deals percent of normal damage: 100 = normal, 200 = double, 1000 = ten times, 0 = none (0-100000). Melee, ranged, spells and periodic damage; healing and pets are unchanged. Without percent it shows the current value. Not saved: it resets to 100 at logout.');
