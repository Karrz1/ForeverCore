-- The Great Outdoors 96606: Lyreena Duskblade 265811 explains camping while the player sits by the fire. Ours said nothing.
-- On live, accepting the quest starts conversation 33590, eight lines in about a minute, from "Go on and have a seat near the fire and we can
-- get started." to "Once you've gained your boon from resting near the fire, speak with me again."
-- Source: own sniff of the live realm, build 71619 (SMSG_UPDATE_OBJECT, conversation 33590 created 0.2 sec after the accept, 1 Jan 2027): lines,
-- actor id 114829 and the actor, which is the quest giver herself. The order and texts of the lines are in the client data.
-- INFERRED: that the accept starts it through a script of hers; live also casts 1327906 on the player, whose client data has no conversation.
-- Safe to run again.
DELETE FROM `conversation_line_template` WHERE `Id` IN (92975,92976,92977,92978,92980,92981,92982,92983);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(92975,0,0,0,0,71619),(92976,0,0,0,0,71619),(92977,0,0,0,0,71619),(92978,0,0,0,0,71619),
(92980,0,0,0,0,71619),(92981,0,0,0,0,71619),(92982,0,0,0,0,71619),(92983,0,0,0,0,71619);

DELETE FROM `conversation_actors` WHERE `ConversationId`=33590;
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,
`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`)
SELECT 33590,114829,MIN(`guid`),0,0,0,0,0,71619 FROM `creature` WHERE `id`=265811 HAVING MIN(`guid`) IS NOT NULL;

DELETE FROM `conversation_template` WHERE `Id`=33590;
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES (33590,92975,0,0,'',71619);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=265811 AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=265811 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,
`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(265811,0,0,0,19,0,100,0,96606,143,33590,7,'Lyreena Duskblade - On Quest The Great Outdoors Accepted - Start Conversation');
