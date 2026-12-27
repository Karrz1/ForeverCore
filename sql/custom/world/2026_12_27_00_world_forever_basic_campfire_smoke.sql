-- Basic Campfire: restore the drifting plume seen after placing kit 279981 on official Forever 1.60.1.71619.
-- Client DB2: SpellVisual 194190 -> kit 284582 -> effect 58111 -> FileDataID 8513696. Visual match by in-game comparison.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 529161 AND `AIName` = '' AND `ScriptName` = '';

-- Wait until the spawn ID has been assigned. Check the exclusions on the triggered event once,
-- since a failed condition on a timed update would keep retrying on permanent fires.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 529161 AND `source_type` = 1 AND `id` IN (0, 1);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `Difficulties`, `event_type`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(529161, 1, 0, '', 60, 100, 1, 3000, 3000, '', 73, 2, 0, 1, 'Basic Campfire - After 3 seconds - Trigger smoke check'),
(529161, 1, 1, '', 59, 100, 1, 2, 0, '', 147, 42, 194190, 1, 'Basic Campfire - On smoke check - Play spell visual on self');

-- Condition target 1 is the script's own gameobject. Exclude every existing world spawn of the same entry.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 2 AND `SourceEntry` = 529161 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
SELECT 22, 2, 529161, 1, 51, 1, 8, 529161, `guid`, 1, 'Basic Campfire - Skip permanent world spawn'
FROM `gameobject` WHERE `id` = 529161;
