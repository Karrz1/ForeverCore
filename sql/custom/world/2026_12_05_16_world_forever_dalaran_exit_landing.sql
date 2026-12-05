-- Forever: the City of Dalaran sewer exit (trigger 332 teleports to safe location 1104131) landed on the Sewer Grate itself.
-- It now lands at (382.756958, 530.924194, 42.094795) on map 0, orientation 0.846501 rad (stored in degrees as world_safe_locs.Facing).
UPDATE `world_safe_locs` SET `LocX` = 382.756958, `LocY` = 530.924194, `LocZ` = 42.094795, `Facing` = 48.5009
WHERE `ID` = 1104131 AND `MapID` = 0;
