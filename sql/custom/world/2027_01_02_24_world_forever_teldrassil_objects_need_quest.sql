-- Teldrassil quest objects that can only be clicked with the quest: they had no flag 4 (interaction needs a condition).
-- Lost Journal 654846 could be clicked at any time. On live it has flag 4, and only answers while it has a quest to offer (928, 96630).
-- Gnarlpine Totems 668482 and 668493 have the same flag on live; ours reached the same result through another flag sent to the client.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, GameObject flags, 1 Jan 2027). Safe to run again.
INSERT INTO `gameobject_template_addon` (`entry`,`faction`,`flags`) VALUES
(654846,0,4),
(668482,0,4),
(668493,0,4)
ON DUPLICATE KEY UPDATE `flags`=`flags`|4;
