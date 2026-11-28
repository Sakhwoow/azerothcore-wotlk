-- Translate login messages to Russian
-- (после апстримного #28281 тексты acore_string лежат в acore_string_locale, колонок locale_* больше нет)
DELETE FROM `acore_string_locale` WHERE `entry` = 11 AND `locale` = 'ruRU';
INSERT INTO `acore_string_locale` (`entry`, `locale`, `content`) VALUES (11, 'ruRU', 'Уровень вашего аккаунта: {}');
