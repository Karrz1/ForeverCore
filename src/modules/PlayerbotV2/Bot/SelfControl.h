// SelfControl - which parts of a self bot's play the bot logic may take over, and the `.playerbot self` command words.
//
// `.playerbot self on` hands a player's own character to the bot logic. With the features below the player keeps some of it for
// himself: the bot can heal while he moves and fights, or fight and heal while he steers, or pull as a tank while he picks the
// targets. A feature that is off is gated at few, central places, so the bot does not try again and again what it may not do:
//   - at the decision: BotAI::owner_stance() / holding_position() read the features (Combat off = the panel's full Passive, Pull off =
//     Defensive, Move off = Stay), and IdleRuleRegistry::tick skips the rules of a feature that is off (IdleRuleSelfFeatures);
//   - at the emit: BotIntentEmitter::emit drops an intent of a feature that is off (IntentNeed / SpellNeed), as it drops any refused
//     emit, so a rotation falls through to its next rule (a healer with Heal off goes on to its damage spells).
//
// Only self bots carry a mask other than kAll: every other bot keeps kAll and runs exactly as before.
// The mask is kept per character for the server's run (Prefs), so `off` then `on` keeps the player's choice; a restart resets it.
//
// Everything in this header is pure (no game objects, no SpellMgr) and tested in tests/game/ClassicSelfControl.cpp. The parts that
// touch the player and the services live in SelfControlController.h/.cpp.
//
// The bit of a feature never changes and a removed feature's bit is never reused: the add-on sends and receives the mask as a
// decimal number (SELF|set|<mask>, SELF_RESP features=<mask>).

#pragma once

