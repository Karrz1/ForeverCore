-- Redridge Mongrel 423 never used Infected Wound 3427: the spell was in its spell list (creature_template_spell), but no script cast it.
-- On live it casts it in combat on the enemy it is fighting. In 6 of 30 fights it started the cast, first 7.6 to 23 seconds after the
-- fight began, and most fights ended without it.
-- Source: own sniff of the live realm, build 71619 (SMSG_SPELL_START and SMSG_SPELL_GO of spell 3427, 29 and 30 Dec 2026).
-- INFERRED: the first cast comes after 7 to 45 seconds, the range that gives about 6 casts in those 30 fights. No fight was long enough to
-- see a second cast, so the repeat, 15 to 45 seconds, is the one Foulmane 1847 already has here for the same spell.
-- Safe to run again.
DELETE FROM `smart_scripts` WHERE `entryorguid`=423 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,
`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(423,0,2,0,0,0,100,0,7000,45000,15000,45000,11,3427,32,2,'Redridge Mongrel - In Combat - Cast Infected Wound');
