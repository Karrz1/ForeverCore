-- WoW Forever: Felguard Sentinels and Hyjal Sentinels of Mount Hyjal on their live spots.
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619. Own guid block 92150300-92150349. Safe to run again.

-- Felguard Sentinel 249229 had one spawn, no weapon and the faction 14.
UPDATE `creature_template` SET `faction`=90 WHERE `entry`=249229 AND `faction`=14;
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (249229,279414) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`,`ItemID2`,`ItemID3`,`VerifiedBuild`) VALUES
(249229,1,17104,0,0,71619),(279414,1,5598,0,2550,71619);

-- Hyjal Sentinel 279414 had no template.
DELETE FROM `creature_template` WHERE `entry`=279414;
INSERT INTO `creature_template` (`entry`,`name`,`faction`,`speed_walk`,`speed_run`,`Classification`,`BaseAttackTime`,`RangeAttackTime`,`unit_class`,
  `unit_flags`,`unit_flags2`,`type`,`VerifiedBuild`) VALUES (279414,'Hyjal Sentinel',3677,1,1.14286,1,2000,2000,1,32768,2048,7,71619);
DELETE FROM `creature_template_difficulty` WHERE `Entry`=279414 AND `DifficultyID`=0;
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,
  `CreatureDifficultyID`,`VerifiedBuild`) VALUES (279414,0,8,1,1,1,363555,71619);
DELETE FROM `creature_template_model` WHERE `CreatureID`=279414;
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`) VALUES
(279414,0,148009,1,1,71619),(279414,1,148010,1,1,71619),(279414,2,148011,1,1,71619),(279414,3,148012,1,1,71619);
DELETE FROM `creature_classic_level` WHERE `entry`=279414;
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`) VALUES (279414,60,60);

-- Spots as first seen. On live some Felguards walk long patrols that the sniff shows only in part: here the ones that moved
-- walk around their spot. That, the wander distance and the respawn time are INFERRED.
DELETE FROM `creature` WHERE `guid` BETWEEN 92150300 AND 92150349 OR (`guid`=24922900 AND `id`=249229);
DELETE FROM `spawn_group` WHERE `spawnType`=0 AND `spawnId`=24922900;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`equipment_id`,
  `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(92150300,249229,1,0,0,'0',0,0,0,-1,1,5442.27,-3212.95,1593.11,0.8664,300,5,1,71619),
(92150301,249229,1,0,0,'0',0,0,0,-1,1,5445.15,-3197.04,1592.26,1.4502,300,5,1,71619),
(92150302,249229,1,0,0,'0',0,0,0,-1,1,5366.90,-3133.62,1587.91,3.3662,300,5,1,71619),
(92150303,249229,1,0,0,'0',0,0,0,-1,1,5460.10,-3133.81,1579.65,0.4182,300,5,1,71619),
(92150304,249229,1,0,0,'0',0,0,0,-1,1,5330.51,-3063.09,1596.88,4.5698,300,5,1,71619),
(92150305,249229,1,0,0,'0',0,0,0,-1,1,5424.21,-3077.15,1591.19,5.3926,300,5,1,71619),
(92150306,249229,1,0,0,'0',0,0,0,-1,1,5272.43,-2924.24,1539.13,3.9219,300,5,1,71619),
(92150307,249229,1,0,0,'0',0,0,0,-1,1,5299.01,-2876.35,1528.55,5.6552,300,0,0,71619),
(92150308,249229,1,0,0,'0',0,0,0,-1,1,5397.55,-2902.11,1530.36,3.6216,300,0,0,71619),
(92150309,249229,1,0,0,'0',0,0,0,-1,1,5439.23,-2884.54,1529.25,5.3746,300,5,1,71619),
(92150310,249229,1,0,0,'0',0,0,0,-1,1,5461.76,-2813.40,1508.26,6.1598,300,5,1,71619),
(92150311,249229,1,0,0,'0',0,0,0,-1,1,5503.58,-2945.94,1538.01,2.7583,300,5,1,71619),
(92150312,249229,1,0,0,'0',0,0,0,-1,1,5507.16,-2934.85,1537.75,2.9534,300,5,1,71619),
(92150313,249229,1,0,0,'0',0,0,0,-1,1,5536.16,-2949.83,1538.38,2.8693,300,5,1,71619),
(92150314,249229,1,0,0,'0',0,0,0,-1,1,5583.39,-2824.00,1508.54,2.8851,300,5,1,71619),
(92150315,249229,1,0,0,'0',0,0,0,-1,1,5615.45,-2838.08,1511.69,2.4737,300,0,0,71619),
(92150316,249229,1,0,0,'0',0,0,0,-1,1,5683.19,-3002.38,1552.38,2.4739,300,5,1,71619),
(92150317,249229,1,0,0,'0',0,0,0,-1,1,5428.60,-2919.98,1537.53,2.1490,300,5,1,71619),
(92150318,249229,1,0,0,'0',0,0,0,-1,1,5409.36,-2947.12,1544.60,5.9753,300,5,1,71619),
(92150319,249229,1,0,0,'0',0,0,0,-1,1,5621.31,-2813.44,1510.48,3.7604,300,0,0,71619),
(92150320,249229,1,0,0,'0',0,0,0,-1,1,5537.13,-2768.44,1498.22,1.6933,300,0,0,71619),
(92150321,249229,1,0,0,'0',0,0,0,-1,1,5471.19,-2655.64,1483.34,2.3071,300,5,1,71619),
(92150322,249229,1,0,0,'0',0,0,0,-1,1,5536.99,-2705.21,1488.17,1.6933,300,0,0,71619),
(92150323,249229,1,0,0,'0',0,0,0,-1,1,5550.30,-2609.20,1483.63,1.5286,300,5,1,71619),
(92150324,249229,1,0,0,'0',0,0,0,-1,1,5581.89,-2654.88,1488.38,4.3102,300,5,1,71619),
(92150325,249229,1,0,0,'0',0,0,0,-1,1,5597.74,-2661.37,1493.83,3.2875,300,0,0,71619),
(92150326,249229,1,0,0,'0',0,0,0,-1,1,5563.90,-2577.22,1484.88,1.7487,300,0,0,71619),
(92150327,249229,1,0,0,'0',0,0,0,-1,1,5548.71,-2547.25,1479.36,1.4375,300,5,1,71619),
(92150328,279414,1,0,0,'0',0,0,0,-1,1,5280.90,-3319.10,1657.86,1.7628,300,0,0,71619),
(92150329,279414,1,0,0,'0',0,0,0,-1,1,5205.51,-3309.62,1644.65,4.4855,300,0,0,71619),
(92150330,279414,1,0,0,'0',0,0,0,-1,1,5269.51,-3306.81,1659.27,5.9341,300,0,0,71619),
(92150331,279414,1,0,0,'0',0,0,0,-1,1,5218.33,-3292.47,1654.64,5.5676,300,0,0,71619),
(92150332,279414,1,0,0,'0',0,0,0,-1,1,5290.09,-3309.85,1658.93,4.4855,300,0,0,71619);
