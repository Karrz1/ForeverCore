-- WoW Forever: Noxious Slime 243509 casts Diseased Slime 6907. It had no spells.
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619.
-- 16 casts by 14 slimes, first one mostly 6 to 17 seconds into the fight, again after 6.1 and 8.5 seconds. Safe to run again.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=243509;
DELETE FROM `smart_scripts` WHERE `entryorguid`=243509 AND `source_type`=0 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `event_param3`,
    `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_x`, `target_y`, `target_z`,
    `target_o`, `comment`) VALUES
(243509, 0, 0, 0, 0, 100, 6000, 17000, 6000, 9000, 11, 6907, 0, 0, 2, 0, 0, 0, 0, 'Noxious Slime - In combat - Cast Diseased Slime');
-- He does not cast it again on a target that still has it (32 = only if the aura is not there). In the sniff no cast started on a
-- player who had it.
UPDATE `smart_scripts` SET `action_param2`=32 WHERE `entryorguid`=243509 AND `source_type`=0 AND `action_type`=11 AND `action_param1`=6907;
