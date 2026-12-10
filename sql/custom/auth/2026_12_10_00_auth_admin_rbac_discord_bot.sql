-- Admin panel (TrinityAdmin issue #56): role 1196 for the Discord bot's panel API token (contrib/discord_bot), self-written.
-- Links only what the bot uses: 1102 ADMIN_SERVER_VIEW (player counts), 1112 ADMIN_COMMAND_RAW (console),
-- 208 RBAC_PERM_COMMAND_BNET_ACCOUNT_CREATE (/register) and 1009 RBAC_PERM_COMMAND_DISCORD_SAY (.discord say).
-- .discord say has its own permission 1009 so the token cannot run .announce (462). Linked into no other role: the
-- worldserver console has every permission. Compared with the admin roles 1190-1195 in 2026_11_29_00_auth_admin_rbac.sql
-- and the permission ids in RBAC.h; not linked into 1195. Safe to run again (links of 1196 are deleted and inserted).
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1009, 'Command: discord say'),
(1196, 'Role: Admin Discord Bot')
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`);

DELETE FROM `rbac_linked_permissions` WHERE `id` = 1196;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(1196, 1102),
(1196, 1112),
(1196, 208),
(1196, 1009);
