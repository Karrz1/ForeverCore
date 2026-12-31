-- Weather overhaul v2: zone profiles, independent lightning, day/night gating and tuned ticks.
--
-- Prerequisite: 2026_12_28_00_world_forever_weather_overhaul.sql (creates game_weather_overhaul).
-- Legacy weather (Weather.Overhaul = 0) still reads game_weather and is unchanged.
-- Overhaul-only seasonal chance columns are owned and seeded by 00; this file leaves them untouched.
--
-- game_weather_overhaul is one row per zone:
--   profile_id          1..26 climate profile in Weather.cpp (0 = legacy migration profile)
--   thunder_chance      percent chance a Rain episode becomes a Thunderstorm
--   blizzard_chance     percent chance a Snow episode reaches Blizzard (only when max_snow_peak >= 3)
--   dry_thunder_chance  optional selection weight override for DryThunder (NULL = profile default)
--   thundersnow_chance  optional percent chance a Snow episode becomes Thundersnow (NULL = profile default)
--   fog_chance          optional selection weight override for the Fog family (NULL = profile default)
--   snow_chance         optional selection weight override for the Snow family (NULL = profile default)
--   sand_chance         optional selection weight override for Sandstorm (NULL = profile default)
--   max_sand_peak       0 none, 1 light 599/600/598, 2 adds 601/632, 3 adds 603, 4 adds 602 (NULL = profile default)
--   max_snow_peak       0 none, 1 light only, 2 medium/heavy without blizzard, 3 blizzard allowed (NULL = profile default)
--   enabled             0 keeps the zone clear (dungeons, battlegrounds, indoor capitals, stale stock zones)
--
-- Profile ids:
--  1 AlpineSnow, 2 MountainForestHyjal, 3 GentleElven, 4 ElvenMarsh, 5 TemperateForest,
--  6 HighlandForest, 7 MountainWild, 8 AutumnCoast, 9 CoastalFarms, 10 RiverCoast,
-- 11 HighlandCoast, 12 HighlandMeadow, 13 CoastalMarsh, 14 BlightedCoast, 15 BlightedForest,
-- 16 HauntedHighland, 17 HauntedArcane, 18 AridFlat, 19 DesertSand, 20 Volcanic,
-- 21 ScarredBadland, 22 JungleCoast, 23 JungleBasin, 24 SkyIsle, 25 CapitalTemperate, 26 CapitalArid.
--
-- Live-tested row notes for addon mismatches:
--   511, 527, 592, 597, 612 are retired from overhaul templates: client Weather.db2 types them
--   as snow, sandstorm, sandstorm, rain, and clear, so installed addons showed snow, sand, sand,
--   rain, and clear/fog instead of fog, fog, snow, fog, and heavy rain.
--   634 is freezing fog that addons show as snow; it remains only as an optional lead-in to light snow.
-- Rows 614-618 have zero intensity and no particles and are not used. Row 572 is excluded (far thunder only).

SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'profile_id') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `profile_id` TINYINT UNSIGNED NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'dry_thunder_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `dry_thunder_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'thundersnow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `thundersnow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'fog_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `fog_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'snow_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `snow_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'sand_chance') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `sand_chance` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'max_sand_peak') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `max_sand_peak` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
SET @sql := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'game_weather_overhaul' AND COLUMN_NAME = 'max_snow_peak') = 0,
    'ALTER TABLE `game_weather_overhaul` ADD COLUMN `max_snow_peak` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Columns: zone, profile_id, thunder_chance, blizzard_chance, dry_thunder_chance, thundersnow_chance,
--          fog_chance, snow_chance, sand_chance, max_sand_peak, max_snow_peak, enabled
INSERT INTO `game_weather_overhaul`
  (`zone`, `profile_id`, `thunder_chance`, `blizzard_chance`, `dry_thunder_chance`, `thundersnow_chance`,
   `fog_chance`, `snow_chance`, `sand_chance`, `max_sand_peak`, `max_snow_peak`, `enabled`) VALUES
