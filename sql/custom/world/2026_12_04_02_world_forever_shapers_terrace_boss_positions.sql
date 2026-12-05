-- The Shaper's Terrace (map 3001): boss spawns moved to the ground where they stand in game.
-- Titanosaur (253201, spawn 48141045): the spawn at z 18.327 is under the floor and the boss falls through it without end. Moved
-- to the spot seen in game at X -5681.807617, Y -760.521851, Z 24.485821, orientation 4.669829 (a standing spawn, MovementType 0).
-- The guard keeps the update to the row that still has the old position (compared with a tolerance, since the columns are float),
-- so running it after .npc move changes nothing.
UPDATE `creature` SET `position_x` = -5681.807617, `position_y` = -760.521851, `position_z` = 24.485821, `orientation` = 4.669829
WHERE `guid` = 48141045 AND `id` = 253201 AND `map` = 3001 AND ABS(`position_x` - (-5681.71)) < 0.01 AND ABS(`position_y` - (-647.823)) < 0.01 AND ABS(`position_z` - 18.327) < 0.01;

-- The Titanosaur (253201) is drawn at its client model scale: CreatureModelScale 2.5 (CreatureDisplayInfo 142989). The server
-- used the template scale 1 for the object, so the boss looked small and its hitbox and combat reach were 1-scale too. Scale 2.5
-- checked in game with .modify scale 2.5. The template is only used by this boss (spawn 48141045). The guard keeps the update
-- to a template that still has scale 1.
UPDATE `creature_template` SET `scale` = 2.5 WHERE `entry` = 253201 AND `scale` = 1;

-- Shaper's Terrace: the other creatures whose client scale (CreatureDisplayInfo.CreatureModelScale x CreatureModelData.ModelScale)
-- is not 1, while the server used the template scale 1. The client does not apply CreatureModelScale on its own (the Titanosaur
-- looked small at 1 and is right at 2.5). Templates 262689 and 262696 also spawn on other maps, and the DNT kill credits are
-- invisible, so they are left out. The guard keeps each update to a template that still has scale 1.
UPDATE `creature_template` SET `scale` = 2.5 WHERE `entry` = 261749 AND `scale` = 1; -- Devilsaur
UPDATE `creature_template` SET `scale` = 2.5 WHERE `entry` = 261750 AND `scale` = 1; -- Tyranosaur
UPDATE `creature_template` SET `scale` = 2.5 WHERE `entry` = 261752 AND `scale` = 1; -- Devilsaur
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 261770 AND `scale` = 1; -- Azurepetal Trapper
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 261771 AND `scale` = 1; -- Diemetradon
UPDATE `creature_template` SET `scale` = 1.75 WHERE `entry` = 261773 AND `scale` = 1; -- Tar Lurker
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 261774 AND `scale` = 1; -- Azurepetal Flayer
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 261779 AND `scale` = 1; -- Tar Walker
UPDATE `creature_template` SET `scale` = 1.25 WHERE `entry` = 261780 AND `scale` = 1; -- Quickpetal Lasher
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 261781 AND `scale` = 1; -- Tar Crawler
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 261782 AND `scale` = 1; -- Tar Hunter
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 261783 AND `scale` = 1; -- Thunderstomp Stegodon
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 261785 AND `scale` = 1; -- Plated Stegodon
UPDATE `creature_template` SET `scale` = 0.5 WHERE `entry` = 261791 AND `scale` = 1; -- Parrot
UPDATE `creature_template` SET `scale` = 1.15 WHERE `entry` = 261811 AND `scale` = 1; -- Tor'Rel
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 261812 AND `scale` = 1; -- Thunderhoof
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 261813 AND `scale` = 1; -- Venomridge
UPDATE `creature_template` SET `scale` = 1.25 WHERE `entry` = 261866 AND `scale` = 1; -- Pterrordax
UPDATE `creature_template` SET `scale` = 1.15 WHERE `entry` = 261898 AND `scale` = 1; -- Ravasaur Juvenile
UPDATE `creature_template` SET `scale` = 0.85 WHERE `entry` = 261934 AND `scale` = 1; -- Ravasaur Stalker
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 261944 AND `scale` = 1; -- Thunderstomp Stegodon
UPDATE `creature_template` SET `scale` = 3 WHERE `entry` = 261952 AND `scale` = 1; -- Lightning
UPDATE `creature_template` SET `scale` = 2.25 WHERE `entry` = 261955 AND `scale` = 1; -- Plated Stegodon
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 261968 AND `scale` = 1; -- Azurepetal Sporecaller
UPDATE `creature_template` SET `scale` = 1.8 WHERE `entry` = 261974 AND `scale` = 1; -- Cinder
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 261980 AND `scale` = 1; -- Terrace Thunderer
UPDATE `creature_template` SET `scale` = 1.3 WHERE `entry` = 262027 AND `scale` = 1; -- Tar Beast
UPDATE `creature_template` SET `scale` = 1.8 WHERE `entry` = 262081 AND `scale` = 1; -- Bolt
UPDATE `creature_template` SET `scale` = 1.1 WHERE `entry` = 262117 AND `scale` = 1; -- Stegodon Young
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 262127 AND `scale` = 1; -- Direhorn Matriarch
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 262167 AND `scale` = 1; -- Emerald Seedling
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 262188 AND `scale` = 1; -- Emberleaf Flayer
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 262191 AND `scale` = 1; -- Emberleaf Scorcher
UPDATE `creature_template` SET `scale` = 1.8 WHERE `entry` = 262297 AND `scale` = 1; -- Snowtalon
UPDATE `creature_template` SET `scale` = 1.15 WHERE `entry` = 262299 AND `scale` = 1; -- Eastgrotto Gorilla
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 262300 AND `scale` = 1; -- Eastgrotto Dweller
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 262301 AND `scale` = 1; -- Eastgrotto Silverback
UPDATE `creature_template` SET `scale` = 1.15 WHERE `entry` = 262685 AND `scale` = 1; -- Ravasaur Trapper
UPDATE `creature_template` SET `scale` = 1.15 WHERE `entry` = 262697 AND `scale` = 1; -- Ravasaur Trapper
UPDATE `creature_template` SET `scale` = 2 WHERE `entry` = 272317 AND `scale` = 1; -- Stone Guardian
UPDATE `creature_template` SET `scale` = 1.25 WHERE `entry` = 272318 AND `scale` = 1; -- Living Blaze
UPDATE `creature_template` SET `scale` = 1.5 WHERE `entry` = 272320 AND `scale` = 1; -- Purified Horror
UPDATE `creature_template` SET `scale` = 1.8 WHERE `entry` = 272561 AND `scale` = 1; -- Vitrix

