-- Seek Redemption! 489 (Teldrassil): the scene at the end came late.
-- Source: own sniff of the live realm, build 71619 (SMSG_CHAT, SMSG_SPELL_GO, 1 Jan 2027). Safe to run again.

-- Zenn Foulhoof 2150: on live he speaks and turns into a frog (3329) at the moment of the turn-in. Ours first cast 24085, which live
-- does not, became a frog after 1 second and spoke after 2.
DELETE FROM `smart_scripts` WHERE `entryorguid`=950000021 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,
`event_param2`,`action_type`,`action_param1`,`action_param3`,`target_type`,`comment`) VALUES
(950000021,9,0,0,0,0,100,0,0,0,1,0,1,7,'Zenn Foulhoof - On Quest Seek Redemption! Finished - Say Line 0'),
(950000021,9,1,0,0,0,100,0,0,0,11,3329,0,1,'Zenn Foulhoof - On Quest Seek Redemption! Finished - Cast 3329');
