-- WoW Forever: Area Denial Skunks (92015) and Fox Hole (92014) of Johun "Punchy" Dillas, Mount Hyjal, as on live.
-- Neither quest had its row, the Skunk Traps and the skunks behind the crates were missing, and the skunks were talked to.
-- On live a used Skunk Trap makes every skunk within 8 yards run off (one credit each). A skunk with a player close to it
-- sprays and runs off without credit.
-- Reported by Fernando Cruz. Source: own sniff of the live realm, build 71619. What it does not cover is marked INFERRED.
-- C++: Custom/Classic/world/classic_forever_quest_mechanics.cpp. Own guid block 92150000-92150049. Safe to run again.

-- The old stand-in: the ordinary Skunk 249476 was talked to for the credit, with six extra spawns.
UPDATE `creature_template` SET `npcflag`=`npcflag`&~1, `ScriptName`='' WHERE `entry`=249476 AND `ScriptName`='classic_npc_forever_area_denial_skunk';
DELETE FROM `creature` WHERE `id`=249476 AND `guid` BETWEEN 92100000 AND 92100005;

-- Skunk 249746 and the credit marker 249845. The marker's row is INFERRED: only its entry is sent.
DELETE FROM `creature_template` WHERE `entry` IN (249746,249845);
INSERT INTO `creature_template` (`entry`,`name`,`faction`,`speed_walk`,`speed_run`,`BaseAttackTime`,`RangeAttackTime`,`unit_class`,`unit_flags2`,
  `type`,`ScriptName`,`VerifiedBuild`) VALUES
(249746,'Skunk',3580,1,0.857143,2000,2000,1,2048,8,'classic_npc_forever_area_denial_skunk',71619),
(249845,'Skunks repelled',35,1,1.14286,2000,2000,1,0,10,'',0);
DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (249746,249845) AND `DifficultyID`=0;
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,
  `TypeFlags`,`VerifiedBuild`) VALUES
(249746,0,0.01,1,1,1,329334,134217728,71619),
(249845,0,1,1,1,1,0,0,0);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (249746,249845);
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`) VALUES
(249746,0,131970,1,1,71619),
(249845,0,11686,1,1,0);
DELETE FROM `creature_model_info` WHERE `DisplayID`=131970;
INSERT INTO `creature_model_info` (`DisplayID`,`BoundingRadius`,`CombatReach`,`DisplayID_Other_Gender`,`VerifiedBuild`) VALUES (131970,0.235,1,0,71619);
DELETE FROM `creature_classic_level` WHERE `entry` IN (249746,249845);
INSERT INTO `creature_classic_level` (`entry`,`level_min`,`level_max`) VALUES (249746,1,1),(249845,1,1);
DELETE FROM `creature_text` WHERE `CreatureID`=249746;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`TextRange`,
  `comment`) VALUES
(249746,0,0,'Panicked, the skunk whirls an intoxicating stench with its tail as it runs away.',16,0,100,53,0,0,0,0,'Skunk - sprays'),
(249746,0,1,'<The skunk hisses and whips up a pungent aroma all around itself in retreat.>',16,0,100,53,0,0,0,0,'Skunk - sprays');

-- The skunks behind the crates, where the sniff first saw them. They walk about; respawn time and wander distance INFERRED.
DELETE FROM `creature` WHERE `guid` BETWEEN 92150000 AND 92150049;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,
  `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(92150000,249746,1,616,0,'0',0,0,0,-1,5469.79,-2429.17,1461.43,4.772,60,5,1,71619),
(92150001,249746,1,616,0,'0',0,0,0,-1,5457.10,-2438.87,1464.65,4.120,60,5,1,71619),
(92150002,249746,1,616,0,'0',0,0,0,-1,5450.00,-2445.31,1468.80,4.712,60,5,1,71619),
(92150003,249746,1,616,0,'0',0,0,0,-1,5462.81,-2427.55,1460.96,5.203,60,5,1,71619),
(92150004,249746,1,616,0,'0',0,0,0,-1,5463.55,-2437.75,1463.55,3.537,60,5,1,71619),
(92150005,249746,1,616,0,'0',0,0,0,-1,5454.17,-2437.50,1464.55,6.139,60,5,1,71619),
(92150006,249746,1,616,0,'0',0,0,0,-1,5453.78,-2428.74,1462.51,5.420,60,5,1,71619),
(92150007,249746,1,616,0,'0',0,0,0,-1,5450.79,-2434.32,1467.27,1.368,60,5,1,71619),
(92150008,249746,1,616,0,'0',0,0,0,-1,5449.88,-2435.20,1467.40,1.363,60,5,1,71619),
(92150009,249746,1,616,0,'0',0,0,0,-1,5448.96,-2436.98,1465.91,0.859,60,5,1,71619),
(92150010,249746,1,616,0,'0',0,0,0,-1,5445.83,-2431.25,1465.71,3.892,60,5,1,71619),
(92150011,249746,1,616,0,'0',0,0,0,-1,5443.71,-2437.50,1467.60,0.000,60,5,1,71619);

