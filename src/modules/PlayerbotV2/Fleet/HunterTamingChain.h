// HunterTamingChain - the Taming the Beast / Training the Beast chains a
// hunter companion resolves without playing the quests. Companions never walk
// the taming rod objectives, so an accepted rod quest would sit in the log
// forever (live: Paladem's Skyborne companion Dimilio held 94792 plus rod
// 266158). Option C: reward the whole chain through the normal quest path,
// remove every taming rod, and keep the quest picker away from these quests.
//
// A companion's chain is chosen by the race / canonical fallback, except that
// a chain already started in its quest log is finished first (Dimilio holds a
// Human chain quest although his race is Skyborne). The chain table is fixed
// from the live world DB: the Skyborne RewardNextQuest data points at Night
// Elf 6101, so walking quest links dynamically would stall or misroute.

#pragma once

#include <array>
#include <cstdint>

class Player;

namespace Playerbot::V2::Fleet {

constexpr uint32_t kHunterTamingMaxQuests = 5;

struct HunterTamingChainDef
{
    uint32_t race = 0;   // 0 = all-race fallback
    std::array<uint32_t, kHunterTamingMaxQuests> quests{};
    uint8_t count = 0;
};

// Pure table helpers. Exact race match only; nullptr when the race has no
// chain of its own (the runtime then tries the all-race fallback).
HunterTamingChainDef const* ChainForRace(uint32_t race);
HunterTamingChainDef const* AllRaceTamingChain();
HunterTamingChainDef const* ChainForQuest(uint32_t quest_id);
bool IsHunterTamingQuest(uint32_t quest_id);

enum class TamingStepAction : uint8_t
{
    Done,
    RewardOnly,
    AddCompleteReward,
    Abort,
};

struct TamingStepPlan
{
    TamingStepAction action = TamingStepAction::Done;
    int32_t index = -1;
    uint32_t quest_id = 0;
};

// Statuses are QuestStatus values (NONE 0, COMPLETE 1, INCOMPLETE 3, FAILED 5,
// REWARDED 6). The first non-REWARDED entry decides:
//   COMPLETE              -> RewardOnly
//   NONE / INCOMPLETE / FAILED -> AddCompleteReward
//   anything else         -> Abort
// The live driver removes a FAILED quest from the log before adding it again.
TamingStepPlan PlanHunterTamingStep(HunterTamingChainDef const& chain,
                                    std::array<int32_t, kHunterTamingMaxQuests> const& statuses);

enum class TamingChainProgress : uint8_t
{
    None,
    InProgress,
    PartialRewarded,
    AllRewarded,
};

// Classifies a chain's quest statuses for chain selection. Any accepted, complete or failed quest makes the chain
// InProgress; some quests rewarded with the rest not yet rewarded makes it PartialRewarded (still a started chain,
// for example Dimilio after 94792 is rewarded and 94863.. are still open); all rewarded is AllRewarded.
TamingChainProgress ClassifyHunterTamingChain(HunterTamingChainDef const& chain,
                                              std::array<int32_t, kHunterTamingMaxQuests> const& statuses);

// Companion hunter on a pool account, level 10+, in the world. Player hunters
// and a player's own alt on a real account are never auto-completed.
bool IsAutoTamingHunter(Player const* p);

struct HunterTamingRunResult
{
    uint32_t completed = 0;
    bool done = false;
    bool progress = false;
};

// Live Player driver (world thread only). Does at most one quest per call:
// Player::RewardQuest saves the character, so callers loop only for companion
// login/setup and single-step from the periodic upkeep.
HunterTamingRunResult RunHunterTamingStep(Player* bot);

// Destroys every Taming Rod carried in the bags (not the bank). Returns the
// number of items destroyed.
uint32_t DestroyTamingRods(Player* bot);

} // namespace Playerbot::V2::Fleet
