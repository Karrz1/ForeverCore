-- Mangy Nightsaber 2032 also counted as a Young Nightsaber 2031 (KillCredit1), so killing it advanced quest 456, which asks for the young ones.
-- On live it gives no credit but its own: creature query of 2032 has both proxy ids at 0, and its kills credit only 2032.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUERY_CREATURE_RESPONSE, SMSG_QUEST_UPDATE_ADD_CREDIT, 1 Jan 2027).
-- Safe to run again.
UPDATE `creature_template` SET `KillCredit1`=0 WHERE `entry`=2032 AND `KillCredit1`=2031;
