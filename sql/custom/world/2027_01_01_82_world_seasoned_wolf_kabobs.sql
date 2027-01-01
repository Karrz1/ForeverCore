-- Seasoned Wolf Kabobs (90): drop the obsolete Stormwind Seasoning Herbs marker.
-- 2026_10_09_01 imported it from WotLK. 2026_11_09_49 removed objective 90000905
-- (item 2665) using Forever live data. Leave the wolf flanks and Chef Grual alone.
DELETE FROM quest_poi_points
WHERE QuestID = 90 AND Idx1 = 0 AND Idx2 = 0 AND VerifiedBuild = 12340
  AND X = -8822 AND Y = 518 AND Z = 0
  AND EXISTS (SELECT 1 FROM quest_poi WHERE QuestID = 90 AND Idx1 = 0 AND ObjectiveIndex = 5
              AND QuestObjectiveID = 90000905 AND QuestObjectID = 2665 AND VerifiedBuild = 12340)
  AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID = 90 AND (ID = 90000905 OR ObjectID = 2665));

DELETE FROM quest_poi
WHERE QuestID = 90 AND Idx1 = 0 AND ObjectiveIndex = 5
  AND QuestObjectiveID = 90000905 AND QuestObjectID = 2665 AND VerifiedBuild = 12340
  AND NOT EXISTS (SELECT 1 FROM quest_poi_points WHERE QuestID = 90 AND Idx1 = 0)
  AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID = 90 AND (ID = 90000905 OR ObjectID = 2665));