#include "BotTypes.h"
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Playerbot::SelfControl {

using Mask = uint32_t;

enum Feature : Mask
{
    Combat = 1u << 0,   // damage rotation: auto attack, harmful spells, the pet's attack
    Heal   = 1u << 1,   // heals on anyone, and buffs, dispels and other friendly spells on others
    Pull   = 1u << 2,   // starting a fight: attacking a mob that is not in combat while the bot is not either (tank pull, grind)
    Move   = 1u << 3,   // walking, following, jumping, mounting, flight paths, hearthstone and the bot's unstuck teleports
    Npc    = 1u << 4,   // talking to NPCs and using objects: quests, vendors, trainers, bank, mail, auction house, flight masters
    Loot   = 1u << 5,   // looting corpses and rolling on drops
};

// Every feature that exists. A bit that is not in here is cleared wherever a mask comes in (command, add-on, profile).
constexpr Mask kAll = Combat | Heal | Pull | Move | Npc | Loot;

struct FeatureName { Feature bit; char const* name; char const* label; };
inline constexpr FeatureName kFeatures[] = {
    { Combat, "combat", "combat rotation" },
    { Heal,   "heal",   "heals and buffs" },
    { Pull,   "pull",   "pulling"         },
    { Move,   "move",   "movement"        },
    { Npc,    "npc",    "NPCs and quests" },
    { Loot,   "loot",   "looting"         },
};

inline char const* NameOf(Feature f)
{
    for (FeatureName const& n : kFeatures)
        if (n.bit == f) return n.name;
    return "?";
}

// A feature by its name or a common alias, lower case; 0 = unknown. "all" gives every feature.
inline Mask ParseFeature(std::string_view w)
{
    if (w == "all")                                                     return kAll;
    if (w == "combat" || w == "fight" || w == "dps" || w == "rotation") return Combat;
    if (w == "heal" || w == "heals" || w == "healing" || w == "support" || w == "buff" || w == "buffs") return Heal;
    if (w == "pull" || w == "pulling")                                  return Pull;
    if (w == "move" || w == "movement" || w == "walk" || w == "follow") return Move;
    if (w == "npc" || w == "npcs" || w == "quest" || w == "quests" || w == "interact") return Npc;
    if (w == "loot" || w == "looting")                                  return Loot;
    return 0;
}

// Only bits of features that exist.
constexpr Mask Sanitize(Mask m) { return m & kAll; }

// "combat=on heal=off ..." for the status line and the add-on.
inline std::string Describe(Mask mask)
{
    std::string out;
    for (FeatureName const& f : kFeatures)
    {
        if (!out.empty()) out += ' ';
        out += f.name;
        out += (mask & f.bit) ? "=on" : "=off";
    }
    return out;
}

// The features a mask turns off that the player may want to know about: a feature that is on but can do nothing without another.
// Pull without Combat: starting a fight is an attack, which Combat off forbids, so the bot pulls nothing.
inline std::vector<std::string> Warnings(Mask mask)
{
    std::vector<std::string> w;
    if ((mask & Pull) && !(mask & Combat))
        w.emplace_back("pull is on but combat is off: the bot starts no fight");
    return w;
}

// ---- The player's choice per character, kept across `off` / `on` (and relogs) until the server restarts ----
class Prefs
{
public:
    static Prefs& Instance() { static Prefs p; return p; }

    Mask Get(BotId id) const
    {
        std::lock_guard lk(mtx_);
        auto it = masks_.find(id);
        return it == masks_.end() ? kAll : it->second;
    }
    void Set(BotId id, Mask mask)
    {
        mask = Sanitize(mask);
        std::lock_guard lk(mtx_);
        if (mask == kAll) masks_.erase(id);
        else masks_[id] = mask;
    }
    void Reset(BotId id)
    {
        std::lock_guard lk(mtx_);
        masks_.erase(id);
    }

private:
    mutable std::mutex mtx_;
    std::unordered_map<BotId, Mask> masks_;
};

// ---- What a cast needs (BotIntentEmitter::self_spell_need fills the facts from SpellInfo and the snapshot) ----
struct SpellFacts
{
    bool known        = false;   // the spell exists (no SpellInfo: nothing is gated)
    bool positive     = false;   // SpellInfo::IsPositive
    bool heals        = false;   // a heal effect or a periodic heal aura
    bool on_self      = false;   // aimed at the bot itself or its own pet
    bool has_target   = false;   // a unit target is named
    bool pet_cast     = false;   // the pet casts it
    bool starts_fight = false;   // neither the bot nor the target is in combat yet (BotIntentEmitter::starts_fight)
};

// Combat for a harmful spell (plus Pull when it would start a fight), Heal for a heal on anyone or a friendly spell on another
// unit, nothing for a friendly spell on the bot itself or its pet (forms, stances, self buffs) or an unknown spell.
inline Mask SpellNeed(SpellFacts const& f)
{
    if (!f.known)
        return 0;
    if (f.positive)
    {
        if (f.heals)
            return Heal;
        // A buff, dispel or resurrection on someone else is support too; one on the bot or its pet is part of its own play.
        return f.has_target && !f.on_self && !f.pet_cast ? Mask(Heal) : Mask(0);
    }
    if (f.on_self)
        return 0;   // Life Tap, Dark Pact, Bloodrage: a harmful spell on itself or its own pet hurts no mob
    return Mask(Combat | (f.starts_fight ? Pull : 0));
}

// The intent families BotIntentEmitter::self_denied sorts every intent kind into.
enum class IntentKind : uint8_t { Other, Move, Travel, Npc, Loot, Attack, Spell };

// What an intent of that family needs; attacks and spells add Pull when they start a fight, spells come from SpellNeed.
inline Mask IntentNeed(IntentKind k, bool starts_fight)
{
    switch (k)
    {
        case IntentKind::Move:   return Move;
        case IntentKind::Travel: return Mask(Move | Npc);   // flight master: walks there and talks to him
        case IntentKind::Npc:    return Npc;
        case IntentKind::Loot:   return Loot;
        case IntentKind::Attack: return Mask(Combat | (starts_fight ? Pull : 0));
        default:                 return 0;
    }
}

// Is an intent that needs `need` allowed under `have`?
constexpr bool Allows(Mask have, Mask need) { return (have & need) == need; }

// ---- The `.playerbot self` command words (pure parse; the handler in cs_playerbot_v2.cpp carries it out) ----
enum class Verb : uint8_t { Status, On, Off, Help, Reset, Set, Only, Invalid };

struct Command
{
    Verb        verb = Verb::Invalid;
    Mask        on   = 0;          // Set: features to turn on; On/Only: the features named (0 = none named)
    Mask        off  = 0;          // Set: features to turn off
    std::string error;             // Invalid: what is wrong, for the reply
};

// Lower-case words, split at space, comma and tab.
inline std::vector<std::string> SplitWords(std::string_view arg)
{
    std::vector<std::string> words;
    std::string w;
    for (char c : arg)
    {
        if (c == ' ' || c == ',' || c == '\t')
        {
            if (!w.empty()) words.push_back(std::move(w));
            w.clear();
        }
        else
            w += (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
    }
    if (!w.empty()) words.push_back(std::move(w));
    return words;
}

// Forms understood:
//   (empty) | status            help                reset
//   on [<feature> ...]          off
//   set <feature> on|off [<feature> on|off ...]
//   only <feature> [<feature> ...]
//   <feature> on|off [<feature> on|off ...]    (the short form of set: `.playerbot self loot off`)
inline Command Parse(std::string_view arg)
{
    std::vector<std::string> const words = SplitWords(arg);
    Command c;
    auto const fail = [&c](std::string msg) { c.verb = Verb::Invalid; c.error = std::move(msg); return c; };
    auto const features_from = [&](size_t from, Mask& out) -> bool
    {
        out = 0;
        for (size_t i = from; i < words.size(); ++i)
        {
            Mask const f = ParseFeature(words[i]);
            if (!f) { c.error = "unknown feature '" + words[i] + "'"; return false; }
            out |= f;
        }
        return true;
    };
    auto const pairs_from = [&](size_t from) -> bool
    {
        if (words.size() <= from || (words.size() - from) % 2 != 0)
        { c.error = "expected <feature> on|off"; return false; }
        for (size_t i = from; i + 1 < words.size(); i += 2)
        {
            Mask const f = ParseFeature(words[i]);
            std::string const& v = words[i + 1];
            if (!f) { c.error = "unknown feature '" + words[i] + "'"; return false; }
            if (v == "on")       { c.on |= f; c.off &= ~f; }
            else if (v == "off") { c.off |= f; c.on &= ~f; }
            else { c.error = "'" + v + "' is not on or off"; return false; }
        }
        return true;
    };

    if (words.empty() || (words[0] == "status" && words.size() == 1)) { c.verb = Verb::Status; return c; }
    std::string const& w0 = words[0];
    if (w0 == "help" && words.size() == 1)  { c.verb = Verb::Help;  return c; }
    if (w0 == "reset" && words.size() == 1) { c.verb = Verb::Reset; return c; }
    if (w0 == "off" && words.size() == 1)   { c.verb = Verb::Off;   return c; }
    if (w0 == "on")
    {
        if (!features_from(1, c.on)) return fail(c.error);
        c.verb = Verb::On;
        return c;
    }
    if (w0 == "only")
    {
        if (words.size() < 2) return fail("expected at least one feature");
        if (!features_from(1, c.on)) return fail(c.error);
        c.verb = Verb::Only;
        return c;
    }
    if (w0 == "set")
    {
        if (!pairs_from(1)) return fail(c.error);
        c.verb = Verb::Set;
        return c;
    }
    if (ParseFeature(w0))
    {
        if (!pairs_from(0)) return fail(c.error);
        c.verb = Verb::Set;
        return c;
    }
    return fail("unknown command '" + w0 + "'");
}

// The new mask a Set / Only / On command leaves; Reset gives kAll, the others keep `current`.
inline Mask Apply(Command const& c, Mask current)
{
    switch (c.verb)
    {
        case Verb::Set:   return Sanitize((current | c.on) & ~c.off);
        case Verb::Only:  return Sanitize(c.on);
        case Verb::On:    return c.on ? Sanitize(c.on) : current;
        case Verb::Reset: return kAll;
        default:          return current;
    }
}

// ---- Idle rules: the features a rule needs, by its name ----
// IdleRuleRegistry::tick skips the rule while one of them is off. 0 = the rule runs whatever the mask (survival, rest, group invites,
// upkeep the bot does where it stands).
inline Mask IdleRuleSelfFeatures(std::string_view name)
{
    auto const starts = [&name](std::string_view p) { return name.starts_with(p); };
    Mask need = 0;
    // Talking to an NPC or using an object.
    if (starts("idle:vendor_visit") || starts("idle:legacy_vendor_dispatch") || starts("idle:critical_repair") ||
        starts("idle:walk_to_known_vendor") || starts("idle:walk_vendor_") || starts("idle:trainer") ||
        starts("idle:quest_accept") || starts("idle:quest_auto_accept") || starts("idle:quest_turnin") ||
        starts("idle:walk_to_quest_ender") || starts("idle:wq_") || starts("idle:bank_") || starts("idle:guild_bank_") ||
        starts("idle:mail") || starts("idle:walk_to_known_mailbox") || starts("idle:walk_mailbox_") || starts("idle:ah_") ||
        starts("idle:rpg_ah_trip") || starts("idle:rpg_talk") || starts("idle:homebind") || starts("idle:walk_to_innkeeper") ||
        starts("idle:walk_innkeeper_") || starts("idle:taxi_discover") || starts("idle:look_at_npc") || starts("idle:capital_bag_run") ||
        starts("idle:town_errand") || starts("idle:loot_chest") || starts("idle:craft_order_") || starts("idle:pet_swap_from_stable") ||
        // 0.1.40: questing, shopping and the trips to an NPC (each one ends at an NPC or a quest object)
        starts("idle:quest_") || starts("idle:companion_quest_") || starts("idle:resolve_junk_quests") || starts("idle:buy_") ||
        starts("idle:repair") || starts("idle:proactive_repair_route") || starts("idle:dungeon_self_repair") ||
        starts("idle:vendor_sell_trash") || starts("idle:travel_to_vendor") || starts("idle:travel_to_trainer") ||
        starts("idle:learn_recipe") || starts("idle:fly_to_taxi") || starts("idle:taxi_flight") || starts("idle:wait_for_flightmaster"))
        need |= Npc;
    // Looting and skinning.
    if (starts("idle:loot_") || starts("idle:skin_corpse"))
        need |= Loot;
    // Healing, buffing and resurrecting others out of combat.
    if (starts("idle:kind_heal") || starts("idle:kind_buff") || starts("idle:kind_rez"))
        need |= Heal;
    // Seeking out a fight.
    if (starts("idle:grind_roam") || starts("idle:pursue_quest_pull_threat") || starts("idle:world_pvp_ambush") ||
        starts("idle:town_duel") || starts("idle:gate_duel") || starts("idle:gate_challenge") ||
        starts("idle:sight_pull") || starts("idle:tank_pull_next") || starts("idle:engage_nearby_mob"))
        need |= Pull;
    // Every rule that walks the bot somewhere. Most errands above walk too, so with Move off they stop as well.
    if (starts("idle:walk_") || starts("idle:wander") || starts("idle:pursue_quest_") || starts("idle:far_same_map_travel") ||
        starts("idle:rejoin_") || starts("idle:ride_with_owner") || starts("idle:transport_ride") || starts("idle:soak_") ||
        starts("idle:party_follow") || starts("idle:move_to_corpse") || starts("idle:rpg_") || starts("idle:town_linger") ||
        starts("idle:bag_hearth") || starts("idle:swim_stuck") || starts("idle:leave_") || starts("idle:water_escape") ||
        starts("idle:dungeon_quest_approach") || starts("idle:bg_jit_staging") || starts("idle:gathering") || starts("idle:gather") ||
        starts("idle:inn_rest") || starts("idle:vendor_visit") || starts("idle:quest_accept_approach") ||
        starts("idle:quest_auto_accept_approach") || starts("idle:critical_repair_approach") || starts("idle:critical_repair_walk") ||
        starts("idle:capital_bag_run") || starts("idle:town_errand") ||
        // 0.1.40: long trips (travel planner, mounts, hearth, portals, ships)
        starts("idle:travel_plan_") || starts("idle:travel_to_") || starts("idle:mount_for_travel") ||
        starts("idle:hearth_to_distant_goal") || starts("idle:alt_hearth_to_distant_goal") || starts("idle:use_portal") ||
        starts("idle:board_transport") || starts("idle:cast_self_teleport") || starts("idle:use_areatrigger_teleport") ||
        starts("idle:fly_to_taxi"))
        need |= Move;
    return need;
}

} // namespace Playerbot::SelfControl
