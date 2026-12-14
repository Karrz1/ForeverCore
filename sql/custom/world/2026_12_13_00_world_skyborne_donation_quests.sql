-- Skyborne cloth donation quests (99193 Mageweave, 99194 Runecloth): CompletionText contains WH.ge JavaScript
-- and mapper data that the client displays as literal text instead of an item icon. Wool (99191) and Silk (99192)
-- are clean and use $B$B line breaks, so these two are brought to the same format.
--
-- Only the CompletionText is cleaned. The item objective (4338 Mageweave Cloth, 14047 Runecloth) is already
-- defined in quest_objectives and the client renders the item icon automatically below the text -- no JavaScript
-- or Flags changes needed there.
--
-- Reputation reward: Wowhead shows 150 rep with High Order for 99193; DB has 6. Brought in line with Wowhead.
--
-- Safe to run twice: UPDATE is idempotent.

-- 99193 A Donation of Mageweave: strip WH.ge JS and mapper data from CompletionText
UPDATE `quest_request_items`
SET `CompletionText` = 'Our mages have been captivated studying the properties of this ''Mageweave'' cloth that is so common here on Azeroth.$B$BIf you could produce a donation of sixty pieces of mageweave cloth it would be a most welcome boon to our studies. Such generosity would surely be noted by the High Order, as well!$B$BIf you have the sixty pieces of mageweave cloth on you and are ready to donate them, I''m able to take them from you now.'
WHERE `ID` = 99193;

-- 99194 A Donation of Runecloth: strip WH.ge JS and mapper data from CompletionText
UPDATE `quest_request_items`
SET `CompletionText` = '$n, thank you for your previous contributions to the High Order. As we work hard to keep up with our people''s demand for cloth, runecloth is in particularly short supply. We sincerely hope that you will be able to help us as you have in the past!$B$BIf you are willing, please bring me what runecloth you can spare. We''ll initially accept a single donation of sixty, and then we''ll go from there.'
WHERE `ID` = 99194;

-- 99193: set High Order reputation reward to 150 to match Wowhead (DB has 6)
UPDATE `quest_template`
SET `RewardFactionValue1` = 150
WHERE `id` = 99193;
