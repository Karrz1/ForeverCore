-- Forever: blue portals (displayId 672, template 1100001) at the entrance and exit triggers that have no visual:
--   Blackmaw Hold entrance (custom area trigger spawn 36, map 1, Azshara furbolg tunnel),
--   Alcaz Prison entrance (custom area trigger spawn 34, map 1, Alcaz Island, orientation 2.3603),
--   Krol'dok Stronghold entrance (custom area trigger spawn 32, map 0) and exit (spawn 33, map 3039).
-- Positions are the trigger centres, Z is the trigger Z. Orientation is the trigger orientation.
-- The Krol'dok triggers are INFERRED spots in the database (see the comments of spawns 32 and 33).
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(21500033, 1100001, 1, 4555.4, -5057.1, 164, 0, 0, 0, 0, 1, 0, 255, 1),
(21500034, 1100001, 1, -2531.7, -4925.8, 22.7, 2.3603, 0, 0, 0.924663, 0.380786, 0, 255, 1),
(21500035, 1100001, 0, -7669.7, -3710.4, 157.5, 0, 0, 0, 0, 1, 0, 255, 1),
(21500036, 1100001, 3039, -7669.7, -3710.4, 157.5, 0, 0, 0, 0, 1, 0, 255, 1);

-- Instance difficulty: the Krol'dok exit portal (map 3039) loads only with the instance difficulty, as spawn 33 does.
UPDATE `gameobject` SET `spawnDifficulties` = '1,201' WHERE `guid` = 21500036 AND `spawnDifficulties` = '0';
