-- WoW Forever: combat and loot of the Mount Hyjal mobs of the quests Cleansing Winds 92017 and Fox Hole 92014.
-- Reported by Fernando Cruz. Source: own sniffs of the live realm, build 71619.
-- Wildbreath Chimaerok 249490 only used one of its three spells. Mountain Squallclimber 249491 lacked Windblast and used
-- Lightning Cloud at once; on live Windblast comes first. The aura of Lightning Cloud (1301404) comes from its area trigger.
-- First casts are as seen live. Repeat times are INFERRED, except Lightning Breath. Safe to run again.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (249490,249491) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
  `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(249490,0,0,0,0,0,100,0,3600,10000,6000,12000,11,1270197,2,'Wildbreath Chimaerok - In Combat - Cast Lightning Breath'),
(249490,0,1,0,0,0,100,0,13000,19000,20000,25000,11,13443,2,'Wildbreath Chimaerok - In Combat - Cast Rend'),
(249490,0,2,0,0,0,100,0,17000,19500,25000,25000,11,20629,2,'Wildbreath Chimaerok - In Combat - Cast Corrosive Venom Spit'),
(249491,0,0,0,0,0,100,0,7000,13000,30000,35000,11,1260576,1,'Mountain Squallclimber - In Combat - Cast Windblast'),
(249491,0,1,0,0,0,100,0,11000,18000,25000,30000,11,6535,2,'Mountain Squallclimber - In Combat - Cast Lightning Cloud'),
(249491,0,2,0,0,0,100,0,15000,21000,20000,25000,11,12553,2,'Mountain Squallclimber - In Combat - Cast Shock');

-- Rustleaf Fox: Thick Furry Mane in 9 of 19 corpses. Squallclimber: item 8146 in 2 of 7, so its 25% is INFERRED from few corpses,
-- and item 15420 came in stacks of 1 to 3.
DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND ((`Entry`=249474 AND `Item`=4583) OR (`Entry`=249491 AND `Item`=8146));
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,
  `Comment`) VALUES
(249474,0,4583,45,0,1,0,1,1,'Rustleaf Fox - Thick Furry Mane: live 9 of 19'),
(249491,0,8146,25,0,1,0,1,1,'Mountain Squallclimber - live 2 of 7');
UPDATE `creature_loot_template` SET `MaxCount`=3 WHERE `Entry`=249491 AND `ItemType`=0 AND `Item`=15420;