-- Rustleaf Foxes around Johun, which had none near. Spots as first seen in the sniff; respawn time and wander distance INFERRED.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,
  `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(92150020,249474,1,616,0,'0',0,0,0,-1,5608.33,-2508.33,1500.22,5.128,300,8,1,71619),
(92150021,249474,1,616,0,'0',0,0,0,-1,5586.95,-2470.91,1481.89,4.481,300,8,1,71619),
(92150022,249474,1,616,0,'0',0,0,0,-1,5526.78,-2453.98,1473.38,1.066,300,8,1,71619),
(92150023,249474,1,616,0,'0',0,0,0,-1,5618.72,-2481.36,1507.47,2.953,300,8,1,71619),
(92150024,249474,1,616,0,'0',0,0,0,-1,5490.62,-2444.94,1480.52,2.812,300,8,1,71619),
(92150025,249474,1,616,0,'0',0,0,0,-1,5463.95,-2458.86,1481.77,0.990,300,8,1,71619),
(92150026,249474,1,616,0,'0',0,0,0,-1,5644.36,-2447.27,1528.19,2.400,300,8,1,71619),
(92150027,249474,1,616,0,'0',0,0,0,-1,5462.93,-2401.50,1460.65,3.478,300,8,1,71619),
(92150028,249474,1,616,0,'0',0,0,0,-1,5547.41,-2338.82,1488.50,1.083,300,8,1,71619),
(92150029,249474,1,616,0,'0',0,0,0,-1,5438.23,-2424.11,1464.94,4.406,300,8,1,71619),
(92150030,249474,1,616,0,'0',0,0,0,-1,5440.69,-2452.55,1471.74,3.302,300,8,1,71619),
(92150031,249474,1,616,0,'0',0,0,0,-1,5402.10,-2432.04,1474.12,0.850,300,8,1,71619),
(92150032,249474,1,616,0,'0',0,0,0,-1,5403.04,-2453.52,1479.14,4.120,300,8,1,71619),
(92150033,249474,1,616,0,'0',0,0,0,-1,5364.13,-2443.93,1494.73,3.338,300,8,1,71619),
(92150034,249474,1,616,0,'0',0,0,0,-1,5580.52,-2296.92,1529.79,0.839,300,8,1,71619),
(92150035,249474,1,616,0,'0',0,0,0,-1,5585.16,-2416.85,1488.03,3.402,300,8,1,71619),
(92150036,249474,1,616,0,'0',0,0,0,-1,5158.76,-2426.69,1436.12,0.229,300,8,1,71619);

-- Skunk Trap: usable on the quest, casts Critter-A-Way 1294946 as the player, open for 7 seconds.
DELETE FROM `gameobject_template` WHERE `entry`=653443;
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`size`,`Data0`,`Data1`,`Data3`,`Data10`,`Data23`,`Data26`,`Data33`,`VerifiedBuild`) VALUES
(653443,10,1247,'Skunk Trap',1,43,92015,7000,1294946,1,1,10,71619);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 92150000 AND 92150049;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,
  `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
  `spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(92150000,653443,1,616,0,'0',0,0,0,-1,5456.413,-2442.446,1466.552,4.86648,-0.143907,-0.038539,-0.651236,0.744109,120,255,1,71619),
(92150001,653443,1,616,0,'0',0,0,0,-1,5466.296,-2442.384,1466.506,4.87949,-0.146623,0.002026,-0.646758,0.748466,120,255,1,71619),
(92150002,653443,1,616,0,'0',0,0,0,-1,5460.028,-2436.151,1463.232,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619),
(92150003,653443,1,616,0,'0',0,0,0,-1,5453.354,-2437.464,1464.773,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619),
(92150004,653443,1,616,0,'0',0,0,0,-1,5461.752,-2428.075,1461.152,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619),
(92150005,653443,1,616,0,'0',0,0,0,-1,5445.043,-2440.820,1467.586,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619),
(92150006,653443,1,616,0,'0',0,0,0,-1,5444.542,-2432.552,1466.114,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619),
(92150007,653443,1,616,0,'0',0,0,0,-1,5451.780,-2430.990,1463.644,4.88058,-0.158506,-0.008258,-0.646709,0.746040,120,255,1,71619);
DELETE FROM `spell_script_names` WHERE `spell_id`=1294946;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (1294946,'classic_spell_forever_critter_a_way');

-- Johun gives and takes quests, on his live spot.
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=249234;
UPDATE `creature` SET `position_x`=5430.09, `position_y`=-2450.33, `position_z`=1470.31, `orientation`=1.7408 WHERE `guid`=24923400 AND `id`=249234;

-- 92015 (level 56, min 54 from public quest data) and 92014 (level 57, min 54). Alliance only, like the race mask of 92014 in the sniff.
-- INFERRED for 92015: the XP step (it gives about a quarter of 92014's XP) and the next quest (its window opened by itself on turn-in).
DELETE FROM `quest_template` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_template` (`ID`,`QuestType`,`QuestSortID`,`QuestInfoID`,`RewardNextQuest`,`RewardXPDifficulty`,`RewardXPMultiplier`,`RewardMoneyDifficulty`,
  `RewardMoneyMultiplier`,`Flags`,`AllowableRaces`,`RewardItem1`,`RewardAmount1`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,
  `QuestCompletionLog`,`VerifiedBuild`) VALUES
