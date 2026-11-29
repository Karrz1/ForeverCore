/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Self-control (Bot/SelfControl.h, Session/SelfBotController.h): the feature manager, the `.playerbot self` command words and the
// pure gates. What needs a live player (attach, hand-back of the keys) is in docs/selfbot/SELF_CONTROL_TESTING.md as in-game checks.

#include "tc_catch2.h"

#include "../../src/modules/PlayerbotV2/Bot/SelfControl.h"
#include "../../src/modules/PlayerbotV2/Session/SelfBotController.h"

#include <filesystem>
#include <fstream>
#include <vector>
#include <set>
#include <sstream>
#include <string>

using namespace Playerbot::SelfControl;

namespace
{
std::string ReadSourceFile(std::filesystem::path const& p)
{
    std::ifstream in(p, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    std::erase(s, '\r');   // the checkout may have CRLF line ends
    return s;
}

// Every "idle:<name>" after `lead` (which ends just before the name's "idle:" part is taken with it), std::regex is far too slow on
// the 23,000-line State_Idle.cpp.
std::vector<std::string> IdleNamesAfter(std::string const& text, std::string const& lead)
{
    std::vector<std::string> out;
    size_t const skip = lead.size() - 5;   // keep "idle:"
    for (size_t pos = text.find(lead); pos != std::string::npos; pos = text.find(lead, pos + 1))
    {
        size_t const a = pos + skip;
        size_t b = a + 5;
        while (b < text.size() && ((text[b] >= 'a' && text[b] <= 'z') || (text[b] >= '0' && text[b] <= '9') || text[b] == '_'))
            ++b;
        out.push_back(text.substr(a, b - a));
    }
    return out;
}

std::filesystem::path ModuleDir() { return std::filesystem::path(TC_SOURCE_DIR) / "src/modules/PlayerbotV2"; }
}

// ---- Feature manager ----

TEST_CASE("SelfControl: every feature is on by default", "[SelfControl]")
{
    Prefs& p = Prefs::Instance();
    p.Reset(900001);
    CHECK(p.Get(900001) == kAll);
    for (FeatureName const& f : kFeatures)
        CHECK(Allows(p.Get(900001), f.bit));
}

TEST_CASE("SelfControl: the feature bits are fixed (the add-on sends them as a number)", "[SelfControl]")
{
    CHECK(Mask(Combat) == 1u);
    CHECK(Mask(Heal)   == 2u);
    CHECK(Mask(Pull)   == 4u);
    CHECK(Mask(Move)   == 8u);
    CHECK(Mask(Npc)    == 16u);
    CHECK(Mask(Loot)   == 32u);
    CHECK(kAll == 63u);
}

TEST_CASE("SelfControl: each feature switches on and off alone", "[SelfControl]")
{
    for (FeatureName const& f : kFeatures)
    {
        Command off;
        off.verb = Verb::Set;
        off.off = f.bit;
        Mask const m = Apply(off, kAll);
        CHECK_FALSE(Allows(m, f.bit));
        CHECK(m == (kAll & ~Mask(f.bit)));   // nothing else changed

        Command on;
        on.verb = Verb::Set;
        on.on = f.bit;
        CHECK(Apply(on, m) == kAll);
    }
}

TEST_CASE("SelfControl: movement off keeps combat, heal off keeps combat, loot off keeps the rest", "[SelfControl]")
{
    Mask const no_move = Apply(Parse("move off"), kAll);
    CHECK(Allows(no_move, Combat));
    CHECK(Allows(no_move, Heal));
    CHECK(Allows(no_move, Pull));
    CHECK_FALSE(Allows(no_move, Move));

    Mask const no_heal = Apply(Parse("heal off"), kAll);
    CHECK(Allows(no_heal, Combat));
    CHECK_FALSE(Allows(no_heal, Heal));

    Mask const no_combat = Apply(Parse("combat off"), kAll);
    CHECK(Allows(no_combat, Heal));
    CHECK(Allows(no_combat, Move));
}

TEST_CASE("SelfControl: combinations of features", "[SelfControl]")
{
    // A healer the player steers: heals, no walking, no pulling, no damage.
    Mask const m = Apply(Parse("only heal loot"), kAll);
    CHECK(m == Mask(Heal | Loot));
    // Then he lets it fight too.
    CHECK(Apply(Parse("combat on"), m) == Mask(Heal | Loot | Combat));
    // Several pairs in one command; the last word for a feature wins.
    CHECK(Apply(Parse("set move off loot off move on"), kAll) == Mask(kAll & ~Mask(Loot)));
}

TEST_CASE("SelfControl: the per-character choice is kept, others are untouched", "[SelfControl]")
{
    Prefs& p = Prefs::Instance();
    p.Set(900002, Combat | Heal);
    p.Reset(900003);
    CHECK(p.Get(900002) == Mask(Combat | Heal));
    CHECK(p.Get(900003) == kAll);
    p.Set(900002, kAll);
    CHECK(p.Get(900002) == kAll);
    p.Set(900002, Mask(0xFFFFFFFFu));   // bits of features that do not exist are dropped
    CHECK(p.Get(900002) == kAll);
    p.Set(900002, Move);
    p.Reset(900002);
    CHECK(p.Get(900002) == kAll);
}

TEST_CASE("SelfControl: names, aliases and the status text", "[SelfControl]")
{
    CHECK(ParseFeature("movement") == Mask(Move));
    CHECK(ParseFeature("heal") == Mask(Heal));
    CHECK(ParseFeature("looting") == Mask(Loot));
    CHECK(ParseFeature("all") == kAll);
    CHECK(ParseFeature("tank") == 0u);   // a role, not a feature
    CHECK(ParseFeature("") == 0u);
    for (FeatureName const& f : kFeatures)
        CHECK(ParseFeature(f.name) == Mask(f.bit));
    CHECK(Describe(kAll) == "combat=on heal=on pull=on move=on npc=on loot=on");
    CHECK(Describe(Combat) == "combat=on heal=off pull=off move=off npc=off loot=off");
}

TEST_CASE("SelfControl: a pull without combat is reported", "[SelfControl]")
{
    CHECK(Warnings(kAll).empty());
    CHECK(Warnings(Mask(Pull | Heal)).size() == 1);
    CHECK(Warnings(Mask(Heal)).empty());
}

// ---- Command words ----

TEST_CASE("SelfControl: command words", "[SelfControl]")
{
    CHECK(Parse("").verb == Verb::Status);
    CHECK(Parse("status").verb == Verb::Status);
    CHECK(Parse("STATUS").verb == Verb::Status);
    CHECK(Parse("help").verb == Verb::Help);
    CHECK(Parse("reset").verb == Verb::Reset);
    CHECK(Parse("off").verb == Verb::Off);
    CHECK(Parse("on").verb == Verb::On);
    CHECK(Parse("on").on == 0u);
    CHECK(Parse("on heal, move").on == Mask(Heal | Move));
    CHECK(Parse("only combat").verb == Verb::Only);
    CHECK(Parse("set loot off").verb == Verb::Set);
    CHECK(Parse("set loot off").off == Mask(Loot));
    CHECK(Parse("loot off").verb == Verb::Set);               // short form
    CHECK(Parse("  Movement   ON ").on == Mask(Move));
}

TEST_CASE("SelfControl: bad command words are refused with a reason", "[SelfControl]")
{
    for (char const* bad : { "dance", "set", "set loot", "set loot maybe", "set flying on", "only", "only flying",
                             "on flying", "off now", "loot", "help me", "reset all", "status combat" })
    {
        Command const c = Parse(bad);
        INFO(bad);
        CHECK(c.verb == Verb::Invalid);
        CHECK_FALSE(c.error.empty());
    }
}

TEST_CASE("SelfControl: what a command leaves", "[SelfControl]")
{
    Mask const some = Mask(Heal | Move);
    CHECK(Apply(Parse("status"), some) == some);
    CHECK(Apply(Parse("off"), some) == some);          // off keeps the choice for the next on
    CHECK(Apply(Parse("on"), some) == some);           // on without features: the last choice
    CHECK(Apply(Parse("on combat"), some) == Mask(Combat));
    CHECK(Apply(Parse("reset"), some) == kAll);
    CHECK(Apply(Parse("set all off"), kAll) == 0u);
    CHECK(Apply(Parse("set all on"), 0u) == kAll);
}

// ---- Gates ----

TEST_CASE("SelfControl: what a cast needs", "[SelfControl]")
{
    SpellFacts f;
    CHECK(SpellNeed(f) == 0u);   // unknown spell: not gated

    f.known = true;
    f.positive = true;
    f.heals = true;
    f.has_target = true;
    CHECK(SpellNeed(f) == Mask(Heal));          // a heal on anyone
    f.on_self = true;
    CHECK(SpellNeed(f) == Mask(Heal));          // also on itself

    SpellFacts buff;
    buff.known = buff.positive = buff.has_target = true;
    CHECK(SpellNeed(buff) == Mask(Heal));       // a buff on another
    buff.on_self = true;
    CHECK(SpellNeed(buff) == 0u);               // a form, stance or self buff is the bot's own play
    SpellFacts nobody;
    nobody.known = nobody.positive = true;
    CHECK(SpellNeed(nobody) == 0u);             // no target: on itself

    SpellFacts harm;
    harm.known = harm.has_target = true;
    CHECK(SpellNeed(harm) == Mask(Combat));
    harm.starts_fight = true;
    CHECK(SpellNeed(harm) == Mask(Combat | Pull));
    harm.on_self = true;
    CHECK(SpellNeed(harm) == 0u);               // Life Tap, Bloodrage
}

TEST_CASE("SelfControl: what an intent needs", "[SelfControl]")
{
    CHECK(IntentNeed(IntentKind::Move, false) == Mask(Move));
    CHECK(IntentNeed(IntentKind::Travel, false) == Mask(Move | Npc));
    CHECK(IntentNeed(IntentKind::Npc, false) == Mask(Npc));
    CHECK(IntentNeed(IntentKind::Loot, false) == Mask(Loot));
    CHECK(IntentNeed(IntentKind::Attack, false) == Mask(Combat));
    CHECK(IntentNeed(IntentKind::Attack, true) == Mask(Combat | Pull));
    CHECK(IntentNeed(IntentKind::Other, true) == 0u);

    // Pull off: an attack on a mob that already fights goes on, a new pull does not.
    Mask const no_pull = kAll & ~Mask(Pull);
    CHECK(Allows(no_pull, IntentNeed(IntentKind::Attack, false)));
    CHECK_FALSE(Allows(no_pull, IntentNeed(IntentKind::Attack, true)));
    // Every other bot has everything.
    CHECK(Allows(kAll, IntentNeed(IntentKind::Travel, false)));
}

TEST_CASE("SelfControl: idle rules and their features", "[SelfControl]")
{
    CHECK(IdleRuleSelfFeatures("idle:vendor_visit") == Mask(Npc | Move));
    CHECK(IdleRuleSelfFeatures("idle:loot_corpse") == Mask(Loot));
    CHECK(IdleRuleSelfFeatures("idle:kind_heal") == Mask(Heal));
    CHECK(IdleRuleSelfFeatures("idle:grind_roam") == Mask(Pull));
    CHECK(IdleRuleSelfFeatures("idle:wander") == Mask(Move));
    CHECK(IdleRuleSelfFeatures("idle:quest_kill") == Mask(Npc));
    CHECK(IdleRuleSelfFeatures("idle:travel_plan_walk") == Mask(Move));
    // Survival and rest run whatever the player switched off.
    CHECK(IdleRuleSelfFeatures("idle:ooc_eat_food") == 0u);
    CHECK(IdleRuleSelfFeatures("idle:flee_hazard") == 0u);
    CHECK(IdleRuleSelfFeatures("idle:surface_to_breathe") == 0u);
}

TEST_CASE("SelfControl: every idle rule prefix still names a rule in the source", "[SelfControl]")
{
    // An upstream rename would silently ungate a rule. Collect the rule names the module uses and the prefixes the map tests.
    std::set<std::string> names;
    for (auto const& e : std::filesystem::recursive_directory_iterator(ModuleDir() / "Bot"))
    {
        if (!e.is_regular_file() || e.path().filename() == "SelfControl.h") continue;
        std::string const ext = e.path().extension().string();
        if (ext != ".cpp" && ext != ".h") continue;
        std::string const text = ReadSourceFile(e.path());
        for (std::string const& n : IdleNamesAfter(text, "\"idle:"))
            names.insert(n);
    }
    REQUIRE(names.size() > 100);

    std::string const header = ReadSourceFile(ModuleDir() / "Bot/SelfControl.h");
    std::string const body = header.substr(header.find("Mask IdleRuleSelfFeatures"));
    size_t prefixes = 0;
    for (std::string const& p : IdleNamesAfter(body, "starts(\"idle:"))
    {
        ++prefixes;
        bool found = false;
        for (std::string const& n : names)
            if (n.starts_with(p)) { found = true; break; }
        INFO(p);
        CHECK(found);
    }
    CHECK(prefixes > 50);
}

// ---- Controller (pure parts) ----

TEST_CASE("SelfControl: who holds the movement keys", "[SelfControl]")
{
    // `.playerbot self on`: the client always keeps them.
    CHECK(ClientKeepsKeys(KeyPolicy::KeepKeys, kAll));
    CHECK(ClientKeepsKeys(KeyPolicy::KeepKeys, 0u));
    // The add-on's toggle: the server takes them only while the bot may move.
    CHECK_FALSE(ClientKeepsKeys(KeyPolicy::LockWhileMoving, kAll));
    CHECK(ClientKeepsKeys(KeyPolicy::LockWhileMoving, kAll & ~Mask(Move)));
}

TEST_CASE("SelfControl: the status line shows the real state", "[SelfControl]")
{
    SelfStatus st;
    CHECK(StatusLine(st) == "attached=0 marked=0 keys=client features=63 combat=on heal=on pull=on move=on npc=on loot=on");
    st.attached = true;
    st.marked = true;
    st.client_keys = false;
    st.features = Mask(Combat | Move);
    CHECK(StatusLine(st) == "attached=1 marked=1 keys=server features=9 combat=on heal=off pull=off move=on npc=off loot=off");
}

TEST_CASE("SelfControl: on and off share one controller", "[SelfControl]")
{
    // Both ways in (chat command and add-on) call the controller; neither keeps its own copy of the attach / detach steps.
    std::string const cmd = ReadSourceFile(ModuleDir() / "Commands/cs_playerbot_v2.cpp");
    std::string const addon = ReadSourceFile(ModuleDir() / "Session/AddonControl.cpp");
    // The body runs from its head to the closing brace at its own indent (a member of the command class: 4 spaces).
    auto const body_of = [](std::string const& text, std::string const& head, std::string const& close)
    {
        size_t const a = text.find(head);
        REQUIRE(a != std::string::npos);
        size_t const b = text.find(close, a);
        REQUIRE(b != std::string::npos);
        return text.substr(a, b - a);
    };
    std::string const self_cmd = body_of(cmd, "static bool HandleSelf(", "\n    }\n");
    std::string const self_addon = body_of(addon, "void HandleSelfToggle(", "\n}\n");
    for (std::string const* body : { &self_cmd, &self_addon })
    {
        CHECK(body->find("Activate(me") != std::string::npos);
        CHECK(body->find("Deactivate(me") != std::string::npos);
        CHECK(body->find("register_bot") == std::string::npos);
        CHECK(body->find("unregister_bot") == std::string::npos);
    }
}
