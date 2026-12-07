# ForeverBot Creator - Changelog

## Unreleased
* New: ForeverBot Creator (player `.bot create/namecheck/rename/surname/appearance/randomize`, GM `.playerbot creator`).
* New: add-on messages `CREATOR_*`.
* New: migration 0075 (cooldown + audit tables), `Playerbot.Creator.*` config (off by default).
* New: `BotCharacterFactory::CreateOptions` (own name, chosen look, commit callback), appearance helpers.
* New: `HireHooks::IsHired`.
* Fix: `BotNamePool::Release` no longer duplicates names that were never handed out.
* Login guard: a companion with a write in flight is not logged in.

Credits: ForeverBot Creator - Created by Tempritscher (OxideGer).
