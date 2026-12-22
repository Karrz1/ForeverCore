-- Last loot method and threshold the group leader picked; read by Group::Create for a new party.
CREATE TABLE IF NOT EXISTS `character_loot_pref` (
  `guid` bigint unsigned NOT NULL,
  `loot_method` tinyint unsigned NOT NULL DEFAULT '4',
  `loot_threshold` tinyint unsigned NOT NULL DEFAULT '2',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='last loot method and threshold the group leader picked';
