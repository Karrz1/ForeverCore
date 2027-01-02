-- Kaylaena Springwhisper 249235 (Mount Hyjal) keeps Mark of the Wild 1291335 and Thorns 1291338 on herself on live; here she had
-- no buffs and no script.
-- Source: seen on live (client 1.60.1.71619): both buffs are on her, and she cast Thorns again after it ran out. Screenshot in the
-- PR. The check times below are ours: out of combat, every 5 to 10 seconds, she casts a buff only if it is missing.
-- Safe to run more than once.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 249235;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 249235 AND `source_type` = 0 AND `id` IN (0, 1);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
`event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(249235, 0, 0, 0, 1, 0, 100, 0, 1000, 1000, 5000, 10000, 11, 1291335, 32, 1,
'Kaylaena Springwhisper - Out of Combat - Cast Mark of the Wild on Self (if not present)'),
(249235, 0, 1, 0, 1, 0, 100, 0, 4000, 4000, 5000, 10000, 11, 1291338, 32, 1,
'Kaylaena Springwhisper - Out of Combat - Cast Thorns on Self (if not present)');
