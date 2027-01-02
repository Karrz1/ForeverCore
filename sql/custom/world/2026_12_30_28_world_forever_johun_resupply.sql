-- WoW Forever: Resupply (96992), the quest of Johun "Punchy" Dillas after Fox Hole, and two details of Cleansing Winds (92017).
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619. Safe to run again.
-- The Piles of Nails 656809 and the Brackets 656812 are placed by 2026_12_30_26. Alliance only, like Fox Hole.
-- It gives 50 reputation with Stormwind (faction 72, step 3), as the live quest data says.
-- Not in the sniff: the turn-in text, and how many nails and brackets one object gives (INFERRED below). Live's next quest, 92593, has no row.
DELETE FROM `quest_template` WHERE `ID`=96992;
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,
  `RewardMoneyMultiplier`,`Flags`,`AllowableRaces`,`RewardFactionID1`,`RewardFactionValue1`,
  `LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(96992,2,616,0,0,3,1,0,1,33554440,6130900294268439629,72,3,'Resupply',
'Look through the burned buildings in the Cradle of Tranquility for $2oa Metal Brackets and $1oa Nails and return to Johun "Punchy" Dillas in Hyjal.',
'You know, they packed enough tools to get the essentials started, but there''s never enough fastening material. Only so much cordage-winding my hands can take.

Resourcefulness is even better than being prepared.

Take an empty bag to the burned-down remains of the alliance buildings around the Cradle of Tranquility southwest of here, and fill it with as many nails and brackets as you can find in the ashes.','','',71619);
DELETE FROM `quest_objectives` WHERE `QuestID`=96992;
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(474668,96992,1,0,0,276087,30,32,1,NULL,71619),
(474707,96992,1,1,1,276088,6,32,1,NULL,71619);
DELETE FROM `quest_template_addon` WHERE `ID`=96992;
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES (96992,92014);
DELETE FROM `quest_classic_level` WHERE `ID`=96992;
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (96992,57,54,0);
DELETE FROM `quest_template_classic_level` WHERE `ID`=96992;
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (96992,2,57);
DELETE FROM `creature_queststarter` WHERE `quest`=96992;
DELETE FROM `creature_questender` WHERE `quest`=96992;
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (249234,96992,71619);
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (249234,96992,71619);

-- INFERRED: 2 to 4 nails per pile and one bracket per object, so the known spots are enough for the 30 nails and 6 brackets.
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (141779,141780);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(141779,0,276087,100,1,1,0,2,4,'Pile of Nails - Resupply 96992'),
(141780,0,276088,100,1,1,0,1,1,'Bracket - Resupply 96992');

-- Map markers.
DELETE FROM `quest_poi` WHERE `QuestID`=96992;
DELETE FROM `quest_poi_points` WHERE `QuestID`=96992;
INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`Idx1`,`ObjectiveIndex`,`QuestObjectiveID`,`QuestObjectID`,`MapID`,`UiMapID`,`Priority`,`Flags`,`WorldEffectID`,
  `PlayerConditionID`,`NavigationPlayerConditionID`,`SpawnTrackingID`,`AlwaysAllowMergingBlobs`,`VerifiedBuild`) VALUES
(96992,0,0,-1,0,0,1,2482,0,0,0,0,0,2927546,0,71619),
(96992,0,1,0,474668,276087,1,2482,0,2,0,0,0,0,0,71619),
(96992,0,2,1,474707,276088,1,2482,0,2,0,0,0,0,0,71619),
(96992,1,3,1,474707,276088,1,2482,0,0,0,0,0,0,0,71619),
(96992,0,4,32,0,0,1,2482,0,0,0,0,0,2927546,0,71619);
INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`Z`,`VerifiedBuild`) VALUES
(96992,0,0,5429,-2448,1471,71619), (96992,1,0,5189,-2113,1278,71619), (96992,1,1,5208,-2113,1278,71619), (96992,1,2,5281,-2012,1285,71619),
(96992,1,3,5264,-2003,1285,71619), (96992,1,4,5172,-2088,1279,71619), (96992,1,5,5172,-2107,1284,71619), (96992,2,0,5327,-2182,1264,71619),
(96992,2,1,5337,-2180,1264,71619), (96992,2,2,5352,-2092,1283,71619), (96992,2,3,5289,-2012,1286,71619), (96992,2,4,5276,-2022,1285,71619),
(96992,2,5,5308,-2170,1263,71619), (96992,3,0,5183,-2104,1279,71619), (96992,3,1,5194,-2094,1279,71619), (96992,3,2,5183,-2092,1279,71619),
(96992,3,3,5173,-2093,1281,71619), (96992,4,0,5429,-2448,1471,71619);

-- Cleansing Winds: the gesture of Marn at the turn-in.
UPDATE `quest_request_items` SET `EmoteOnComplete`=69 WHERE `ID`=92017 AND `EmoteOnComplete`=0;
UPDATE `quest_offer_reward` SET `Emote1`=69 WHERE `ID`=92017 AND `Emote1`=0;
