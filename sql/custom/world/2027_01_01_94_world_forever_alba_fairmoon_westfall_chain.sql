-- Westfall, Alba Fairmoon (253092) and her new Forever quests The State of the Mines (92745) and Moonbrook Espionage (92747), as on live.
-- Source: own sniff of the live realm, build 71619 (create block of Alba, SMSG_QUEST_GIVER_OFFER_REWARD_MESSAGE of 92745,
-- SMSG_QUEST_POI_QUERY_RESPONSE of 92747). Safe to run again.

-- Alba stood 3 yards away from her live spot, with empty hands: her weapons (2716 and 3694) were in creature_equip_template,
-- but the spawn did not use them.
UPDATE `creature` SET `position_x` = -10635.589, `position_y` = 1179.8385, `position_z` = 34.8592, `orientation` = 3.0237679, `equipment_id` = 1
WHERE `guid` = 25309200 AND `id` = 253092;

-- Immune to NPCs (512).
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 512 WHERE `entry` = 253092;

-- The State of the Mines: she salutes (66) when the quest is handed in.
UPDATE `quest_offer_reward` SET `Emote1` = 66, `VerifiedBuild` = 71619 WHERE `ID` = 92745;

-- Map: the turn-in mark of Moonbrook Espionage follows her to the live spot.
UPDATE `quest_poi_points` SET `X` = -10636, `Y` = 1180, `Z` = 35, `VerifiedBuild` = 71619
WHERE `QuestID` = 92747 AND `Idx1` = 0 AND `Idx2` = 0;

-- Map: Moonbrook Espionage has one area on live, the middle of Moonbrook. Ours had two, and one led towards the mine.
DELETE FROM `quest_poi` WHERE `QuestID` = 92747 AND `Idx1` = 2 AND `ObjectiveIndex` = 0;
DELETE FROM `quest_poi_points` WHERE `QuestID` = 92747 AND `Idx1` IN (1, 2);
INSERT INTO `quest_poi_points` (`QuestID`, `Idx1`, `Idx2`, `X`, `Y`, `Z`, `VerifiedBuild`) VALUES
(92747, 1, 0, -11048, 1410, 44, 71619),
(92747, 1, 1, -10980, 1442, 44, 71619),
(92747, 1, 2, -10948, 1488, 51, 71619),
(92747, 1, 3, -10947, 1575, 46, 71619),
(92747, 1, 4, -11073, 1566, 43, 71619),
(92747, 1, 5, -11069, 1440, 45, 71619);
