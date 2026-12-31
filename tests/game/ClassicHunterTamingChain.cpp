/*
 * Companion hunter Taming the Beast / Training the Beast chain table and step planner.
 */

#include "tc_catch2.h"

#include "../../src/modules/PlayerbotV2/Fleet/HunterTamingChain.h"

#include <array>
#include <cstdint>
#include <vector>

using namespace Playerbot::V2::Fleet;

namespace {

void CheckChain(uint32_t race, std::vector<uint32_t> const& expected)
{
    HunterTamingChainDef const* chain = ChainForRace(race);
    REQUIRE(chain != nullptr);
    REQUIRE(chain->count == expected.size());
    for (size_t i = 0; i < expected.size(); ++i)
        CHECK(chain->quests[i] == expected[i]);
}

std::array<int32_t, kHunterTamingMaxQuests> Statuses(std::initializer_list<int32_t> values)
{
    std::array<int32_t, kHunterTamingMaxQuests> out{};
    size_t i = 0;
    for (int32_t v : values)
    {
        if (i >= out.size())
            break;
        out[i++] = v;
    }
    return out;
}

} // namespace

TEST_CASE("Hunter taming: every hunter race selects its verified chain", "[hunter_taming]")
{
    // Race ids from RaceMask.h: Human 1, Orc 2, Dwarf 3, Night Elf 4, Tauren 6, Troll 8, Blood Elf 10, Draenei 11,
    // Skyborne Alliance 95, Skyborne Horde 96.
    CheckChain(6, { 6061, 6087, 6088, 6089 });
    CheckChain(2, { 6062, 6083, 6082, 6081 });
    CheckChain(8, { 6062, 6083, 6082, 6081 });
    CheckChain(4, { 6063, 6101, 6102, 6103 });
    CheckChain(3, { 6064, 6084, 6085, 6086 });
    CheckChain(1, { 94792, 94863, 94864, 94793 });
    CheckChain(95, { 94007, 94978, 94979, 94013, 94050 });
    CheckChain(96, { 94007, 94978, 94979, 94013, 94050 });
    CheckChain(10, { 9484, 9486, 9485, 9673 });
    CheckChain(11, { 9591, 9592, 9593, 9675 });

    CHECK(ChainForRace(2) == ChainForRace(8));       // Orc and Troll share the Durotar chain
    CHECK(ChainForRace(95) == ChainForRace(96));     // both Skyborne races share the Zephras chain
    CHECK(ChainForRace(5) == nullptr);               // Undead have no own chain
    CHECK(ChainForRace(7) == nullptr);               // Gnome has no own chain
    CHECK(ChainForRace(0) == nullptr);
}

TEST_CASE("Hunter taming: the all-race fallback and quest lookup cover all 37 quest ids", "[hunter_taming]")
{
    HunterTamingChainDef const* all = AllRaceTamingChain();
    REQUIRE(all != nullptr);
    CHECK(all->race == 0);
    REQUIRE(all->count == 4);
    CHECK(all->quests[0] == 25076);
    CHECK(all->quests[1] == 25077);
    CHECK(all->quests[2] == 25078);
    CHECK(all->quests[3] == 25083);
    CHECK(ChainForQuest(25076) == all);
    CHECK(ChainForQuest(25083) == all);

    std::vector<uint32_t> const all_ids = {
        6061, 6087, 6088, 6089,
        6062, 6083, 6082, 6081,
        6063, 6101, 6102, 6103,
        6064, 6084, 6085, 6086,
        94792, 94863, 94864, 94793,
        94007, 94978, 94979, 94013, 94050,
        9484, 9486, 9485, 9673,
        9591, 9592, 9593, 9675,
        25076, 25077, 25078, 25083,
    };
    CHECK(all_ids.size() == 37);
    for (uint32_t qid : all_ids)
    {
        CHECK(IsHunterTamingQuest(qid));
        HunterTamingChainDef const* chain = ChainForQuest(qid);
        REQUIRE(chain != nullptr);
        bool found = false;
        for (uint8_t i = 0; i < chain->count; ++i)
            if (chain->quests[i] == qid)
                found = true;
        CHECK(found);
    }
    CHECK_FALSE(IsHunterTamingQuest(0));
    CHECK_FALSE(IsHunterTamingQuest(6065));
    CHECK_FALSE(IsHunterTamingQuest(797));
    CHECK_FALSE(IsHunterTamingQuest(12345));
    CHECK(ChainForQuest(6065) == nullptr);
}

