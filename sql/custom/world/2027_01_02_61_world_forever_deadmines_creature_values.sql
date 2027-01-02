-- The Deadmines: creature values as on the live realm.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_ATTACKER_STATE_UPDATE).
-- Safe to run again.

-- Defias Watchman 1725 hit for 74-96, its value from before the live melee files. Live: 23 swings of 52-66 before armor, mean 57.8, the
-- same as Defias Overseer 634 (59.6). Set as in 2026_12_25_62: live mean / 1.096, and our spread is kept.
UPDATE `creature_classic_melee` SET `dmg_min` = 45.92, `dmg_max` = 59.56 WHERE `entry` = 1725;

-- Walking speed: 2.5 yards a second for these three on live (rate 1), and 1.667 for Miner Johnson.
UPDATE `creature_template` SET `speed_walk` = 1 WHERE `entry` IN (643,2520,3450); -- Sneed, Remote-Controlled Golem, Defias Companion
UPDATE `creature_template` SET `speed_walk` = 0.666668 WHERE `entry` = 3586;      -- Miner Johnson

-- Miner Johnson 3586 swings every 2 seconds, not 1.5, and his idle emote is 173, not 233.
UPDATE `creature_classic_melee` SET `attack_ms` = 2000 WHERE `entry` = 3586;
UPDATE `creature_addon` SET `emote` = 173 WHERE `guid` = 20084079 AND `emote` = 233;

-- Rhahk'Zor 644 holds item 3326.
UPDATE `creature_equip_template` SET `ItemID1` = 3326 WHERE `CreatureID` = 644 AND `ID` = 1;
