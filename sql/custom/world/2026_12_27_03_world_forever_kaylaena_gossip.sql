-- Kaylaena Springwhisper 249235 (Mount Hyjal): the talk options she has on live. We only had her greeting (menu 40211) and the
-- automatic "Train me." option.
-- Source: live capture of 2026-12-28 UTC (client 1.60.1.71619). Menus, options and their order are as live sent them; what each
-- option opens is the menu live answered with:
--   40211 "Where's Yaely now?" -> 40486 "Go on..." -> 40487 "I see. ..." -> 40211
--   40211 "Where'd you get all this stuff?" -> 40492 "I see. ..." -> 40211
--   40211 "I would like to gain engineering knowledge from you." -> her trainer list (1249235, unchanged)
-- The three new texts are BroadcastText records; they come with hotfixes 2026_12_27_00. Safe to run more than once.
DELETE FROM `npc_text` WHERE `ID` IN (10040486, 10040487, 10040492);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(10040486, 1, 299946, 71619),
(10040487, 1, 299949, 71619),
(10040492, 1, 299959, 71619);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (40486, 40487, 40492);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(40486, 10040486, 71619),
(40487, 10040487, 71619),
(40492, 10040492, 71619);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (40211, 40486, 40487, 40492);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `ActionMenuID`, `VerifiedBuild`) VALUES
(40211, 135695, 0, 0, 'Where\'s Yaely now?', 40486, 71619),
(40211, 135694, 1, 0, 'Where\'d you get all this stuff?', 40492, 71619),
(40211, 138597, 2, 3, 'I would like to gain engineering knowledge from you.', 0, 71619),
(40486, 135709, 0, 0, 'Go on...', 40487, 71619),
(40487, 135710, 0, 0, 'I see. I\'d like to ask you something else.', 40211, 71619),
(40492, 135717, 0, 0, 'I see. I\'d like to ask you something else.', 40211, 71619);

-- Her trainer list now opens from option 2 of menu 40211.
DELETE FROM `creature_trainer` WHERE `CreatureID` = 249235;
INSERT INTO `creature_trainer` (`CreatureID`, `TrainerID`, `MenuID`, `OptionID`) VALUES (249235, 1249235, 40211, 2);

-- On live the three submenus have no trainer option. The core adds "Train me." to every menu of a trainer that has no trainer option
-- in its data (Player::PrepareGossipMenu), but not when the menu has one that its conditions hide. So each submenu gets one that is
-- never shown (level = 0). These three rows are ours, not from live.
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `ActionMenuID`, `VerifiedBuild`) VALUES
(40486, 138597, 1, 3, 'I would like to gain engineering knowledge from you.', 0, 0),
(40487, 138597, 1, 3, 'I would like to gain engineering knowledge from you.', 0, 0),
(40492, 138597, 1, 3, 'I would like to gain engineering knowledge from you.', 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (40486, 40487, 40492) AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`,
`ConditionValue2`, `Comment`) VALUES
(15, 40486, 1, 27, 0, 0, 'Kaylaena Springwhisper - Submenu - Never show the trainer option (level = 0)'),
(15, 40487, 1, 27, 0, 0, 'Kaylaena Springwhisper - Submenu - Never show the trainer option (level = 0)'),
(15, 40492, 1, 27, 0, 0, 'Kaylaena Springwhisper - Submenu - Never show the trainer option (level = 0)');

-- On live, going back to menu 40211 shows her quests again, as on the first talk. The core rebuilds a menu opened by an option without
-- the quests, so SmartAI opens it here with them (the action asks for the quests). The buff script uses ids 0 and 1.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 249235;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 249235 AND `source_type` = 0 AND `id` IN (2, 3);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
`event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(249235, 0, 2, 0, 62, 0, 100, 0, 40487, 0, 98, 40211, 0, 7,
'Kaylaena Springwhisper - On Gossip Option 0 of Menu 40487 Selected - Send Gossip Menu 40211 with Quests'),
(249235, 0, 3, 0, 62, 0, 100, 0, 40492, 0, 98, 40211, 0, 7,
'Kaylaena Springwhisper - On Gossip Option 0 of Menu 40492 Selected - Send Gossip Menu 40211 with Quests');
