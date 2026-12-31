-- WoW Forever: quest 5713, One Shot. One Kill. (Ashenvale) - fast-kill completion race.
--
-- The rebuilt event from 2026_10_26_74_world_quest_event_one_shot_one_kill.sql starts Aynasha's action list
-- 950000245 when the quest is accepted. That list still has its final Talk (id11) waiting when Marosh appears:
-- roughly 100 s spawn, then 20 s until the talk. Killing Marosh while that old list is still active makes his
-- death trigger action80 (row 11711/10) request the success list 1171100, but its allowOverride (action_param3)
-- is 0. SmartScript::SetTimedActionList returns without queueing or retrying when a list is non-empty and
-- override is false. Completing the quest and cancelling the 600 s failure timer are in the rejected list, so
-- a fast kill can remain incomplete and later fail. Killing after the old list has drained completes normally.
--
-- Let only this Marosh-death success call replace the still-running timed list. The failure timer, spawn timing,
-- completion distance, dialogue, reward and all other rows are unchanged. Idempotent: second run affects 0 rows.
-- Requires worldserver startup (or a reliable smart_scripts reload) to take effect.
UPDATE `smart_scripts`
SET `action_param3` = 1
WHERE `entryorguid` = 11711
  AND `source_type` = 0
  AND `id` = 10
  AND `event_type` = 38
  AND `event_param1` = 1
  AND `event_param2` = 1
  AND `action_type` = 80
  AND `action_param1` = 1171100
  AND `action_param2` = 2
  AND `action_param3` = 0
  AND `target_type` = 1
  AND `link` = 0;
