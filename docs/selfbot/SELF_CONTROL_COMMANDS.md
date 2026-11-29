# Self-control commands

State: Phase 2. Only the commands below exist. The rest of the specification's command list (modes, roles, per-feature
toggles for tank / healer / DPS, profiles, presets) arrives with the phases that give them an effect; no placeholder is registered.

Permission: every player (`RBAC_PERM_JOIN_NORMAL_BG`), in game only. Words are case-insensitive; space, comma or tab separate them.

| Command | Effect | Reply |
| --- | --- | --- |
| `.playerbot self` / `.playerbot self status` | none | status line |
| `.playerbot self help` | none | usage and feature list |
| `.playerbot self on` | attach with the last feature choice (all at first) | `Self-bot: ON …` or `already attached`, then status line |
| `.playerbot self on <feature> [...]` | only those features on, then attach | as above |
| `.playerbot self off` | detach and hand control back | `Self-bot: OFF …` or `not attached`, then status line |
| `.playerbot self reset` | every feature on | status line |
| `.playerbot self set <feature> on\|off [<feature> on\|off ...]` | switch single features (the last word per feature wins) | status line |
| `.playerbot self <feature> on\|off [...]` | short form of `set` (`.playerbot self loot off`) | status line |
| `.playerbot self only <feature> [...]` | those on, every other off | status line |

Feature changes work while the self bot is off too; they apply at the next `on`.

Features: `combat` (alias fight, dps, rotation), `heal` (heals, healing, support, buff, buffs), `pull` (pulling),
`move` (movement, walk, follow), `npc` (npcs, quest, quests, interact), `loot` (looting), `all`.

Any other word is refused with a reason (`Self-bot: unknown feature 'x'.`) plus the usage; nothing changes.

## Status line (stable, key=value)

```
Self-bot status: attached=1 marked=1 keys=client features=55 combat=on heal=on pull=on move=off npc=on loot=on
Self-bot warning: pull is on but combat is off: the bot starts no fight
```

| Key | Values |
| --- | --- |
| `attached` | 1 = bot logic drives the character |
| `marked` | 1 = in the bot table (session mark or bot pool character) |
| `keys` | `client` = you hold the movement keys, `server` = the bot holds them |
| `features` | decimal mask (combat 1, heal 2, pull 4, move 8, npc 16, loot 32; 63 = all) |
| `<feature>` | `on` / `off` |

Warning lines appear only for combinations where a feature that is on cannot act.

## Add-on (PBC protocol, existing)

```
SELF|on[|<mask>]   SELF|off   SELF|set|<mask>   SELF|status
-> SELF_RESP|attached=<0|1>|marked=<0|1>|features=<mask>|keys=<client|server>
```
