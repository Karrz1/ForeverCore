-- Dolanaar vendors: Brannol Eaglemoon repairs, and the menus of Aldia and Innkeeper Keldamyr are live's.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_GOSSIP_MESSAGE, 1 Jan 2027). Safe to run again.

-- 1. Brannol Eaglemoon 3611 (clothing and leather) sells and repairs on live (npc flags 4224 = vendor 128 + repair 4096). Ours only sold.
UPDATE `creature_template` SET `npcflag`=`npcflag`|4096 WHERE `entry`=3611;

-- 2. Aldia 3608 opens menu 44137 ("Greetings.", option "I would like to see your wares."). The menu was here, but she used a made-up one.
UPDATE `creature_template_gossip` SET `MenuID`=44137, `VerifiedBuild`=71619 WHERE `CreatureID`=3608;

-- 3. Innkeeper Keldamyr 6736, menu 1293: order, ids and text of the three options. Only he uses this menu.
DELETE FROM `gossip_menu_option` WHERE `MenuID`=1293 AND `OptionID` IN (1,2,3);
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`VerifiedBuild`) VALUES
(1293,95445,1,1,'I want to browse your goods.',3370,0,71619),
(1293,95446,2,0,'What can I do at an inn?',4308,1221,71619),
(1293,95447,3,5,'Make this inn your home.',0,0,71619);
