-- Dolanaar (Teldrassil): gestures of the quest givers, and two texts.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUEST_GIVER_QUEST_DETAILS, SMSG_QUEST_GIVER_OFFER_REWARD_MESSAGE,
-- SMSG_QUEST_GIVER_REQUEST_ITEMS, SMSG_QUERY_QUEST_INFO_RESPONSE, 1 Jan 2027). The values are live's, unchanged. Safe to run again.

-- 1. Gesture of the quest giver when the quest is offered: seven quests had none. Zenn's Bidding 488 had one, live has none.
DELETE FROM `quest_details` WHERE `ID` IN (488,4161,87288,96606,96634,97949,98391,99046);
INSERT INTO `quest_details` (`ID`,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`VerifiedBuild`) VALUES
(4161,1,0,0,0,0,0,0,0,71619),
(87288,1143,0,0,0,3000,0,0,0,71619),
(96606,1,1,0,0,0,0,0,0,71619),
(96634,1,1,0,0,0,0,0,0,71619),
(97949,1,1,0,0,0,0,0,0,71619),
(98391,1,1,1,0,0,0,0,0,71619),
(99046,1143,1143,1143,113,0,0,0,0,71619);

-- 2. Gestures when the quest is turned in: The Great Outdoors 96606, The Adventurer 96630 and Camping 101: Cooking 96634.
UPDATE `quest_offer_reward` SET `Emote1`=273, `Emote2`=273, `VerifiedBuild`=71619 WHERE `ID` IN (96606,96630,96634);
UPDATE `quest_request_items` SET `EmoteOnComplete`=6, `VerifiedBuild`=71619 WHERE `ID`=96630;

-- 3. Quest 96634 of Teldrassil sent the player to the cook of Goldshire. Its own cook is Zarrin 6286.
UPDATE `quest_objectives` SET `Description`='Learn cooking from Zarrin in Dolanaar', `VerifiedBuild`=71619 WHERE `QuestID`=96634 AND `ObjectID`=227868;

-- 4. Quest 98391: the quest text live has for some players (player condition 161157, it speaks to a fellow priest).
DELETE FROM `quest_description_conditional` WHERE `QuestId`=98391 AND `PlayerConditionId`=161157 AND `locale`='enUS';
INSERT INTO `quest_description_conditional` (`QuestId`,`PlayerConditionId`,`QuestgiverCreatureId`,`locale`,`Text`,`OrderIndex`,`VerifiedBuild`) VALUES
(98391,161157,0,'enUS',
  CONCAT('Blessings to you, $Gsister:fellow priest;. Our Sisterhood of Elune has stood as a pillar of kaldorei society for thousands of ',
  'years.$B$BBefore the Great Sundering, before the War of the Ancients, through the Long Vigil, we have guided and healed our people ',
  'through the darkness. Such is our charge, and such is the demand of the peerless Mother Moon.$B$BWe now require your aid in a matter of ',
  'great importance. Sister Aquinne awaits your arrival in Darnassus.'),0,71619);
