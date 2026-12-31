-- Migration: 0085_bot_look
-- Date:    2026-12-31
-- Purpose: playerbot_v2_bot_look: a bot's fixed look (Session/BotWardrobe.cpp), one item look per equipment slot. The worn items are never
--          changed; the look is put on again at every login.
-- Reverts: yes (DROP TABLE playerbot_v2_bot_look).

CREATE TABLE IF NOT EXISTS playerbot_v2_bot_look (
    bot_guid   BIGINT UNSIGNED  NOT NULL,
    slot       TINYINT UNSIGNED NOT NULL,
    item_entry INT UNSIGNED     NOT NULL,
    PRIMARY KEY (bot_guid, slot)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO playerbot_v2_schema_version (version, sha256) VALUES
    (85, REPEAT('0', 64))
ON DUPLICATE KEY UPDATE applied_at = CURRENT_TIMESTAMP;
