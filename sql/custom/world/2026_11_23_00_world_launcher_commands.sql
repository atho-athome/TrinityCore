-- .launcher help (cs_launcher.cpp): announcements for the Forever launcher. Safe to run again.
DELETE FROM `command` WHERE `name` IN ('launcher', 'launcher announce', 'launcher list', 'launcher remove');
INSERT INTO `command` (`name`, `help`) VALUES
('launcher', 'Syntax: .launcher $subcommand\r\n\r\nAnnouncements for the Forever launcher: type .launcher to see the list of possible subcommands or .help launcher $subcommand to see info on subcommands.'),
('launcher announce', 'Syntax: .launcher announce [$duration] $text\r\n\r\nPost an announcement to the Forever launcher (desktop notification and banner) and to everyone in game. $duration like 30m, 3h, 2d or 1d12h sets how long launchers show it; without it, 24 hours. It also ends when this realm starts again. At most 255 characters.'),
('launcher list', 'Syntax: .launcher list\r\n\r\nList the active launcher announcements with id, author, remaining time and text.'),
('launcher remove', 'Syntax: .launcher remove #id\r\n\r\nDelete the launcher announcement with that id (see .launcher list).');
