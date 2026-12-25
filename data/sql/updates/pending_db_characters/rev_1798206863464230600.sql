--
-- Bridge of the world-wide General to the outside chats (Chat.Bridge.Enable).
-- chat_bridge_out: written by the world, read and deleted by the chat service. chat_bridge_in: the other way round.
CREATE TABLE IF NOT EXISTS `chat_bridge_out` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `sent_at` BIGINT UNSIGNED NOT NULL COMMENT 'unix time',
  `guid` BIGINT UNSIGNED NOT NULL,
  `account` INT UNSIGNED NOT NULL,
  `name` VARCHAR(24) NOT NULL,
  `race` TINYINT UNSIGNED NOT NULL,
  `class` TINYINT UNSIGNED NOT NULL,
  `team` TINYINT UNSIGNED NOT NULL COMMENT '0 Alliance, 1 Horde',
  `level` TINYINT UNSIGNED NOT NULL,
  `message` VARCHAR(511) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `chat_bridge_in` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `sender` VARCHAR(48) NOT NULL,
  `message` VARCHAR(255) NOT NULL,
  `src` VARCHAR(8) NOT NULL DEFAULT '' COMMENT 'forum, pve, hc, keeper or empty for the launcher',
  `gm` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
