-- 79008 (... and that note you found): move only the Alliance turn-in to the Nailed Plank in The Barrens.
-- Source: 2026_11_05_99 (both points in Westfall), 2026_11_13_87 (ender 417072),
-- 2026_11_19_84 (plank height) and 2026_12_26_16 (ObjectiveIndex -1 for turn-ins).
UPDATE quest_poi AS p
JOIN quest_poi_points AS t ON t.QuestID = p.QuestID AND t.Idx1 = p.Idx1
JOIN gameobject_questender AS e ON e.quest = p.QuestID AND e.id = 417072
JOIN gameobject AS g ON g.id = e.id AND g.guid = 41707200 AND g.map = 1
SET p.MapID = g.map, p.UiMapID = 1413,
    t.X = ROUND(g.position_x), t.Y = ROUND(g.position_y), t.Z = ROUND(g.position_z)
WHERE p.QuestID = 79008 AND p.Idx1 = 0 AND p.ObjectiveIndex = -1 AND t.Idx2 = 0
  AND p.MapID = 0 AND p.UiMapID = 1436 AND (t.X, t.Y, t.Z) = (-10581, 1708, 41)
  AND p.VerifiedBuild = 0 AND t.VerifiedBuild = 0;
