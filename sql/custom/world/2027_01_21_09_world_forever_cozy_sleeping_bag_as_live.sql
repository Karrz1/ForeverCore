-- Cozy Sleeping Bag 211527 (Unroll Bag 429961): the bag's rested area as on the live realm. World 2026_11_11_93 made it without a
-- capture, as a 3 yard area that only adds Well-Rested Tracking Aura 429960 on entry. Moving takes that aura off and nothing puts
-- it back, so walking into the bag gives no bonus. The aura is also added without a cast, so its visual never plays, the
-- player does not lie down, gets no Resting 1331671 and is not in a rested area.
-- Live: area trigger 34297 (create properties 30821), a sphere of 1.5 yards. The auras, lying down and the
-- resting state are in the script classic_at_cozy_sleeping_bag.
-- The bag creature 214589 is uninteractible and immune to players and creatures on live (unit flags 0x02000300), so its name does
-- not show and it cannot be selected.
-- The bag cannot be placed in capitals, inns and other rested areas (script classic_spell_unroll_bag). Source for this rule: player
-- reports and a public guide. It is not in the sniff.
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, SMSG_SPELL_GO, SMSG_AURA_UPDATE).
-- Safe to run again.
DELETE FROM `areatrigger_template` WHERE (`Id` = 30821 AND `IsCustom` = 1) OR (`Id` = 34297 AND `IsCustom` = 0);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(34297, 0, 0, 0, 0, 71619);
DELETE FROM `areatrigger_template_actions` WHERE (`AreaTriggerId` = 30821 AND `IsCustom` = 1) OR (`AreaTriggerId` = 34297 AND `IsCustom` = 0);
UPDATE `areatrigger_create_properties` SET `AreaTriggerId` = 34297, `IsAreatriggerCustom` = 0, `ShapeData0` = 1.5, `ShapeData1` = 1.5,
`ScriptName` = 'classic_at_cozy_sleeping_bag', `VerifiedBuild` = 71619 WHERE `Id` = 30821 AND `IsCustom` = 0;
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 0x02000300 WHERE `entry` = 214589;
DELETE FROM `spell_script_names` WHERE `spell_id` = 429961 AND `ScriptName` = 'classic_spell_unroll_bag';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(429961, 'classic_spell_unroll_bag');
