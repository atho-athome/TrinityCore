-- Character transfers between realms from the Forever launcher (bnetserver /bnetserver/launcher/transfers/).
-- Safe to run again.

-- Each worldserver mirrors the characters of its realm here (at start-up and every CharacterTransfer.IndexInterval seconds),
-- because the bnetserver cannot read the realms' character databases.
CREATE TABLE IF NOT EXISTS `battlenet_character_index` (
  `realm_id` INT UNSIGNED NOT NULL COMMENT 'realmlist.id',
  `guid` BIGINT UNSIGNED NOT NULL COMMENT 'characters.guid on that realm',
  `account_id` INT UNSIGNED NOT NULL COMMENT 'account.id (game account)',
  `name` VARCHAR(12) NOT NULL DEFAULT '',
  `race` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `class` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`realm_id`, `guid`),
  KEY `idx_account` (`account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Characters per realm (Forever launcher realm transfers)';

-- One row per transfer. The launcher adds it as pending; the source worldserver exports the character into `dump` and unlinks it
-- (exported), the target worldserver imports it (imported) or gives up (import_failed), and the source worldserver then deletes
-- its copy (done) or links it back to the account (failed). The dump stays as a backup.
CREATE TABLE IF NOT EXISTS `battlenet_character_transfers` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `battlenet_account_id` INT UNSIGNED NOT NULL COMMENT 'battlenet_accounts.id that asked for it',
  `account_id` INT UNSIGNED NOT NULL COMMENT 'account.id (game account), the same on both realms',
  `source_realm_id` INT UNSIGNED NOT NULL,
  `source_guid` BIGINT UNSIGNED NOT NULL,
  `target_realm_id` INT UNSIGNED NOT NULL,
  `target_guid` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `name` VARCHAR(12) NOT NULL DEFAULT '',
  `race` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `class` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `status` ENUM('pending','exporting','exported','imported','import_failed','done','failed','cancelled') NOT NULL DEFAULT 'pending',
  `error` VARCHAR(32) NOT NULL DEFAULT '' COMMENT 'why it failed, or rename when the name was taken on the target realm',
  `dump` MEDIUMTEXT NULL COMMENT 'PlayerDump of the character',
  `created` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time',
  `updated` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time',
  PRIMARY KEY (`id`),
  KEY `idx_account` (`battlenet_account_id`),
  KEY `idx_source` (`source_realm_id`, `status`),
  KEY `idx_target` (`target_realm_id`, `status`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Realm transfers (Forever launcher)';

-- Realms whose worldserver takes part (CharacterTransfer.Enable = 1); the launcher only offers these as source and target.
CREATE TABLE IF NOT EXISTS `battlenet_character_transfer_realms` (
  `realm_id` INT UNSIGNED NOT NULL COMMENT 'realmlist.id',
  `updated` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time of the last character index sync',
  PRIMARY KEY (`realm_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Realms that take part in launcher realm transfers';
