-- Per-character stack limit for the in-game shop "stack expansion" service.
-- Table is additive; absence of a row means the default limit (20 items per stack).
CREATE TABLE IF NOT EXISTS `character_stack_limit` (
    `guid` INT UNSIGNED NOT NULL,
    `tier` SMALLINT UNSIGNED NOT NULL DEFAULT 20,
    `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
