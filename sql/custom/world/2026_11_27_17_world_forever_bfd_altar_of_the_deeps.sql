-- WoW Forever hotfix 2026-11-25: "the Altar of the Deeps in Blackfathom Deeps can be used again after 3 seconds and properly gives
-- the Blessing of Blackfathom".
-- Sources: foreverdb.net/article/wow-forever-hotfixes-november-25-2026 (ForeverDB, 2026-11-26); Data from ForeverDB.net, build
-- 1.60.1.71139. Client data 71139: the blessing is spell 8733, cast by the trap 94039 that both BFD buttons link (Data3).
-- Altar of the Deeps (103016) reset after 65536 ms (Data2 autoClose); the hotfix gives 3 seconds. Both buttons (also the Shrine of
-- Gelihast 103015, which keeps its reset time) get classic_go_blackfathom_blessing: this core's button Use does not fire the
-- linked trap (VMaNGOS and 3.3.5 do), so neither gave the blessing.
UPDATE `gameobject_template` SET `Data2`=3000, `ScriptName`='classic_go_blackfathom_blessing' WHERE `entry`=103016;
UPDATE `gameobject_template` SET `ScriptName`='classic_go_blackfathom_blessing' WHERE `entry`=103015;
