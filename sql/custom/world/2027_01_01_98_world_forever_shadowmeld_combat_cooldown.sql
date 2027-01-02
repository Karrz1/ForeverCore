-- Shadowmeld 20580: the script that makes its cooldown 2 minutes when it is used in combat.
-- Source: own sniff of the live realm, build 71619 (SMSG_SPELL_COOLDOWN, 1 Jan 2027). Safe to run again.
DELETE FROM `spell_script_names` WHERE `spell_id`=20580 AND `ScriptName`='classic_spell_shadowmeld';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (20580,'classic_spell_shadowmeld');
