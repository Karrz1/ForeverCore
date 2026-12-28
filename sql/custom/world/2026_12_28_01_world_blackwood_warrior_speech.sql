-- WoW Forever: quest 4763, The Blackwood Corrupted - restore the missing Blackwood Warrior speech.
--
-- Only the Fruit Stores (175330) and Grain Stores (175331) have an original SmartAI ambush that refers to
-- creature_text groups 0/1 of Blackwood Warrior (2168). Those rows exist in the original world data but the
-- two speech rows were absent. Restore just the two messages referenced by those original scripts.
--
-- Deliberately NOT changed: the Nut Stores (175329) has no SmartAI/ambush rows in the original WotLK/TBC
-- data and no speech exists for a nut-store ambush. It must stay a plain quest container. The original
-- Fruit/Grain summon rows also remain untouched (flags 0, original world coordinates); do not add an invented
-- attack flag or a synthetic nut summon. Safe to run again.
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`,
 `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(2168, 0, 0, '%s spies you tampering with the camp\'s fruit stores and attacks you!', 16, 0, 100, 0, 0, 0, 0, 5684, 0, 'Blackwood Warrior - Fruit Stores ambush'),
(2168, 1, 0, '%s emerges from the log hovel and catches you tampering with the grain stores!', 16, 0, 100, 0, 0, 0, 0, 5685, 0, 'Blackwood Warrior - Grain Stores ambush')
ON DUPLICATE KEY UPDATE
 `Text` = VALUES(`Text`), `Type` = VALUES(`Type`), `Language` = VALUES(`Language`), `Probability` = VALUES(`Probability`),
 `Emote` = VALUES(`Emote`), `Duration` = VALUES(`Duration`), `Sound` = VALUES(`Sound`), `SoundPlayType` = VALUES(`SoundPlayType`),
 `BroadcastTextId` = VALUES(`BroadcastTextId`), `TextRange` = VALUES(`TextRange`), `comment` = VALUES(`comment`);
