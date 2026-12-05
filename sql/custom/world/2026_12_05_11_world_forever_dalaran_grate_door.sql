-- Forever: the Sewer Grate of City of Dalaran (object 21201374, template 656283, type 0 = door) is a door that opens on
-- click, but its script classic_go_cod_sewer_grate teleported the player inside instead (only refused with no Dalaran Sewer Key).
-- Removes the script so the grate opens like a door (Data2 = 6000 closes it again after 6 seconds). The sewer entrance trigger is
-- added separately, at the spot behind the grate.
UPDATE `gameobject_template` SET `ScriptName` = '' WHERE `entry` = 656283 AND `ScriptName` = 'classic_go_cod_sewer_grate';
