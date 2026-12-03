-- Classic 1.60 (Forever): Waylaid Crates drop as on live (GitHub #351 follow-up; replaces the 2 % / 8 % defaults of 2026_11_20_41).
-- Sources: Wowhead WoW Forever, "dropped by" of all 30 labeled crates (about 82,000 drops over 2,000 creatures, read 3 December),
-- and Efficient Games' EG Link loot windows (https://efficient.games, CC BY 4.0, github.com/JIVESCORP/eg-link-output-wowf,
-- builds 70205-71139). Changed: counted and converted to the rates below.
--
-- What live does:
--  * Creatures drop the labeled crates (Waylaid Crate: Apprentice Herbs ...) directly. The unlabeled Waylaid Crate 248549 is in
--    no loot window on either source, in any build (EG Link: 194 labeled crates in 36,708 creature loot windows, 0 unlabeled).
--    Its Read Label spell is left as it is, so crates players already hold still open.
--  * Gathered crates (Herbs, Ore, Textiles, Curiosities) are white, crafted ones (Fabrics, Ingots, Parts) green. Open-world
--    creatures drop mostly white ones, dungeon creatures mostly green ones. Per kill, creatures with 300 or more kills:
--                               white    green
--      normal, open world       0.379 %  0.062 %   (876 creatures, 4.0 million kills)
--      normal, dungeon          0.055 %  0.467 %   ( 47 creatures, 0.5 million kills)
--      elite, open world        0.750 %  0.521 %   (279 creatures, 0.8 million kills)
--      elite, dungeon           0.519 %  0.841 %   (468 creatures, 3.7 million kills)
--      rare                     0.64 %   0.18 %    ( 55 creatures with 100+ kills, 15,000 kills: few, and an upper bound)
--      rare elite               0.24 %   0.21 %    ( 32 creatures with 100+ kills, 13,000 kills: few, and an upper bound)
--    The same at every level. No crate from bosses, "minus" or trivial creatures, nor below creature level 13.
--  * The tier follows the creature's level, with a blend where one tier hands over to the next (share of the higher tier
--    among single-level creatures): 21 5 %, 22 13 %, 23 41 %, 24 88 %; 31 16 %, 32 16 %, 33 71 %, 34 91 %; 45 5 %,
--    46 12 %, 47 50 %, 48 83 %. So: 13-20 Apprentice, 25-30 Journeyman, 35-44 Expert, 49+ Artisan.
--  * Within a colour the kinds come about evenly (Expert / Artisan herbs: Earthly and Flowering share the herb part).
--  * Filling a crate (Stock Crate) gives the Sealed crate of the crate's own colour: crafted crates pay 10/20/30/40 Merchant's
--    Favor, gathered ones 5/10/15/20 (players' reports on Wowhead, one per crate). Here it was 75 % white / 25 % green.
-- Which creatures: as in 2026_11_20_41 (a loot table, a spawn, not a critter / totem / non-combat pet / gas cloud / wild pet),
-- classic level 13 or more, normal / elite / rare / rare elite, spawned in the open world (maps 0, 1, Alterac Valley 30) or in
-- a dungeon or raid (instance_template). A loot table shared by several creatures takes the creature it is named after.
-- Safe to run again.

-- Reference tables: 9248600 + 10 * tier (1 Apprentice .. 4 Artisan) + colour (1 white, 2 green); one crate of that kind each.
DELETE FROM `reference_loot_template` WHERE `Entry` IN (9248611,9248612,9248621,9248622,9248631,9248632,9248641,9248642);
INSERT INTO `reference_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(9248611,0,248682,25,0,1,1,1,1,'Waylaid Crates, white Apprentice: Apprentice Herbs'),
(9248611,0,248683,25,0,1,1,1,1,'Waylaid Crates, white Apprentice: Apprentice Ore'),
(9248611,0,248684,25,0,1,1,1,1,'Waylaid Crates, white Apprentice: Apprentice Textiles'),
(9248611,0,248685,25,0,1,1,1,1,'Waylaid Crates, white Apprentice: Apprentice Curiosities'),
(9248612,0,248702,0,0,1,1,1,1,'Waylaid Crates, green Apprentice: Apprentice Fabrics'),
(9248612,0,248703,0,0,1,1,1,1,'Waylaid Crates, green Apprentice: Apprentice Ingots'),
(9248612,0,248704,0,0,1,1,1,1,'Waylaid Crates, green Apprentice: Apprentice Parts'),
(9248621,0,248686,25,0,1,1,1,1,'Waylaid Crates, white Journeyman: Journeyman Herbs'),
(9248621,0,248687,25,0,1,1,1,1,'Waylaid Crates, white Journeyman: Journeyman Ore'),
(9248621,0,248688,25,0,1,1,1,1,'Waylaid Crates, white Journeyman: Journeyman Textiles'),
(9248621,0,248689,25,0,1,1,1,1,'Waylaid Crates, white Journeyman: Journeyman Curiosities'),
(9248622,0,248705,0,0,1,1,1,1,'Waylaid Crates, green Journeyman: Journeyman Fabrics'),
(9248622,0,248706,0,0,1,1,1,1,'Waylaid Crates, green Journeyman: Journeyman Ingots'),
(9248622,0,248707,0,0,1,1,1,1,'Waylaid Crates, green Journeyman: Journeyman Parts'),
(9248631,0,248690,12.5,0,1,1,1,1,'Waylaid Crates, white Expert: Earthly Expert Herbs'),
(9248631,0,248691,12.5,0,1,1,1,1,'Waylaid Crates, white Expert: Flowering Expert Herbs'),
(9248631,0,248692,25,0,1,1,1,1,'Waylaid Crates, white Expert: Expert Ore'),
(9248631,0,248693,25,0,1,1,1,1,'Waylaid Crates, white Expert: Expert Textiles'),
(9248631,0,248694,25,0,1,1,1,1,'Waylaid Crates, white Expert: Expert Curiosities'),
(9248632,0,248708,0,0,1,1,1,1,'Waylaid Crates, green Expert: Expert Fabrics'),
(9248632,0,248709,0,0,1,1,1,1,'Waylaid Crates, green Expert: Expert Ingots'),
(9248632,0,248710,0,0,1,1,1,1,'Waylaid Crates, green Expert: Expert Parts'),
(9248641,0,248695,12.5,0,1,1,1,1,'Waylaid Crates, white Artisan: Earthly Artisan Herbs'),
(9248641,0,248696,12.5,0,1,1,1,1,'Waylaid Crates, white Artisan: Flowering Artisan Herbs'),
(9248641,0,248697,25,0,1,1,1,1,'Waylaid Crates, white Artisan: Artisan Ore'),
(9248641,0,248698,25,0,1,1,1,1,'Waylaid Crates, white Artisan: Artisan Textiles'),
(9248641,0,248699,25,0,1,1,1,1,'Waylaid Crates, white Artisan: Artisan Curiosities'),
(9248642,0,248711,0,0,1,1,1,1,'Waylaid Crates, green Artisan: Artisan Fabrics'),
(9248642,0,248712,0,0,1,1,1,1,'Waylaid Crates, green Artisan: Artisan Ingots'),
(9248642,0,248713,0,0,1,1,1,1,'Waylaid Crates, green Artisan: Artisan Parts');

-- Tier by creature level: `tier`, and the share of `tier` + 1 in the hand-over levels.
DROP TEMPORARY TABLE IF EXISTS `waylaid_tier`;
CREATE TEMPORARY TABLE `waylaid_tier` (`lvl` TINYINT UNSIGNED PRIMARY KEY, `tier` TINYINT UNSIGNED NOT NULL, `next_share` FLOAT NOT NULL);
INSERT INTO `waylaid_tier` VALUES
(13,1,0),(14,1,0),(15,1,0),(16,1,0),(17,1,0),(18,1,0),(19,1,0),(20,1,0),(21,1,0.05),(22,1,0.13),(23,1,0.41),(24,1,0.88),
(25,2,0),(26,2,0),(27,2,0),(28,2,0),(29,2,0),(30,2,0),(31,2,0.16),(32,2,0.16),(33,2,0.71),(34,2,0.91),
(35,3,0),(36,3,0),(37,3,0),(38,3,0),(39,3,0),(40,3,0),(41,3,0),(42,3,0),(43,3,0),(44,3,0),(45,3,0.05),(46,3,0.12),(47,3,0.50),(48,3,0.83),
(49,4,0),(50,4,0),(51,4,0),(52,4,0),(53,4,0),(54,4,0),(55,4,0),(56,4,0),(57,4,0),(58,4,0),(59,4,0),(60,4,0),(61,4,0),(62,4,0),(63,4,0);

-- Chance per kill by classification (0 normal, 1 elite, 2 rare elite, 4 rare) and place (0 open world, 1 dungeon).
DROP TEMPORARY TABLE IF EXISTS `waylaid_rate`;
CREATE TEMPORARY TABLE `waylaid_rate` (`cls` TINYINT UNSIGNED, `inst` TINYINT UNSIGNED, `white` FLOAT NOT NULL, `green` FLOAT NOT NULL, `what` VARCHAR(32) NOT NULL, PRIMARY KEY (`cls`,`inst`));
INSERT INTO `waylaid_rate` VALUES
(0,0,0.379,0.062,'normal, open world'),(0,1,0.055,0.467,'normal, dungeon'),
(1,0,0.750,0.521,'elite, open world'),(1,1,0.519,0.841,'elite, dungeon'),
(4,0,0.64,0.18,'rare'),(4,1,0.64,0.18,'rare'),
(2,0,0.24,0.21,'rare elite'),(2,1,0.24,0.21,'rare elite');

-- The creatures (crate rows of earlier runs do not count as a loot table).
DROP TEMPORARY TABLE IF EXISTS `waylaid_src`;
CREATE TEMPORARY TABLE `waylaid_src` AS
SELECT d.`LootID` AS `loot`, t.`entry`, t.`Classification` AS `cls`, LEAST(l.`level_min`, 63) AS `lvl`,
  CASE WHEN EXISTS (SELECT 1 FROM `creature` c WHERE c.`id` = t.`entry` AND c.`map` IN (0, 1, 30)) THEN 0
       WHEN EXISTS (SELECT 1 FROM `creature` c JOIN `instance_template` i ON i.`map` = c.`map` WHERE c.`id` = t.`entry`) THEN 1 END AS `inst`
FROM `creature_template` t
JOIN `creature_template_difficulty` d ON d.`Entry` = t.`entry` AND d.`DifficultyID` = 0
JOIN `creature_classic_level` l ON l.`entry` = t.`entry`
WHERE d.`LootID` > 0
  AND l.`level_min` >= 13
  AND t.`Classification` IN (0, 1, 2, 4)
  AND t.`type` NOT IN (8, 11, 12, 13, 14)
  AND EXISTS (SELECT 1 FROM `creature_loot_template` x WHERE x.`Entry` = d.`LootID`
              AND NOT (x.`ItemType` = 0 AND (x.`Item` = 248549 OR x.`Item` BETWEEN 248682 AND 248713))
              AND NOT (x.`ItemType` = 1 AND x.`Item` BETWEEN 9248611 AND 9248642));
DELETE FROM `waylaid_src` WHERE `inst` IS NULL;
DROP TEMPORARY TABLE IF EXISTS `waylaid_pick`;
CREATE TEMPORARY TABLE `waylaid_pick` AS
SELECT `loot`, COALESCE(MAX(CASE WHEN `entry` = `loot` THEN `entry` END), MIN(`entry`)) AS `entry` FROM `waylaid_src` GROUP BY `loot`;

-- Out with the old crate drops: the unlabeled crate (2026_11_20_41), labeled crates from single-creature lists (they are now
-- covered here), earlier runs of this file.
DELETE FROM `creature_loot_template` WHERE `ItemType` = 0 AND (`Item` = 248549 OR `Item` BETWEEN 248682 AND 248713);
DELETE FROM `creature_loot_template` WHERE `ItemType` = 1 AND `Item` BETWEEN 9248611 AND 9248642;

INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT s.`loot`, 1, 9248600 + 10 * (t.`tier` + k.`up`) + c.`col`,
       ROUND(IF(c.`col` = 1, r.`white`, r.`green`) * IF(k.`up` = 1, t.`next_share`, 1 - t.`next_share`), 4), 0, 1, 0, 1, 1,
       CONCAT('Waylaid Crates, ', IF(c.`col` = 1, 'white ', 'green '), ELT(t.`tier` + k.`up`, 'Apprentice', 'Journeyman', 'Expert', 'Artisan'),
              ' (live rate: ', r.`what`, ', level ', s.`lvl`, ')')
FROM `waylaid_src` s
JOIN `waylaid_pick` p ON p.`loot` = s.`loot` AND p.`entry` = s.`entry`
JOIN `waylaid_tier` t ON t.`lvl` = s.`lvl`
JOIN `waylaid_rate` r ON r.`cls` = s.`cls` AND r.`inst` = s.`inst`
JOIN (SELECT 1 AS `col` UNION ALL SELECT 2) c
JOIN (SELECT 0 AS `up` UNION ALL SELECT 1) k
WHERE k.`up` = 0 OR t.`next_share` > 0;

DROP TEMPORARY TABLE `waylaid_tier`;
DROP TEMPORARY TABLE `waylaid_rate`;
DROP TEMPORARY TABLE `waylaid_src`;
DROP TEMPORARY TABLE `waylaid_pick`;

-- Stock Crate: the Sealed crate of the crate's own colour (gathered 1247426-1247443 white, crafted 1247446-1247457 green).
DELETE FROM `spell_loot_template` WHERE `Entry` BETWEEN 1247426 AND 1247457 AND `Item` BETWEEN 248765 AND 248779;
INSERT INTO `spell_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(1247426,0,248765,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Herbs) - Sealed Apprentice Crate, white'),
(1247427,0,248765,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Ore) - Sealed Apprentice Crate, white'),
(1247428,0,248765,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Textiles) - Sealed Apprentice Crate, white'),
(1247429,0,248765,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Curiosities) - Sealed Apprentice Crate, white'),
(1247430,0,248766,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Herbs) - Sealed Journeyman Crate, white'),
(1247431,0,248766,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Ore) - Sealed Journeyman Crate, white'),
(1247432,0,248766,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Textiles) - Sealed Journeyman Crate, white'),
(1247433,0,248766,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Curiosities) - Sealed Journeyman Crate, white'),
(1247434,0,248767,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Earthly Expert Herbs) - Sealed Expert Crate, white'),
(1247435,0,248767,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Flowering Expert Herbs) - Sealed Expert Crate, white'),
(1247436,0,248767,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Ore) - Sealed Expert Crate, white'),
(1247437,0,248767,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Textiles) - Sealed Expert Crate, white'),
(1247438,0,248767,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Curiosities) - Sealed Expert Crate, white'),
(1247439,0,248768,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Earthly Artisan Herbs) - Sealed Artisan Crate, white'),
(1247440,0,248768,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Flowering Artisan Herbs) - Sealed Artisan Crate, white'),
(1247441,0,248768,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Ore) - Sealed Artisan Crate, white'),
(1247442,0,248768,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Textiles) - Sealed Artisan Crate, white'),
(1247443,0,248768,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Curiosities) - Sealed Artisan Crate, white'),
(1247446,0,248770,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Fabrics) - Sealed Apprentice Crate, green'),
(1247447,0,248770,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Ingots) - Sealed Apprentice Crate, green'),
(1247448,0,248770,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Apprentice Parts) - Sealed Apprentice Crate, green'),
(1247449,0,248771,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Fabrics) - Sealed Journeyman Crate, green'),
(1247450,0,248771,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Ingots) - Sealed Journeyman Crate, green'),
(1247451,0,248771,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Journeyman Parts) - Sealed Journeyman Crate, green'),
(1247452,0,248772,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Fabrics) - Sealed Expert Crate, green'),
(1247453,0,248772,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Ingots) - Sealed Expert Crate, green'),
(1247454,0,248772,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Expert Parts) - Sealed Expert Crate, green'),
(1247455,0,248773,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Fabrics) - Sealed Artisan Crate, green'),
(1247456,0,248773,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Ingots) - Sealed Artisan Crate, green'),
(1247457,0,248773,100,0,1,0,1,1,'Stock Crate (Waylaid Crate: Artisan Parts) - Sealed Artisan Crate, green');
