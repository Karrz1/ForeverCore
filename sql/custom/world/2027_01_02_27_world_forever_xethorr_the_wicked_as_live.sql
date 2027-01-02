-- Xethorr the Wicked 272116 (Teldrassil, quest Twisted Hatred 98403): his place, channeling there, and live's faction and spells.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_ON_MONSTER_MOVE, SMSG_SPELL_GO, 1 Jan 2027). Safe to run again.

-- 1. His place. On live he stands still at one point at the end of the cave, and ran back to it after a fight. Ours appeared at one of four
-- points (pool 48201003) and wandered 5 yards.
-- INFERRED: the other three points are not places of his. They lie on the way he ran back, where players had pulled him.
-- The respawn time stays at 600 seconds: the sniff does not show it.
DELETE FROM `pool_members` WHERE `type`=0 AND `spawnId` IN (48201183,48201184,48201186) AND `poolSpawnId`=48201003;
DELETE FROM `creature` WHERE `guid` IN (48201183,48201184,48201186) AND `id`=272116;
UPDATE `creature` SET `position_x`=10279.651, `position_y`=1199.4434, `position_z`=1456.8889, `orientation`=0, `wander_distance`=0, `MovementType`=0
WHERE `guid`=48201185 AND `id`=272116;

-- 2. Faction 90 on live (ours 82, the one of the Gnarlpine furbolgs), and he runs at 6 yards per second (ours 8).
UPDATE `creature_template` SET `faction`=90, `speed_run`=0.857143 WHERE `entry`=272116;

-- 3. Spells.
-- Shadow Channel 1310046 out of combat: he had it when first seen, and cast it again when he was back at his place.
-- Curse of Agony 14868: 6 seconds after the first hit, then again after 32.7, 35.6 and 36.4 seconds (ours 30 to 35).
-- Drain Life 1310087: in both fights right after his health went below 70% (66% and 69%). Ours waited for 50%.
-- INFERRED: it comes again after 60 to 65 seconds, from the only repeat seen (63 seconds). Ours repeated it every 14 to 18.
DELETE FROM `smart_scripts` WHERE `entryorguid`=272116 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,
`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(272116,0,0,0,0,0,100,0,5000,7000,32000,37000,11,14868,5,'Xethorr the Wicked - In Combat - Cast Curse of Agony'),
(272116,0,1,0,2,0,100,0,0,70,60000,65000,11,1310087,2,'Xethorr the Wicked - Between 0-70% Health - Cast Drain Life'),
(272116,0,2,0,11,0,100,0,0,0,0,0,11,1310046,1,'Xethorr the Wicked - On Respawn - Cast Shadow Channel'),
(272116,0,3,0,21,0,100,0,0,0,0,0,11,1310046,1,'Xethorr the Wicked - On Reached Home - Cast Shadow Channel'),
(272116,0,4,0,4,0,100,0,0,0,0,0,92,0,1,'Xethorr the Wicked - On Aggro - Interrupt Shadow Channel');
