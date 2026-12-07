INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1121, 'ADMIN_WORLD_SPAWN_PERSISTENT')
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`);

INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(1193, 1121)
ON DUPLICATE KEY UPDATE `linkedId` = VALUES(`linkedId`);
