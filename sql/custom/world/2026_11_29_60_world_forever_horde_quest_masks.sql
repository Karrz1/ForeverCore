-- Three Horde quests whose race mask leaves out Orcs and/or Undead (0xAA2AAAAA4E0AB5A0 = Tauren, Troll and the Windshaper
-- Skyborne) while their siblings use the full Horde mask 0xAA2AAAAA4E0AB3B2. Wowhead Forever (read 2026-11-29): all three
-- "Side: Horde", no race limit.
--   Drive Them Back 95163 (level 40): the zone's other Horde quests (QuestSortID 16591) all use the full Horde mask.
--   Anthion's Parting Words 97413 and Saving the Best for Last 97414: the last steps of the Horde paladin chain whose earlier
--   steps (An Earnest Proposition 97411, Just Compensation 97412) and other Horde paladin quests (97179-97185) use the full
--   Horde mask; Orcs and Trolls can't be paladins, so this shut out Undead paladins only.
-- Safe to run again (only changes the old mask).
UPDATE `quest_template` SET `AllowableRaces` = 0xAA2AAAAA4E0AB3B2 WHERE `ID` IN (95163, 97413, 97414) AND `AllowableRaces` = 0xAA2AAAAA4E0AB5A0;
