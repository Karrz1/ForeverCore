-- Migration: 0086_taming_chain_done
-- Date:    2026-12-31
-- Purpose: A hunter companion's Taming the Beast / Training the Beast chain has been fully rewarded, so the
--          reconciliation pass runs once and stays quiet afterwards. Quest statuses remain the source of truth.
-- Reverts: yes (DROP COLUMN taming_chain_done).

ALTER TABLE playerbot_v2_character
    ADD COLUMN taming_chain_done TINYINT UNSIGNED NOT NULL DEFAULT 0;

INSERT INTO playerbot_v2_schema_version (version, sha256) VALUES
    (86, REPEAT('0', 64))
ON DUPLICATE KEY UPDATE applied_at = CURRENT_TIMESTAMP;
