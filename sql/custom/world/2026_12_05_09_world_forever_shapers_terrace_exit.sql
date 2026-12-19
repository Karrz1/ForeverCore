-- Forever: The Shaper's Terrace exit (spawn 39, map 3001, create properties 329, template action teleport 1104129).
-- It was a sphere of radius 4 at (-5800, -1280, -6.7), not on the trigger. Moves it to the point given in game and makes it a flat
-- disc: a vertical cylinder of radius 4 and height 2, from Z - 1 to Z + 1 (ShapeData4 = -1 is the Z offset). Orientation is 0: a disc
-- is symmetric around Z, so it has no effect. Create properties 329 is used only by this spawn.
UPDATE `areatrigger` SET `PosX` = -5924.118652, `PosY` = -970.060913, `PosZ` = 63.259998, `Orientation` = 0
WHERE `SpawnId` = 39 AND `MapId` = 3001 AND `AreaTriggerCreatePropertiesId` = 329;

UPDATE `areatrigger_create_properties` SET `Shape` = 4, `ShapeData0` = 4, `ShapeData1` = 4, `ShapeData2` = 2, `ShapeData3` = 2, `ShapeData4` = -1, `ShapeData5` = -1
WHERE `Id` = 329 AND `IsCustom` = 1;