(92015,2,616,0,92014,2,1,0,1,8,6130900294268439629,0,0,'Area Denial Skunks','Make skunks leave the area around Johun''s equipment without killing them.',
'You say you want to help? Alright, I''ve got a task for ya.

Ever been skunked on a hot day? Nothing worse, I tell you. Bloody things cover everything within spittin'' distance in the most vile lingering stench!

A family of skunks have started making their home behind my equipment crates. Help me gently expel them from our perimeter and I''ll think about sharing some of this gear, once we can get to it...

I can''t stress this enough: don''t attack them - they WILL spray you!','','',71619),
(92014,2,616,0,96992,5,1,0,1,8,6130900294268439629,275633,1,'Fox Hole','Return $1oa Rustleaf Fox Tails to Johun "Punchy" Dillas in Hyjal.',
'Every time I take my attention off the supplies I''ve lugged up here for more than a few minutes, one of nature''s finest thieves is pilfering and rummaging through it.

The damned foxes seem to have made a burrow beneath the boulders nearby. Apparently, me digging out this hole gave them an idea of their own.

I''m working on a solution. Tell you what, bring back some of their fox tails. That''ll teach them a lesson, and I''ll hang the tails around the perimeter to scare the others off!','','',71619);
DELETE FROM `quest_objectives` WHERE `QuestID` IN (92014,92015);
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`Order`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Visible`,`Description`,`VerifiedBuild`) VALUES
(463938,92015,0,0,0,249845,6,0,1,'Skunks repelled',71619),
(473383,92014,1,0,0,274586,9,32,1,NULL,71619);
-- Fox Hole was not in Johun's list before Area Denial Skunks was turned in, and was offered right after.
DELETE FROM `quest_template_addon` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES (92015,0),(92014,92015);
DELETE FROM `quest_classic_money` WHERE `ID` IN (92014,92015);
DELETE FROM `quest_classic_level` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_classic_level` (`ID`,`QuestLevel`,`MinLevel`,`MaxLevel`) VALUES (92015,56,54,0),(92014,57,54,0);
DELETE FROM `quest_template_classic_level` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_template_classic_level` (`ID`,`LevelType`,`QuestLevel`) VALUES (92015,2,56),(92014,2,57);
DELETE FROM `quest_details` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_details` (`ID`,`Emote1`,`Emote2`,`Emote3`,`Emote4`,`EmoteDelay1`,`EmoteDelay2`,`EmoteDelay3`,`EmoteDelay4`,`VerifiedBuild`) VALUES
(92015,1,1,5,0,0,2,4,0,71619);
DELETE FROM `quest_offer_reward` WHERE `ID` IN (92014,92015);
INSERT INTO `quest_offer_reward` (`ID`,`RewardText`,`VerifiedBuild`) VALUES (92015,'Not the kind of skunk-works you were expecting, is it? The right person comes along for every job, even the ones that stink.

Now that I can get to more of these tools, I''ll put together a thing or two here that might help us both out.',71619),
(92014,'Ha! That''s the last time they''ll steal my lunch!

Hey, for doing me a favor, I can give you one of these wards while we take a break. Care for a spring water?',71619);
DELETE FROM `quest_request_items` WHERE `ID`=92014;
INSERT INTO `quest_request_items` (`ID`,`CompletionText`,`VerifiedBuild`) VALUES
(92014,'Don''t mind if you keep the finest furs for yourself, but any nine tails will do.',71619);
DELETE FROM `creature_queststarter` WHERE `quest` IN (92014,92015);
DELETE FROM `creature_questender` WHERE `quest` IN (92014,92015);
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (249234,92014,71619),(249234,92015,71619);
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (249234,92014,71619),(249234,92015,71619);

-- Rustleaf Fox Tail: the live client lists it for the fox. Chance: 9 tails in 18 looted foxes, a small sample.
UPDATE `creature_template_difficulty` SET `LootID`=249474 WHERE `Entry`=249474 AND `DifficultyID`=0 AND `LootID`=0;
DELETE FROM `creature_loot_template` WHERE `Entry`=249474 AND `ItemType`=0 AND `Item`=274586;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(249474,0,274586,50,1,1,0,1,1,'Rustleaf Fox - Rustleaf Fox Tail (Fox Hole 92014)');

-- Map markers.
DELETE FROM `quest_poi` WHERE `QuestID` IN (92014,92015);
DELETE FROM `quest_poi_points` WHERE `QuestID` IN (92014,92015);
INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`Idx1`,`ObjectiveIndex`,`QuestObjectiveID`,`QuestObjectID`,`MapID`,`UiMapID`,`Priority`,`Flags`,`WorldEffectID`,
  `PlayerConditionID`,`NavigationPlayerConditionID`,`SpawnTrackingID`,`AlwaysAllowMergingBlobs`,`VerifiedBuild`) VALUES
(92015,0,0,-1,0,0,1,2482,0,0,0,0,0,2927546,0,71619),
(92015,0,1,0,463938,249845,1,2482,0,2,0,0,0,0,0,71619),
(92015,0,2,32,0,0,1,2482,0,0,0,0,0,2927546,0,71619),
(92014,0,0,-1,0,0,1,2482,0,0,0,0,0,2927546,0,71619),
(92014,0,1,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,1,2,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,2,3,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,3,4,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,4,5,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,5,6,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,6,7,0,473383,274586,1,2482,0,0,0,0,0,0,0,71619),
(92014,0,8,32,0,0,1,2482,0,0,0,0,0,2927546,0,71619);
INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`Z`,`VerifiedBuild`) VALUES
(92015,0,0,5429,-2448,1471,71619), (92015,1,0,5436,-2480,0,71619), (92015,1,1,5449,-2472,0,71619), (92015,1,2,5453,-2465,0,71619),
(92015,1,3,5464,-2430,0,71619), (92015,1,4,5448,-2416,0,71619), (92015,1,5,5436,-2411,0,71619), (92015,1,6,5418,-2409,0,71619),
(92015,1,7,5400,-2421,0,71619), (92015,1,8,5395,-2435,0,71619), (92015,1,9,5399,-2456,0,71619), (92015,1,10,5409,-2466,0,71619),
(92015,1,11,5423,-2479,0,71619), (92015,2,0,5429,-2448,1471,71619), (92014,0,0,5429,-2448,1471,71619), (92014,1,0,5066,-2467,1435,71619),
(92014,1,1,5156,-2430,1436,71619), (92014,1,2,5140,-2403,1426,71619), (92014,1,3,5107,-2376,1419,71619), (92014,2,0,5149,-2134,1295,71619),
(92014,2,1,5207,-2127,1270,71619), (92014,2,2,5286,-2107,1266,71619), (92014,2,3,5355,-2060,1292,71619), (92014,2,4,5153,-2101,1294,71619),
(92014,3,0,5305,-3565,1592,71619), (92014,3,1,5377,-3535,1565,71619), (92014,3,2,5386,-3452,1563,71619), (92014,3,3,5250,-3485,1593,71619),
(92014,4,0,5609,-2507,1500,71619), (92014,4,1,5645,-2448,1529,71619), (92014,4,2,5587,-2295,1535,71619), (92014,4,3,5418,-2365,1507,71619),
(92014,4,4,5365,-2442,1493,71619), (92014,5,0,4652,-3885,948,71619), (92014,5,1,4700,-3883,946,71619), (92014,5,2,4554,-3859,963,71619),
(92014,5,3,4585,-3874,944,71619), (92014,6,0,5027,-2276,1408,71619), (92014,6,1,5040,-2261,1402,71619), (92014,6,2,5042,-2080,1369,71619),
(92014,6,3,4995,-2007,1373,71619), (92014,6,4,4975,-2000,1383,71619), (92014,7,0,5466,-3827,1614,71619), (92014,7,1,5671,-3773,1632,71619),
(92014,7,2,5593,-3487,1578,71619), (92014,7,3,5575,-3445,1576,71619), (92014,7,4,5493,-3405,1564,71619), (92014,8,0,5429,-2448,1471,71619);
