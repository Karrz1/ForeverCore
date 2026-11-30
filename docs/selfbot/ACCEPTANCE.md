# Final acceptance (specification section 25)

State: 2026-11-30, branch `feature/selfcontrol`. "Done" needs both: the code (unit tested) and the in-game check of
SELF_CONTROL_TESTING.md. Anything not checked in game is listed as open, never as done.

| Criterion | Code | In game | Status |
| --- | --- | --- | --- |
| **Core** | | | |
| Selfbot can be activated and deactivated reliably | `SelfBotController` (one path for command and add-on) | checks 1, 2, 7, 8 passed | DONE |
| Manual control can always be restored | `Deactivate`, key policy, `move off` stop | checks 3, 7, 9 passed | DONE |
| Every feature has an independent state | 31 bits, `Prefs`, tests "each feature switches alone" | checks 3-6, 14-24 passed for the first 17; 25-44 open | PARTLY (in-game for the newer 14 open) |
| Status accurately reports actual configuration | `StatusLine` from live state | checks 1, 9, 10 passed | DONE |
| **CombatBot** | | | |
| Autonomous target selection | existing target pick + `targeting` | check 25 open | OPEN (in game) |
| Autonomous combat | existing APLs + `combat` | checks 4, 15-17 passed | DONE |
| Movement works independently | `move` gates | check 3 passed | DONE |
| Class-specific combat routines work | Classic APLs, all 9 classes | class check open | OPEN (Phase 7 in game) |
| Recovery works | `autorecovery` | check 22 passed | DONE |
| Pull behaviour configurable and safe | `pull`, `FightStart` (no chain pulls) | check 5, 14 passed | DONE |
| **RaidBot** | | | |
| Group awareness | `status raid` | check 42 open | OPEN (in game) |
| Role awareness | `role`, class table, rotation registry | checks 23, 24 passed | DONE |
| Tank behaviour | existing tank APLs + `taunt`, `aggro`, `aoeaggro`, `autodefense` | check 16 passed; 37, 38 open | PARTLY |
| Healer behaviour | existing heal logic + heal switches | checks 18, 19 passed; 33-35 open | PARTLY |
| DPS behaviour | existing DPS APLs + `cooldowns`, `dotmanagement`, `threat` | checks 15, 17 passed; 29, 36, 39 open | PARTLY |
| Group combat decisions | `engage`, `mode raid`, raid layer | check 14 passed; 41 open | PARTLY |
| **Class support** | | | |
| All nine Classic classes verified | APLs exist and are registered for every role (test) | class check open | OPEN (in game) |
| Available roles supported | `ClassCanRole` = ClassTables (test) | checks 23, 24 passed | DONE |
| Learned spells respected | existing rank resolution / known-spell checks | — | EXISTING (not re-verified per class) |
| Talent-dependent decisions respected | `Classic::EffectiveSpecId`, talent spells checked on the snapshot | — | EXISTING (not re-verified per class) |
| Resource management | existing APL resource gates + `manamanagement`, `autopotion` | checks 21 passed; 35 open | PARTLY |
| **Advanced systems** | | | |
| Navigation works | existing MMAP movement | (all movement checks) | DONE |
| Avoidance works for supported hazards | generic ground-zone step-out, now also open world for the self bot | check 40 open | OPEN (in game) |
| Encounter extension system works | existing raid / dungeon registries, documented | — | EXISTING (documented) |
| Profiles work | `profile …`, encode / decode tested | checks 43, 44 open | OPEN (in game) |
| Debugging works | `playerbot.v2.self` log lines, status line with `doing=<last rule>` (the named APL / idle rule) | — | PARTLY: no per-decision explain mode (see below) |
| **Quality** | | | |
| The project builds | worldserver + tests, RelWithDebInfo, VS 2026 | — | DONE |
| Relevant tests pass | whole suite (see SELF_CONTROL_TESTING.md) | — | DONE |
| Existing PlayerbotV2 functionality intact | whole suite green; ordinary bots keep every feature | check 13 passed | DONE |
| Documentation complete | `docs/selfbot/*`, BOT_COMMANDS.md | — | DONE |
| No misleading placeholder | names without effect are refused with their reason (only `single target`, `role hybrid` remain) | — | DONE |

## Known gaps (not hidden)

- **Explain mode for decisions** (spec section 18): the status line shows what the bot did last (`doing=classic_war:execute`,
  `doing=idle:loot_corpse`), the self bot logs on / off / changes (`playerbot.v2.self`) and the module logs its rule names; there is no
  per-player switch that explains every target / heal / pull decision in chat.
- **Real-client facing**: `facing off` stops the server from turning you; whether the client then keeps your orientation in every
  case is only visible in game (check 26).
- **Localization**: this branch is based on 0.1.40 without the localization branch (PR 442); merging the two is a separate step.
- **Debug info**: the test builds are linked without debug info (notebook RAM); a release build should link with it.
