# Self-control features

State: Phase 2. Six features exist; each has its own bit and is switched alone. Bits never change and are never reused.

| Bit | Feature | While on, the bot … | While off | Gates |
| --- | --- | --- | --- | --- |
| 1 | `combat` | runs the damage rotation, auto attack, pet attack | attacks nothing, casts no harmful spell (heals and buffs go on) | stance → NoFight; emit: attack intents, harmful casts |
| 2 | `heal` | heals anyone, buffs / dispels / resurrects others | none of those; a healer's rotation goes on to its damage spells | emit: heal casts, friendly casts on others; idle `kind_heal/buff/rez` |
| 4 | `pull` | starts fights (attacks a mob not in combat while out of combat itself) | defends itself and the group only | stance → at least Passive; emit: fight-starting attacks / casts; idle grind, sight pull, duels |
| 8 | `move` | walks, follows, mounts, flies, hearths, unstuck teleports | never moves you; fights / heals where you stand | holding_position; emit: movement intents; idle walking / travel rules |
| 16 | `npc` | quests, vendors, repairs, trainers, bank, mail, auction house, flight masters, objects | talks to no NPC; those errands do not start | emit: NPC / quest / economy intents; idle errand and quest rules |
| 32 | `loot` | loots corpses, rolls on drops | leaves looting and rolls to you | emit: loot / roll intents; idle `loot_`, `skin_corpse` |

Defaults: all on. The choice is per character and kept until the server restarts (profiles: Phase 11).

What stays on whatever the features say: survival and rest rules (eating, drinking, fleeing hazards, surfacing to breathe), friendly
spells the bot casts on itself or its own pet (forms, stances, self buffs), group invites. These are part of keeping the
character alive or need no permission the player could withhold.

Independence: switching one feature never changes another's bit (tested). Effects can still combine: `pull` on with `combat`
off starts no fight, because a pull is an attack; the status reply warns about that combination.

Spell classification (`SelfControl::SpellNeed`, filled from `SpellInfo` in `BotIntentEmitter::self_spell_need`):

| Spell | Needs |
| --- | --- |
| positive with a heal effect or periodic heal aura | heal |
| positive on another unit (buff, dispel, resurrection) | heal |
| positive on itself / its pet, or without a target | — |
| harmful on itself / its pet (Life Tap, Bloodrage) | — |
| harmful on a mob | combat (+ pull when neither side is in combat yet) |
| unknown spell id | — |
