-- Champions' Hall (Stormwind) and Hall of Legends (Orgrimmar): the entrances to the instances (maps 449 and 450) are removed,
-- as on the official Forever server. Trigger 2532 ("Stormwind - Champions Hall") sends the player to map 449 and trigger 2527
-- ("Hall of Legends - Ogrimmar") sends the player to map 450. Both come from the vanilla 1.12 data (MaNGOS Zero has them);
-- The exits from the halls (2530 and 2534) are kept.
DELETE FROM `areatrigger_teleport` WHERE `ID` IN (2527, 2532);
