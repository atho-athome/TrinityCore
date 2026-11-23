-- Announcements for the Forever launcher: GMs post them with .launcher announce (cs_launcher.cpp), the bnetserver serves the
-- active ones to launchers without sign-in (GET /bnetserver/launcher/announcements/). An announcement ends at its expiry or
-- when the realm whose worldserver posted it starts again, whichever comes first: most are about that restart. Safe to run again.
CREATE TABLE IF NOT EXISTS `battlenet_launcher_announcements` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `text` VARCHAR(255) NOT NULL COMMENT 'what the launcher shows',
  `author` VARCHAR(32) NOT NULL DEFAULT '' COMMENT 'character name of the GM, or Console',
  `realm_id` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'realmlist.id of the worldserver that posted it; its next start ends it',
  `created` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time it was posted',
  `expires` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix time it disappears, 0 = never',
  PRIMARY KEY (`id`),
  KEY `idx_expires` (`expires`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Forever launcher announcements';

-- .launcher announce / list / remove: 1005-1007 (RBAC_PERM_COMMAND_LAUNCHER_ANNOUNCE, _LIST, _REMOVE), linked to
-- 198 = Role: Moderator Commands like .announce (462).
INSERT IGNORE INTO `rbac_permissions` (`id`, `name`) VALUES
(1005, 'Command: launcher announce'),
(1006, 'Command: launcher list'),
(1007, 'Command: launcher remove');
INSERT IGNORE INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(198, 1005),
(198, 1006),
(198, 1007);
