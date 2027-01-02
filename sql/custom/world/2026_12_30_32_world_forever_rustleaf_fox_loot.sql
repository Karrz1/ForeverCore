-- WoW Forever: the Rustleaf Fox 249474 of Mount Hyjal drops its other loot. It only had the quest tail and Thick Furry Mane, so many
-- corpses were empty. In the live sniff 3 of 19 looted foxes were empty, and others had a Waylaid Crate or green gear.
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619, for the tail (2026_12_30_20) and the mane (2026_12_30_30),
-- which stay as they are. The sniff is too small for the rest, so those chances come from public drop data: times seen in 8129 kills.
-- Gear, crates, scrolls and recipes use the shared tables of the other mobs of this level. Items seen only once and in none of these
-- tables (811, 13101 and 3914) are left out. Safe to run again.
DELETE FROM `creature_loot_template` WHERE `Entry`=249474 AND ((`ItemType`=0 AND `Item` IN (4500,4584,5759,7909,7910,262890))
  OR (`ItemType`=1 AND `Item` IN (24016,24032,30046,30047,30080,30081,9248641,9248642,9302630,48203357)));
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,
  `Comment`) VALUES
(249474,0,4584,18.7231,0,1,0,1,1,'Rustleaf Fox - Large Trophy Paw: 1522 of 8129'),
(249474,0,262890,0.3075,0,1,0,1,1,'Rustleaf Fox - Sealed Artisan''s Writ: 25 of 8129'),
(249474,0,5759,0.1845,0,1,0,1,1,'Rustleaf Fox - Thorium Lockbox: 15 of 8129'),
(249474,0,7909,0.1107,0,1,0,1,1,'Rustleaf Fox - Aquamarine: 9 of 8129'),
(249474,0,7910,0.0861,0,1,0,1,1,'Rustleaf Fox - Star Ruby: 7 of 8129'),
(249474,0,4500,0.0615,0,1,0,1,1,'Rustleaf Fox - Traveler''s Backpack: 5 of 8129'),
(249474,1,30080,1.2794,0,1,0,1,1,'Rustleaf Fox - Green gear: 104 of 8129'),
(249474,1,30081,0.5290,0,1,0,1,1,'Rustleaf Fox - Green gear: 43 of 8129'),
(249474,1,30046,0.2583,0,1,0,1,1,'Rustleaf Fox - Green gear: 21 of 8129'),
(249474,1,24016,0.0492,0,1,0,1,1,'Rustleaf Fox - Green gear: 4 of 8129'),
(249474,1,24032,0.0492,0,1,0,1,1,'Rustleaf Fox - Rare gear: 4 of 8129'),
(249474,1,30047,0.0246,0,1,0,1,1,'Rustleaf Fox - Rare gear: 2 of 8129'),
(249474,1,48203357,0.1722,0,1,0,1,1,'Rustleaf Fox - Recipes: 14 of 8129'),
(249474,1,9248641,1.1564,0,1,0,1,1,'Rustleaf Fox - Waylaid Crates, white Artisan: 94 of 8129'),
(249474,1,9248642,0.2337,0,1,0,1,1,'Rustleaf Fox - Waylaid Crates, green Artisan: 19 of 8129'),
(249474,1,9302630,0.7012,0,1,0,1,1,'Rustleaf Fox - Untranslated mage scroll: 57 of 8129');
