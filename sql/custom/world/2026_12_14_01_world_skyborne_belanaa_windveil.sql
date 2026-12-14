-- Belanaa Windveil (entry 276170) - High Order Cloth Quartermaster
-- Spawn added to the world database so everyone installing the patches gets her.
-- Coordinates from the live realm; map 0 (Eastern Kingdoms / Alterac Mountains area).
--
-- Safe to run twice: INSERT IGNORE skips if the guid already exists.

INSERT IGNORE INTO `creature` (
    `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`,
    `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`,
    `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`,
    `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`,
    `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`,
    `StringId`, `VerifiedBuild`
) VALUES (
    987603441, 276170, 0, 0, 0, 0, 0,
    0, 0, -1, 0, 0,
    421.584, 458.152, 110.746, 5.4066, 300,
    0, 0, 100, 0,
    100, NULL, NULL, NULL, '',
    NULL, 0
);
