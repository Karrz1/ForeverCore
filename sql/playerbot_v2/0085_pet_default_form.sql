-- Migration: 0085_pet_default_form
-- Date:    2026-12-30
-- Purpose: A hunter companion's original beast form is stored so "pet revert" can restore it while the pet keeps its
--          level, training and name. One row per character and pet number holds the entry and display id of the first
--          form a pet was switched from. The default form is kept when a pet is switched again.
-- Reverts: yes (DROP TABLE playerbot_v2_pet_default).

CREATE TABLE IF NOT EXISTS playerbot_v2_pet_default (
    character_guid_low BIGINT UNSIGNED NOT NULL,
    pet_number         INT UNSIGNED NOT NULL DEFAULT 0,
    entry              INT UNSIGNED NOT NULL DEFAULT 0,
    display_id         INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (character_guid_low, pet_number)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO playerbot_v2_schema_version (version, sha256) VALUES
    (85, REPEAT('0', 64))
ON DUPLICATE KEY UPDATE applied_at = CURRENT_TIMESTAMP;
