-- #346 Sister Svalna (37126) hung in the air in a standing pose: her addon had bytes1 = 0, so the
-- client used the ground animation tier while she floats above the platform (Flight = 1, home z 371.5).
-- Every other Val'kyr in Icecrown Citadel (Val'kyr Herald spawns 201245/201322, Val'kyr Shadowguard 36609)
-- carries anim tier 3 (Fly). MoveLand at EVENT_SVALNA_START still switches her to the ground tier, and
-- _EnterEvadeMode reloads the addon, so she floats with the flight animation again after a gauntlet reset.
UPDATE `creature_template_addon` SET `bytes1` = 50331648 WHERE `entry` = 37126;
