-- Kaylaena Springwhisper 249235 (Mount Hyjal) offered Premiere Parts 92008 and Rubble Rummage 92011 to everyone, before the earlier
-- quests of the same chain were done.
-- Chain: One Person's Trash 94479 -> Woods Workshop 96796 -> Premiere Parts 92008 -> Crate Expectations 92009 -> Rubble Rummage 92011.
-- 96796 and 92009 already ask for the quest before them; 92008 and 92011 had PrevQuestID 0.
-- Source: the next quest live sends (`RewardNextQuest`, already in this repo): 96796 -> 92008 and 92009 -> 92011; Wowhead lists the
-- same order. In a live capture of 2026-12-28 UTC (client 1.60.1.71619) she offers a level 60 only Kindling, Kinda 92594.
-- Safe to run more than once.
UPDATE `quest_template_addon` SET `PrevQuestID` = 96796 WHERE `ID` = 92008;
UPDATE `quest_template_addon` SET `PrevQuestID` = 92009 WHERE `ID` = 92011;
