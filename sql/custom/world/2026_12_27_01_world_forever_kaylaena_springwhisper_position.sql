-- Kaylaena Springwhisper 249235 (Cenarion Circle engineering trainer, Mount Hyjal) stood on the ground under the ramp instead of on
-- top of it, inside her workshop (Discord bug report by TheOlz, 2026-12-26).
-- Her spawn (guid 24923500) came from the restore import (2026_11_05_99) at 4883.01, -3013.61, 1190.11, the ground height below
-- the ramp. 2026_12_13_72 already noted that a live capture saw her 5.8 yd away from this spot.
-- Source: on the live server (client 1.60.x build 71619) a player standing at her spot in the workshop got X 4888, Y -3010.5 from
-- /run print(UnitPosition("player")), with screenshots of her there. That command gives no height: Z 1196.33 is the workshop floor
-- at that X/Y, read with .gps (FloorZ) on a local ForeverCore server, not taken from live. Her facing stays as it is.
-- Safe to run more than once.
UPDATE `creature` SET `position_x` = 4888, `position_y` = -3010.5, `position_z` = 1196.33
WHERE `guid` = 24923500 AND `id` = 249235;
