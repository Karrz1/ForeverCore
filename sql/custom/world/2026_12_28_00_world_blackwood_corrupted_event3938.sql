-- WoW Forever: quest 4763, The Blackwood Corrupted (spell 16072 -> event 3938).
--
-- The converted SmartAI event summoned three hostile Blackwood Warriors and Xabraxxis together, all with
-- AttackInvoker; a legacy event_scripts row also summoned another satyr immediately. Neither path ran any
-- purification: surrounding furbolgs stayed hostile, and the satyr arrived at the same moment as the warriors.
--
-- The complete feast is now the named C++ event classic_event_purify_food (src/server/scripts/Custom/Classic/
-- kalimdor/classic_darkshore.cpp): nearby and newly summoned Blackwood furbolgs converge on the food, eat,
-- turn friendly, and later restore; only after they are purified does Xabraxxis appear, after at least 20 seconds.
-- Retire both old database spawn paths so only that controller creates the satyr. Safe to run again.
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES (3938, 'classic_event_purify_food')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);
DELETE FROM `event_scripts` WHERE `id` = 3938;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 3938 AND `source_type` = 3;
