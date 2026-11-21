-- Upstream TrinityCore (sql/updates/auth/master/2026_10_23_00_auth.sql, "Updated allowed build to 12.1.5.70575") gives build 70575 to the
-- retail client 12.1.5.70575: build_info (70575,12,1,5) and seven retail build_auth_key rows. 70575 is also the WoW Forever client
-- 1.60.1.70575 (2026_10_24_00_auth_classic_70575.sql). On a database that already had the Forever file, the upstream file runs after it
-- and the Classic row would become 12.1.5; with a key row for the client's variant the world server checks the digest against the retail
-- key and refuses the Classic client. This file runs after every upstream auth update and puts the Forever state back: the 1.60.1 row
-- and no auth key (Network.SkipBuildAuthKeyCheck = 1, as for every Forever build). Realms are not touched: the upstream gamebuild
-- updates only match retail builds (69933, 70391, 70448, 70529, 70575, 70688, 70783) and no Forever realm sits on 70575.
-- bnetserver and worldserver read build_info only at startup. Safe to run again.
DELETE FROM `build_auth_key` WHERE `build`=70575;
DELETE FROM `build_info` WHERE `build`=70575;
INSERT INTO `build_info` (`build`,`majorVersion`,`minorVersion`,`bugfixVersion`,`hotfixVersion`) VALUES
(70575,1,60,1,NULL);
