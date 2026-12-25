-- Forever: the Stratholme main gate entrance triggers 2216 and 2217 (map 0) teleport to safe locations 1102216 and 1102217 (map 329).
-- Those arrival points sat inside the front exit discs of 6210 and 6211 (radius 4), so the player was sent back out. They move along
-- Y, outside the discs: 1102216 (right, next to 6210) to Y -3391.77 and 1102217 (left, next to 6211) to Y -3366.78. X, Z and the facing do not change.
UPDATE `world_safe_locs` SET `LocY` = -3391.77 WHERE `ID` = 1102216 AND `MapID` = 329 AND ABS(`LocY` + 3395.03) < 0.01;
UPDATE `world_safe_locs` SET `LocY` = -3366.78 WHERE `ID` = 1102217 AND `MapID` = 329 AND ABS(`LocY` + 3364.44) < 0.01;
