# Self-control implementation matrix

Statuses (per specification): NOT IMPLEMENTED · EXISTING · PARTIALLY IMPLEMENTED · IMPLEMENTED · TESTED · BLOCKED.

Two things are tracked separately, because most behaviour already exists for bots but the player cannot control it on a
self bot:

- **Behaviour** — does PlayerbotV2 already do this when it drives a character? (`EXISTING` = present in upstream
  `forever-bots` 0.1.40, verified in code, not yet verified in game for a self bot.)
- **Self control** — status of *this project's* deliverable: the toggle / command / mode for the self bot.

Branch `feature/selfbot-features` (unmerged, 0.1.39.1) is counted as `PARTIALLY IMPLEMENTED` where it covers an item: it must
be ported to 0.1.40 and widened.

Last update: Phase 1, 2026-11-29.

## Core

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Activate / deactivate | EXISTING | `cs_playerbot_v2.cpp` `HandleSelf`, `AddonControl.cpp` `HandleSelfToggle` | EXISTING (`on`/`off`) |
| Repeated on / off safe | EXISTING | early returns in `HandleSelf` | EXISTING (needs a test) |
| No takeover at login | EXISTING | `Session/HumanLogin.h`, test `ClassicHumanLogin.cpp` | EXISTING |
| Status | PARTIALLY IMPLEMENTED | prints only marked/attached | NOT IMPLEMENTED (features, mode, role, profile) |
| Help / reset | — | — | NOT IMPLEMENTED |
| Feature manager (independent states) | — | — | PARTIALLY IMPLEMENTED (6 features on old branch) |
| Mode combat / raid / auto / custom | — | — | NOT IMPLEMENTED |
| Role auto / tank / healer / dps / hybrid | EXISTING (`setrole`, `setspec`, `Classic::EffectiveSpecId`) | `BotCommandParser.cpp` 5018 / 6180 | NOT IMPLEMENTED (self command) |
| Manual override (client input wins) | EXISTING | move intents yield to client input; `off` clears MotionMaster | PARTIALLY IMPLEMENTED (no per-feature hand-back) |
| Debug / explain decisions | PARTIALLY IMPLEMENTED (log categories, named APL rules) | `playerbot.v2.*`, `Diagnostics/` | NOT IMPLEMENTED (per-player switch) |

## CombatBot — general

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Auto Combat (rotation) | EXISTING | `State_InCombat.cpp`, APLs | PARTIALLY IMPLEMENTED (`combat` on old branch) |
| Auto Pull | EXISTING | idle grind/pull rules, `PackPullGate.h`, `PullDelay.h` | PARTIALLY IMPLEMENTED (`pull`) |
| Auto Engage (join fights already started) | EXISTING | stance Passive/Aggressive in `BotAI` | NOT IMPLEMENTED |
| Auto Target | EXISTING | target pick in `State_InCombat.cpp`, marks, assist | NOT IMPLEMENTED |
| Auto Movement | EXISTING | movement intents, `Formation`, `Placement` | PARTIALLY IMPLEMENTED (`move`) |
| Auto Facing | EXISTING (executor turns before casting) | `BotIntentExecutor.cpp` | NOT IMPLEMENTED — real-client facing needs in-game check |
| Auto Attack | EXISTING | `DoAutoAttack` in every APL | NOT IMPLEMENTED |
| Auto Recovery (eat/drink/rest) | EXISTING | `SurvivalRules.cpp`, `OocConsumableRules.cpp`, `RecoverRules.h` | NOT IMPLEMENTED |
| Auto Buff | EXISTING | `ClassicUpkeepRules.cpp`, `ClassicBuffLedger.h`, `AlwaysBuffs.h` | PARTIALLY IMPLEMENTED (inside `heal`) |
| Auto Loot | EXISTING | `LootDrainRules.cpp` | PARTIALLY IMPLEMENTED (`loot`) |
| Auto Defense (defensive cooldowns) | EXISTING (per-APL rules: Shield Wall, Last Stand, Ice Block …) | APLs | NOT IMPLEMENTED |
| Auto Interrupt | EXISTING | `ApInterrupt.h`, `Raid/KickRules.h` | NOT IMPLEMENTED |
| Auto Cooldowns (offensive) | EXISTING | APL rules (Recklessness, Death Wish, Arcane Power …) | NOT IMPLEMENTED |
| Auto Potion / healthstone | EXISTING | `State_InCombat.cpp` ≈ 160 | NOT IMPLEMENTED |
| Auto Pet Management | EXISTING | `HunterPetRules.cpp`, `AplPetThrottle.h` | NOT IMPLEMENTED |
| NPC / quest / errand life simulation (must be switchable off for CombatBot) | EXISTING | `State_Idle.cpp`, `States/Rules/*` | PARTIALLY IMPLEMENTED (`npc`) |

