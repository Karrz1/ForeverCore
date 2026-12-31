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
#include "tc_catch2.h"

#include "../../src/modules/PlayerbotV2/Api/PetFormSpells.h"

using namespace Playerbot::PetForm;

namespace
{
Spell Make(std::uint32_t id, std::uint8_t active, std::uint32_t cost = 0, bool trainer = false,
           std::uint32_t first = 0, std::uint32_t rank = 0)
{
    Spell s;
    s.id = id;
    s.active = active;
    s.cost = cost;
    s.trainer_taught = trainer;
    s.chain_first = first ? first : id;
    s.chain_rank = rank;
    return s;
}

bool Has(std::vector<PlannedSpell> const& rows, std::uint32_t id, std::uint8_t* active_out = nullptr)
{
    for (PlannedSpell const& r : rows)
        if (r.id == id)
        {
            if (active_out)
                *active_out = r.active;
            return true;
        }
    return false;
}
}

TEST_CASE("PetForm: old identity strips and new identity joins while trained rows stay", "[petform]")
{
    std::vector<Spell> carried = {
        Make(100, 0x81, 0, false),           // old innate, strip
        Make(200, 0xC1, 5, true),            // trained, also in strip: keep
        Make(300, 0xC1, 5, true),            // trained, not in strip: keep
    };
    std::vector<Spell> added = {
        Make(400, 0x81, 0, false),
        Make(401, 0xC1, 0, false),
    };
    PlanResult r = PlanPetFormSpells(carried, { 100, 200 }, added, 60, 6);
    CHECK(Has(r.spells, 200));
    CHECK(Has(r.spells, 300));
    CHECK(Has(r.spells, 400));
    CHECK(Has(r.spells, 401));
    CHECK_FALSE(Has(r.spells, 100));
    CHECK(r.stripped == std::vector<std::uint32_t>{ 100 });
    CHECK(r.spells.size() == 4);
}

TEST_CASE("PetForm: higher rank replaces a lower one and inherits its active state", "[petform]")
{
    std::uint8_t active = 0;
    PlanResult r = PlanPetFormSpells({ Make(100, 0xC1, 0, false) }, {}, { Make(101, 0x81, 0, false, 100, 1) }, 60, 6);
    REQUIRE(r.spells.size() == 1);
    CHECK(Has(r.spells, 101, &active));
    CHECK(active == 0xC1);

    PlanResult keep = PlanPetFormSpells({ Make(101, 0x81, 0, false, 100, 1) }, {}, { Make(100, 0xC1, 0, false, 100, 0) }, 60, 6);
    REQUIRE(keep.spells.size() == 1);
    CHECK(Has(keep.spells, 101, &active));
    CHECK(active == 0x81);

    PlanResult both = PlanPetFormSpells({}, {}, { Make(100, 0x81, 0, false, 100, 0), Make(101, 0x81, 0, false, 100, 1) }, 60, 6);
    REQUIRE(both.spells.size() == 1);
    CHECK(Has(both.spells, 101, &active));
    CHECK(active == 0x81);
}

TEST_CASE("PetForm: training point budget drops the largest newly added row first", "[petform]")
{
    // level 10, Best Friend: 10 * 5 = 50 points
    std::vector<Spell> carried = { Make(100, 0xC1, 20, true) };
    std::vector<Spell> added = { Make(200, 0x81, 40), Make(201, 0x81, 30) };
    PlanResult r = PlanPetFormSpells(carried, {}, added, 10, 6);
    CHECK(Has(r.spells, 100));
    CHECK(Has(r.spells, 201));
    CHECK_FALSE(Has(r.spells, 200));
    CHECK(r.budget_dropped == std::vector<std::uint32_t>{ 200 });

    // Equal costs pick the highest spell id first: 10 + 40 + 40 = 90, budget 50 -> drop 201 only.
    std::vector<Spell> tied = { Make(200, 0x81, 40), Make(201, 0x81, 40) };
    PlanResult rt = PlanPetFormSpells({ Make(100, 0xC1, 10, true) }, {}, tied, 10, 6);
    CHECK(Has(rt.spells, 200));
    CHECK_FALSE(Has(rt.spells, 201));
    CHECK(rt.budget_dropped == std::vector<std::uint32_t>{ 201 });

    // A dropped added rank that replaced a carried trained rank restores the carried rank.
    // Level 10, Submissive: 10 * 2 = 20 points, enough for the carried rank (20) but not the added one (40).
    std::vector<Spell> upgrade = { Make(501, 0x81, 40, false, 500, 1) };
    PlanResult ru = PlanPetFormSpells({ Make(500, 0xC1, 20, true) }, {}, upgrade, 10, 3);
    std::uint8_t active = 0;
    REQUIRE(ru.spells.size() == 1);
    CHECK(Has(ru.spells, 500, &active));
    CHECK(active == 0xC1);
    CHECK(ru.budget_dropped == std::vector<std::uint32_t>{ 501 });
}

TEST_CASE("PetForm: a shared innate id in both strip and add keeps its carried autocast", "[petform]")
{
    std::uint8_t active = 0;
    // Same-family convert: the old and new forms list the same level-up/innate id 100, the owner had it on passive.
    PlanResult r = PlanPetFormSpells({ Make(100, 0x81, 0, false) }, { 100 }, { Make(100, 0xC1, 0, false) }, 60, 6);
    REQUIRE(r.spells.size() == 1);
    CHECK(Has(r.spells, 100, &active));
    CHECK(active == 0x81);
    CHECK(r.stripped.empty());

    // A shared id that is trained and stripped keeps its carried state too.
    PlanResult t = PlanPetFormSpells({ Make(200, 0xC1, 5, true) }, { 200 }, { Make(200, 0x81, 0, false) }, 60, 6);
    REQUIRE(t.spells.size() == 1);
    CHECK(Has(t.spells, 200, &active));
    CHECK(active == 0xC1);
}

TEST_CASE("PetForm: free and carried rows are never dropped for the budget", "[petform]")
{
    std::vector<Spell> carried = { Make(100, 0xC1, 100, true) };
    std::vector<Spell> added = { Make(200, 0x81, 0) };
    PlanResult r = PlanPetFormSpells(carried, {}, added, 10, 2);   // total 10, carried alone uses 100
    CHECK(Has(r.spells, 100));
    CHECK(Has(r.spells, 200));
    CHECK(r.budget_dropped.empty());
}

TEST_CASE("PetForm: converting A to B and back restores A's innate set with trained rows invariant", "[petform]")
{
    std::uint8_t active = 0;
    std::vector<Spell> a = { Make(100, 0x81, 0, false), Make(500, 0xC1, 10, true) };
    std::vector<Spell> b = { Make(200, 0xC1, 0, false) };

    PlanResult to_b = PlanPetFormSpells(a, { 100 }, b, 60, 6);
    REQUIRE(to_b.spells.size() == 2);
    CHECK(Has(to_b.spells, 200));
    CHECK(Has(to_b.spells, 500));

    std::vector<Spell> carried_b;
    for (PlannedSpell const& row : to_b.spells)
        carried_b.push_back(Make(row.id, row.active, row.id == 500 ? 10 : 0, row.id == 500));
    PlanResult to_a = PlanPetFormSpells(carried_b, { 200 }, { Make(100, 0x81, 0, false) }, 60, 6);
    REQUIRE(to_a.spells.size() == 2);
    CHECK(Has(to_a.spells, 100, &active));
    CHECK(active == 0x81);
    CHECK(Has(to_a.spells, 500, &active));
    CHECK(active == 0xC1);
    CHECK(to_a.stripped == std::vector<std::uint32_t>{ 200 });
}
