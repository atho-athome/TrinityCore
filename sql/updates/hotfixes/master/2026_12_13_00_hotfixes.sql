--
-- Table structure for table `player_expected_stat`
--
DROP TABLE IF EXISTS `player_expected_stat`;
CREATE TABLE `player_expected_stat` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Level` int NOT NULL DEFAULT '0',
  `ClassID` int NOT NULL DEFAULT '0',
  `ContentSetID` int NOT NULL DEFAULT '0',
  `BaseMana` int NOT NULL DEFAULT '0',
  `HPPerStamina` int NOT NULL DEFAULT '0',
  `BaseItemLevel` int NOT NULL DEFAULT '0',
  `CritPerAgility` float NOT NULL DEFAULT '0',
  `SpellCritPerIntellect` float NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

ALTER TABLE `trait_system` ADD COLUMN `SpecializationID` int NOT NULL DEFAULT 0 AFTER `VariationType`;
