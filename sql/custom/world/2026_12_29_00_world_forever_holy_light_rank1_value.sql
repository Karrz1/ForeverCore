-- Restore Holy Light rank 1 (635) heal dice. The 2026-11-03 class ability batch
-- dropped the vanilla heal rows, and the 2026-11-22 heal hotfix restored the missing
-- paladin ranks from 639 up, leaving 635 without a classic_spell_value row. Without
-- a row the server keeps the client's raw value for the spell, which heals for 1.
-- Values match 2026_10_10_02_world_classic_paladin_heals.sql: 38 base + 1d9,
-- 0.8 per level, client heal coefficient (-1). Safe to run again.
INSERT INTO `classic_spell_value`
  (`spell_id`, `effect_index`, `effect`, `apply_aura`, `base_points`, `die_sides`,
   `points_per_level`, `misc_value`, `points_per_combo`, `bonus_coeff`, `spell_name`)
VALUES
  (635, 0, 10, 0, 38, 9, 0.80, 0, 0, -1, 'Holy Light') AS new
ON DUPLICATE KEY UPDATE
  `effect` = new.`effect`,
  `apply_aura` = new.`apply_aura`,
  `base_points` = new.`base_points`,
  `die_sides` = new.`die_sides`,
  `points_per_level` = new.`points_per_level`,
  `misc_value` = new.`misc_value`,
  `points_per_combo` = new.`points_per_combo`,
  `bonus_coeff` = new.`bonus_coeff`,
  `spell_name` = new.`spell_name`;
