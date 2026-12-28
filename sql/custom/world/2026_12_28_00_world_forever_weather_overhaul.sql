-- Server-side weather overhaul for client 1.60.1.71542.
--
-- Legacy weather (Weather.Overhaul = 0) keeps reading game_weather and is unchanged.
-- Overhaul weather (Weather.Overhaul = 1) adds bounded episodes on 2 minute ticks:
--   rain: overcast lead-in (581), light/medium/heavy stages, chance for thunder (585/586);
--   snow: light/medium/heavy stages, chance for blizzard (631);
--   sandstorm: light/medium/heavy stages (598/632);
--   then a guaranteed clear cooldown.
--
-- game_weather_overhaul holds per-zone thunder and blizzard chances plus an enabled switch.
-- In overhaul mode only zones with an enabled = 1 row receive default weather. Missing rows or
-- rows with enabled = 0 stay clear (dungeons, battlegrounds, indoor capitals, stale stock zones).
--
-- Safe to run again: the table is created if absent, missing game_weather rows use INSERT IGNORE
-- so existing tuned rows stay untouched, and overhaul profiles are updated in place.

CREATE TABLE IF NOT EXISTS `game_weather_overhaul` (
  `zone` INT UNSIGNED NOT NULL,
  `thunder_chance` TINYINT UNSIGNED NOT NULL DEFAULT 20,
  `blizzard_chance` TINYINT UNSIGNED NOT NULL DEFAULT 25,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Missing classic outdoor zones, outdoor capitals, and Forever outdoor zones.
-- Existing 27 open-world game_weather rows and the dungeon/battleground rows are left as they are.
INSERT IGNORE INTO `game_weather` (`zone`,
  `spring_rain_chance`,`spring_snow_chance`,`spring_storm_chance`,
  `summer_rain_chance`,`summer_snow_chance`,`summer_storm_chance`,
  `fall_rain_chance`,`fall_snow_chance`,`fall_storm_chance`,
  `winter_rain_chance`,`winter_snow_chance`,`winter_storm_chance`,`ScriptName`) VALUES
-- Temperate rain zones.
(4,    15,0,5,  10,0,10, 15,0,5,  15,0,0,  ''), -- Blasted Lands
(8,    30,0,0,  25,0,0,  30,0,0,  25,0,0,  ''), -- Swamp of Sorrows
(16,   30,0,0,  25,0,0,  30,0,0,  25,0,0,  ''), -- Azshara
(40,   25,0,0,  15,0,0,  25,0,0,  25,0,0,  ''), -- Westfall
(46,   10,0,0,   5,0,0,  10,0,0,  10,0,0,  ''), -- Burning Steppes
(51,    5,0,5,   5,0,10,  5,0,5,   5,0,0,  ''), -- Searing Gorge
(130,  30,0,0,  25,0,0,  35,5,0,  30,10,0, ''), -- Silverpine Forest
(331,  30,0,0,  25,0,0,  30,0,0,  25,0,0,  ''), -- Ashenvale
(361,  25,0,0,  25,0,0,  30,0,0,  25,0,0,  ''), -- Felwood
(406,  20,0,0,  15,0,0,  20,5,0,  15,10,0, ''), -- Stonetalon Mountains
(493,  30,0,0,  25,0,0,  30,5,0,  25,15,0, ''), -- Moonglade
(1638, 15,0,0,  10,0,0,  20,0,0,  15,0,0,  ''), -- Thunder Bluff
(1657, 25,0,0,  20,0,0,  25,0,0,  25,0,0,  ''), -- Darnassus
(16591,35,0,0,  30,0,0,  35,0,0,  30,0,0,  ''), -- Riverglades
(16593,25,0,0,  20,0,0,  30,0,0,  25,0,0,  ''), -- Zephras Isle
(16651,25,0,0,  20,0,0,  25,0,0,  20,0,0,  ''), -- Shen'dralas
(16756,30,0,0,  25,0,0,  35,0,0,  30,0,0,  ''), -- Ruins of Gilneas
-- Savanna and dry plains.
(14,   10,0,5,   5,0,15, 10,0,10, 15,0,0,  ''), -- Durotar
(17,   10,0,5,   5,0,15, 10,0,10, 15,0,0,  ''), -- The Barrens
(400,  10,0,5,   5,0,15, 10,0,10, 15,0,0,  ''), -- Thousand Needles
(1637, 10,0,5,   5,0,15, 10,0,10, 15,0,0,  ''), -- Orgrimmar
-- Alpine snow.
(616,   5,35,0,  5,10,0, 10,30,0,  5,55,0,  ''); -- Mount Hyjal

-- Overhaul profiles for every seeded open-world zone. Existing zones keep their game_weather
-- chances and gain per-zone thunder/blizzard settings. Dungeons, battlegrounds, and the
-- indoor capitals are disabled so no default weather object is created for them.
INSERT INTO `game_weather_overhaul` (`zone`, `thunder_chance`, `blizzard_chance`, `enabled`) VALUES
-- Alpine snow.
(1,    5,30,1),   -- Dun Morogh
(36,  10,30,1),   -- Alterac Mountains
(618, 10,35,1),   -- Winterspring
(616, 10,35,1),   -- Mount Hyjal
-- Light snow only.
(38,  10,0,1),    -- Loch Modan
-- Temperate rain.
(4,   10,0,1),    -- Blasted Lands
(8,   30,0,1),    -- Swamp of Sorrows
(10,  25,0,1),    -- Duskwood
(11,  25,0,1),    -- Wetlands
(12,  25,0,1),    -- Elwynn Forest
(15,  25,0,1),    -- Dustwallow Marsh
(16,  25,0,1),    -- Azshara
(28,  20,10,1),   -- Western Plaguelands
(33,  30,0,1),    -- Stranglethorn Vale
(40,  25,0,1),    -- Westfall
(41,  10,0,1),    -- Deadwind Pass
(44,  20,0,1),    -- Redridge Mountains
(45,  20,0,1),    -- Arathi Highlands
(46,  10,0,1),    -- Burning Steppes
(47,  25,0,1),    -- The Hinterlands
(51,   5,0,1),    -- Searing Gorge
(85,  20,0,1),    -- Tirisfal Glades
(130, 20,0,1),    -- Silverpine Forest
(139, 20,10,1),   -- Eastern Plaguelands
(141, 20,0,1),    -- Teldrassil
(148, 20,0,1),    -- Darkshore
(215, 20,0,1),    -- Mulgore
(267, 20,5,1),    -- Hillsbrad Foothills
(331, 25,0,1),    -- Ashenvale
(357, 30,0,1),    -- Feralas
(361, 25,0,1),    -- Felwood
(405, 10,0,1),    -- Desolace
(406, 20,0,1),    -- Stonetalon Mountains
(490, 30,0,1),    -- Un'Goro Crater
(493, 20,5,1),    -- Moonglade
(1519,25,0,1),    -- Stormwind City
(1638,15,0,1),    -- Thunder Bluff
(1657,20,0,1),    -- Darnassus
(16591,25,0,1),   -- Riverglades
(16593,20,0,1),   -- Zephras Isle
(16651,20,0,1),   -- Shen'dralas
(16756,25,0,1),   -- Ruins of Gilneas
-- Savanna and dry plains.
(14,   5,0,1),    -- Durotar
(17,   5,0,1),    -- The Barrens
(400,  5,0,1),    -- Thousand Needles
(1637, 5,0,1),    -- Orgrimmar
-- Desert sand.
(3,    0,0,1),    -- Badlands
(440,  0,0,1),    -- Tanaris
(1377, 0,0,1),    -- Silithus
-- Disabled: dungeons, battlegrounds, indoor capitals.
(796,  0,0,0),    -- Scarlet Monastery
(1497, 0,0,0),    -- Undercity
(1537, 0,0,0),    -- Ironforge
(1977, 0,0,0),    -- Zul'Gurub
(2017, 0,0,0),    -- Stratholme
(2597, 0,0,0),    -- Alterac Valley
(3358, 0,0,0),    -- Arathi Basin
(3428, 0,0,0),    -- Ahn'Qiraj
(3429, 0,0,0),    -- Ruins of Ahn'Qiraj
(3521, 0,0,0),    -- legacy stock weather row, not in 1.60.1 AreaTable
(4080, 0,0,0)     -- legacy stock weather row, not in 1.60.1 AreaTable
ON DUPLICATE KEY UPDATE
  `thunder_chance` = VALUES(`thunder_chance`),
  `blizzard_chance` = VALUES(`blizzard_chance`),
  `enabled` = VALUES(`enabled`);
