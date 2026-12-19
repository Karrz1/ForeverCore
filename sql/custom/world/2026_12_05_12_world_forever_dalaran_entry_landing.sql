-- Forever: the City of Dalaran entry landing (safe location 1104130, map 2959, the sewer side) was at (309.8, 384.0, 67.5),
-- which is wrong. The correct point in game is (373.670502, 519.839172, 42.114391) with orientation 4.200402 rad, stored here
-- in degrees as world_safe_locs.Facing (240.6653).
UPDATE `world_safe_locs` SET `LocX` = 373.670502, `LocY` = 519.839172, `LocZ` = 42.114391, `Facing` = 240.6653
WHERE `ID` = 1104130 AND `MapID` = 2959;
