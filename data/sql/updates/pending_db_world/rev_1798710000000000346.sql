-- #346 (part 2) Sister Svalna, 25-man normal and heroic: her difficulty entry 38258 (difficulty_entry_1 of 37126)
-- still had bytes1 = 0. Without a creature_addon row for the spawn (guid 137753 has none) the core takes the
-- creature_template_addon row of the difficulty entry, so the fix for 37126 covered only 10-man. Same anim tier 3 (Fly).
UPDATE `creature_template_addon` SET `bytes1` = 50331648 WHERE `entry` = 38258;
