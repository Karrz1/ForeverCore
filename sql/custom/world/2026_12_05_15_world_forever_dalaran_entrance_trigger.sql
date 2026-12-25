-- Forever: City of Dalaran entrance. The Sewer Grate (map 0) has no trigger that leads inside, so the entrance does not work.
-- Adds a server-side custom trigger on map 0 at the point given in game: a flat disc (vertical cylinder of radius 4 and height 2,
-- from Z - 1 to Z + 1). Orientation is 0: a disc is symmetric around Z, so it has no effect.
-- It teleports to safe location 1104130 (the City of Dalaran sewer landing, map 2959).

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(333, 1, 0, 0, 0, 0);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `AnimKitId`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `VerifiedBuild`) VALUES
(333, 1, 333, 1, 0, -1, 0, 4, 4, 4, 2, 2, -1, -1, 0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(333, 1, 2, 1104130, 5);

INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(43, 333, 1, 0, '0', 377.046295, 524.977600, 42.118912, 0, 1, 0, 0, '', 'City of Dalaran - sewer entrance (Sewer Grate) to the sewer landing 1104130, flat trigger at the gps point in game', 0);
