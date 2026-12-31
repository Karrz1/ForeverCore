-- Server-side weather overhaul for client 1.60.1.71542.
--
-- Legacy weather (Weather.Overhaul = 0) keeps reading game_weather only and is unchanged.
-- Overhaul weather (Weather.Overhaul = 1) adds bounded episodes on 2 minute ticks:
--   rain: overcast lead-in (581), light/medium/heavy stages, chance for thunder (585/586);
--   snow: light/medium/heavy stages, chance for blizzard (631);
--   sandstorm: light/medium/heavy stages (598/632);
--   then a guaranteed clear cooldown.
--
-- game_weather_overhaul holds per-zone thunder and blizzard chances, per-zone seasonal
-- chances, and an enabled switch. The seasonal columns are read only by overhaul mode.
-- Zones without a season override fall back to their original game_weather row.
-- In overhaul mode only zones with an enabled = 1 row receive default weather. Missing rows
-- or rows with enabled = 0 stay clear (dungeons, battlegrounds, indoor capitals, stale stock zones).
--
-- Safe to run again: the table is created if absent, missing columns are added, and overhaul
-- profiles are updated in place. On databases that applied an earlier revision, run this file
-- first and then 2026_12_28_01_world_forever_weather_v2.sql. A rerun resets the 21 seeded
-- seasonal tuples to the values in this file; NULL-seeded zones keep any manually tuned season
-- values. Re-running this file also removes only the exact rows that earlier revision's seed
-- path added to game_weather; tuned legacy rows and zone 17's original row are left alone.

