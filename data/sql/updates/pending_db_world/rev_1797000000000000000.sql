--
-- Quest 11140 "Recover the Cargo!": restore Shipwreck Debris (GO 186283) as a Spell Focus object.
-- Commit c3101fa62 turned it into a chest (type 3) for quest 825, which removed the spell focus 1458 and the SmartAI that
-- spell 42287 "Salvage Wreckage" (Salvage Kit 33044) needs: players got "must be near the wreckage" (21.12.2026).
-- Quest 825 gets its Gnomish Tools (4863) from Gnomish Toolbox 3236 (loot 2422), so it does not need this object.

UPDATE `gameobject_template`
SET
    `type`   = 8,    -- SPELL_FOCUS
    `Data0`  = 1458, -- spell focus id
    `Data1`  = 10,   -- distance
    `Data2`  = 0,
    `Data3`  = 0,
    `AIName` = 'SmartGameObjectAI'
WHERE `entry` = 186283;

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 1458;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 186283 AND `source_type` = 1;
INSERT INTO `smart_scripts` VALUES
(186283,1,0,0,8,0,100,0,42287,0,0,0,0,0,99,3,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Shipwreck Debris - On Spellhit \'Salvage Wreckage\' - Set Lootstate Deactivated');
