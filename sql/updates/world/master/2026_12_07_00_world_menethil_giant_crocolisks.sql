-- Wetlands: restores the missing Menethil lake cluster of Giant Wetlands
-- Crocolisks (entry 2089) for quest 471 "Apprentice's Duties".
--
-- The base world data has only the 13 northern Sundown Marsh/Saltspray Glen
-- spawns of entry 2089. Contemporary Wowhead comments on quest 471 describe a
-- second cluster in the lake east/southeast of Menethil Harbour ("kill them in
-- the Lake as soon as u go out of Menethil Bay... at the South end at 16,58";
-- "a bunch of these in the protected bay East of Menethil"), and Questie's
-- Classic Era NPC corrections carry six pins there (map coordinates
-- 16.6-18.7, 57.8-61.6). Those six spawns are absent here while ordinary
-- Wetlands Crocolisks occupy the same water.
--
-- X/Y are the Questie map pins converted to world coordinates; Z is the
-- terrain height at each point (the points are underwater, as expected for
-- crocolisks in this lake). Orientation 0 and the depth within the water
-- column are inferred; all other fields mirror the existing Giant Wetlands
-- Crocolisk rows. VerifiedBuild 0: reconstructed positions, not a capture.
-- Safe to run again: the rows are deleted before they are inserted.

SET @CGUID := 3000200; -- 6

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+5;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID+0, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3793.85, -1085.07, -28.03, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(@CGUID+1, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3740.88, -1107.38, -42.82, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(@CGUID+2, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3815.65, -1164.80, -14.07, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(@CGUID+3, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3780.61, -1145.80, -29.16, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(@CGUID+4, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3821.16, -1121.42, -12.40, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(@CGUID+5, 2089, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3845.72, -1077.22,  -5.27, 0, 300, 10, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0);

-- Same outdoor-combat spawn group the existing crocolisks in this lake use.
DELETE FROM `spawn_group` WHERE `groupId` = 901036 AND `spawnType` = 0 AND `spawnId` BETWEEN @CGUID+0 AND @CGUID+5;
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(901036, 0, @CGUID+0),
(901036, 0, @CGUID+1),
(901036, 0, @CGUID+2),
(901036, 0, @CGUID+3),
(901036, 0, @CGUID+4),
(901036, 0, @CGUID+5);