-- Vitrix (272561, spawn 48140005): moved to the spot seen in game at X -5591.769531, Y -1320.290283, Z 36.374119, orientation
-- 3.034984 (a standing spawn, MovementType 0). The guard keeps the update to the row that still has the old position.
UPDATE `creature` SET `position_x` = -5591.769531, `position_y` = -1320.290283, `position_z` = 36.374119, `orientation` = 3.034984
WHERE `guid` = 48140005 AND `id` = 272561 AND `map` = 3001 AND ABS(`position_x` - (-5520.8)) < 0.01 AND ABS(`position_y` - (-845.8)) < 0.01 AND ABS(`position_z` - 22.67) < 0.01;

-- Bolt (262081, spawn 48140001): moved to the spot seen in game at X -5926.861816, Y -1221.150391, Z 9.394838, orientation 0.063295
-- (a standing spawn, MovementType 0). The guard keeps the update to the row that still has the old position.
UPDATE `creature` SET `position_x` = -5926.861816, `position_y` = -1221.150391, `position_z` = 9.394838, `orientation` = 0.063295
WHERE `guid` = 48140001 AND `id` = 262081 AND `map` = 3001 AND ABS(`position_x` - (-5933)) < 0.01 AND ABS(`position_y` - (-1183.3)) < 0.01 AND ABS(`position_z` - 9.12) < 0.01;

-- Izha'Rel (253218, spawn 48141082) and Tor'Rel (261811, spawn 48141187): the pair is moved so its midpoint stands at the spot
-- seen in game (X -5659.914551, Y -1621.429199, Z 41.481712), keeping their original distance and facing (orientation unchanged).
-- Each guard only applies to the row that still has the old position.
UPDATE `creature` SET `position_x` = -5661.579551, `position_y` = -1622.149199, `position_z` = 41.321712
WHERE `guid` = 48141082 AND `id` = 253218 AND `map` = 3001 AND ABS(`position_x` - (-5631.65)) < 0.01 AND ABS(`position_y` - (-1225.24)) < 0.01 AND ABS(`position_z` - 33.516) < 0.01;
UPDATE `creature` SET `position_x` = -5658.249551, `position_y` = -1620.709199, `position_z` = 41.641712
WHERE `guid` = 48141187 AND `id` = 261811 AND `map` = 3001 AND ABS(`position_x` - (-5628.32)) < 0.01 AND ABS(`position_y` - (-1223.8)) < 0.01 AND ABS(`position_z` - 33.836) < 0.01;
