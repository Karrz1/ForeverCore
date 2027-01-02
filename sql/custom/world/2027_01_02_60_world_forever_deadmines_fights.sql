-- The Deadmines: fights as on the live realm.
-- 1. Edwin VanCleef 639 and Sneed 643 hold a weapon in each hand but only swung the main one. On live they swing both: 16 of 37 swings
--    of VanCleef and 11 of 23 swings of Sneed were off hand. Flag 0x800 is CREATURE_FLAG_EXTRA_USE_OFFHAND_ATTACK.
--    Mr. Smite 646 does it only with his two axes, so that is in his script (classic_boss_mr_smite.cpp): 5 of 10 swings.
-- 2. Defias Pirate 657 casts Attack 7389 when the fight starts if it has its parrot out: the parrot attacks 50% faster. Seen on 17
--    Pirates. The spell needs a pet, so a Pirate without a parrot casts nothing.
-- 3. Defias Blackguard 636 casts Faded 6408 on itself when the fight starts (stealth, 30% slower). Seen on 4 of 4.
-- Source: own sniff of the live realm, build 71619 (SMSG_ATTACKER_STATE_UPDATE, SMSG_SPELL_START, SMSG_SPELL_GO).
-- Safe to run again.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x800 WHERE `entry` IN (639,643);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `id` = 1 AND `entryorguid` IN (636,657);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(636,0,1,0,4,0,100,0,11,6408,1,'Defias Blackguard - On Aggro - Cast Faded on self'),
(657,0,1,0,4,0,100,0,11,7389,1,'Defias Pirate - On Aggro - Cast Attack on its parrot');
