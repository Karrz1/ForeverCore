-- Zarla's Snack Pouch (item 276744, spell 1315190): the Black Dragon Whelp (274297) fights as on the live realm.
-- It had no level and no AI: it took the level of its summoner, attacked hostile creatures on its own and never cast.
-- Live, summoned by a level 60 paladin: level 55 (4683 health, 5013 mana) and walk speed 2.77778. It stays with its owner next to
-- hostile creatures, goes for the owner's target when the owner attacks, and casts Fireball (9053) 2.7 seconds later.
-- INFERRED: the repeat time of Fireball. The whelp left 4.8 seconds after its only cast started, without a second one.
-- Reported by Fernando Cruz.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_ON_MONSTER_MOVE, SMSG_ATTACK_START, SMSG_SPELL_START).
-- Safe to run again.
DELETE FROM `creature_classic_level` WHERE `entry` = 274297;
INSERT INTO `creature_classic_level` (`entry`, `level_min`, `level_max`) VALUES
(274297, 55, 55);

UPDATE `creature_template` SET `speed_walk` = 1.11111, `AIName` = 'SmartAI' WHERE `entry` = 274297 AND `ScriptName` = '';

DELETE FROM `smart_scripts` WHERE `entryorguid` = 274297 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_flags`,
`event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(274297, 0, 0, 0, 54, 100, 0, 0, 0, 0, 0, 8, 1, 0, 1, 'Black Dragon Whelp - On Just Summoned - Set Reactstate Defensive'),
(274297, 0, 1, 0, 0, 100, 0, 2700, 2700, 5000, 8000, 11, 9053, 0, 2, 'Black Dragon Whelp - In Combat - Cast Fireball (repeat time INFERRED)');
