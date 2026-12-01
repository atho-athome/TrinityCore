INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1119, 'ADMIN_SERVER_DIAGNOSTICS')
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`);

INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(1194, 1119)
ON DUPLICATE KEY UPDATE `linkedId` = VALUES(`linkedId`);
