-- WoW Forever: Felflick, Curious Crow and Fraxinus offered most of their quests from the start. On live each one waits for the quest before it.
-- Reported by Fernando Cruz. Safe to run again.

-- Part 1. Source: own sniff of the live realm, build 71619. The quest list of the NPC did not have the next quest before the
-- turn-in, and had it right after.
-- Crystalline Collection after Taste of Ash
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (95319, 95318) ON DUPLICATE KEY UPDATE `PrevQuestID`=95318;
-- The Hydra's Head after Crystalline Collection
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (95378, 95319) ON DUPLICATE KEY UPDATE `PrevQuestID`=95319;
-- A Revenge So Sweet after Crystalline Collection
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (95379, 95319) ON DUPLICATE KEY UPDATE `PrevQuestID`=95319;
-- A Prolific Source after Notation, Notation, Notation
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (95380, 95317) ON DUPLICATE KEY UPDATE `PrevQuestID`=95317;
-- Prickly Pinecones after Notation, Notation, Notation
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96262, 95317) ON DUPLICATE KEY UPDATE `PrevQuestID`=95317;
-- Fine Feathered Friend after Bark Bite
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (95766, 91770) ON DUPLICATE KEY UPDATE `PrevQuestID`=91770;

-- Part 2. Source: the quest order in public guides. In the sniff, 96435 and 95316 were not offered yet at a
-- point where the quests before them were still open. The sniff does not cover the others.
-- Not changed: guides put Notation, Notation, Notation 95317 after Fine Feathered Friend 95766, but in the sniff the player had
-- 95317 in the log before turning in 95766.
-- Bark Bite after Leaves to Ligatures
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (91770, 91755) ON DUPLICATE KEY UPDATE `PrevQuestID`=91755;
-- A Fitting End 96435 after both The Hydra's Head 95378 and A Revenge So Sweet 95379 (a negative group means all of them)
UPDATE `quest_template_addon` SET `NextQuestID`=96435, `ExclusiveGroup`=-95378 WHERE `ID` IN (95378,95379);
-- Amalgamated Marrow after A Fitting End
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96255, 96435) ON DUPLICATE KEY UPDATE `PrevQuestID`=96435;
-- The Experimental Method 95316 after both A Prolific Source 95380 and Prickly Pinecones 96262. It only waited for 96262.
UPDATE `quest_template_addon` SET `NextQuestID`=95316, `ExclusiveGroup`=-95380 WHERE `ID` IN (95380,96262);
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=95316;
-- The Western Post (Alliance) after The Experimental Method
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (91881, 95316) ON DUPLICATE KEY UPDATE `PrevQuestID`=95316;
-- The Western Post (Horde) after The Experimental Method
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (94782, 95316) ON DUPLICATE KEY UPDATE `PrevQuestID`=95316;
-- An Oldstone But An Old Friend after The Dying God
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96131, 96321) ON DUPLICATE KEY UPDATE `PrevQuestID`=96321;
-- Aid from Moonglade after An Oldstone But An Old Friend
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (92612, 96131) ON DUPLICATE KEY UPDATE `PrevQuestID`=96131;
-- The Capricious Corvid after The Pact
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96930, 93773) ON DUPLICATE KEY UPDATE `PrevQuestID`=93773;
-- Heading Up the Mountain after The Capricious Corvid
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96931, 96930) ON DUPLICATE KEY UPDATE `PrevQuestID`=96930;
-- A Clever Creature after Heading Up the Mountain
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (96964, 96931) ON DUPLICATE KEY UPDATE `PrevQuestID`=96931;
-- Ashes of the Legion Ascent after A Clever Creature
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (92335, 96964) ON DUPLICATE KEY UPDATE `PrevQuestID`=96964;
