-- Teldrassil creatures: walking speed, faction and kill credit as on live.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_QUERY_CREATURE_RESPONSE, 1 Jan 2027). Safe to run again.

-- 1. Gnarlpine furbolgs, Timberlings and Boglings walk at 1.67 yards per second on live (speed_walk 0.666668). Ours walked at 2.5.
UPDATE `creature_template` SET `speed_walk`=0.666668 WHERE `entry` IN (2006,2007,2008,2009,2010,2022,2025,3569,7234,7235,11690);
-- Gnarlpine Instigator 11690 runs at 6 yards per second and Ferocitas the Dream Eater 7234 at 6.94. Ours ran at 8.
UPDATE `creature_template` SET `speed_run`=0.857143 WHERE `entry`=11690;
UPDATE `creature_template` SET `speed_run`=0.992063 WHERE `entry`=7234;

-- 2. Befouled Webwood 272096 had the faction of the furbolgs (82). On live it has the one of every other Webwood spider (22).
UPDATE `creature_template` SET `faction`=22 WHERE `entry`=272096;
-- Wrathvine 276099: 7 on live, ours had 189.
UPDATE `creature_template` SET `faction`=7 WHERE `entry`=276099;

-- 3. Gnarlpine Shaman 2009 and Augur 2011 also counted as a Gnarlpine Defender 2010. On live they give no credit but their own.
UPDATE `creature_template` SET `KillCredit1`=0 WHERE `entry` IN (2009,2011) AND `KillCredit1`=2010;
