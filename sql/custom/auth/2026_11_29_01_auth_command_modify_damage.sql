-- .modify damage [percent] (cs_modify.cpp): the selected player (or the GM) deals percent of normal damage, 100 = normal.
-- 1008 = Command: modify damage (RBAC_PERM_COMMAND_MODIFY_DAMAGE), 196 = Role: Administrator Commands, like .damage and
-- .cheat god. Safe to run again.
INSERT IGNORE INTO `rbac_permissions` (`id`, `name`) VALUES (1008, 'Command: modify damage');
INSERT IGNORE INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES (196, 1008);
