-- Redridge Thrasher 712 and Redridge Brute 426 also counted as a Redridge Mongrel 423 (KillCredit1), so killing them advanced quest 246
-- Assessing the Threat, which asks for mongrels and poachers. On live they give no credit but their own: the creature query of both has
-- the two proxy ids at 0, and three Thrasher kills with quest 246 unfinished gave no credit.
-- Source: own sniff of the live realm, build 71619 (SMSG_QUERY_CREATURE_RESPONSE, SMSG_QUEST_UPDATE_ADD_CREDIT, 30 Dec 2026).
-- Safe to run again.
UPDATE `creature_template` SET `KillCredit1`=0 WHERE `entry` IN (426,712) AND `KillCredit1`=423;
