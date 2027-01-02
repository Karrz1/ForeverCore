-- Forever: Stratholme front exits. Teleports 6210 (Front Right Exit, lands at 3392.41, -3406.85, 142.25 on map 0) and
-- 6211 (Front Left Exit, lands at 3393.17, -3352.15, 142.25 on map 0) have no trigger, so the front exits do not work.
-- Adds server-side custom triggers on map 329 at the points given in game:
--   right exit (6210): 3392.518066, -3396.645264, 143.083344
--   left exit (6211):  3392.913086, -3362.071533, 142.802948
-- Each trigger is a flat disc: a vertical cylinder of radius 4 and height 2, from Z - 1 to Z + 1 (ShapeData4 = -1 is the
-- Z offset, ShapeData2 = 2 is the height). Orientation is 0: a disc is symmetric around Z, so it has no effect.
-- Each one teleports to the landing of 6210 and 6211 in areatrigger_teleport (world_safe_locs 3962 and 3963).

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(330, 1, 0, 0, 0, 0),
(331, 1, 0, 0, 0, 0);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `AnimKitId`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `VerifiedBuild`) VALUES
(330, 1, 330, 1, 0, -1, 0, 4, 4, 4, 2, 2, -1, -1, 0),
(331, 1, 331, 1, 0, -1, 0, 4, 4, 4, 2, 2, -1, -1, 0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(330, 1, 2, 3962, 5),
(331, 1, 2, 3963, 5);

INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(40, 330, 1, 329, '1,201', 3392.518066, -3396.645264, 143.083344, 0, 1, 0, 0, '', 'Stratholme - front right exit (6210), flat trigger at the gps point in game', 0),
(41, 331, 1, 329, '1,201', 3392.913086, -3362.071533, 142.802948, 0, 1, 0, 0, '', 'Stratholme - front left exit (6211), flat trigger at the gps point in game', 0);
