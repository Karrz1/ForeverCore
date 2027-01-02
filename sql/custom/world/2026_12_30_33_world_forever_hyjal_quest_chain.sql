-- WoW Forever: thirteen quests on Mount Hyjal were offered from the start. Each one now waits for the quest before it.
-- Source: own sniffs of the live realm, build 71619 (SMSG_QUEST_GIVER_STATUS), the quest texts and public guides. Safe to run again.

-- Part 1. In the sniffs the quest giver had no new quest to offer while the quest before it was not turned in.
-- Jereman, with Heading Up the Mountain 96931 ready to turn in: The Balance of Life and Death, Violent Venison. An older file of this
-- repo (2026_12_01_30) already had 96931 before Violent Venison, and 2026_12_01_70 set it back to 0.
UPDATE `quest_template_addon` SET `PrevQuestID`=96931 WHERE `ID` IN (96939,96978) AND `PrevQuestID`=0;
-- Renalard, with A Clever Creature 96964 not done: To Outfox a Demon
UPDATE `quest_template_addon` SET `PrevQuestID`=96964 WHERE `ID`=96971 AND `PrevQuestID`=0;
-- Galvinquam Leafsyre, with Sacred Refreshment 96979 in the log: Trail Assist
UPDATE `quest_template_addon` SET `PrevQuestID`=96979 WHERE `ID`=96991 AND `PrevQuestID`=0;
-- Tiala Whitemane, with A Thorn in the Paw 93407 in the log: A Thorny Solution, Summit Sentries
UPDATE `quest_template_addon` SET `PrevQuestID`=93407 WHERE `ID` IN (93547,93127) AND `PrevQuestID`=0;

-- Part 2. INFERRED from the quest texts and public guides.
-- Taking to New Heights after The Pact
UPDATE `quest_template_addon` SET `PrevQuestID`=93773 WHERE `ID`=92171 AND `PrevQuestID`=0;
-- Stolen Life and Bone Sweet Bone after The Balance of Life and Death, the quest that sends the player to Marrosis
UPDATE `quest_template_addon` SET `PrevQuestID`=96939 WHERE `ID` IN (92317,96957) AND `PrevQuestID`=0;
-- Prey and Predator after Violent Venison, the quest that sends the player to Kala'th
UPDATE `quest_template_addon` SET `PrevQuestID`=96978 WHERE `ID`=93617 AND `PrevQuestID`=0;
-- The Staff of the Mountain 90647 after Stolen Life, Ashes of the Legion Ascent and A Bit of the Sky (a negative group means all of them)
UPDATE `quest_template_addon` SET `NextQuestID`=90647, `ExclusiveGroup`=-92317
WHERE `ID` IN (92317,92335,92500) AND `NextQuestID`=0 AND `ExclusiveGroup`=0;
-- Work Well Done, Return to Jereman: Tiala Whitemane did not offer them in the sniffs. Guides put them after Ve'han's Fall 92833, which
-- this realm does not have, so they wait for 90647, the last quest of that chain that exists here.
UPDATE `quest_template_addon` SET `PrevQuestID`=90647 WHERE `ID` IN (93848,99670) AND `PrevQuestID`=0;
