-- Forever: City of Dalaran sewer exit. The sewers (map 2959) have no trigger that leads out, so the exit does not work.
-- Adds a server-side custom trigger on map 2959 at the point given in game: a flat disc (vertical cylinder of radius 4 and
-- height 2, from Z - 1 to Z + 1). Orientation is 0: a disc is symmetric around Z, so it has no effect.
-- It teleports to safe location 1104131 (the Sewer Grate in Alterac, map 0).

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(332, 1, 0, 0, 0, 0);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `AnimKitId`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `VerifiedBuild`) VALUES
(332, 1, 332, 1, 0, -1, 0, 4, 4, 4, 2, 2, -1, -1, 0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(332, 1, 2, 1104131, 5);

INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(42, 332, 1, 2959, '1,201', 376.937408, 524.673157, 42.086868, 0, 1, 0, 0, '', 'City of Dalaran - sewer exit to the Sewer Grate (1104131), flat trigger at the gps point in game', 0);
