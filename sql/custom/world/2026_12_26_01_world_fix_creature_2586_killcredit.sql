-- Fixes incorrect quest kill credit for creature 2586.
-- Source: In-game testing identified that KillCredit1 granted
-- unintended quest objective credit for creature 2589 when creature 2586 was killed.

UPDATE creature_template
SET KillCredit1 = 0
WHERE entry = 2586;
