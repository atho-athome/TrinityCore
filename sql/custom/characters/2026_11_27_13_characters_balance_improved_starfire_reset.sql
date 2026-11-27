-- Blizzard, Balance talent adjustments 25 November 2026: "Improved Starfire reduced to 2 points (was 5 points) ... Druids with 3 or more
-- points spent in this talent will have all their talent points reset and unspent."
-- Improved Starfire is trait node 104933 of the druid tree. Only the talent configs (combat trait configs) with 3 or
-- more ranks in it are reset:
--  * the config the druid logs in with (spec group 0: flagged ActiveForSpec, spec group 1 = characters.activeTalentGroup 1: flagged
--    SecondarySpec, Player::_LoadTraits) gets AT_LOGIN_RESET_TALENTS (0x4): at the next login Player::ResetTalents clears it the
--    normal way (spells of the talents removed, trainer ranks of talent spells disabled, points unspent, the player is told).
--  * the other config (dual spec) loses its bought ranks here; the talents of a config that is not active are not learned, and a
--    spec switch applies the emptied config the normal way.
-- Run it with the world server stopped (an online character saves its configs over it). Running it again changes nothing for a config
-- already reset; a druid who buys 3 or more ranks again after the reset would be reset again by another run.
DROP TEMPORARY TABLE IF EXISTS `tmp_improved_starfire_reset`;
CREATE TEMPORARY TABLE `tmp_improved_starfire_reset` (
  `guid` bigint unsigned NOT NULL,
  `traitConfigId` int NOT NULL,
  `isActive` tinyint NOT NULL,
  PRIMARY KEY (`guid`, `traitConfigId`)
)
SELECT DISTINCT `te`.`guid`, `te`.`traitConfigId`,
    IF(`tc`.`chrSpecializationId` = `c`.`primarySpecialization` AND (
        (`c`.`activeTalentGroup` = 1 AND (`tc`.`combatConfigFlags` & 8) <> 0)
        OR ((`tc`.`combatConfigFlags` & 1) <> 0 AND NOT (`c`.`activeTalentGroup` = 1 AND EXISTS (
            SELECT 1 FROM `character_trait_config` `sec` WHERE `sec`.`guid` = `c`.`guid` AND `sec`.`type` = 1
            AND `sec`.`chrSpecializationId` = `c`.`primarySpecialization` AND (`sec`.`combatConfigFlags` & 8) <> 0)))), 1, 0) AS `isActive`
FROM `character_trait_entry` `te`
JOIN `character_trait_config` `tc` ON `tc`.`guid` = `te`.`guid` AND `tc`.`traitConfigId` = `te`.`traitConfigId` AND `tc`.`type` = 1
JOIN `characters` `c` ON `c`.`guid` = `te`.`guid` AND `c`.`class` = 11
WHERE `te`.`traitNodeId` = 104933 AND `te`.`rank` >= 3;

UPDATE `characters` `c`
JOIN (SELECT DISTINCT `guid` FROM `tmp_improved_starfire_reset` WHERE `isActive` = 1) `r` ON `r`.`guid` = `c`.`guid`
SET `c`.`at_login` = `c`.`at_login` | 4;

DELETE `te` FROM `character_trait_entry` `te`
JOIN `tmp_improved_starfire_reset` `r` ON `r`.`guid` = `te`.`guid` AND `r`.`traitConfigId` = `te`.`traitConfigId` AND `r`.`isActive` = 0
WHERE `te`.`rank` > 0;

DROP TEMPORARY TABLE `tmp_improved_starfire_reset`;
