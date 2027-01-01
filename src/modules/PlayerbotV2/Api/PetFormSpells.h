// SPDX-License-Identifier: GPL-2.0-or-later
// PetFormSpells - pure planner for a hunter pet's spell rows when its beast form changes.
// Family passives are rebuilt from the creature template on load and never stored in the database. The rows here are the
// persistent pet_spell rows: the old identity's innate and level-up spells leave, the new identity's join, and every
// trained ability (cost > 0 and taught by a pet trainer) keeps its rank and autocast state. New spells get the same
// default active state Pet::addSpell uses for ACT_DECIDE. An id the new form also brings is not stripped, so a
// same-family convert keeps its carried autocast state. A higher rank in the same chain replaces a lower one and
// keeps the chain's active state, as Pet::addSpell does for a rank upgrade. If newly added ranks push the training point
// use over the pet's budget, the most expensive newly added row (highest spell id on a tie) is left out; a carried row
// restored in its place is kept. Tested in tests/game/ClassicPetFormSpells.cpp.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace Playerbot::PetForm {

struct Spell
{
    std::uint32_t id = 0;
    std::uint8_t active = 0;             // carried: current autocast/passive state, added: desired state
    std::uint32_t cost = 0;              // training point cost, 0 = free
    bool trainer_taught = false;         // taught by a pet trainer spell
    std::uint32_t chain_first = 0;       // first spell in the rank chain, 0 = itself
    std::uint32_t chain_rank = 0;        // 0-based position in the chain
};

struct PlannedSpell
{
    std::uint32_t id = 0;
    std::uint8_t active = 0;
};

struct PlanResult
{
    std::vector<PlannedSpell> spells;
    std::vector<std::uint32_t> stripped;
    std::vector<std::uint32_t> budget_dropped;
};

inline PlanResult PlanPetFormSpells(std::vector<Spell> const& carried,
                                    std::vector<std::uint32_t> const& strip_ids,
                                    std::vector<Spell> const& added,
                                    std::uint32_t pet_level,
                                    std::uint32_t loyalty_level)
{
    struct Row
    {
        Spell spell;
        bool is_new = false;
        std::optional<Spell> fallback;   // carried row replaced by a higher added rank
    };
    std::map<std::uint32_t, Row> chains;
    auto key_of = [](Spell const& s) { return s.chain_first ? s.chain_first : s.id; };
    auto in_strip = [&strip_ids](std::uint32_t id)
    {
        return std::find(strip_ids.begin(), strip_ids.end(), id) != strip_ids.end();
    };

    PlanResult out;
    for (Spell const& s : carried)
    {
        bool const trained = s.cost > 0 && s.trainer_taught;
        // An id the new form also brings (same-family convert) stays as carried: its autocast state is kept.
        bool const shared = std::any_of(added.begin(), added.end(), [&s](Spell const& a) { return a.id == s.id; });
        if (in_strip(s.id) && !trained && !shared)
        {
            out.stripped.push_back(s.id);
            continue;
        }
        std::uint32_t const key = key_of(s);
        auto it = chains.find(key);
        if (it == chains.end())
            chains.emplace(key, Row{ s, false, std::nullopt });
        else if (s.chain_rank > it->second.spell.chain_rank)
            it->second = Row{ s, false, std::nullopt };
    }

    for (Spell const& s : added)
    {
        std::uint32_t const key = key_of(s);
        auto it = chains.find(key);
        if (it == chains.end())
        {
            chains.emplace(key, Row{ s, true, std::nullopt });
            continue;
        }
        if (s.chain_rank <= it->second.spell.chain_rank)
            continue;
        Spell ns = s;
        ns.active = it->second.spell.active;   // a rank upgrade keeps the chain's autocast setting
        std::optional<Spell> fallback;
        if (!it->second.is_new)
            fallback = it->second.spell;
        else if (it->second.fallback)
            fallback = it->second.fallback;
        it->second = Row{ ns, true, fallback };
    }

    std::uint32_t const total = pet_level * (loyalty_level > 1 ? loyalty_level - 1 : 0);
    auto used_now = [&chains]()
    {
        std::uint32_t used = 0;
        for (auto const& [key, row] : chains)
            used += row.spell.cost;
        return used;
    };
    while (used_now() > total)
    {
        auto best = chains.end();
        for (auto it = chains.begin(); it != chains.end(); ++it)
        {
            Row const& r = it->second;
            if (!r.is_new || r.spell.cost == 0)
                continue;
            if (best == chains.end() || r.spell.cost > best->second.spell.cost ||
                (r.spell.cost == best->second.spell.cost && r.spell.id > best->second.spell.id))
                best = it;
        }
        if (best == chains.end())
            break;
        out.budget_dropped.push_back(best->second.spell.id);
        if (best->second.fallback)
        {
            Spell back = *best->second.fallback;
            best->second = Row{ back, false, std::nullopt };
        }
        else
            chains.erase(best);
    }

    for (auto const& [key, row] : chains)
        out.spells.push_back(PlannedSpell{ row.spell.id, row.spell.active });
    std::sort(out.spells.begin(), out.spells.end(), [](PlannedSpell const& a, PlannedSpell const& b) { return a.id < b.id; });
    return out;
}

} // namespace Playerbot::PetForm
