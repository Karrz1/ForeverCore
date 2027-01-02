-- Befouled Webwood 272096: Small Spider Leg 5465 comes one or two at a time. Ours always gave one.
-- Source: own sniff of the live realm, build 71619, 1 Jan 2027: 29 looted, 17 had the item, 11 of them two and 6 of them one.
-- The chance is not changed: 17 of 29 (59%) fits the 65.5% it has. Safe to run again.
UPDATE `creature_loot_template` SET `MaxCount`=2 WHERE `Entry`=272096 AND `ItemType`=0 AND `Item`=5465;
