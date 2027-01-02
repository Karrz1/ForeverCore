-- WoW Forever: more thorium veins and herbs in Mount Hyjal that live has and the realm did not (9 spots).
-- Reported by Fernando Cruz. Source: own sniffs of the live realm, build 71619. Own guid and pool block 92151000-92151099. Safe to run again.
-- Runs after 2026_12_30_21 and 2026_12_30_24. One node is up per spot, common to rare 90 to 10 (veins) and 97 to 3 (herbs), INFERRED.
DELETE FROM `pool_members` WHERE `type` IN (1,2) AND `spawnId` BETWEEN 92151000 AND 92151099;
DELETE FROM `pool_template` WHERE `entry` BETWEEN 92151000 AND 92151099;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 92151000 AND 92151099;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,
  `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
  `spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(92151000,176586,1,0,0,'0',0,0,0,-1,4877.766,-2860.419,1460.875,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151001,566786,1,0,0,'0',0,0,0,-1,4877.766,-2860.419,1460.875,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0),
(92151002,176586,1,0,0,'0',0,0,0,-1,4664.480,-2717.608,1161.392,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151003,566786,1,0,0,'0',0,0,0,-1,4664.480,-2717.608,1161.392,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0),
(92151004,175404,1,0,0,'0',0,0,0,-1,4652.394,-2750.585,1169.894,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,71619),
(92151005,566779,1,0,0,'0',0,0,0,-1,4652.394,-2750.585,1169.894,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,0),
(92151006,176586,1,0,0,'0',0,0,0,-1,5110.946,-2446.564,1440.338,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151007,566786,1,0,0,'0',0,0,0,-1,5110.946,-2446.564,1440.338,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0),
(92151008,176586,1,0,0,'0',0,0,0,-1,5114.452,-2247.111,1387.273,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151009,566786,1,0,0,'0',0,0,0,-1,5114.452,-2247.111,1387.273,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0),
(92151010,176586,1,0,0,'0',0,0,0,-1,5191.674,-1961.781,1375.375,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151011,566786,1,0,0,'0',0,0,0,-1,5191.674,-1961.781,1375.375,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0),
(92151012,175404,1,0,0,'0',0,0,0,-1,5156.740,-2293.858,1284.405,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,0),
(92151013,566779,1,0,0,'0',0,0,0,-1,5156.740,-2293.858,1284.405,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,71619),
(92151014,175404,1,0,0,'0',0,0,0,-1,5056.552,-2560.224,1439.532,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,71619),
(92151015,566779,1,0,0,'0',0,0,0,-1,5056.552,-2560.224,1439.532,0.55596,0.000000,0.000000,0.274412,0.961612,300,100,1,0),
(92151016,176584,1,0,0,'0',0,0,0,-1,5420.284,-3254.108,1607.091,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,71619),
(92151017,566788,1,0,0,'0',0,0,0,-1,5420.284,-3254.108,1607.091,0.00000,0.000000,0.000000,0.000000,1.000000,300,100,1,0);
INSERT INTO `pool_template` (`entry`,`max_limit`,`description`) VALUES
(92151000,1,'Mountain Silversage in Mount Hyjal - sniffed spot 1 of 2026-12-30'),
(92151001,1,'Mountain Silversage in Mount Hyjal - sniffed spot 2 of 2026-12-30'),
(92151002,1,'Thorium in Mount Hyjal - sniffed spot 1 of 2026-12-30'),
(92151003,1,'Mountain Silversage in Mount Hyjal - sniffed spot 3 of 2026-12-30'),
(92151004,1,'Mountain Silversage in Mount Hyjal - sniffed spot 4 of 2026-12-30'),
(92151005,1,'Mountain Silversage in Mount Hyjal - sniffed spot 5 of 2026-12-30'),
(92151006,1,'Thorium in Mount Hyjal - sniffed spot 2 of 2026-12-30'),
(92151007,1,'Thorium in Mount Hyjal - sniffed spot 3 of 2026-12-30'),
(92151008,1,'Dreamfoil in Mount Hyjal - sniffed spot 1 of 2026-12-30');
INSERT INTO `pool_members` (`type`,`spawnId`,`poolSpawnId`,`chance`,`description`) VALUES
(1,92151000,92151000,97,'Mountain Silversage in Mount Hyjal'),
(1,92151001,92151000,3,'Demonsage in Mount Hyjal'),
(1,92151002,92151001,97,'Mountain Silversage in Mount Hyjal'),
(1,92151003,92151001,3,'Demonsage in Mount Hyjal'),
(1,92151004,92151002,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92151005,92151002,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92151006,92151003,97,'Mountain Silversage in Mount Hyjal'),
(1,92151007,92151003,3,'Demonsage in Mount Hyjal'),
(1,92151008,92151004,97,'Mountain Silversage in Mount Hyjal'),
(1,92151009,92151004,3,'Demonsage in Mount Hyjal'),
(1,92151010,92151005,97,'Mountain Silversage in Mount Hyjal'),
(1,92151011,92151005,3,'Demonsage in Mount Hyjal'),
(1,92151012,92151006,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92151013,92151006,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92151014,92151007,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92151015,92151007,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92151016,92151008,97,'Dreamfoil in Mount Hyjal'),
(1,92151017,92151008,3,'Marefoil in Mount Hyjal'),
(2,92151000,48202003,0,'Mountain Silversage in Mount Hyjal - sniffed spot 1 of 2026-12-30'),
(2,92151001,48202003,0,'Mountain Silversage in Mount Hyjal - sniffed spot 2 of 2026-12-30'),
(2,92151002,48202001,0,'Thorium in Mount Hyjal - sniffed spot 1 of 2026-12-30'),
(2,92151003,48202003,0,'Mountain Silversage in Mount Hyjal - sniffed spot 3 of 2026-12-30'),
(2,92151004,48202003,0,'Mountain Silversage in Mount Hyjal - sniffed spot 4 of 2026-12-30'),
(2,92151005,48202003,0,'Mountain Silversage in Mount Hyjal - sniffed spot 5 of 2026-12-30'),
(2,92151006,48202001,0,'Thorium in Mount Hyjal - sniffed spot 2 of 2026-12-30'),
(2,92151007,48202001,0,'Thorium in Mount Hyjal - sniffed spot 3 of 2026-12-30'),
(2,92151008,48202002,0,'Dreamfoil in Mount Hyjal - sniffed spot 1 of 2026-12-30');
-- The share of spots that is up at a time stays the same (INFERRED).
UPDATE `pool_template` SET `max_limit`=14 WHERE `entry`=48202001;
UPDATE `pool_template` SET `max_limit`=9 WHERE `entry`=48202002;
UPDATE `pool_template` SET `max_limit`=13 WHERE `entry`=48202003;
