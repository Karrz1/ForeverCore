-- Shadowglen (night elf starting area): gestures of the quest givers and texts that were missing or cut.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUEST_GIVER_QUEST_DETAILS, SMSG_QUEST_GIVER_OFFER_REWARD_MESSAGE,
-- SMSG_QUEST_GIVER_QUEST_LIST_MESSAGE, SMSG_QUERY_QUEST_INFO_RESPONSE, 1 Jan 2027). The values are live's, unchanged.
-- Safe to run again.

-- 1. Gesture of the quest giver when the quest is offered. Eleven quests had none; 916 and 4495 had another one (4 instead of 1),
--    3519 had the right one without its delay.
DELETE FROM `quest_details` WHERE `ID` IN (456,457,458,916,920,921,928,3519,3521,3522,4495,96630,97236,97979);
INSERT INTO `quest_details` (`ID`,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`VerifiedBuild`) VALUES
(456,2,1,0,0,0,0,0,0,71619),
(457,1,1,25,0,0,0,0,0,71619),
(458,1,1,1,0,0,0,0,0,71619),
(916,1,0,0,0,0,0,0,0,71619),
(920,1,0,0,0,0,0,0,0,71619),
(921,1,0,0,0,0,0,0,0,71619),
(928,1,0,0,0,0,0,0,0,71619),
(3519,34,0,0,0,300,0,0,0,71619),
(3521,1,0,0,0,0,0,0,0,71619),
(3522,1,0,0,0,0,0,0,0,71619),
(4495,1,0,0,0,0,0,0,0,71619),
(96630,1,1,0,0,0,0,0,0,71619),
(97236,1,0,0,0,0,0,0,0,71619),
(97979,1143,1143,25,0,0,0,0,0,71619);

-- 2. Gesture when the quest is turned in: Fang of Githyiss 97236 and The Goddess Provides 97979.
UPDATE `quest_offer_reward` SET `Emote1`=1, `VerifiedBuild`=71619 WHERE `ID`=97236;
UPDATE `quest_offer_reward` SET `Emote1`=2, `VerifiedBuild`=71619 WHERE `ID`=97979;

-- 3. Quest 458: the turn-in text stopped after its second sentence.
UPDATE `quest_offer_reward` SET `VerifiedBuild`=71619, `RewardText`=
  CONCAT('I see you found me, young $r.  Melithar is a wise druid to have sent you. But you still have much to learn. I understand your kind ',
  'enjoys books. Please take one of these to further your education.')
WHERE `ID`=458;

-- 4. Quest 97979: the two objective lines as live words them.
UPDATE `quest_objectives` SET `Description`='Elune\'s Light cast', `VerifiedBuild`=71619 WHERE `ID`=476662 AND `QuestID`=97979;
UPDATE `quest_objectives` SET `Description`='Shadowmeld cast', `VerifiedBuild`=71619 WHERE `ID`=476663 AND `QuestID`=97979;

-- 5. Quest 97979: the quest text live has for priests (player condition 137888).
DELETE FROM `quest_description_conditional` WHERE `QuestId`=97979 AND `PlayerConditionId`=137888 AND `locale`='enUS';
INSERT INTO `quest_description_conditional` (`QuestId`,`PlayerConditionId`,`QuestgiverCreatureId`,`locale`,`Text`,`OrderIndex`,`VerifiedBuild`) VALUES
(97979,137888,3595,'enUS',
  CONCAT('You are born kaldorei--the children of the stars--and shall become a great priestess of our goddess Elune. Her grace may illuminate our ',
  'strengths, helping our strikes hit true, or it may help conceal us just as the moon may eclipse the sun.$B$BOur Long Vigil after the ',
  'defense of Mount Hyjal has ended, and we have joined an Alliance of others--which you will meet in due time. For now, you are nestled in ',
  'the boughs of Teldrassil.$B$BDemonstrate Mother Moon\'s gifts, and bask in her blessings.'),0,71619);

-- 6. Greeting above the quest list of the quest givers 1992 and 2082.
DELETE FROM `quest_greeting` WHERE `ID` IN (1992,2082) AND `Type`=0;
INSERT INTO `quest_greeting` (`ID`,`Type`,`GreetEmoteType`,`GreetEmoteDelay`,`Greeting`,`VerifiedBuild`) VALUES
(1992,0,0,0,
  'Only in Nature do we find purity.',71619),
(2082,0,1,0,
  CONCAT('The flora and fauna of Shadowglen is a testament to our talents at working with nature.  It is an honor to bear witness to our grand ',
  'achievement.'),71619);
