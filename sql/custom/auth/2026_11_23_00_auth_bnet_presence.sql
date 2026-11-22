-- Where Battle.net accounts are online, for the Forever launcher's friends list (bnetserver /bnetserver/launcher/friends/).
-- Each worldserver keeps one row per account that has a character in world on it (realm_id = realmlist.id) and drops its rows at
-- start-up; realm_id 0 is the launcher itself, refreshed while its friends list is open. Safe to run again.
CREATE TABLE IF NOT EXISTS `battlenet_presence` (
  `account_id` INT UNSIGNED NOT NULL COMMENT 'battlenet_accounts.id',
  `realm_id` INT UNSIGNED NOT NULL COMMENT 'realmlist.id, 0 = launcher',
  `realm_name` VARCHAR(100) NOT NULL DEFAULT '',
  `character_name` VARCHAR(64) NOT NULL DEFAULT '',
  `race` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `class` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `zone` VARCHAR(100) NOT NULL DEFAULT '',
  `status` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 online, 1 away, 2 busy, 3 appears offline',
  `updated` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time',
  PRIMARY KEY (`account_id`, `realm_id`),
  KEY `idx_realm` (`realm_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Online Battle.net accounts (Forever launcher friends list)';
