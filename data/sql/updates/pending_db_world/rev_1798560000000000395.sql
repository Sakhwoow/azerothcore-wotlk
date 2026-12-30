-- #395 Quest 12828 Ample Inspiration: the exploded U.D.E.D. (40686) stays in the bag and the dispenser gives no new one (maxcount 1).
-- 54892 Unstable Explosive Detonation now destroys the device (spell_storm_peaks_unstable_explosive_detonation).
DELETE FROM `spell_script_names` WHERE `spell_id` = 54892 AND `ScriptName` = 'spell_storm_peaks_unstable_explosive_detonation';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (54892, 'spell_storm_peaks_unstable_explosive_detonation');
