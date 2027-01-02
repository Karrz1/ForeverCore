-- Darkshire: replace random wandering with walking routes for Town Crier and Watcher Keefer.
-- Source: AzerothCore/azerothcore-wotlk (GPL-2.0), data/sql/base/db_world/waypoint_data.sql,
-- paths 41850 and 59650. Pause one second at node 18 so the crier takes the corner.
-- Skip spawns that have changed, already have addon data or would reuse an occupied path.
CREATE TEMPORARY TABLE tmp_darkshire_patrol (Guid INT UNSIGNED PRIMARY KEY, PathId INT UNSIGNED UNIQUE, Label VARCHAR(64));
CREATE TEMPORARY TABLE tmp_darkshire_node (PathId INT UNSIGNED, NodeId INT UNSIGNED, X FLOAT, Y FLOAT, Z FLOAT, WaitMs INT UNSIGNED);

INSERT INTO tmp_darkshire_patrol (Guid, PathId, Label)
SELECT c.guid, r.PathId, r.Label
FROM creature c
JOIN (
    SELECT 20004185 AS Guid, 468 AS EntryId, 5 AS Radius, 800041850 AS PathId, 'Darkshire - Town Crier' AS Label
    UNION ALL SELECT 20005965, 495, 4, 800059650, 'Darkshire - Watcher Keefer'
) r ON c.guid = r.Guid AND c.id = r.EntryId AND c.wander_distance = r.Radius
WHERE c.map = 0 AND c.MovementType = 1
  AND NOT EXISTS (SELECT 1 FROM creature_addon a WHERE a.guid = c.guid OR a.PathId = r.PathId)
  AND NOT EXISTS (SELECT 1 FROM waypoint_path p WHERE p.PathId = r.PathId)
  AND NOT EXISTS (SELECT 1 FROM waypoint_path_node n WHERE n.PathId = r.PathId);

INSERT INTO tmp_darkshire_node (PathId, NodeId, X, Y, Z, WaitMs) VALUES
(800041850,1,-10558.7,-1189.72,28.0581,0),
(800041850,2,-10537.1,-1189.93,27.8595,0),
(800041850,3,-10533.8,-1202.97,27.3122,0),
(800041850,4,-10535.7,-1190.08,27.815,0),
(800041850,5,-10555.1,-1180.8,27.8818,0),
(800041850,6,-10551.4,-1160.59,27.8957,0),
(800041850,7,-10537.1,-1159.61,28.0878,0),
(800041850,8,-10547.1,-1160.33,27.9215,0),
(800041850,9,-10556.5,-1156.86,28.0371,0),
(800041850,10,-10557.6,-1146.69,28.0353,0),
(800041850,11,-10558.4,-1141.58,30.0688,0),
(800041850,12,-10560.3,-1125.83,30.067,0),
(800041850,13,-10558.4,-1141.53,30.0684,0),
(800041850,14,-10557.7,-1146.49,28.0342,0),
(800041850,15,-10557.7,-1153.57,28.0342,0),
(800041850,16,-10577.8,-1167.91,28.2595,0),
(800041850,17,-10568.4,-1190.9,27.9345,0),
(800041850,18,-10573,-1195.28,27.5341,1000),
(800041850,19,-10582.4,-1196.94,27.6474,0),
(800041850,20,-10563,-1195.51,27.8512,0),
(800059650,1,-10553,-1181.95,27.9657,0),
(800059650,2,-10554.4,-1162.24,27.9124,0),
(800059650,3,-10562.6,-1157.19,27.839,0),
(800059650,4,-10572.7,-1161.97,27.713,0),
(800059650,5,-10576.7,-1173.85,28.2541,0),
(800059650,6,-10563.8,-1181.82,28.1008,0);

INSERT INTO waypoint_path (PathId, MoveType, Flags, Comment)
SELECT PathId, 0, 0, Label FROM tmp_darkshire_patrol;

INSERT INTO waypoint_path_node (PathId, NodeId, PositionX, PositionY, PositionZ, Delay)
SELECT n.PathId, n.NodeId, n.X, n.Y, n.Z, n.WaitMs
FROM tmp_darkshire_node n JOIN tmp_darkshire_patrol r ON r.PathId = n.PathId;

INSERT INTO creature_addon (guid, PathId)
SELECT Guid, PathId FROM tmp_darkshire_patrol;

UPDATE creature c JOIN tmp_darkshire_patrol r ON r.Guid = c.guid
SET c.MovementType = 2, c.wander_distance = 0;

DROP TEMPORARY TABLE tmp_darkshire_node;
DROP TEMPORARY TABLE tmp_darkshire_patrol;
