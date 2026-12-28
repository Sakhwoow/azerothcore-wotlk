-- Доска #100451 (x1): Торек (12858) и Рейдер Щепчатого дерева (12859) не враждебны к Альянсу.
-- Правка 4a5364f07 поставила фракцию 29 только в creature_template, а SmartAI (событие 11, действие 2, строка id 0)
-- при каждом появлении ставит фракцию 113 (дружественна игрокам, ни с кем не враждует) поверх шаблона.
-- Меняем 113 на 29 (Оргриммар, враждебна Альянсу). Задание 6544: при принятии скрипт 1285800 и «On Data Set» рейдеров
-- ставят фракцию 83 (Орда, тоже враждебна Альянсу), после despawn/respawn снова срабатывает строка id 0, то есть 29.
-- Откат: UPDATE `smart_scripts` SET `action_param1` = 113 WHERE `entryorguid` IN (12858, 12859) AND `source_type` = 0 AND `id` = 0;
UPDATE `smart_scripts` SET `action_param1` = 29
WHERE `entryorguid` IN (12858, 12859) AND `source_type` = 0 AND `id` = 0 AND `event_type` = 11 AND `action_type` = 2 AND `action_param1` = 113;
