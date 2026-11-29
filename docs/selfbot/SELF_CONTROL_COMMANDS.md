# Self-control commands

State: Phase 3. Every command below has a real effect. Command names of the specification without an effect yet are refused with
a reason (`'<name>' is not available yet (comes with the … phase)`); no placeholder is registered.

Permission: every player (`RBAC_PERM_JOIN_NORMAL_BG`), in game only. Words are case-insensitive; space, comma or tab separate them.

## Commands

| Command | Effect | Reply |
| --- | --- | --- |
| `.playerbot self` / `status` | none | status line |
| `.playerbot self status general\|combat\|tank\|healer\|dps` | none | status line with that group's features |
| `.playerbot self help` | none | usage and feature list |
| `.playerbot self on [<feature> ...]` | attach (with features named: only those on) | `Self-bot: ON …` / `already attached`, status line |
| `.playerbot self off` | detach, hand control back | `Self-bot: OFF …` / `not attached`, status line |
| `.playerbot self reset` | every feature on (the role stays) | status line |
| `.playerbot self set <feature> on\|off [...]` | switch features (last word per feature wins) | status line |
| `.playerbot self <feature> on\|off [...]` | short form of `set` | status line |
| `.playerbot self only <feature> [...]` | those on, every other off | status line |
| `.playerbot self role auto\|tank\|healer\|dps` | pin the role (refused for a role the class cannot play) | `Self-bot role: …`, status line |

Feature and role changes work while the self bot is off too; they apply at the next `on`.

## The specification's command list (section 15) and where it stands

| Specification | Here | |
| --- | --- | --- |
| `on`, `off`, `status`, `help`, `reset` | same | ✓ |
| `mode combat\|raid\|auto\|custom` | refused | CombatBot / RaidBot phases |
| `role auto\|tank\|healer\|dps` | `role …` | ✓ |
| `role hybrid` | refused | no Classic rotation mixes roles |
| `movement on\|off` | alias of `move` | ✓ |
| `targeting`, `facing`, `autodefense`, `interrupt` | refused | CombatBot phase |
| `autobuff`, `autoattack`, `autopotion`, `autoloot`, `autorecovery` | features | ✓ |
| `pull`, `engage`, `aoe` | features | ✓ |
| `rotation` | alias of `combat` | ✓ |
| `cooldowns`, `threat` | refused | CombatBot / role phases |
| `avoidance` | refused | avoidance phase |
| `aggro`, `defensive`, `aoeaggro` | refused | tank phase |
| `taunt` | feature | ✓ |
| `heal`, `resurrect`, `cleanse`, `dispel` | features | ✓ |
| `healself`, `healgroup`, `healraid`, `manamanagement` | refused | healer phase |
| `single target`, `dotmanagement` | refused | DPS phase |
| `pet` | feature | ✓ |
| `status general\|combat\|tank\|healer\|dps` | same | ✓ |
| `status raid` | refused | RaidBot phase |
| `profile list\|save\|load\|delete`, `preset solo\|dungeon\|raid` | refused | profiles phase |

## Status line (stable, key=value)

```
Self-bot status: attached=1 marked=1 keys=client role=auto features=131063 move=off autoattack=on ... pet=on
Self-bot warning: pull is on but combat is off: it does nothing
```

| Key | Values |
| --- | --- |
| `attached` | 1 = bot logic drives the character |
| `marked` | 1 = in the bot table (session mark or bot pool character) |
| `keys` | `client` = you hold the movement keys, `server` = the bot holds them |
| `role` | `auto`, `tank`, `healer`, `dps` |
| `features` | decimal mask (bits: SELF_CONTROL_FEATURES.md; 131071 = all), always the whole mask, also with a group |
| `<feature>` | `on` / `off` (with a group: only that group's) |

## Add-on (PBC protocol, existing)

```
SELF|on[|<mask>]   SELF|off   SELF|set|<mask>   SELF|role|<auto|tank|healer|dps>   SELF|status
-> SELF_RESP|attached=<0|1>|marked=<0|1>|features=<mask>|keys=<client|server>|role=<role>
   a refused role: EVENT_PUSH warn|0|self_role|<role>
```
