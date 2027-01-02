-- Timberling 2022: Timberling Seed 5168 (quest Timberling Seeds 918) dropped from 80% of them, a value of an older game version.
-- Source: own sniff of the live realm, build 71619, 1 Jan 2027: 8 seeds in 20 Timberlings looted with the quest active = 40%.
-- It is a small sample: with 20 kills the real chance is between 19% and 64%, so 80% is ruled out and 40% is the best estimate.
-- The other creatures that drop the seed are not changed: they were not killed enough. Safe to run again.
UPDATE `creature_loot_template` SET `Chance`=40, `Comment`='Own sniff 71619: 8 of 20' WHERE `Entry`=2022 AND `ItemType`=0 AND `Item`=5168;
