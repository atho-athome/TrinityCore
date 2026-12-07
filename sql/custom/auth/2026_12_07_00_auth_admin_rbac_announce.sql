INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1120, 'ADMIN_ANNOUNCE')
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`);

INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(1191, 1120)
ON DUPLICATE KEY UPDATE `linkedId` = VALUES(`linkedId`);
