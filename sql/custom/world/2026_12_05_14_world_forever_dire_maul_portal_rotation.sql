-- Forever: the Dire Maul portals 21500023 (Dire Maul East) and 21500027 (Dire Maul exit 6) are turned 90 degrees, to be
-- perpendicular to where they were: orientation 0 becomes pi/2 (1.570796), with rotation2 = sin(pi/4) and rotation3 = cos(pi/4).
UPDATE `gameobject` SET `orientation` = 1.570796, `rotation2` = 0.707107, `rotation3` = 0.707107
WHERE `guid` IN (21500023, 21500027) AND `id` = 1100001 AND `orientation` = 0;
