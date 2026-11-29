# Self-control implementation matrix

Statuses (per specification): NOT IMPLEMENTED · EXISTING · PARTIALLY IMPLEMENTED · IMPLEMENTED · TESTED · BLOCKED.

Two things are tracked separately, because most behaviour already exists for bots but the player cannot control it on a
self bot:

- **Behaviour** — does PlayerbotV2 already do this when it drives a character? (`EXISTING` = present in upstream
  `forever-bots` 0.1.40, verified in code, not yet verified in game for a self bot.)
- **Self control** — status of *this project's* deliverable: the toggle / command / mode for the self bot.

The older branch `feature/selfbot-features` was ported to 0.1.40 in Phase 2 (six features: combat, heal, pull, move, npc, loot).

Last update: Phase 3, 2026-11-29. `IMPLEMENTED` = in code on `feature/selfcontrol`, unit tested where marked, **not yet checked in game** (SELF_CONTROL_TESTING.md lists the in-game checks).

## Core

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Activate / deactivate | EXISTING | `Session/SelfBotController` (shared by `HandleSelf` and `HandleSelfToggle`) | IMPLEMENTED (one controller for both paths; source test) |
| Repeated on / off safe | EXISTING | `Activate` refuses a second attachment, `Deactivate` reports not attached | IMPLEMENTED (in-game check 2, 8 open) |
| No takeover at login | EXISTING | `Session/HumanLogin.h`, test `ClassicHumanLogin.cpp` | EXISTING |
| Status | EXISTING | `SelfControl::StatusLine` (attached, marked, keys, role, features; `status <group>`) | IMPLEMENTED + unit tested (`status raid`, mode, profile follow their phases) |
| Help / reset | — | `HandleSelf`, `SelfControl::Parse/Apply` | IMPLEMENTED + unit tested (parse) |
| Feature manager (independent states) | — | `Bot/SelfControl.h` (32-bit mask, stable bits, Prefs, Parse/Apply, warnings) | IMPLEMENTED + unit tested (6 features; more per phase) |
| Mode combat / raid / auto / custom | — | — | NOT IMPLEMENTED |
| Role auto / tank / healer / dps / hybrid | EXISTING (`setrole`, `setspec`, `Classic::EffectiveSpecId`) | `SelfControl::SetRole` (role override + Classic spec override, no DB write) | IMPLEMENTED + unit tested (class table checked against ClassTables); hybrid BLOCKED (no mixed rotation) |
| Manual override (client input wins) | EXISTING | `KeyPolicy` / `ClientKeepsKeys`; Move off stops a running bot move and frees the keys; `off` clears MotionMaster | IMPLEMENTED + unit tested (key policy); in-game checks 3, 7, 9 open |
| Debug / explain decisions | PARTIALLY IMPLEMENTED (log categories, named APL rules) | `playerbot.v2.*`, `Diagnostics/` | NOT IMPLEMENTED (per-player switch) |

## CombatBot — general

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Auto Combat (rotation) | EXISTING | `State_InCombat.cpp`, APLs | IMPLEMENTED (`combat`; gate unit tested) |
| Auto Pull | EXISTING | idle grind/pull rules, `PackPullGate.h`, `PullDelay.h` | IMPLEMENTED (`pull`; gate unit tested) |
| Auto Engage (join fights already started) | EXISTING | `BotIntentEmitter::fight_start` → `FightStart::Ongoing` | IMPLEMENTED (`engage`; gate unit tested) |
| Auto Target | EXISTING | target pick in `State_InCombat.cpp`, marks, assist | NOT IMPLEMENTED |
| Auto Movement | EXISTING | movement intents, `Formation`, `Placement` | IMPLEMENTED (`move`; gate unit tested) |
| Auto Facing | EXISTING (executor turns before casting) | `BotIntentExecutor.cpp` | NOT IMPLEMENTED — real-client facing needs in-game check |
| Auto Attack | EXISTING | `DoAutoAttack` in every APL | IMPLEMENTED (`autoattack`: StartAttack + Auto Shot / Shoot; unit tested) |
| Auto Recovery (eat/drink/rest) | EXISTING | `SurvivalRules.cpp`, `OocConsumableRules.cpp`, `RecoverRules.h` | IMPLEMENTED (`autorecovery`: idle eat / drink / bandage rules) |
| Auto Buff | EXISTING | `ClassicUpkeepRules.cpp`, `ClassicBuffLedger.h`, `AlwaysBuffs.h` | IMPLEMENTED (`autobuff`: buffs on others + buff rounds; self buffs in the rotation stay) |
| Auto Loot | EXISTING | `LootDrainRules.cpp` | IMPLEMENTED (`loot`; gate unit tested) |
| Auto Defense (defensive cooldowns) | EXISTING (per-APL rules: Shield Wall, Last Stand, Ice Block …) | APLs | NOT IMPLEMENTED |
| Auto Interrupt | EXISTING | `ApInterrupt.h`, `Raid/KickRules.h` | NOT IMPLEMENTED |
| Auto Cooldowns (offensive) | EXISTING | APL rules (Recklessness, Death Wish, Arcane Power …) | NOT IMPLEMENTED |
| Auto Potion / healthstone | EXISTING | `State_InCombat.cpp` survival / mana / resist item pickers | IMPLEMENTED (`autopotion`) |
| Auto Pet Management | EXISTING | `HunterPetRules.cpp`, `AplPetThrottle.h` | IMPLEMENTED (`pet`: pet attack / spells / management intents, summon / revive / Mend Pet, pet idle rules) |
| NPC / quest / errand life simulation (must be switchable off for CombatBot) | EXISTING | `State_Idle.cpp`, `States/Rules/*` | IMPLEMENTED (`npc`; idle map extended for 0.1.40 rules, prefix test) |

