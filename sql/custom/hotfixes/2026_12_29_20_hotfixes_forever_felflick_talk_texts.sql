-- WoW Forever: the seven talk texts of Felflick 263757 in the Tainted Foothills (world 2026_12_29_20).
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619 (broadcast_text replies of the talk).
-- The client does not have these texts by itself, so without them the talk menus have no text.
-- hotfix_data ids 2126100-2126106 are ours. Safe to run again.
DELETE FROM `broadcast_text` WHERE `ID` IN (314430,314435,314436,314437,314438,314590,314592);
INSERT INTO `broadcast_text` (`Text`, `Text1`, `ID`, `LanguageID`, `ConditionID`, `EmotesID`, `Flags`, `ChatBubbleDurationMs`,
    `VoiceOverPriorityID`, `SoundKitID1`, `SoundKitID2`, `EmoteID1`, `EmoteID2`, `EmoteID3`, `EmoteDelay1`, `EmoteDelay2`,
    `EmoteDelay3`, `VerifiedBuild`) VALUES
('Look, if you want me to talk then you gotta do something for me, yeah?',
    '', 314430, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('The House of Slimes is a joke at this point; their newly promoted leader is worthless. Their previous ''master'' of the '
    'house recently got eaten by a massive slime.\r\n\r\n<Felflick grins gleefully.>\r\n\r\nI admit it: I couldn''t have had a better '
    'front-row seat to that sludgy fiasco. Ah, the screams were beautiful. He really did get what was coming to him.\r\n\r\nThe '
    'newly appointed ''master'' is just as incompetent as the last, but I still would char his bones if I could.',
    '', 314435, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('Ah, yes. Arguably the least predictable of those sycophants is the ''Master of Alchemical Creations'' Dazka Shadowsleep. '
    'He''s bad news on the best of days, and more twisted than most demons I know.\r\n\r\nHis alchemical atrocities have been '
    'used on everything from creatures, demons and fellow warlocks. Even himself at times.\r\n\r\nIt is high time he took a bit '
    'of his own... medicine.\r\n\r\nYou will find him just north of here in the warlock camp, most likely patrolling the cages '
    'of his victims.',
    '', 314436, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('Of all of those deranged warlocks, there is one that stands above the rest for her cruelty. It''s excessive, even by my '
    'standards and I''m a demon!\r\n\r\nTyaeha Darkoath, the Master of Diseases, is perhaps one of the most terrifying '
    'individuals I''ve encountered on this pathetic rock you call home. Her experiments on the local animals and plants are '
    'some of the most horrific things I''ve witnessed in a very long time.\r\n\r\nWhen I was subjugated for the third or fourth '
    'time, they decided to ''help'' me fall in line better. That wretched fool Brashaan handed me over to her ''care'' for a '
    'time.\r\n\r\nIn my mind she''s an honorary demon, but after the experiments I''ve been through, my revenge is '
    'personal.\r\n\r\n<Felflick glowers angrily at the cage bars.>',
    '', 314437, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('I hate that orc! He was the one who subjugated me!\r\n\r\n<Felflick seethes a bit before remembering you''re there.>\r\n\r\nI''ve '
    'seen them speaking in the night, and sending messages to one another. No idea what they''re up to, but I doubt it will '
    'be of any good to either of us.\r\n\r\n<Felflick pauses looking thoughtful.>\r\n\r\nYou know, you''ve got some pretty messed up '
    'people living on this rock of yours. I''m a bit impressed actually.',
    '', 314438, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('The houses, huh? Well you''ve proved yourself. What do you want to know?',
    '', 314590, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619),
('<Felflick''s eyes gleam. Clearly he has been waiting for you to ask this question.>\r\n\r\nExcessive, huh? Is that because '
    'I''m an imp?\r\n\r\nI''ll have you know I burnt down half of the camp before they were able to lock me up in this foul '
    'thing.\r\n\r\nYou should have seen their faces when I broke free from their subjugation the first five times. Then when I '
    'got free the sixth time they weren''t able to stop me.\r\n\r\nI really should have killed the warlocks first, THEN set the '
    'camp on fire. But to be honest it was worth it to watch them flee every which way in terror. It took them the better '
    'part of a week to get the camp back together and bury the dead.\r\n\r\nAh, I can''t wait to be free again.',
    '', 314592, 0, 0, 0, 256, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 71619);

DELETE FROM `hotfix_data` WHERE `Id` BETWEEN 2126100 AND 2126106;
DELETE FROM `hotfix_data` WHERE `TableHash`=35137211 AND `RecordId` IN (314430,314435,314436,314437,314438,314590,314592);
INSERT INTO `hotfix_data` (`Id`, `UniqueId`, `TableHash`, `RecordId`, `Status`, `VerifiedBuild`) VALUES
(2126100, 1397846100, 35137211, 314430, 1, 71619),
(2126101, 1397846101, 35137211, 314435, 1, 71619),
(2126102, 1397846102, 35137211, 314436, 1, 71619),
(2126103, 1397846103, 35137211, 314437, 1, 71619),
(2126104, 1397846104, 35137211, 314438, 1, 71619),
(2126105, 1397846105, 35137211, 314590, 1, 71619),
(2126106, 1397846106, 35137211, 314592, 1, 71619);
