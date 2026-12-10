INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1196, 'Role: Admin Discord Bot')
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`);

DELETE FROM `rbac_linked_permissions` WHERE `id` = 1196;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(1196, 1102),
(1196, 1112),
(1196, 208),
(1196, 462);