CREATE TABLE IF NOT EXISTS `game_weather_overhaul` (
  `zone` INT UNSIGNED NOT NULL,
  `thunder_chance` TINYINT UNSIGNED NOT NULL DEFAULT 20,
  `blizzard_chance` TINYINT UNSIGNED NOT NULL DEFAULT 25,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `spring_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `spring_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `spring_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `summer_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `summer_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `summer_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `fall_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `fall_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `fall_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `winter_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `winter_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  `winter_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL,
  PRIMARY KEY (`zone`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'spring_rain_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `spring_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'spring_snow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `spring_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'spring_storm_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `spring_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'summer_rain_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `summer_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'summer_snow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `summer_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'summer_storm_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `summer_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'fall_rain_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `fall_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'fall_snow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `fall_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'fall_storm_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `fall_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'winter_rain_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `winter_rain_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'winter_snow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `winter_snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'winter_storm_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `winter_storm_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Overhaul rows for every seeded open-world zone. The 21 zones that had no original
-- game_weather row carry overhaul-only seasonal chances; all other rows leave the
-- season columns NULL and fall back to their existing game_weather row.
INSERT INTO `game_weather_overhaul`
  (`zone`, `thunder_chance`, `blizzard_chance`, `enabled`,
   `spring_rain_chance`, `spring_snow_chance`, `spring_storm_chance`,
   `summer_rain_chance`, `summer_snow_chance`, `summer_storm_chance`,
   `fall_rain_chance`, `fall_snow_chance`, `fall_storm_chance`,
   `winter_rain_chance`, `winter_snow_chance`, `winter_storm_chance`) VALUES
-- Alpine snow.
(1,    5,30,1, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Dun Morogh
(36,  10,30,1, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Alterac Mountains
(618, 10,35,1, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Winterspring
(616, 10,35,1, 5,35,0, 5,10,0, 10,30,0, 5,55,0), -- Mount Hyjal
-- Light snow only.
(38,  10,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Loch Modan
-- Temperate rain.
(4,   10,0,1,  15,0,5, 10,0,10, 15,0,5, 15,0,0), -- Blasted Lands
(8,   30,0,1,  30,0,0, 25,0,0, 30,0,0, 25,0,0), -- Swamp of Sorrows
(10,  25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Duskwood
(11,  25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Wetlands
(12,  25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Elwynn Forest
(15,  25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Dustwallow Marsh
(16,  25,0,1,  30,0,0, 25,0,0, 30,0,0, 25,0,0), -- Azshara
(28,  20,10,1, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Western Plaguelands
(33,  30,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Stranglethorn Vale
(40,  25,0,1,  25,0,0, 15,0,0, 25,0,0, 25,0,0), -- Westfall
(41,  10,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Deadwind Pass
(44,  20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Redridge Mountains
(45,  20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Arathi Highlands
(46,  10,0,1,  10,0,0, 5,0,0, 10,0,0, 10,0,0), -- Burning Steppes
(47,  25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- The Hinterlands
(51,  5,0,1,   5,0,5, 5,0,10, 5,0,5, 5,0,0), -- Searing Gorge
(85,  20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Tirisfal Glades
(130, 20,0,1,  30,0,0, 25,0,0, 35,5,0, 30,10,0), -- Silverpine Forest
(139, 20,10,1, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Eastern Plaguelands
(141, 20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Teldrassil
(148, 20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Darkshore
(215, 20,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Mulgore
(267, 20,5,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Hillsbrad Foothills
(331, 25,0,1,  30,0,0, 25,0,0, 30,0,0, 25,0,0), -- Ashenvale
(357, 30,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Feralas
(361, 25,0,1,  25,0,0, 25,0,0, 30,0,0, 25,0,0), -- Felwood
(405, 10,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Desolace
(406, 20,0,1,  20,0,0, 15,0,0, 20,5,0, 15,10,0), -- Stonetalon Mountains
(490, 30,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Un'Goro Crater
(493, 20,5,1,  30,0,0, 25,0,0, 30,5,0, 25,15,0), -- Moonglade
(1519,25,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Stormwind City
(1638,15,0,1,  15,0,0, 10,0,0, 20,0,0, 15,0,0), -- Thunder Bluff
(1657,20,0,1,  25,0,0, 20,0,0, 25,0,0, 25,0,0), -- Darnassus
(16591,25,0,1, 35,0,0, 30,0,0, 35,0,0, 30,0,0), -- Riverglades
(16593,20,0,1, 25,0,0, 20,0,0, 30,0,0, 25,0,0), -- Zephras Isle
(16651,20,0,1, 25,0,0, 20,0,0, 25,0,0, 20,0,0), -- Shen'dralas
(16756,25,0,1, 30,0,0, 25,0,0, 35,0,0, 30,0,0), -- Ruins of Gilneas
-- Savanna and dry plains.
(14,   5,0,1,  10,0,5, 5,0,15, 10,0,10, 15,0,0), -- Durotar
(17,   5,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- The Barrens
(400,  5,0,1,  10,0,5, 5,0,15, 10,0,10, 15,0,0), -- Thousand Needles
(1637, 5,0,1,  10,0,5, 5,0,15, 10,0,10, 15,0,0), -- Orgrimmar
-- Desert sand.
(3,    0,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Badlands
(440,  0,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Tanaris
(1377, 0,0,1,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Silithus
-- Disabled: dungeons, battlegrounds, indoor capitals.
(796,  0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Scarlet Monastery
(1497, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Undercity
(1537, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Ironforge
(1977, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Zul'Gurub
(2017, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Stratholme
(2597, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Alterac Valley
(3358, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Arathi Basin
(3428, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Ahn'Qiraj
(3429, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- Ruins of Ahn'Qiraj
(3521, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL), -- legacy stock weather row, not in 1.60.1 AreaTable
(4080, 0,0,0,  NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL, NULL,NULL,NULL)  -- legacy stock weather row, not in 1.60.1 AreaTable
ON DUPLICATE KEY UPDATE
  `thunder_chance` = VALUES(`thunder_chance`),
  `blizzard_chance` = VALUES(`blizzard_chance`),
  `enabled` = VALUES(`enabled`),
  `spring_rain_chance` = COALESCE(VALUES(`spring_rain_chance`), `spring_rain_chance`),
  `spring_snow_chance` = COALESCE(VALUES(`spring_snow_chance`), `spring_snow_chance`),
  `spring_storm_chance` = COALESCE(VALUES(`spring_storm_chance`), `spring_storm_chance`),
  `summer_rain_chance` = COALESCE(VALUES(`summer_rain_chance`), `summer_rain_chance`),
  `summer_snow_chance` = COALESCE(VALUES(`summer_snow_chance`), `summer_snow_chance`),
  `summer_storm_chance` = COALESCE(VALUES(`summer_storm_chance`), `summer_storm_chance`),
  `fall_rain_chance` = COALESCE(VALUES(`fall_rain_chance`), `fall_rain_chance`),
  `fall_snow_chance` = COALESCE(VALUES(`fall_snow_chance`), `fall_snow_chance`),
  `fall_storm_chance` = COALESCE(VALUES(`fall_storm_chance`), `fall_storm_chance`),
  `winter_rain_chance` = COALESCE(VALUES(`winter_rain_chance`), `winter_rain_chance`),
  `winter_snow_chance` = COALESCE(VALUES(`winter_snow_chance`), `winter_snow_chance`),
  `winter_storm_chance` = COALESCE(VALUES(`winter_storm_chance`), `winter_storm_chance`);

-- Remove the exact game_weather rows seeded by an earlier revision of this file.
-- Exact matching leaves later tuned rows and zone 17's original row untouched.
-- Re-run this file then 2026_12_28_01_world_forever_weather_v2.sql on databases that
-- applied the earlier revision. Audit query for any intentionally retuned leftovers:
--   SELECT * FROM `game_weather` WHERE `zone` IN
--   (4,8,14,16,40,46,51,130,331,361,400,406,493,616,1637,1638,1657,16591,16593,16651,16756);
DELETE FROM `game_weather`
WHERE (`zone`, `spring_rain_chance`, `spring_snow_chance`, `spring_storm_chance`,
       `summer_rain_chance`, `summer_snow_chance`, `summer_storm_chance`,
       `fall_rain_chance`, `fall_snow_chance`, `fall_storm_chance`,
       `winter_rain_chance`, `winter_snow_chance`, `winter_storm_chance`, `ScriptName`) IN
(
  (4, 15,0,5, 10,0,10, 15,0,5, 15,0,0, ''),
  (8, 30,0,0, 25,0,0, 30,0,0, 25,0,0, ''),
  (16, 30,0,0, 25,0,0, 30,0,0, 25,0,0, ''),
  (40, 25,0,0, 15,0,0, 25,0,0, 25,0,0, ''),
  (46, 10,0,0, 5,0,0, 10,0,0, 10,0,0, ''),
  (51, 5,0,5, 5,0,10, 5,0,5, 5,0,0, ''),
  (130, 30,0,0, 25,0,0, 35,5,0, 30,10,0, ''),
  (331, 30,0,0, 25,0,0, 30,0,0, 25,0,0, ''),
  (361, 25,0,0, 25,0,0, 30,0,0, 25,0,0, ''),
  (406, 20,0,0, 15,0,0, 20,5,0, 15,10,0, ''),
  (493, 30,0,0, 25,0,0, 30,5,0, 25,15,0, ''),
  (1638, 15,0,0, 10,0,0, 20,0,0, 15,0,0, ''),
  (1657, 25,0,0, 20,0,0, 25,0,0, 25,0,0, ''),
  (16591, 35,0,0, 30,0,0, 35,0,0, 30,0,0, ''),
  (16593, 25,0,0, 20,0,0, 30,0,0, 25,0,0, ''),
  (16651, 25,0,0, 20,0,0, 25,0,0, 20,0,0, ''),
  (16756, 30,0,0, 25,0,0, 35,0,0, 30,0,0, ''),
  (14, 10,0,5, 5,0,15, 10,0,10, 15,0,0, ''),
  (400, 10,0,5, 5,0,15, 10,0,10, 15,0,0, ''),
  (1637, 10,0,5, 5,0,15, 10,0,10, 15,0,0, ''),
  (616, 5,35,0, 5,10,0, 10,30,0, 5,55,0, '')
);
