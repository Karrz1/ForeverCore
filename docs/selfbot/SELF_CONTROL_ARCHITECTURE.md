# Self-control architecture

State: Phase 2 (core controller and feature manager). See IMPLEMENTATION_MATRIX.md for what each feature does today.

## Principle

The self bot is an ordinary PlayerbotV2 bot that drives the player's own character. Self control adds **no second behaviour
engine**: it decides *which parts* of the existing engine may act, at a few central choke points. Everything that decides runs on
the bot worker threads from the snapshot; everything that touches the player runs on the world thread.

```
 world thread                                   bot worker (snapshot only)
 ─────────────                                  ──────────────────────────
 .playerbot self ...  ─┐                         BotAI::self_features()  (atomic)
 add-on SELF|...      ─┼─> SelfBotController ──>   │
                       │   Activate / Deactivate    ├─> owner_stance(), holding_position()   (stance gate)
                       │   SetFeatures / Query      ├─> IdleRuleRegistry::tick               (idle-rule gate)
 SelfControl::Prefs <──┘                            └─> BotIntentEmitter::emit               (intent gate)
 (per character, memory)                                     │ refused emit → rotation falls through
                                                             ▼
                                                    IntentQueue → world thread executes
```

## Components

| Responsibility (spec §4) | Where | Notes |
| --- | --- | --- |
| SelfBot Controller | `Session/SelfBotController.h/.cpp` | `Activate`, `Deactivate`, `SetFeatures`, `Query`, `StatusLine`. The only place that registers / unregisters a self bot; used by the chat command and the add-on. |
| Configuration | `Bot/SelfControl.h` | Feature bits (stable numbers), names, aliases, `Sanitize`, `Warnings`. |
| Feature Manager | `Bot/SelfControl.h` `Prefs`, `Command`, `Parse`, `Apply` | Per character, memory only (server run). Profiles: Phase 11. |
| Behaviour Engine | existing: APLs (`Combat/ApRotation.h`), idle rules (`Bot/IdleRule.h`), states | Not duplicated. |
| Gates | `BotAI.h` (`self_features`, `owner_stance`, `holding_position`), `IdleRule.cpp`, `BotIntentEmitter.h/.cpp` (`self_denied`, `self_spell_need`, `starts_fight`) | Pure decisions in `SelfControl::SpellNeed` / `IntentNeed` / `IdleRuleSelfFeatures`. |
| Command | `Commands/cs_playerbot_v2.cpp` `HandleSelf` | Parses with `SelfControl::Parse`, acts through the controller. |
| Add-on wire | `Session/AddonControl.cpp` `HandleSelfToggle` | Existing PBC verb `SELF`; reply `SELF_RESP`. |
| Debug / logging | log category `playerbot.v2.self` | `INFO` on on/off, `DEBUG` on feature changes. Decision explain mode: later phase. |

Modes (CombatBot / RaidBot), roles, presets, profiles, avoidance and encounters are later phases; nothing for them is registered yet.

## Gates in detail

1. **Stance** (`BotAI::owner_stance`): Combat off → `NoFight` (no attack, no harmful spell, heals go on); Pull off → at least
   `Passive` ("defensive": starts nothing, defends itself and the group). Every rule that reads the stance follows.
2. **Position** (`BotAI::holding_position`): Move off → true, as a Stay order; follow and rejoin logic stand still.
3. **Idle rules** (`IdleRuleRegistry::tick`): a rule whose `self_need` (from its name, `IdleRuleSelfFeatures`) is not fully
   allowed is skipped, so the bot does not try an errand over and over. A test checks every name prefix still exists in the source.
4. **Intents** (`BotIntentEmitter::emit` → `self_denied`): each intent kind maps to a family (`IntentKind`); casts are classified
   from `SpellInfo` and the snapshot (`SpellFacts` → `SpellNeed`). A denied intent counts as a refused emit. `move_to` returns
   before its dedup and refusal bookkeeping so a reachable spot is never marked refused.

Every other bot carries `kAll` and leaves each gate on its first comparison.

## Control hand-back

`Deactivate`: unregister (scheduler, snapshot, registry — the intent queue goes with the registry entry, so nothing queued runs
afterwards), release the mark as at logout (`HumanLogin.h`), clear the owner, `MotionMaster::Clear` + `StopMoving`, give the
client the movement keys. A swing or cast already running is left to the player.

Key policy (`KeyPolicy`): `.playerbot self on` keeps the keys with the client (key presses interrupt the bot's moves, as before);
the add-on toggle takes them while the bot may move (as before). Both behaviours were kept; they now live in one function
(`ClientKeepsKeys`). Turning Move off stops a bot move that is still running, once, at that change.

Lifecycle: no takeover at login (`HumanLogin.h`, unchanged); logout ends the self bot; `on` while attached is refused, so there is
never a second attachment. Death, resurrection, teleport and map change are handled by the bot's own states (unchanged).

## Threading

`SelfControl::Prefs` and the controller's key-policy map are mutex-guarded; `BotAI::self_features_` is an atomic read by the
worker. The controller runs only on the world thread (command and add-on handlers).
