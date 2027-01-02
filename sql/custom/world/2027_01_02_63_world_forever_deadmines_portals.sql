-- The Deadmines: the Instance Portal 620182 at both exits, seen from inside. Live has one at the entrance and one at the back exit.
-- Map 36 had none.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT).
-- Safe to run again.
DELETE FROM `gameobject` WHERE `guid` IN (927530111,927530112) AND `id` = 620182;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,
`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(927530111,620182,36,'1',-14.328,-389.073,63.316,4.5831,-0.751322,0.659936,120,255,1,71619),
(927530112,620182,36,'1',-109.330,-1004.012,34.693,1.2217,0.573576,0.819152,120,255,1,71619);