(1, 1, 5, 30, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Dun Morogh (AlpineSnow)
(36, 1, 10, 30, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Alterac Mountains (AlpineSnow)
(618, 1, 10, 35, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Winterspring (AlpineSnow)
(616, 2, 10, 12, NULL, NULL, NULL, NULL, NULL, NULL, 3, 1), -- Mount Hyjal (MountainForestHyjal)
(141, 3, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Teldrassil (GentleElven)
(493, 3, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Moonglade (GentleElven)
(331, 3, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Ashenvale (GentleElven)
(1657, 3, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Darnassus (GentleElven)
(357, 4, 5, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Feralas (ElvenMarsh)
(12, 5, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Elwynn Forest (TemperateForest)
(44, 6, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Redridge Mountains (HighlandForest)
(47, 6, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- The Hinterlands (HighlandForest)
(267, 6, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Hillsbrad Foothills (HighlandForest)
(38, 6, 25, 0, NULL, NULL, NULL, 12, NULL, NULL, 1, 1), -- Loch Modan (HighlandForest, rare light snow)
(406, 7, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Stonetalon Mountains (MountainWild)
(16, 8, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Azshara (AutumnCoast)
(40, 9, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Westfall (CoastalFarms)
(16591, 10, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Riverglades (RiverCoast)
(45, 11, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Arathi Highlands (HighlandCoast)
(215, 12, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Mulgore (HighlandMeadow)
(1638, 12, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Thunder Bluff (HighlandMeadow)
(11, 13, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Wetlands (CoastalMarsh)
(15, 13, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Dustwallow Marsh (CoastalMarsh)
(148, 13, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Darkshore (CoastalMarsh)
(8, 14, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Swamp of Sorrows (BlightedCoast)
(130, 14, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Silverpine Forest (BlightedCoast)
(16756, 14, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Ruins of Gilneas (BlightedCoast)
(10, 15, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Duskwood (BlightedForest)
(85, 15, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Tirisfal Glades (BlightedForest)
(28, 15, 25, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 1), -- Western Plaguelands (BlightedForest, no snow)
(139, 15, 25, 0, NULL, NULL, NULL, 0, NULL, 0, 0, 1), -- Eastern Plaguelands (BlightedForest, no snow)
(361, 15, 25, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Felwood (BlightedForest)
(41, 16, 12, 0, 38, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Deadwind Pass (HauntedHighland)
(16651, 17, 12, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Shen'dralas (HauntedArcane)
(405, 18, 12, 0, NULL, NULL, NULL, NULL, 45, NULL, NULL, 1), -- Desolace (AridFlat, high light dust)
(14, 18, 12, 0, NULL, NULL, NULL, NULL, 24, NULL, NULL, 1), -- Durotar (AridFlat)
(17, 18, 12, 0, 36, NULL, NULL, NULL, 12, NULL, NULL, 1), -- The Barrens (AridFlat, high dry thunder)
(3, 19, 0, 0, NULL, NULL, NULL, NULL, 26, 4, NULL, 1), -- Badlands (DesertSand, rare extreme)
(440, 19, 0, 0, NULL, NULL, NULL, NULL, NULL, 4, NULL, 1), -- Tanaris (DesertSand)
(1377, 19, 0, 0, NULL, NULL, NULL, NULL, 38, 4, NULL, 1), -- Silithus (DesertSand, DustWall primary)
(400, 19, 0, 0, NULL, NULL, NULL, NULL, NULL, 3, NULL, 1), -- Thousand Needles (DesertSand, no 602)
(46, 20, 10, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Burning Steppes (Volcanic)
(51, 20, 5, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Searing Gorge (Volcanic)
(4, 21, 10, 0, 38, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Blasted Lands (ScarredBadland)
(33, 22, 30, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Stranglethorn Vale (JungleCoast)
(490, 23, 30, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Un'Goro Crater (JungleBasin)
(16593, 24, 35, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Zephras Isle (SkyIsle)
(1519, 25, 5, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Stormwind City (CapitalTemperate)
(1637, 26, 5, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1), -- Orgrimmar (CapitalArid)
-- Disabled zones: fail closed, no default weather object.
(796, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Scarlet Monastery
(1497, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Undercity
(1537, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Ironforge
(1977, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Zul'Gurub
(2017, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Stratholme
(2597, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Alterac Valley
(3358, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Arathi Basin
(3428, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Ahn'Qiraj
(3429, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- Ruins of Ahn'Qiraj
(3521, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0), -- legacy stock weather row, not in AreaTable
(4080, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0)  -- legacy stock weather row, not in AreaTable
ON DUPLICATE KEY UPDATE
  `profile_id` = VALUES(`profile_id`),
  `thunder_chance` = VALUES(`thunder_chance`),
  `blizzard_chance` = VALUES(`blizzard_chance`),
  `dry_thunder_chance` = VALUES(`dry_thunder_chance`),
  `thundersnow_chance` = VALUES(`thundersnow_chance`),
  `fog_chance` = VALUES(`fog_chance`),
  `snow_chance` = VALUES(`snow_chance`),
  `sand_chance` = VALUES(`sand_chance`),
  `max_sand_peak` = VALUES(`max_sand_peak`),
  `max_snow_peak` = VALUES(`max_snow_peak`),
  `enabled` = VALUES(`enabled`);
