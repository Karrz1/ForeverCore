-- Classic 1.60 (build 1.60.1.71619): the client data now links the Skyborne racials directly:
-- SkillLine 2980 "Skyborne Racial", SkillRaceClassInfo 2525 (races 95 High Order / 96 Windshaper,
-- MinLevel 0), SkillLineAbility 55323 Read Ley Line 1259705 (race 95 only), 55324 Walk on Air
-- 1259416, 55325 Elemental Insight 1259707, 55326 Wind Blessed 1259710, 55327 Skysight 1259686
-- (race 96 only), all AcquireMethod 2 AutomaticCharLevel with no required level above 1.
-- Player::LearnDefaultSkills teaches them at level 1 with PlayerStart.AllSpells at its default 0.
-- Live check 2027-01-01 on commit 2a29142ceb54 with the toggle removed and these rows still present:
-- race 96 learned 1259416,1259686,1259707,1259710; race 95 learned 1259416,1259705,1259707,1259710;
-- race 1 human learned none of the five. Supersedes 2026_10_02_01_world_skyborne_racials.sql; the
-- historical sniff files stay unchanged. Scope: only the five Skyborne racial rows for the two
-- Skyborne race masks (shared 12884901888, race 95 4294967296, race 96 8589934592). Safe to run again.
DELETE FROM `playercreateinfo_spell_custom`
WHERE `racemask` IN (12884901888, 4294967296, 8589934592)
  AND `Spell` IN (1259705, 1259686, 1259416, 1259707, 1259710);
