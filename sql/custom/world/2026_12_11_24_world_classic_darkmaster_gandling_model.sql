-- Darkmaster Gandling 1853 never appeared in Scholomance, so nothing of his loot could drop. His only model, display 40322 (a later
-- one), is not in the 1.60 client's CreatureDisplayInfo, so the server cannot create him: the instance script's SummonCreature after
-- the six room bosses returns nothing, and so does a GM summon.
-- Fix: the classic model of Gandling, display 11070 (in the client; creature_model_info has it).
-- Source: client data (CreatureDisplayInfo of 1.60.1 has 11070 and not 40322); AtlasLootClassic (DisplayIDs 11070 for Darkmaster
-- Gandling). Safe to run twice.

-- old state: (1853, 0, 40322, 1, 1, 69497)
-- UNDO: UPDATE `creature_template_model` SET `CreatureDisplayID` = 40322, `VerifiedBuild` = 69497 WHERE `CreatureID` = 1853 AND `Idx` = 0 AND `CreatureDisplayID` = 11070;
UPDATE `creature_template_model` SET `CreatureDisplayID` = 11070, `VerifiedBuild` = 0
WHERE `CreatureID` = 1853 AND `Idx` = 0 AND `CreatureDisplayID` = 40322;
