-- Fixes incorrect reagent requirements for Flame Gown. 
-- Source: In-game testing identified that Greater Astral Essence was
-- incorrectly required for creation. 

UPDATE spell_reagents
SET Reagent6 = 0
WHERE ID = 37034
  AND SpellID = 1257408;
