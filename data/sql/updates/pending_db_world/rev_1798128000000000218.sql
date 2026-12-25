-- Доска #218 (бывшая #120): Ваелан (10296) не принимает задание 4743 «Печать вознесения».
-- Флаг заданий он получает только после строки «Как скажешь, Ваелан.» (меню 12039, пункт 1), а она показывалась лишь с Простой
-- печатью вознесения (12219) в сумках; после сдачи 4742 этой печати уже нет. 8c4eb4aae1 вернул только превращение.
-- Вторая группа условий той же строки: 4742 сдано, 4743 ещё не сдано, уровень 57 (как CanRevealVaelan в ядре).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12039 AND `SourceEntry` = 1 AND `ElseGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 12039, 1, 0, 1, 8, 0, 4742, 0, 0, 0, 0, 0, '', 'Vaelan - show gossip option if Seal of Ascension (4742) is rewarded'),
(15, 12039, 1, 0, 1, 8, 0, 4743, 0, 0, 1, 0, 0, '', 'Vaelan - show gossip option if Seal of Ascension (4743) is not rewarded'),
(15, 12039, 1, 0, 1, 27, 0, 57, 3, 0, 0, 0, 0, '', 'Vaelan - show gossip option if player is at least level 57');
