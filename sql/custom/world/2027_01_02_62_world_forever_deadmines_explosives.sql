-- Destruction in Deadmines 92753: the explosives show up when they are placed.
-- On live, six Explosives 583966 appear in the foundry when Place Explosives 1258822 ends. Here the quest gave its credit and nothing
-- appeared. The spell sends event 100543, so the event now shows six objects that are hidden by default (negative spawn time).
-- Live still showed them about two minutes later, with no end seen. They stay for two hours here (INFERRED).
-- Source: own sniff of the live realm, build 71619 (SMSG_SPELL_GO, SMSG_UPDATE_OBJECT).
-- Safe to run again.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 927530101 AND 927530106 AND `id` = 583966;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,
`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(927530101,583966,36,'1',-200.700,-583.097,20.977,4.9567,-0.615685,0.787992,-7200,255,1,71619),
(927530102,583966,36,'1',-200.370,-576.616,20.977,0.9264,0.446808,0.894630,-7200,255,1,71619),
(927530103,583966,36,'1',-207.807,-573.866,20.977,1.0936,0.519949,0.854197,-7200,255,1,71619),
(927530104,583966,36,'1',-210.700,-582.790,20.977,3.2433,-0.998708,0.050821,-7200,255,1,71619),
(927530105,583966,36,'1',-211.332,-575.297,20.977,3.0080,0.997770,0.066742,-7200,255,1,71619),
(927530106,583966,36,'1',-207.377,-585.160,20.977,4.1137,-0.884192,0.467125,-7200,255,1,71619);

DELETE FROM `event_scripts` WHERE `id` = 100543 AND `command` = 9;
INSERT INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`Comment`) VALUES
(100543,0,9,927530101,7200,'Place Explosives - show Explosives 1'),
(100543,0,9,927530102,7200,'Place Explosives - show Explosives 2'),
(100543,0,9,927530103,7200,'Place Explosives - show Explosives 3'),
(100543,0,9,927530104,7200,'Place Explosives - show Explosives 4'),
(100543,0,9,927530105,7200,'Place Explosives - show Explosives 5'),
(100543,0,9,927530106,7200,'Place Explosives - show Explosives 6');
