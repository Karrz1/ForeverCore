-- WoW Forever: Johun "Punchy" Dillas 249234 talks, and the Mount Hyjal quests of his camp and of the Shrine of Aviana show their
-- live map marks. Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619 (talk menu, creature data and quest
-- mark replies) and the quest data of the live client. Needs the text of hotfixes 2026_12_30_31. Safe to run again.

-- Talk menu 40210. The npc_text id is ours; the text is broadcast text 296175.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=249234;
DELETE FROM `npc_text` WHERE `ID`=10040210;
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`VerifiedBuild`) VALUES (10040210,1,296175,71619);
DELETE FROM `gossip_menu` WHERE `MenuID`=40210;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES (40210,10040210,71619);
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=249234;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES (249234,40210,71619);

-- Factions of the four quest givers as on live (they had 7, the neutral creature faction).
UPDATE `creature_template` SET `faction`=1078 WHERE `entry`=249234;
UPDATE `creature_template` SET `faction`=994 WHERE `entry` IN (263406,264795);
UPDATE `creature_template` SET `faction`=3592 WHERE `entry`=254915;

-- Fox Hole 92014 offers Resupply 96992 right after it is turned in. Objective flags of Cleansing Winds 92017 and quest 96302.
UPDATE `quest_template` SET `RewardNextQuest`=96992 WHERE `ID`=92014;
UPDATE `quest_objectives` SET `Flags`=32 WHERE `ID` IN (463947,463948,472782) AND `QuestID` IN (92017,96302);

-- Map marks: objective -1 is the mark of the quest itself, 32 the turn-in.
DELETE FROM `quest_poi` WHERE `QuestID` IN (96025,96302,96979);
DELETE FROM `quest_poi_points` WHERE `QuestID` IN (96025,96302,96979);
INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`Idx1`,`ObjectiveIndex`,`QuestObjectiveID`,`QuestObjectID`,`MapID`,`UiMapID`,`Flags`,
  `SpawnTrackingID`,`VerifiedBuild`) VALUES
(96025,0,0,-1,0,0,1,2482,0,3089012,71619),
(96025,0,1,32,0,0,1,2482,0,3236837,71619),
(96302,0,0,-1,0,0,1,2482,0,3253347,71619),
(96302,0,1,0,472782,264528,1,2482,2,0,71619),
(96302,0,2,32,0,0,1,2482,0,3253347,71619),
(96979,0,0,-1,0,0,1,2482,0,3283812,71619),
(96979,0,1,0,474629,267213,1,2482,2,0,71619),
(96979,0,2,32,0,0,1,2482,0,3283812,71619);
INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`Z`,`VerifiedBuild`) VALUES
(96025,0,0,5147,-3319,1646,71619),
(96025,1,0,5558,-2443,1475,71619),
(96302,0,0,5223,-3295,1655,71619),
(96302,1,0,5375,-3377,0,71619),
(96302,2,0,5223,-3295,1655,71619),
(96979,0,0,5044,-2065,1368,71619),
(96979,1,0,5272,-2358,1430,71619),
(96979,2,0,5044,-2065,1368,71619);
