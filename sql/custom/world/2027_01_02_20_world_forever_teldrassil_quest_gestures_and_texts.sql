-- Teldrassil, levels 7 to 10: gestures of the quest givers, and the reward and texts of five quests.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUEST_GIVER_QUEST_DETAILS, SMSG_QUEST_GIVER_OFFER_REWARD_MESSAGE,
-- SMSG_QUEST_GIVER_REQUEST_ITEMS, SMSG_QUERY_QUEST_INFO_RESPONSE, 1 Jan 2027). The values are live's. Safe to run again.

-- 1. Gesture of the quest giver when the quest is offered: Camping 101: First Aid 97942 and Twisted Hatred 98403 had none.
DELETE FROM `quest_details` WHERE `ID` IN (97942,98403);
INSERT INTO `quest_details` (`ID`,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`VerifiedBuild`) VALUES
(97942,1,1,0,0,0,0,0,0,71619),
(98403,1143,1143,1143,0,0,0,0,0,71619);

-- 2. Soft Saber Pelts 87288: Aldia had no gesture when the pelts are handed in.
UPDATE `quest_offer_reward` SET `Emote1`=1143, `EmoteDelay1`=1000, `VerifiedBuild`=71619 WHERE `ID`=87288;
UPDATE `quest_request_items` SET `EmoteOnComplete`=1143, `EmoteOnCompleteDelay`=1000, `VerifiedBuild`=71619 WHERE `ID`=87288;

-- 3. Twisted Hatred 98403 pays experience (900) and no money on live. Ours paid money too.
UPDATE `quest_template` SET `RewardMoneyDifficulty`=0 WHERE `ID`=98403;

-- 4. Twisted Hatred 98403 handed in: Tallonkai Swiftroot had no gesture, and one word of his text was wrong ("we kept this quiet").
UPDATE `quest_request_items` SET `EmoteOnComplete`=1143, `VerifiedBuild`=71619 WHERE `ID`=98403;
UPDATE `quest_offer_reward` SET `Emote1`=1143, `Emote2`=1143, `Emote3`=1143, `Emote4`=1143,
`RewardText`=REPLACE(`RewardText`,'it is best we kept this quiet','it is best we keep this quiet'), `VerifiedBuild`=71619 WHERE `ID`=98403;

-- 5. Camping 101 quests 96634, 97942 and 97946: live writes the class name in small letters ($c).
UPDATE `quest_template` SET `QuestDescription`=REPLACE(`QuestDescription`,'$C','$c') WHERE `ID` IN (96634,97942,97946);
