#include "HunterTamingChain.h"
#include "BotAccountMgr.h"
#include "BotItemScorer.h"
#include "Creature.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "LootItemType.h"
#include "ObjectMgr.h"
#include "OwnerRegistry.h"
#include "Player.h"
#include "QuestDef.h"
#include "RaceMask.h"
#include "../Services.h"
#include "WorldSession.h"
#include <limits>
#include <unordered_set>

namespace Playerbot::V2::Fleet {

namespace {

constexpr std::array<uint32_t, kHunterTamingMaxQuests> kTaurenQuests    = { 6061, 6087, 6088, 6089, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kOrcTrollQuests  = { 6062, 6083, 6082, 6081, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kNightElfQuests  = { 6063, 6101, 6102, 6103, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kDwarfQuests     = { 6064, 6084, 6085, 6086, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kHumanQuests     = { 94792, 94863, 94864, 94793, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kSkyborneQuests  = { 94007, 94978, 94979, 94013, 94050 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kBloodElfQuests  = { 9484, 9486, 9485, 9673, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kDraeneiQuests   = { 9591, 9592, 9593, 9675, 0 };
constexpr std::array<uint32_t, kHunterTamingMaxQuests> kAllRaceQuests   = { 25076, 25077, 25078, 25083, 0 };

// One entry per distinct quest chain; races that share a chain resolve to the
// same def pointer.
constexpr std::array<HunterTamingChainDef, 9> kChains = { {
    { RACE_TAUREN,             kTaurenQuests,   4 },
    { RACE_ORC,                kOrcTrollQuests, 4 },   // Orc and Troll
    { RACE_NIGHTELF,           kNightElfQuests, 4 },
    { RACE_DWARF,              kDwarfQuests,    4 },
    { RACE_HUMAN,              kHumanQuests,    4 },
    { RACE_SKYBORNE_ALLIANCE,  kSkyborneQuests, 5 },   // both Skyborne races
    { RACE_BLOODELF,           kBloodElfQuests, 4 },
    { RACE_DRAENEI,            kDraeneiQuests,  4 },
    { 0,                       kAllRaceQuests,  4 },
} };

bool HasTemplate(uint32_t quest_id)
{
    return quest_id != 0 && sObjectMgr->GetQuestTemplate(quest_id) != nullptr;
}

bool ChainTemplatesPresent(HunterTamingChainDef const& chain)
{
    if (chain.count == 0)
        return false;
    for (uint8_t i = 0; i < chain.count; ++i)
        if (!HasTemplate(chain.quests[i]))
            return false;
    return true;
}

bool ChainEligible(Player* bot, HunterTamingChainDef const& chain)
{
    Quest const* head = sObjectMgr->GetQuestTemplate(chain.quests[0]);
    return head && bot->SatisfyQuestClass(head, false) && bot->SatisfyQuestRace(head, false);
}

std::unordered_set<uint32_t> const& TamingRodItems()
{
    static std::unordered_set<uint32_t> const items = []()
    {
        std::unordered_set<uint32_t> out;
        for (HunterTamingChainDef const& chain : kChains)
        {
            for (uint8_t i = 0; i < chain.count; ++i)
            {
                uint32_t const qid = chain.quests[i];
                Quest const* quest = sObjectMgr->GetQuestTemplate(qid);
                if (!quest)
                    continue;
                if (uint32_t src = quest->GetSrcItemId())
                    out.insert(src);
                for (QuestObjective const& obj : quest->GetObjectives())
                    if (obj.Type == QUEST_OBJECTIVE_ITEM && obj.ObjectID != 0)
                        out.insert(obj.ObjectID);
                for (uint8_t j = 0; j < QUEST_ITEM_DROP_COUNT; ++j)
                    if (quest->ItemDrop[j] != 0)
                        out.insert(quest->ItemDrop[j]);
            }
        }
        return out;
    }();
    return items;
}

uint32_t PickBestRewardChoice(Quest const* q, Player* bot)
{
    uint32_t const n = q->GetRewChoiceItemsCount();
    if (n <= 1)
        return 0;

    int32_t best_score = std::numeric_limits<int32_t>::min();
    uint32_t best_idx = 0;
    for (uint32_t i = 0; i < n && i < QUEST_REWARD_CHOICES_COUNT; ++i)
    {
        if (q->RewardChoiceItemType[i] != LootItemType::Item)
            continue;
        uint32_t entry = q->RewardChoiceItemId[i];
        if (!entry)
            continue;
        ItemTemplate const* tpl = sObjectMgr->GetItemTemplate(entry);
        int32_t s = ::Playerbot::Gear::ScoreItemForBot(tpl, bot);
        if (s > best_score)
        {
            best_score = s;
            best_idx = i;
        }
    }
    return best_idx;
}

Object* FindQuestEnder(Quest const* q, Player* bot)
{
    auto bounds = sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(q->GetQuestId());
    for (auto it = bounds.begin(); it != bounds.end(); ++it)
    {
        uint32_t ender_entry = it->second;
        if (Creature* c = bot->FindNearestCreature(ender_entry, 500.0f, /*alive=*/true))
            return c;
    }
    return nullptr;
}

struct ChainPick
{
    HunterTamingChainDef const* chain = nullptr;
    bool done = false;
};

// Finish any chain already started first (Dimilio holds 94792 from the Human
// chain although his race has the Skyborne chain). A chain stays started after
// a turn-in while later quests are not yet rewarded, so a partly rewarded chain
// is finished before a race chain is picked; then a fully rewarded chain counts
// as already done; else pick the race's chain, or the all-race fallback when
// the race has no chain of its own.
ChainPick SelectChain(Player* bot)
{
    auto chain_statuses = [&](HunterTamingChainDef const& chain)
    {
        std::array<int32_t, kHunterTamingMaxQuests> statuses{};
        for (uint8_t i = 0; i < chain.count; ++i)
            statuses[i] = int32_t(bot->GetQuestStatus(chain.quests[i]));
        return statuses;
    };

    for (HunterTamingChainDef const& chain : kChains)
    {
        if (!ChainTemplatesPresent(chain))
            continue;
        if (ClassifyHunterTamingChain(chain, chain_statuses(chain)) == TamingChainProgress::InProgress)
            return { &chain, false };
    }

    for (HunterTamingChainDef const& chain : kChains)
    {
        if (!ChainTemplatesPresent(chain) || !ChainEligible(bot, chain))
            continue;
        if (ClassifyHunterTamingChain(chain, chain_statuses(chain)) == TamingChainProgress::PartialRewarded)
            return { &chain, false };
    }

    for (HunterTamingChainDef const& chain : kChains)
    {
        if (!ChainTemplatesPresent(chain))
            continue;
        if (ClassifyHunterTamingChain(chain, chain_statuses(chain)) == TamingChainProgress::AllRewarded)
            return { &chain, true };
    }

    if (HunterTamingChainDef const* exact = ChainForRace(bot->GetRace());
        exact && ChainTemplatesPresent(*exact) && ChainEligible(bot, *exact))
        return { exact, false };
    if (HunterTamingChainDef const* fallback = AllRaceTamingChain();
        fallback && ChainTemplatesPresent(*fallback) && ChainEligible(bot, *fallback))
        return { fallback, false };
    return { nullptr, true };
}

} // namespace

HunterTamingChainDef const* ChainForRace(uint32_t race)
{
    if (race == 0)
        return nullptr;
    if (race == RACE_TROLL)
        race = RACE_ORC;
    else if (race == RACE_SKYBORNE_HORDE)
        race = RACE_SKYBORNE_ALLIANCE;
    for (HunterTamingChainDef const& chain : kChains)
        if (chain.race == race)
            return &chain;
    return nullptr;
}

HunterTamingChainDef const* AllRaceTamingChain()
{
    for (HunterTamingChainDef const& chain : kChains)
        if (chain.race == 0)
            return &chain;
    return nullptr;
}

HunterTamingChainDef const* ChainForQuest(uint32_t quest_id)
{
    if (quest_id == 0)
        return nullptr;
    for (HunterTamingChainDef const& chain : kChains)
        for (uint8_t i = 0; i < chain.count; ++i)
            if (chain.quests[i] == quest_id)
                return &chain;
    return nullptr;
}

bool IsHunterTamingQuest(uint32_t quest_id)
{
    return ChainForQuest(quest_id) != nullptr;
}

TamingStepPlan PlanHunterTamingStep(HunterTamingChainDef const& chain,
                                    std::array<int32_t, kHunterTamingMaxQuests> const& statuses)
{
    for (int32_t i = 0; i < int32_t(chain.count); ++i)
    {
        int32_t const st = statuses[size_t(i)];
        if (st == QUEST_STATUS_REWARDED)
            continue;
        if (st == QUEST_STATUS_COMPLETE)
            return { TamingStepAction::RewardOnly, i, chain.quests[size_t(i)] };
        if (st == QUEST_STATUS_NONE || st == QUEST_STATUS_INCOMPLETE || st == QUEST_STATUS_FAILED)
            return { TamingStepAction::AddCompleteReward, i, chain.quests[size_t(i)] };
        return { TamingStepAction::Abort, i, chain.quests[size_t(i)] };
    }
    return { TamingStepAction::Done, -1, 0 };
}

TamingChainProgress ClassifyHunterTamingChain(HunterTamingChainDef const& chain,
                                              std::array<int32_t, kHunterTamingMaxQuests> const& statuses)
{
    if (chain.count == 0)
        return TamingChainProgress::None;
    bool any_rewarded = false;
    bool all_rewarded = true;
    for (int32_t i = 0; i < int32_t(chain.count); ++i)
    {
        int32_t const st = statuses[size_t(i)];
        if (st == QUEST_STATUS_INCOMPLETE || st == QUEST_STATUS_COMPLETE || st == QUEST_STATUS_FAILED)
            return TamingChainProgress::InProgress;
        if (st == QUEST_STATUS_REWARDED)
            any_rewarded = true;
        else
            all_rewarded = false;
    }
    if (all_rewarded)
        return TamingChainProgress::AllRewarded;
    if (any_rewarded)
        return TamingChainProgress::PartialRewarded;
    return TamingChainProgress::None;
}

bool IsAutoTamingHunter(Player const* p)
{
    if (!p || !p->IsInWorld() || p->GetClass() != CLASS_HUNTER || p->GetLevel() < 10)
        return false;
    WorldSession const* sess = p->GetSession();
    if (!sess || !sess->IsBot())
        return false;
    if (!Services::Accounts().is_pool_account(sess->GetAccountId()))
        return false;
    return Services::Owners().GetOwner(p->GetGUID().GetCounter()).account_id != 0;
}

uint32_t DestroyTamingRods(Player* bot)
{
    if (!bot)
        return 0;
    uint32_t destroyed = 0;
    for (uint32_t item : TamingRodItems())
    {
        uint32_t const have = bot->GetItemCount(item, /*inBankAlso*/ false);
        if (!have)
            continue;
        bot->DestroyItemCount(item, have, true);
        destroyed += have;
    }
    return destroyed;
}

HunterTamingRunResult RunHunterTamingStep(Player* bot)
{
    if (!bot || !IsAutoTamingHunter(bot))
        return { 0, true, false };

    ChainPick const pick = SelectChain(bot);
    if (!pick.chain || pick.done)
    {
        DestroyTamingRods(bot);
        return { 0, true, false };
    }

    HunterTamingChainDef const& chain = *pick.chain;
    std::array<int32_t, kHunterTamingMaxQuests> statuses{};
    for (uint8_t i = 0; i < chain.count; ++i)
        statuses[i] = int32_t(bot->GetQuestStatus(chain.quests[i]));

    TamingStepPlan const plan = PlanHunterTamingStep(chain, statuses);
    if (plan.action == TamingStepAction::Done)
    {
        DestroyTamingRods(bot);
        return { 0, true, false };
    }
    if (plan.action == TamingStepAction::Abort || plan.quest_id == 0)
    {
        TC_LOG_WARN("playerbot.v2", "[hunter_taming] {} quest {} has an unexpected status {}, left for inspection",
            bot->GetName(), plan.quest_id, plan.index >= 0 ? statuses[size_t(plan.index)] : int32_t(-1));
        return { 0, false, false };
    }

    uint32_t const quest_id = plan.quest_id;
    Quest const* quest = sObjectMgr->GetQuestTemplate(quest_id);
    if (!quest)
        return { 0, false, false };

    Object* giver = FindQuestEnder(quest, bot);
    if (!giver)
        giver = bot;

    if (plan.action == TamingStepAction::AddCompleteReward)
    {
        QuestStatus st = bot->GetQuestStatus(quest_id);
        if (st == QUEST_STATUS_FAILED)
        {
            bot->RemoveActiveQuest(quest_id);
            st = bot->GetQuestStatus(quest_id);
        }
        if (st == QUEST_STATUS_NONE)
        {
            DestroyTamingRods(bot);
            if (!bot->SatisfyQuestLog(false))
            {
                TC_LOG_INFO("playerbot.v2", "[hunter_taming] {} quest {}: quest log full, will retry", bot->GetName(), quest_id);
                return { 0, false, false };
            }
            if (!bot->CanTakeQuest(quest, false))
            {
                TC_LOG_INFO("playerbot.v2", "[hunter_taming] {} cannot take quest {} yet, will retry", bot->GetName(), quest_id);
                return { 0, false, false };
            }
            if (!bot->CanAddQuest(quest, false))
            {
                TC_LOG_INFO("playerbot.v2", "[hunter_taming] {} cannot store source item for quest {}, will retry", bot->GetName(), quest_id);
                return { 0, false, false };
            }
            bot->AddQuest(quest, giver);
            st = bot->GetQuestStatus(quest_id);
            if (st == QUEST_STATUS_NONE)
            {
                TC_LOG_ERROR("playerbot.v2", "[hunter_taming] {} AddQuest failed for quest {}", bot->GetName(), quest_id);
                return { 0, false, false };
            }
        }
        if (st != QUEST_STATUS_COMPLETE)
        {
            bot->CompleteQuest(quest_id);
            if (bot->GetQuestStatus(quest_id) != QUEST_STATUS_COMPLETE)
            {
                TC_LOG_ERROR("playerbot.v2", "[hunter_taming] {} could not complete quest {} (status {})", bot->GetName(), quest_id,
                    uint32(bot->GetQuestStatus(quest_id)));
                return { 0, false, false };
            }
        }
    }

    if (bot->GetQuestStatus(quest_id) != QUEST_STATUS_COMPLETE)
    {
        TC_LOG_ERROR("playerbot.v2", "[hunter_taming] {} quest {} is not complete before reward (status {})", bot->GetName(), quest_id,
            uint32(bot->GetQuestStatus(quest_id)));
        return { 0, false, false };
    }

    uint32_t const reward_idx = PickBestRewardChoice(quest, bot);
    bot->RewardQuest(quest, LootItemType::Item, reward_idx, giver, /*announce*/ false);
    if (bot->GetQuestStatus(quest_id) != QUEST_STATUS_REWARDED)
    {
        TC_LOG_ERROR("playerbot.v2", "[hunter_taming] {} quest {} was not REWARDED after turn-in (status {})", bot->GetName(), quest_id,
            uint32(bot->GetQuestStatus(quest_id)));
        return { 0, false, false };
    }

    uint32_t const removed = DestroyTamingRods(bot);
    TC_LOG_INFO("playerbot.v2", "[hunter_taming] {} rewarded quest {} ({} of {} in race {} chain)", bot->GetName(), quest_id,
        uint32(plan.index + 1), uint32(chain.count), uint32(bot->GetRace()));
    if (removed)
        TC_LOG_INFO("playerbot.v2", "[hunter_taming] {} removed {} taming rod(s)", bot->GetName(), removed);
    return { 1, false, true };
}

} // namespace Playerbot::V2::Fleet
