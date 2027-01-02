-- Denalan 2080, turn-in of Denalan's Earth 997: the scene at his planter took longer than on live and left him 1.8 yards from his place.
-- Live (seconds after the turn-in): 0 walks to the planter and says "Now let us place this rare earth in my planter...", 2.5 kneels, 7.3 turns to
-- the player, bows and says "Thank you again...", 12.2 runs back to his place and turns as before.
-- Source: own sniff of the live realm, build 71619 (SMSG_ON_MONSTER_MOVE, SMSG_CHAT, SMSG_EMOTE, 1 Jan 2027). Ours came from an older game
-- version (kneeled 5 seconds after the turn-in). Safe to run again.
DELETE FROM `smart_scripts` WHERE `entryorguid`=950000082 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,
`event_param2`,`action_type`,`action_param1`,`target_type`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(950000082,9,0,0,0,0,100,0,0,0,83,2,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Remove Npc Flag Questgiver'),
(950000082,9,1,0,0,0,100,0,0,0,59,0,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Set Run Off'),
(950000082,9,2,0,0,0,100,0,0,0,69,0,8,9505.719,718.9418,1256.3969,0,'Denalan - On Quest Denalan\'s Earth Finished - Move To Planter'),
(950000082,9,3,0,0,0,100,0,0,0,1,8,7,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Say Line 8'),
(950000082,9,4,0,0,0,100,0,2500,2500,5,16,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Play Emote 16'),
(950000082,9,5,0,0,0,100,0,4800,4800,66,0,7,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Face Invoker'),
(950000082,9,6,0,0,0,100,0,0,0,5,2,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Play Emote 2'),
(950000082,9,7,0,0,0,100,0,0,0,1,9,7,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Say Line 9'),
(950000082,9,8,0,0,0,100,0,4900,4900,59,1,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Set Run On'),
(950000082,9,9,0,0,0,100,0,0,0,69,0,8,9506.918,713.7659,1255.8854,0,'Denalan - On Quest Denalan\'s Earth Finished - Move Back'),
(950000082,9,10,0,0,0,100,0,1000,1000,66,0,8,0,0,0,0.279253,'Denalan - On Quest Denalan\'s Earth Finished - Set Orientation'),
(950000082,9,11,0,0,0,100,0,0,0,82,2,1,0,0,0,0,'Denalan - On Quest Denalan\'s Earth Finished - Add Npc Flag Questgiver');
