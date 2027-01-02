-- WoW Forever: Curious Crow 257753 (Mount Hyjal), the option "I see." closed the window. On live it goes back to her first page.
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619 (option 138949 of menu 42629 answers with menu 42623).
-- Safe to run again.
UPDATE `gossip_menu_option` SET `ActionMenuID`=42623 WHERE `MenuID`=42629 AND `GossipOptionID`=138949;

-- Live shows her quests again on that page. The core opens a menu from an option without the quests, so SmartAI opens it with them.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=257753;
DELETE FROM `smart_scripts` WHERE `entryorguid`=257753 AND `source_type`=0 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(257753, 0, 0, 0, 62, 0, 100, 0, 42629, 0, 98, 42623, 0, 7, 'Curious Crow - On Gossip Option 0 of Menu 42629 - Send Gossip Menu 42623 with Quests');
