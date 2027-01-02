-- Redridge Mountains: three quest givers greet as on live, and one quest gesture.
-- Deputy Feldon 1070 had no greeting. Magistrate Solomon 344 had the text and the gesture of a later expansion. Martie Jainrose 342 had small
-- differences. In the details of quest 89 The Everstill Bridge, the third gesture is 29, not 25.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUEST_GIVER_QUEST_LIST_MESSAGE, SMSG_QUEST_GIVER_QUEST_DETAILS, 29 and 30 Dec 2026).
-- "Lakshire" is how live writes it. Live sends the player name token of Martie in capitals; here it is $n, as in 2026_11_29_81.
-- Safe to run again.
DELETE FROM `quest_greeting` WHERE `Type`=0 AND `ID` IN (342,344,1070);
INSERT INTO `quest_greeting` (`ID`,`Type`,`GreetEmoteType`,`GreetEmoteDelay`,`Greeting`,`VerifiedBuild`) VALUES
(342,0,0,0,'Hail, $n!  Welcome to my humble garden.  The weather has been perfect lately.  Let us hope it holds steady for a ripe harvest.',71619),
(344,0,0,0,CONCAT('Who is this $c who goes before the Court of Lakshire in the Kingdom of Stormwind?  State your business within this township, $R.',
'  The orc threat to the Kingdom is far too great to squander time in idle conversation.'),71619),
(1070,0,0,0,CONCAT('You''ll find the town of Lakeshire yonder, across the bridge. But you''ll not find it a peaceful place. ',
'If you''re here for adventure, $glad:lass;, then mark me--you''ve found it!'),71619);

UPDATE `quest_details` SET `Emote3`=29, `VerifiedBuild`=71619 WHERE `ID`=89;
