-- Thorns adds 6% of the caster's spell power to its damage again, as on live.
-- 2026_12_25_36 removed the vanilla value rows of Thorns because the client data has a spell power coefficient of 0. Live does not use 0.
-- Source: own sniff of the live realm, build 71619, 1 Jan 2027. The aura value (Points) in SMSG_AURA_UPDATE is base + 0.06 x spell power:
--   Rank 1 (467), base 3: a druid with 80 spell power (SpellPower 80 in the SMSG_SPELL_GO of the same cast) gives 7.8.
--   Rank 1 from other druids: 3, 3.3, 7.92, 8.22 and 9.9. Rank 2 (782), base 6: 6.36, 10.92 and 12.72.
--   Rank 3 (1075), base 9: 14.1. Rank 4 (8914), base 12: 23.04.
--   The spell power of the other druids is not in the sniff, but (value - base) / 0.06 is a whole number every time (5 to 184).
-- The spell power is the caster's, not the target's: 61 hits of a rank 1 cast by a druid without spell power did 3 on a target with 80.
-- INFERRED: rank 5 (9756) and rank 6 (9910) take the same 6%. They are not in the sniff.
-- The base damage does not change (3, 6, 9, 12, 15, 18: base_points plus a die of 1). Retribution Aura is not touched. Safe to run again.
DELETE FROM `classic_spell_value` WHERE `spell_id` IN (467,782,1075,8914,9756,9910) AND `effect_index`=0;
INSERT INTO `classic_spell_value`
(`spell_id`,`effect_index`,`effect`,`apply_aura`,`base_points`,`die_sides`,`points_per_level`,`misc_value`,`points_per_combo`,`bonus_coeff`,`spell_name`) VALUES
(467,0,6,15,2,1,0,0,0,0.06,'Thorns'),
(782,0,6,15,5,1,0,0,0,0.06,'Thorns'),
(1075,0,6,15,8,1,0,0,0,0.06,'Thorns'),
(8914,0,6,15,11,1,0,0,0,0.06,'Thorns'),
(9756,0,6,15,14,1,0,0,0,0.06,'Thorns'),
(9910,0,6,15,17,1,0,0,0,0.06,'Thorns');