## CombatBot — combat behaviour

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Single target | EXISTING | APLs | NOT IMPLEMENTED |
| Multi-target / AoE | EXISTING | APL AoE rules, `AoeDeny.h` (`aoe on/off` owner order) | NOT IMPLEMENTED (self command; owner order exists) |
| Execute behaviour | EXISTING | Execute (Warrior), finisher rules (Rogue, Druid cat) | NOT IMPLEMENTED |
| Crowd-control awareness | EXISTING | `CcDeny.h`, `CcPick.h`, `ApCrowdControl.h`, `MarkCc.h` | NOT IMPLEMENTED |
| Threat awareness | EXISTING | `ThreatDiscipline.h`, `ThreatLimits.h` | NOT IMPLEMENTED |
| Resource management | EXISTING | rage/energy/mana gates in APLs, `RaidManaLedger.h` | NOT IMPLEMENTED |
| Pull intelligence (safe pull) | PARTIALLY IMPLEMENTED (pack gate, delay, marks gate; no explicit "too dangerous" check for solo) | `PackPullGate.h`, `PullDelay.h`, `MarkGate.h` | NOT IMPLEMENTED |

## Tank

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Auto Aggro / threat | EXISTING | tank APLs, `ApTankThreat.h` | NOT IMPLEMENTED |
| Auto Taunt (no spam) | EXISTING | `ApTankThreat.h` | NOT IMPLEMENTED |
| AoE aggro | EXISTING | Thunder Clap, Challenging Shout, Consecration, Swipe rules | NOT IMPLEMENTED |
| Add management / pick up loose mobs | EXISTING | `classic_prot:pick_up_loose`, `tab_sunder` | NOT IMPLEMENTED |
| Defensive abilities | EXISTING | tank APLs | NOT IMPLEMENTED |
| Healer protection | EXISTING | loose-mob pickup on healer | NOT IMPLEMENTED |
| Tank positioning | EXISTING | `TankStill.h`, raid movement data | NOT IMPLEMENTED |

## Healer

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Heal (prioritised, tank weight, preheal, overheal guard) | EXISTING | `ApClassicHeal.h`, `HealClaimStore.h` | PARTIALLY IMPLEMENTED (`heal`) |
| Self heal / group heal / raid heal separately | PARTIALLY IMPLEMENTED (one picker; scope via `focus heal`) | `ApClassicHeal.h`, `ClassicHealScope.h` | NOT IMPLEMENTED |
| HoT management | EXISTING | `PriestRenewRules.h`, Rejuvenation/Regrowth rules | NOT IMPLEMENTED |
| Resurrection | EXISTING | `RezRule.h`, `RezClaims.h`, `idle:kind_rez` | NOT IMPLEMENTED |
| Cleanse / dispel | EXISTING | `ApDispelHelpers.h`, `DispelWorth.h` | NOT IMPLEMENTED |
| Mana management | EXISTING | mana tiers in `ApClassicHeal.h`, `RaidManaLedger.h` | NOT IMPLEMENTED |
| Healing cooldowns | EXISTING (where Classic has them, e.g. Nature's Swiftness, Inner Focus) | healer APLs | NOT IMPLEMENTED |

## DPS

| Feature | Behaviour | Where | Self control |
| --- | --- | --- | --- |
| Rotation | EXISTING | DPS APLs | PARTIALLY IMPLEMENTED (`combat`) |
| DoT management | EXISTING | DoT rules in Warlock / Priest / Druid APLs | NOT IMPLEMENTED |
| Pet damage | EXISTING | pet attack intents | NOT IMPLEMENTED |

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
| Structured replies for a future add-on | EXISTING protocol (PBC, verb `SELF`) | `AddonControl.cpp` | PARTIALLY IMPLEMENTED (`SELF|set|<mask>` on old branch) |

## Blocked or limited

| Item | Status | Reason |
| --- | --- | --- |
| Visual-only boss mechanics | BLOCKED | the server does not see client visuals; only auras, dynamic objects, area triggers, casts and scripted data |
| Reliable facing of a real client | to verify | server orientation can be overridden by the client; needs in-game test before it can be marked IMPLEMENTED |
| Incoming-damage prediction beyond melee swings / scripted data | BLOCKED | not tracked server-side |