## CombatBot — combat behaviour

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Single target | EXISTING | APLs | NOT IMPLEMENTED |
| Multi-target / AoE | EXISTING | APL AoE rules, `AoeDeny.h` (`aoe on/off` owner order) | IMPLEMENTED (`aoe` reuses the owner's AoE gate) |
| Execute behaviour | EXISTING | Execute (Warrior), finisher rules (Rogue, Druid cat) | NOT IMPLEMENTED |
| Crowd-control awareness | EXISTING | `CcDeny.h`, `CcPick.h`, `ApCrowdControl.h`, `MarkCc.h` | NOT IMPLEMENTED |
| Threat awareness | EXISTING | `ThreatDiscipline.h`, `ThreatLimits.h` | NOT IMPLEMENTED |
| Resource management | EXISTING | rage/energy/mana gates in APLs, `RaidManaLedger.h` | NOT IMPLEMENTED |
| Pull intelligence (safe pull) | PARTIALLY IMPLEMENTED (pack gate, delay, marks gate; no explicit "too dangerous" check for solo) | `PackPullGate.h`, `PullDelay.h`, `MarkGate.h` | NOT IMPLEMENTED |

## Tank

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Auto Aggro / threat | EXISTING | tank APLs, `ApTankThreat.h` | NOT IMPLEMENTED |
| Auto Taunt (no spam) | EXISTING | `ApTankThreat.h` | IMPLEMENTED (`taunt`: Attack Me effect / taunt aura; unit tested) |
| AoE aggro | EXISTING | Thunder Clap, Challenging Shout, Consecration, Swipe rules | NOT IMPLEMENTED |
| Add management / pick up loose mobs | EXISTING | `classic_prot:pick_up_loose`, `tab_sunder` | NOT IMPLEMENTED |
| Defensive abilities | EXISTING | tank APLs | NOT IMPLEMENTED |
| Healer protection | EXISTING | loose-mob pickup on healer | NOT IMPLEMENTED |
| Tank positioning | EXISTING | `TankStill.h`, raid movement data | NOT IMPLEMENTED |

## Healer

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Heal (prioritised, tank weight, preheal, overheal guard) | EXISTING | `ApClassicHeal.h`, `HealClaimStore.h` | IMPLEMENTED (`heal`: heal spells only; buffs, dispels, rez have their own switches) |
| Self heal / group heal / raid heal separately | PARTIALLY IMPLEMENTED (one picker; scope via `focus heal`) | `ApClassicHeal.h`, `ClassicHealScope.h` | NOT IMPLEMENTED |
| HoT management | EXISTING | `PriestRenewRules.h`, Rejuvenation/Regrowth rules | NOT IMPLEMENTED |
| Resurrection | EXISTING | `RezRule.h`, `RezClaims.h`, `idle:kind_rez` | IMPLEMENTED (`resurrect`) |
| Cleanse / dispel | EXISTING | `ApDispelHelpers.h`, `DispelWorth.h` | IMPLEMENTED (`dispel` = magic + curse, `cleanse` = poison + disease) |
| Mana management | EXISTING | mana tiers in `ApClassicHeal.h`, `RaidManaLedger.h` | NOT IMPLEMENTED |
| Healing cooldowns | EXISTING (where Classic has them, e.g. Nature's Swiftness, Inner Focus) | healer APLs | NOT IMPLEMENTED |

## DPS

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Rotation | EXISTING | DPS APLs | IMPLEMENTED (`combat`) |
| DoT management | EXISTING | DoT rules in Warlock / Priest / Druid APLs | NOT IMPLEMENTED |
| Pet damage | EXISTING | pet attack intents | IMPLEMENTED (`pet`) |

## Classes (behaviour exists; per-class in-game verification for self bots is Phase 7)

| Class | Roles in code | Behaviour | Verified for self bot |
| --- | --- | --- | --- |
| Warrior | Tank, DPS | EXISTING | NOT IMPLEMENTED (unverified) |
| Paladin | Tank, Healer, DPS | EXISTING | unverified |
| Hunter | DPS | EXISTING | unverified |
| Rogue | DPS | EXISTING | unverified |
| Priest | Healer, DPS | EXISTING | unverified |
| Shaman | Healer, DPS | EXISTING | unverified |
| Mage | DPS | EXISTING | unverified |
| Warlock | DPS | EXISTING | unverified |
| Druid | Tank, Healer, DPS | EXISTING | unverified |

`HYBRID` role: no rotation mixes roles today; Hybrid can only mean "keep the talent/spec rotation and allow heals on others
when the class can heal". Status: NOT IMPLEMENTED, definition to be agreed.

## RaidBot, navigation, avoidance, encounters

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Group awareness (members, HP, roles, dead/alive, map) | EXISTING | `Group/GroupSnapshot.h` | NOT IMPLEMENTED (status view) |
| Raid awareness (roster, heal slots, mana) | EXISTING | `Bot/Raid/*` | NOT IMPLEMENTED |
| Role awareness (main tank / off tank / main healer) | PARTIALLY IMPLEMENTED (tank assignment by marks, heal slots) | `Bot/Raid/RaidRoster.h`, `RaidHealSlots.h`, `assign` orders | NOT IMPLEMENTED |
| Respect assigned targets / no stray pulls in encounter | EXISTING | marks, `MarksNeedOrder`, `PveGroupCoordinator` | NOT IMPLEMENTED |
| Navigation (MMAP) | EXISTING | MotionMaster + `Travel/*` | — (reused) |
| Melee range / ranged distance / follow | EXISTING | `MeleeReach.h`, `Formation`, `Placement.h` | PARTIALLY IMPLEMENTED (via `move`) |
| Unreachable target detection | EXISTING | `Travel/ReachMemory.h` | — |
| Scripted avoidance (boss keep-out circles) | EXISTING | `RaidOrder::keep_out`, `RaidEncounterData_*_Movement.cpp` | NOT IMPLEMENTED (toggle) |
| Generic avoidance (any hostile ground effect) | NOT IMPLEMENTED | — | NOT IMPLEMENTED |
| Encounter engine (MC, BWL, Ony, ZG, AQ20, AQ40, Naxx; dungeon scripts) | EXISTING | `Bot/Raid/RaidEncounters*`, `Bot/Dungeon/*` | — (extension point to document) |

## Profiles, presets, add-on

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Profile save / load / list / delete | — | store candidate `playerbot_v2_squad_preset` | NOT IMPLEMENTED |
| Presets solo / dungeon / raid | — | — | NOT IMPLEMENTED |
| Structured replies for a future add-on | EXISTING protocol (PBC, verb `SELF`) | `AddonControl.cpp` | IMPLEMENTED for the Phase 3 state (`SELF|set|<mask>`, `SELF|role|<role>`, `SELF_RESP` with features, keys, role) |

## Blocked or limited

| Item | Status | Reason |
| --- | --- | --- |
| Visual-only boss mechanics | BLOCKED | the server does not see client visuals; only auras, dynamic objects, area triggers, casts and scripted data |
| Reliable facing of a real client | to verify | server orientation can be overridden by the client; needs in-game test before it can be marked IMPLEMENTED |
| Incoming-damage prediction beyond melee swings / scripted data | BLOCKED | not tracked server-side |
