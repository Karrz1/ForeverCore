-- Classic 1.60: Leyline (602735, 613248) belongs to the High Order Skyborne (race 95, Alliance) and Elemental Convergence
-- (616992) belongs to the Windshaper Skyborne (race 96, Horde). Without a server visibility gate the client renders both
-- world effects for every race.
-- Race 95/96 are race-mask bits 32/33, outside CONDITION_RACE's 32-bit mask, so each template first excludes every low
-- playable race (mask 4290772991 = 0xFFBFFFFF, all playable bits 0..31 except the unassigned bit 22) and then selects the
-- team. No low playable race, including Worgen and the later allied races, satisfies the negative race check; only races
-- whose bit is outside the 32-bit mask do. The two conditions share ElseGroup 0 so both must match. Safe to run again.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (602735, 613248, 616992) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(32,8,602735,0,0,16,0,4290772991,0,0,'',1,0,0,'','Leyline: not any low playable race (leaves the Skyborne races)'),
(32,8,602735,0,0,6,0,469,0,0,'',0,0,0,'','Leyline: High Order Skyborne team (Alliance)'),
(32,8,613248,0,0,16,0,4290772991,0,0,'',1,0,0,'','Leyline: not any low playable race (leaves the Skyborne races)'),
(32,8,613248,0,0,6,0,469,0,0,'',0,0,0,'','Leyline: High Order Skyborne team (Alliance)'),
(32,8,616992,0,0,16,0,4290772991,0,0,'',1,0,0,'','Elemental Convergence: not any low playable race (leaves the Skyborne races)'),
(32,8,616992,0,0,6,0,67,0,0,'',0,0,0,'','Elemental Convergence: Windshaper Skyborne team (Horde)');