TEST_CASE("Hunter taming: step planner resumes partial chains and follows the verified order", "[hunter_taming]")
{
    HunterTamingChainDef const& human = *ChainForRace(1);

    TamingStepPlan done = PlanHunterTamingStep(human, Statuses({ 6, 6, 6, 6 }));
    CHECK(done.action == TamingStepAction::Done);
    CHECK(done.index == -1);
    CHECK(done.quest_id == 0);

    // Paladem's Skyborne companion Dimilio holds Human-chain quest 94792 (status INCOMPLETE, 3).
    TamingStepPlan dimilio = PlanHunterTamingStep(human, Statuses({ 3, 0, 0, 0 }));
    CHECK(dimilio.action == TamingStepAction::AddCompleteReward);
    CHECK(dimilio.index == 0);
    CHECK(dimilio.quest_id == 94792);

    TamingStepPlan reward_only = PlanHunterTamingStep(human, Statuses({ 6, 1, 0, 0 }));
    CHECK(reward_only.action == TamingStepAction::RewardOnly);
    CHECK(reward_only.index == 1);
    CHECK(reward_only.quest_id == 94863);

    TamingStepPlan next_none = PlanHunterTamingStep(human, Statuses({ 6, 0, 0, 0 }));
    CHECK(next_none.action == TamingStepAction::AddCompleteReward);
    CHECK(next_none.index == 1);
    CHECK(next_none.quest_id == 94863);

    // Earlier quest still open while a later one is complete: finish the earlier one first.
    TamingStepPlan ordered = PlanHunterTamingStep(human, Statuses({ 0, 1, 0, 0 }));
    CHECK(ordered.action == TamingStepAction::AddCompleteReward);
    CHECK(ordered.index == 0);
    CHECK(ordered.quest_id == 94792);

    TamingStepPlan failed = PlanHunterTamingStep(human, Statuses({ 5, 0, 0, 0 }));
    CHECK(failed.action == TamingStepAction::AddCompleteReward);
    CHECK(failed.index == 0);
    CHECK(failed.quest_id == 94792);

    TamingStepPlan unknown = PlanHunterTamingStep(human, Statuses({ 2, 0, 0, 0 }));
    CHECK(unknown.action == TamingStepAction::Abort);
    CHECK(unknown.index == 0);
    CHECK(unknown.quest_id == 94792);

    HunterTamingChainDef const& skyborne = *ChainForRace(95);
    TamingStepPlan sk_final = PlanHunterTamingStep(skyborne, Statuses({ 6, 6, 6, 6, 0 }));
    CHECK(sk_final.action == TamingStepAction::AddCompleteReward);
    CHECK(sk_final.index == 4);
    CHECK(sk_final.quest_id == 94050);
    TamingStepPlan sk_done = PlanHunterTamingStep(skyborne, Statuses({ 6, 6, 6, 6, 6 }));
    CHECK(sk_done.action == TamingStepAction::Done);
}

TEST_CASE("Hunter taming: a partially rewarded chain stays selected until finished", "[hunter_taming]")
{
    HunterTamingChainDef const& human = *ChainForRace(1);
    using Progress = TamingChainProgress;

    CHECK(ClassifyHunterTamingChain(human, Statuses({ 0, 0, 0, 0 })) == Progress::None);
    CHECK(ClassifyHunterTamingChain(human, Statuses({ 3, 0, 0, 0 })) == Progress::InProgress);
    CHECK(ClassifyHunterTamingChain(human, Statuses({ 5, 0, 0, 0 })) == Progress::InProgress);
    CHECK(ClassifyHunterTamingChain(human, Statuses({ 1, 0, 0, 0 })) == Progress::InProgress);

    // Dimilio after his first turn-in: 94792 rewarded, 94863.. still open. The
    // chain is still started and must be finished before a race chain is chosen.
    CHECK(ClassifyHunterTamingChain(human, Statuses({ 6, 0, 0, 0 })) == Progress::PartialRewarded);
    CHECK(ClassifyHunterTamingChain(human, Statuses({ 6, 6, 0, 0 })) == Progress::PartialRewarded);
    TamingStepPlan partial = PlanHunterTamingStep(human, Statuses({ 6, 0, 0, 0 }));
    CHECK(partial.action == TamingStepAction::AddCompleteReward);
    CHECK(partial.index == 1);
    CHECK(partial.quest_id == 94863);

    CHECK(ClassifyHunterTamingChain(human, Statuses({ 6, 6, 6, 6 })) == Progress::AllRewarded);
    HunterTamingChainDef const& skyborne = *ChainForRace(95);
    CHECK(ClassifyHunterTamingChain(skyborne, Statuses({ 6, 6, 6, 6, 6 })) == Progress::AllRewarded);
    CHECK(ClassifyHunterTamingChain(skyborne, Statuses({ 6, 0, 0, 0, 0 })) == Progress::PartialRewarded);
}
