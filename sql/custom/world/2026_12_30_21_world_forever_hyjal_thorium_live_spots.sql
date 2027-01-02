-- WoW Forever: seven thorium spots in Mount Hyjal that live has and the realm did not.
-- Reported by Fernando Cruz. Source: own sniffs of the live realm, build 71619 (six showed a Rich Thorium Vein 175404, one a
-- Heavy Thorium Vein 566779). As at the realm's other 49 Hyjal spots, one of the two veins is up at a time; that both can
-- come up at each of these spots, 90 to 10 as at the others, is INFERRED. Own guid and pool block 92150100-92150149. Safe to run again.
DELETE FROM `pool_members` WHERE `type` IN (1,2) AND `spawnId` BETWEEN 92150100 AND 92150149;
DELETE FROM `pool_template` WHERE `entry` BETWEEN 92150100 AND 92150149;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 92150100 AND 92150149;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,
  `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
  `spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(92150100,175404,1,0,0,'0',0,0,0,-1,4664.785,-1586.396,1328.591,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150101,566779,1,0,0,'0',0,0,0,-1,4664.785,-1586.396,1328.591,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150102,175404,1,0,0,'0',0,0,0,-1,4744.226,-2640.120,1177.104,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150103,566779,1,0,0,'0',0,0,0,-1,4744.226,-2640.120,1177.104,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150104,175404,1,0,0,'0',0,0,0,-1,4781.851,-1839.278,1281.420,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150105,566779,1,0,0,'0',0,0,0,-1,4781.851,-1839.278,1281.420,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150106,175404,1,0,0,'0',0,0,0,-1,4911.300,-2480.580,1446.891,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150107,566779,1,0,0,'0',0,0,0,-1,4911.300,-2480.580,1446.891,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150108,175404,1,0,0,'0',0,0,0,-1,5032.373,-2662.997,1439.486,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150109,566779,1,0,0,'0',0,0,0,-1,5032.373,-2662.997,1439.486,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150110,175404,1,0,0,'0',0,0,0,-1,5264.314,-2244.372,1285.767,0.55596,0,0,0.274412,0.961612,600,100,1,71619),
(92150111,566779,1,0,0,'0',0,0,0,-1,5264.314,-2244.372,1285.767,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150112,175404,1,0,0,'0',0,0,0,-1,5300.458,-3179.776,1629.301,0.55596,0,0,0.274412,0.961612,600,100,1,0),
(92150113,566779,1,0,0,'0',0,0,0,-1,5300.458,-3179.776,1629.301,0.55596,0,0,0.274412,0.961612,600,100,1,71619);
INSERT INTO `pool_template` (`entry`,`max_limit`,`description`) VALUES
(92150100,1,'Thorium in Mount Hyjal - sniffed spot 1'),
(92150101,1,'Thorium in Mount Hyjal - sniffed spot 2'),
(92150102,1,'Thorium in Mount Hyjal - sniffed spot 3'),
(92150103,1,'Thorium in Mount Hyjal - sniffed spot 4'),
(92150104,1,'Thorium in Mount Hyjal - sniffed spot 5'),
(92150105,1,'Thorium in Mount Hyjal - sniffed spot 6'),
(92150106,1,'Thorium in Mount Hyjal - sniffed spot 7');
INSERT INTO `pool_members` (`type`,`spawnId`,`poolSpawnId`,`chance`,`description`) VALUES
(1,92150100,92150100,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150101,92150100,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150102,92150101,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150103,92150101,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150104,92150102,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150105,92150102,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150106,92150103,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150107,92150103,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150108,92150104,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150109,92150104,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150110,92150105,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150111,92150105,10,'Heavy Thorium Vein in Mount Hyjal'),
(1,92150112,92150106,90,'Rich Thorium Vein in Mount Hyjal'),
(1,92150113,92150106,10,'Heavy Thorium Vein in Mount Hyjal');
-- The spots join the zone's thorium pool 48202001, which decides how many are up at a time: 12 of 49 before, 14 of 56 now
-- (same share, INFERRED). `type`=2 is a pool inside a pool.
INSERT INTO `pool_members` (`type`,`spawnId`,`poolSpawnId`,`chance`,`description`) VALUES
(2,92150100,48202001,0,'Thorium in Mount Hyjal - sniffed spot 1'),
(2,92150101,48202001,0,'Thorium in Mount Hyjal - sniffed spot 2'),
(2,92150102,48202001,0,'Thorium in Mount Hyjal - sniffed spot 3'),
(2,92150103,48202001,0,'Thorium in Mount Hyjal - sniffed spot 4'),
(2,92150104,48202001,0,'Thorium in Mount Hyjal - sniffed spot 5'),
(2,92150105,48202001,0,'Thorium in Mount Hyjal - sniffed spot 6'),
(2,92150106,48202001,0,'Thorium in Mount Hyjal - sniffed spot 7');
UPDATE `pool_template` SET `max_limit`=14 WHERE `entry`=48202001;
