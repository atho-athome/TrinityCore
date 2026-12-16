-- WoW Forever client 1.60.1.71427 (Battle.net update seen 15 December 2026, EU client on 71427 by 20:02 UTC, live hotfix cache on 71427 from 23:03 UTC, buildConfig 8ef14882).
-- Its 1136 DB2 files have the same layouts as 71309 and match DB2Metadata.h (layout hash and field count of every table the server
-- loads), no table added or removed.
-- Realm 70 stays on gamebuild 70707. A 71427 client sees and joins it when bnetserver.conf and worldserver.conf have 71427 in
-- Realm.AlsoAcceptBuilds (the repack's start script writes it from repack\client-builds.txt); this row lets bnetserver and worldserver
-- accept that client. 71427 clients get the 70790 numbering (Classic.Build70790.FirstBuild = 70790 covers every later build) until a
-- 71427 change is known.
-- No auth key is known for 71427: keep Network.SkipBuildAuthKeyCheck = 1 in worldserver.conf.
-- Every older build stays accepted. bnetserver and worldserver read build_info only at startup: restart both once after this update.
-- Safe to run again.
DELETE FROM `build_info` WHERE `build`=71427;
INSERT INTO `build_info` (`build`,`majorVersion`,`minorVersion`,`bugfixVersion`,`hotfixVersion`) VALUES
(71427,1,60,1,NULL);
