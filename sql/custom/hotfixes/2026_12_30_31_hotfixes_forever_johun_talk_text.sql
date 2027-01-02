-- WoW Forever: the talk text of Johun "Punchy" Dillas 249234 in Mount Hyjal (world 2026_12_30_31).
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619 (broadcast_text reply of the talk).
-- The client does not have this text by itself, so without it the talk menu has no text.
-- hotfix_data id 2126107 is ours. Safe to run again.
DELETE FROM `broadcast_text` WHERE `ID`=296175;
INSERT INTO `broadcast_text` (`Text`,`Text1`,`ID`,`LanguageID`,`ConditionID`,`EmotesID`,`Flags`,`ChatBubbleDurationMs`,
  `VoiceOverPriorityID`,`SoundKitID1`,`SoundKitID2`,`EmoteID1`,`EmoteID2`,`EmoteID3`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,
  `VerifiedBuild`) VALUES
('Eh, sure, I''ll rest for a minute. Seems like every time I stick my head back up from this foxhole another traveler drops in. '
  '\r\n\r\nYou made it up here too, huh? You here to help?',
 'Eh, sure, I''ll rest for a minute. Seems like every time I stick my head back up from this foxhole another traveler drops in. '
  '\r\n\r\nYou made it up here too, huh? You here to help?',
 296175,0,0,0,256,0,4,0,0,0,0,0,0,0,0,71619);
DELETE FROM `hotfix_data` WHERE `Id`=2126107 OR (`TableHash`=35137211 AND `RecordId`=296175);
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(2126107,1397846107,35137211,296175,1,71619);
