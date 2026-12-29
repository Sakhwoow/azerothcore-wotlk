-- #368 High Inquisitor Whitemane freezes after Deep Sleep: actionlist 397701 is silently refused
-- while the already finished actionlist 397700 is not cleared yet (world update diff above 200 ms).
-- action_param3 = allowOverride
UPDATE `smart_scripts` SET `action_param3` = 1 WHERE `entryorguid` = 3977 AND `source_type` = 0 AND `id` IN (17, 19) AND `action_type` = 80 AND `action_param1` = 397701;
