#include "BotCharacterFactory.h"
#include "BotAccountMgr.h"
#include "BotIdentityRegistry.h"
#include "BotNamePool.h"
#include "BotCustomizationRoll.h"
#include "../Services.h"
#include "../Session/BotSession.h"

#include "AccountMgr.h"
#include "AsyncCallbackProcessor.h"
#include "CharacterCache.h"
#include "CharacterPackets.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DB2DatabaseLoader.h"
#include "DB2Metadata.h"
#include "DB2Store.h"
#include "DB2Stores.h"
#include "DB2Structure.h"
#include "RaceMask.h"
#include <random>
#include "Log.h"
#include "MotionMaster.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RealmList.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"

#include <fmt/format.h>
#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <tuple>
#include <unordered_map>

namespace Playerbot::V2 {

namespace {

bool IsRacePlayable(uint8 race)
{
    ChrRacesEntry const* entry = sChrRacesStore.LookupEntry(race);
    if (!entry)
        return false;
    return !entry->GetFlags().HasFlag(ChrRacesFlag::NPCOnly);
}

bool IsClassPlayable(uint8 cls)
{
    return sChrClassesStore.LookupEntry(cls) != nullptr;
}

// Session-free evaluation of a ChrCustomizationReq for a bot of (race, class).
// The full WorldSession::MeetsChrCustomizationReq needs a live player/collection for its
// achievement/appearance/quest/dependent-choice gates; at bot-creation time we only have the
// race/class, so we evaluate the session-independent class- and race-mask gates and treat any
// account/character-scoped gate as unavailable. Every ChrCustomizationChoice in the 12.1 data
// carries a non-zero ChrCustomizationReqID, so a blanket "ReqID != 0 -> skip" filter rejected
// ALL choices and produced empty (client-crashing) appearances.
bool BotMeetsCustomizationReq(uint32 reqId, uint8 race, uint8 cls)
{
    if (!reqId)
        return true;

    ChrCustomizationReqEntry const* req = sChrCustomizationReqStore.LookupEntry(reqId);
    if (!req)
        return true;

    if (!req->GetFlags().HasFlag(ChrCustomizationReqFlag::HasRequirements))
        return true;

    if (req->ClassMask && !(req->ClassMask & (1 << (cls - 1))))
        return false;

    if (race != RACE_NONE && !req->RaceMask.IsEmpty()
        && req->RaceMask != RACEMASK_ALL_v<int32, 2> && !req->RaceMask.HasRace(Races(race)))
        return false;

    if (req->AchievementID || req->ItemModifiedAppearanceID || req->QuestID)
        return false;

    return true;
}

// The character creator only offers what the client itself can show. Beyond the
// race/class gates above it hides disabled options, NPC-only choices and anything
// tied to a non-default OverrideArchive. Classic 1.60 (Forever) ships ChrCustomization
// rows the client rejects (extra option 8522 on human males, newer skin choices);
// a bot carrying one crashed the owner's client (Invalid Option ID / JamVectorDelta).
//
// In the 70532 data every choice the creator offers carries a requirement with
// HasRequirements set. The rows tied to a requirement without it (req 12: option
// 8522/8523 and the extra retail skin and hair colours; req 10: the hidden "none"
// choices) are the ones the client rejects, so a bot never takes them.
bool BotCanUseCustomizationReq(uint32 reqId, uint8 race, uint8 cls)
{
    if (!BotMeetsCustomizationReq(reqId, race, cls))
        return false;
    if (ChrCustomizationReqEntry const* req = sChrCustomizationReqStore.LookupEntry(reqId))
    {
        if (!req->GetFlags().HasFlag(ChrCustomizationReqFlag::HasRequirements))
            return false;
        if (req->OverrideArchive > 0)
            return false;
    }
    return true;
}

bool BotCanUseOption(ChrCustomizationOptionEntry const* opt, uint8 race, uint8 cls)
{
    if (opt->Flags & AsUnderlyingType(ChrCustomizationOptionFlag::Disabled))
        return false;
    return BotCanUseCustomizationReq(opt->ChrCustomizationReqID, race, cls);
}

bool BotCanUseChoice(ChrCustomizationChoiceEntry const* c, uint8 race, uint8 cls)
{
    if (c->Flags & 0x1)   // NPC-only choice
        return false;
    return BotCanUseCustomizationReq(c->ChrCustomizationReqID, race, cls);
}

// Appearances of client-made (non-bot) characters, by (race, gender): the options
// the client sends and every choice seen per option. When a race/gender has one,
// bots use only the options the client sends. Within each option a bot may take
// any choice the data offers its race and class (BotCanUseChoice) plus any choice
// seen on a client-made character. Choices used to come from the seen set alone,
// so a realm with one client-made human woman gave every female human bot her
// exact face, hair and colours.
struct AppearanceTemplate
{
    std::map<uint32, std::set<uint32>> choicesByOption;
};

std::mutex g_templateLock;
std::map<std::pair<uint8, uint8>, AppearanceTemplate> g_templates;
bool g_templatesLoaded = false;

void LoadAppearanceTemplates_locked()
{
    g_templates.clear();
    g_templatesLoaded = true;
    QueryResult r = CharacterDatabase.Query(
        "SELECT c.race, c.gender, cc.chrCustomizationOptionID, cc.chrCustomizationChoiceID "
        "FROM characters c JOIN character_customizations cc ON cc.guid = c.guid "
        "WHERE c.account NOT IN (SELECT account_id FROM playerbot_v2_account)");
    if (!r)
        return;
    do
    {
        Field* f = r->Fetch();
        g_templates[{ f[0].GetUInt8(), f[1].GetUInt8() }].choicesByOption[f[2].GetUInt32()].insert(f[3].GetUInt32());
    } while (r->NextRow());
}

// The options a bot of (race, gender, class) carries, each with the choices it may take, in option order.
std::vector<std::pair<ChrCustomizationOptionEntry const*, std::vector<ChrCustomizationChoiceEntry const*>>>
AllowedCustomizations(uint8 race, uint8 gender, uint8 cls)
{
    std::vector<std::pair<ChrCustomizationOptionEntry const*, std::vector<ChrCustomizationChoiceEntry const*>>> out;
    auto const* options = sDB2Manager.GetCustomiztionOptions(race, gender);
    if (!options)
        return out;

    AppearanceTemplate tmpl;
    bool haveTemplate = false;
    {
        std::lock_guard lock(g_templateLock);
        if (!g_templatesLoaded)
            LoadAppearanceTemplates_locked();
        if (auto itr = g_templates.find({ race, gender }); itr != g_templates.end())
        {
            tmpl = itr->second;
            haveTemplate = true;
        }
    }

    for (ChrCustomizationOptionEntry const* opt : *options)
    {
        if (!opt)
            continue;
        std::set<uint32> const* seen = nullptr;
        if (haveTemplate)
        {
            auto itr = tmpl.choicesByOption.find(opt->ID);
            if (itr == tmpl.choicesByOption.end())
                continue;   // the client does not send this option
            seen = &itr->second;
        }
        else if (!BotCanUseOption(opt, race, cls))
            continue;

        auto const* choices = sDB2Manager.GetCustomiztionChoices(opt->ID);
        if (!choices || choices->empty())
            continue;

        std::vector<ChrCustomizationChoiceEntry const*> allowed;
        for (ChrCustomizationChoiceEntry const* c : *choices)
            if (c && ((seen && seen->count(c->ID)) || BotCanUseChoice(c, race, cls)))
                allowed.push_back(c);
        if (!allowed.empty())
            out.emplace_back(opt, std::move(allowed));
    }
    return out;
}

std::vector<UF::ChrCustomizationChoice> RollCustomizations(uint8 race, uint8 gender, uint8 cls)
{
    std::vector<UF::ChrCustomizationChoice> out;

    static thread_local std::mt19937 cust_rng{std::random_device{}()};
    // Core also requires that a choice whose ChrCustomizationReq lists dependent choices (e.g. a hair
    // colour that exists only for some hair styles) has one of them selected, so the roll is dependency-aware.
    std::vector<CustomizationRollOption> rollOptions;
    for (auto const& [opt, choices] : AllowedCustomizations(race, gender, cls))
    {
        CustomizationRollOption ro;
        ro.id = opt->ID;
        for (ChrCustomizationChoiceEntry const* c : choices)
        {
            CustomizationRollChoice rc;
            rc.id = c->ID;
            if (ChrCustomizationReqEntry const* req = sChrCustomizationReqStore.LookupEntry(c->ChrCustomizationReqID);
                req && req->GetFlags().HasFlag(ChrCustomizationReqFlag::HasRequirements))
                if (auto const* required = sDB2Manager.GetRequiredCustomizationChoices(req->ID))
                    for (auto const& [optionId, anyOf] : *required)
                        rc.needsOneOf.push_back(anyOf);
            ro.choices.push_back(std::move(rc));
        }
        rollOptions.push_back(std::move(ro));
    }
    for (auto const& [optionId, choiceId] : RollCustomizationChoices(rollOptions, cust_rng))
    {
        UF::ChrCustomizationChoice entry;
        entry.ChrCustomizationOptionID = optionId;
        entry.ChrCustomizationChoiceID = choiceId;
        out.push_back(entry);
    }
    std::ranges::sort(out, {}, &UF::ChrCustomizationChoice::ChrCustomizationOptionID);
    return out;
}

// Would RollCustomizations have produced this (option, choice) set's shape? A bot with no
// customizations at all wears the bare default look (and a migration clears them to ask
// for a re-roll), so an empty set is valid only when the race/gender has nothing to roll.
bool IsBotAppearanceValid(uint8 race, uint8 gender, uint8 cls, std::vector<std::pair<uint32, uint32>> const& current)
{
    auto const allowed = AllowedCustomizations(race, gender, cls);
    if (current.empty())
        return allowed.empty();

    for (auto const& [optionId, choiceId] : current)
    {
        auto optItr = std::ranges::find_if(allowed, [&](auto const& a) { return a.first->ID == optionId; });
        if (optItr == allowed.end())
            return false;
        if (std::ranges::none_of(optItr->second, [&](ChrCustomizationChoiceEntry const* c) { return c->ID == choiceId; }))
            return false;
    }
    return true;
}

using AllowedCustomizationList = std::vector<std::pair<ChrCustomizationOptionEntry const*, std::vector<ChrCustomizationChoiceEntry const*>>>;

// AllowedCustomizations in the order the character creator lists them: options by their UI order, the choices of each
// option by theirs (ids break ties). This is the numbering CreateOptions::customization and PickAppearance use. The
// filtering (which options and choices a bot may take at all) is AllowedCustomizations' own, unchanged.
AllowedCustomizationList CreatorOrderedCustomizations(uint8 race, uint8 gender, uint8 cls)
{
    AllowedCustomizationList list = AllowedCustomizations(race, gender, cls);
    std::ranges::stable_sort(list, [](auto const& a, auto const& b)
    {
        return std::tie(a.first->UiOrderIndex, a.first->SortIndex, a.first->ID) < std::tie(b.first->UiOrderIndex, b.first->SortIndex, b.first->ID);
    });
    for (auto& [opt, choices] : list)
        std::ranges::stable_sort(choices, [](ChrCustomizationChoiceEntry const* a, ChrCustomizationChoiceEntry const* b)
        {
            return std::tie(a->UiOrderIndex, a->SortOrder, a->ID) < std::tie(b->UiOrderIndex, b->SortOrder, b->ID);
        });
    return list;
}

std::string CustomizationOptionName(ChrCustomizationOptionEntry const* opt, LocaleConstant locale)
{
    char const* name = opt->Name[locale];
    if (!name || !*name)
        name = opt->Name[LOCALE_enUS];
    return (name && *name) ? std::string(name) : fmt::format("option {}", opt->ID);
}

// "1 Skin Color 1-10, 2 Face 1-12, ...": what each position of the value list sets and the numbers it takes.
std::string DescribeCustomizations(AllowedCustomizationList const& list, LocaleConstant locale)
{
    if (list.empty())
        return "this race and sex have no appearance options";
    std::string out;
    for (size_t i = 0; i < list.size(); ++i)
    {
        if (i)
            out += ", ";
        out += fmt::format("{} {} 1-{}", i + 1, CustomizationOptionName(list[i].first, locale), list[i].second.size());
    }
    return out;
}

// The appearance asked for (`wanted`, see BotCharacterFactory::CreateOptions), the unchosen options rolled around it.
// False with `error` set when a value does not fit the race/sex/class.
bool PickCustomizations(uint8 race, uint8 gender, uint8 cls, std::vector<uint32> const& wanted, LocaleConstant locale,
    std::vector<std::pair<uint32, uint32>>& out, std::string& error)
{
    AllowedCustomizationList const list = CreatorOrderedCustomizations(race, gender, cls);

    std::vector<CustomizationRollOption> rollOptions;
    for (auto const& [opt, choices] : list)
    {
        CustomizationRollOption ro;
        ro.id = opt->ID;
        for (ChrCustomizationChoiceEntry const* c : choices)
        {
            CustomizationRollChoice rc;
            rc.id = c->ID;
            if (ChrCustomizationReqEntry const* req = sChrCustomizationReqStore.LookupEntry(c->ChrCustomizationReqID);
                req && req->GetFlags().HasFlag(ChrCustomizationReqFlag::HasRequirements))
                if (auto const* required = sDB2Manager.GetRequiredCustomizationChoices(req->ID))
                    for (auto const& [optionId, anyOf] : *required)
                        rc.needsOneOf.push_back(anyOf);
            ro.choices.push_back(std::move(rc));
        }
        rollOptions.push_back(std::move(ro));
    }

    static thread_local std::mt19937 pick_rng{std::random_device{}()};
    CustomizationPickResult picked = PickCustomizationChoices(rollOptions, wanted, pick_rng);
    switch (picked.error)
    {
        case CustomizationPickError::None:
            break;
        case CustomizationPickError::TooManyValues:
            error = fmt::format("{} appearance values given, this race and sex have {} options: {}",
                wanted.size(), list.size(), DescribeCustomizations(list, locale));
            return false;
        case CustomizationPickError::ValueOutOfRange:
            error = fmt::format("appearance value {} ({}) is {}, allowed 1-{} (0 = random). Options: {}",
                picked.option + 1, CustomizationOptionName(list[picked.option].first, locale), wanted[picked.option],
                list[picked.option].second.size(), DescribeCustomizations(list, locale));
            return false;
        case CustomizationPickError::DependencyUnmet:
            error = fmt::format("appearance value {} ({}) = {} does not go with the other chosen values "
                "(it exists only together with other choices of another option)",
                picked.option + 1, CustomizationOptionName(list[picked.option].first, locale), wanted[picked.option]);
            return false;
    }
    out = std::move(picked.choices);
    return true;
}

// The onCommitted callbacks of creations still waiting for their transaction (world thread only).
AsyncCallbackProcessor<TransactionCallback> g_commitCallbacks;

// ---- creator preview: NPC displays of a race and sex, with the customization choices baked into them ----------------------
// CreatureDisplayInfoOption.db2 lists, per CreatureDisplayInfoExtra, the (option, choice) pairs an NPC display was baked with.
// The core does not load it (nothing else needs it), so the preview reads the file once on first use; without it the preview
// still works, it only cannot match looks.
struct NpcDisplayOptionRow
{
    uint32 ID;
    int32 ChrCustomizationOptionID;
    int32 ChrCustomizationChoiceID;
    int32 CreatureDisplayInfoExtraID;
};

struct NpcDisplayOptionLoadInfo
{
    static constexpr DB2FieldMeta Fields[4] =
    {
        { .IsSigned = false, .Type = FT_INT, .Name = "ID" },
        { .IsSigned = true, .Type = FT_INT, .Name = "ChrCustomizationOptionID" },
        { .IsSigned = true, .Type = FT_INT, .Name = "ChrCustomizationChoiceID" },
        { .IsSigned = true, .Type = FT_INT, .Name = "CreatureDisplayInfoExtraID" },
    };
    // Read from the file only (DB2StorageBase::Load), never from the hotfix database: no statement.
    static constexpr DB2LoadInfo Instance{ Fields, 4, &CreatureDisplayInfoOptionMeta::Instance, MAX_HOTFIXDATABASE_STATEMENTS };
};

using BakedChoices = std::unordered_map<uint32 /*extra id*/, std::vector<std::pair<uint32, uint32>>>;

BakedChoices const& NpcBakedChoices()
{
    static BakedChoices byExtra;
    static std::once_flag once;
    std::call_once(once, []
    {
        static DB2Storage<NpcDisplayOptionRow> store("CreatureDisplayInfoOption.db2", &NpcDisplayOptionLoadInfo::Instance);
        std::string const path = sWorld->GetDataPath() + "dbc/" + localeNames[sWorld->GetDefaultDbcLocale()] + '/';
        try
        {
            store.Load(path, sWorld->GetDefaultDbcLocale());
        }
        catch (std::exception const& e)
        {
            TC_LOG_WARN("playerbot.v2", "ForeverBot Creator: CreatureDisplayInfoOption.db2 not read ({}); the preview cannot match looks.", e.what());
            return;
        }
        for (NpcDisplayOptionRow const* row : store)
            if (row->CreatureDisplayInfoExtraID > 0 && row->ChrCustomizationOptionID > 0 && row->ChrCustomizationChoiceID > 0)
                byExtra[uint32(row->CreatureDisplayInfoExtraID)].emplace_back(uint32(row->ChrCustomizationOptionID), uint32(row->ChrCustomizationChoiceID));
        TC_LOG_INFO("playerbot.v2", "ForeverBot Creator: {} NPC displays with baked looks read for the preview.", byExtra.size());
    });
    return byExtra;
}

struct PreviewCandidate
{
    uint32 display = 0;
    bool sameClass = false;
    std::vector<std::pair<uint32, uint32>> choices;    // (option id, choice id), only options a character of this race has
};

struct PreviewSet
{
    uint32 bareModel = 0;                               // ChrModel.DisplayID: untextured, the last resort
    std::vector<PreviewCandidate> candidates;           // by display id
};

// The textured NPC displays of exactly this body (same model as the race and sex's ChrModel, same race and sex in their
// CreatureDisplayInfoExtra). A display baked with a choice this race and sex cannot take is left out: the other faction's
// variant of a shared race (Skyborne 95 Alliance / 96 Horde share the body) shows its own eyes and markings.
PreviewSet const& PreviewCandidates(uint8 race, uint8 gender, uint8 cls)
{
    static std::mutex lock;
    static std::map<std::tuple<uint8, uint8, uint8>, PreviewSet> cache;
    std::lock_guard guard(lock);
    auto [it, fresh] = cache.try_emplace({ race, gender, cls });
    PreviewSet& set = it->second;
    if (!fresh)
        return set;

    ChrModelEntry const* chr = sDB2Manager.GetChrModel(race, gender);
    if (!chr)
        return set;
    set.bareModel = chr->DisplayID;
    CreatureDisplayInfoEntry const* base = sCreatureDisplayInfoStore.LookupEntry(chr->DisplayID);
    if (!base)
        return set;

    BakedChoices const& baked = NpcBakedChoices();
    // Every choice the data gives a character of this race and sex, by option. Only the race decides here (the class,
    // achievement and NPC-only rules are not the point): a choice whose requirement names other races only, such as the
    // eyes of the other faction's variant of a shared body, is missing from this list.
    auto const raceMayTake = [race](uint32 reqId)
    {
        ChrCustomizationReqEntry const* req = reqId ? sChrCustomizationReqStore.LookupEntry(reqId) : nullptr;
        return !req || req->RaceMask.IsEmpty() || req->RaceMask == RACEMASK_ALL_v<int32, 2> || req->RaceMask.HasRace(Races(race));
    };
    std::map<uint32, std::set<uint32>> raceChoices;
    if (auto const* options = sDB2Manager.GetCustomiztionOptions(race, gender))
        for (ChrCustomizationOptionEntry const* opt : *options)
        {
            if (!opt)
                continue;
            std::set<uint32>& mine = raceChoices[opt->ID];      // listed even when empty: the option is this body's
            if (!raceMayTake(opt->ChrCustomizationReqID))
                continue;
            if (auto const* choices = sDB2Manager.GetCustomiztionChoices(opt->ID))
                for (ChrCustomizationChoiceEntry const* c : *choices)
                    if (c && raceMayTake(c->ChrCustomizationReqID))
                        mine.insert(c->ID);
        }

    for (CreatureDisplayInfoEntry const* info : sCreatureDisplayInfoStore)
    {
        if (info->ModelID != base->ModelID || info->ExtendedDisplayInfoID <= 0)
            continue;
        CreatureDisplayInfoExtraEntry const* extra = sCreatureDisplayInfoExtraStore.LookupEntry(info->ExtendedDisplayInfoID);
        if (!extra || extra->DisplayRaceID != race || extra->DisplaySexID != gender
            || (extra->BakeMaterialResourcesID <= 0 && extra->HDBakeMaterialResourcesID <= 0))
            continue;
        PreviewCandidate c;
        c.display = info->ID;
        c.sameClass = extra->DisplayClassID == cls;
        bool fits = true;
        if (auto b = baked.find(extra->ID); b != baked.end())
            for (auto const& [opt, choice] : b->second)
            {
                auto const known = raceChoices.find(opt);
                if (known == raceChoices.end())
                    continue;                           // an option characters of this race do not have
                if (!known->second.contains(choice))
                {
                    fits = false;                       // a choice this race cannot take (the other faction's look)
                    break;
                }
                c.choices.emplace_back(opt, choice);
            }
        if (fits)
            set.candidates.push_back(std::move(c));
    }
    std::ranges::sort(set.candidates, {}, &PreviewCandidate::display);
    return set;
}

} // anonymous

uint32 BotCharacterFactory::PreviewDisplay(uint8 race, uint8 gender, uint8 cls, std::vector<uint32> const& wanted)
{
    // The chosen values as (option id, choice id), numbered as in CreateOptions::customization (0 = random, not asked).
    std::vector<std::pair<uint32, uint32>> asked;
    AllowedCustomizationList const list = CreatorOrderedCustomizations(race, gender, cls);
    for (size_t i = 0; i < wanted.size() && i < list.size(); ++i)
        if (wanted[i] >= 1 && wanted[i] <= list[i].second.size())
            asked.emplace_back(list[i].first->ID, list[i].second[wanted[i] - 1]->ID);

    PreviewSet const& set = PreviewCandidates(race, gender, cls);
    // The display that shows most of the chosen values; among those one of the chosen class, then the lowest id (so one
    // pick always shows one figure).
    PreviewCandidate const* best = nullptr;
    size_t bestHits = 0;
    for (PreviewCandidate const& c : set.candidates)
    {
        size_t hits = 0;
        for (auto const& a : asked)
            if (std::ranges::find(c.choices, a) != c.choices.end())
                ++hits;
        if (!best || hits > bestHits || (hits == bestHits && c.sameClass && !best->sameClass))
        {
            best = &c;
            bestHits = hits;
        }
    }
    return best ? best->display : set.bareModel;
}

std::vector<BotCharacterFactory::AppearanceOption> BotCharacterFactory::AppearanceOptions(uint8 race, uint8 gender, uint8 cls, LocaleConstant locale)
{
    std::vector<AppearanceOption> out;
    for (auto const& [opt, choices] : CreatorOrderedCustomizations(race, gender, cls))
        out.push_back({ opt->ID, CustomizationOptionName(opt, locale), uint32(choices.size()) });
    return out;
}

bool BotCharacterFactory::PickAppearance(uint8 race, uint8 gender, uint8 cls, std::vector<uint32> const& wanted, LocaleConstant locale,
                                         std::vector<std::pair<uint32, uint32>>& out, std::string& error)
{
    return PickCustomizations(race, gender, cls, wanted, locale, out, error);
}

std::vector<uint32> BotCharacterFactory::AppearanceNumbers(uint8 race, uint8 gender, uint8 cls, std::vector<std::pair<uint32, uint32>> const& current)
{
    std::vector<uint32> out;
    for (auto const& [opt, choices] : CreatorOrderedCustomizations(race, gender, cls))
    {
        uint32 number = 0;
        auto const stored = std::ranges::find_if(current, [&](auto const& c) { return c.first == opt->ID; });
        if (stored != current.end())
            for (size_t i = 0; i < choices.size(); ++i)
                if (choices[i]->ID == stored->second)
                    number = uint32(i + 1);
        out.push_back(number);
    }
    return out;
}

bool BotCharacterFactory::IsAppearanceValid(uint8 race, uint8 gender, uint8 cls, std::vector<std::pair<uint32, uint32>> const& current)
{
    return IsBotAppearanceValid(race, gender, cls, current);
}

void BotCharacterFactory::ProcessCommitCallbacks()
{
    g_commitCallbacks.ProcessReadyCallbacks();
}

BotCharacterFactory::Result BotCharacterFactory::Create(
    WorldSession*      ownerSession,
    std::string const& name,
    uint8              race,
    uint8              charClass,
    uint8              gender,
    std::string const& surname)
{
    return Create(ownerSession, name, race, charClass, gender, surname, CreateOptions{});
}

BotCharacterFactory::Result BotCharacterFactory::Create(
    WorldSession*        ownerSession,
    std::string const&   name,
    uint8                race,
    uint8                charClass,
    uint8                gender,
    std::string const&   surname,
    CreateOptions const& options)
{
    if (!IsRacePlayable(race))
        return {false, fmt::format("race {} is not playable", race), {}};

    if (!IsClassPlayable(charClass))
        return {false, fmt::format("class {} is not playable", charClass), {}};

    if (gender != GENDER_MALE && gender != GENDER_FEMALE)
        return {false, fmt::format("gender {} must be 0 (male) or 1 (female)", gender), {}};

    // race/class pair must have a PlayerInfo (start position, items, spells)
    if (!sObjectMgr->GetPlayerInfo(race, charClass))
        return {false, fmt::format("race/class pair {}/{} has no PlayerInfo (invalid combination)", race, charClass), {}};

    // Build name: normalize, validate, and ensure uniqueness via the cache.
    // ownerSession is optional — null comes from headless callers (auto-spawn
    // on boot) where there's no GM session to read locale from. Default to
    // LOCALE_enUS in that case so the latin name validator runs the same
    // ruleset it would for an English-locale GM.
    std::string normalized = name;
    if (!normalizePlayerName(normalized))
        return {false, "invalid name (failed normalization)", {}};

    const LocaleConstant nameLocale = ownerSession
        ? ownerSession->GetSessionDbcLocale()
        : LOCALE_enUS;
    if (auto code = ObjectMgr::CheckPlayerName(normalized, nameLocale, true);
        code != CHAR_NAME_SUCCESS)
        return {false, fmt::format(
            "ObjectMgr::CheckPlayerName rejected '{}' with code={}", normalized, uint32(code)), {}};

    if (sObjectMgr->IsReservedName(normalized))
        return {false, "name is reserved", {}};

    if (sCharacterCache->GetCharacterCacheByName(normalized))
        return {false, "name already in use", {}};

    // An appearance the caller chose is checked before any account slot is taken, so a refused value leaves nothing behind.
    std::vector<std::pair<uint32, uint32>> chosenCustomizations;
    bool const customizationChosen = std::ranges::any_of(options.customization, [](uint32 v) { return v != 0; });
    if (customizationChosen)
    {
        std::string error;
        if (!PickCustomizations(race, gender, charClass, options.customization, nameLocale, chosenCustomizations, error))
            return {false, error, {}};
    }

    // Acquire a slot from the dedicated bot account pool. The new char
    // is owned by that pool account, NOT the GM's. AcquireSlot returns 0
    // only if pool starvation (account creation refused) — see log.
    const uint32 botAccountId = Services::Accounts().AcquireSlot();
    if (!botAccountId)
        return {false, "BotAccountMgr::AcquireSlot failed (pool starvation; see playerbot.v2 log)", {}, true};

    // Resolve the bot account name for the temporary BotSession's audit
    // string (used by WorldSession diagnostics). Falls back to a synthetic
    // tag if the account name lookup fails (which only happens if the
    // account was deleted between AcquireSlot and now — race-impossible
    // on the world thread).
    std::string botAccountName;
    if (!sAccountMgr->GetName(botAccountId, botAccountName))
        botAccountName = fmt::format("acct{}", botAccountId);

    // Build CharacterCreateInfo with DB2-driven random customizations.
    //
    // Previously Customizations was left empty. Player::Create accepts that
    // (ValidateAppearance treats an empty iterator as valid after confirming
    // the race/gender has DB2 options at all), but the resulting bot has
    // the bare default face/hair/skin — every bot of a given race+sex
    // looks identical, which reads as "obvious bot" in a city full of them.
    //
    // The client-side character creator picks one Choice per Option for the
    // chosen (race, sex). We mirror that by walking
    // sDB2Manager.GetCustomiztionOptions(race, sex) and rolling one valid
    // Choice per option. Skips choices flagged with NPC_ONLY (Flags bit 0)
    // to avoid awkward NPC-template appearances slipping into player bots.
    auto createInfo = std::make_shared<WorldPackets::Character::CharacterCreateInfo>();
    createInfo->Race  = race;
    createInfo->Class = charClass;
    createInfo->Sex   = gender;
    createInfo->Name  = normalized;

    if (customizationChosen)
    {
        for (auto const& [optionId, choiceId] : chosenCustomizations)
        {
            UF::ChrCustomizationChoice entry;
            entry.ChrCustomizationOptionID = optionId;
            entry.ChrCustomizationChoiceID = choiceId;
            createInfo->Customizations.push_back(entry);
        }
    }
    else
        for (UF::ChrCustomizationChoice const& c : RollCustomizations(race, gender, charClass))
            createInfo->Customizations.push_back(c);

    // Temporary BotSession owned by the bot account. Player::Create reads
    // GetSession()->GetAccountId() when writing the characters row, and
    // ValidateAppearance / IsARecruiter via GetSession() — all of which
    // are safe on a socketless BotSession. The session is discarded as
    // soon as this function returns; the actual login uses a fresh
    // BotSession created by BotSessionMgr::LoginBot.
    auto creationSession = std::make_shared<BotSession>(botAccountId, std::string(botAccountName));

    // Mirror the core's shared_ptr<Player> with cleanup deleter so the
    // Player is properly torn down (map, motion master, lock state) when it
    // goes out of scope.
    std::shared_ptr<Player> newChar(new Player(creationSession.get()), [](Player* p)
    {
        p->CleanupsBeforeDelete();
        delete p;
    });

    newChar->GetMotionMaster()->Initialize();

    ObjectGuid::LowType newGuidLow = sObjectMgr->GetGenerator<HighGuid::Player>().Generate();
    if (!newChar->Create(newGuidLow, createInfo.get()))
    {
        // Player::Create failed AFTER we may have acquired the name from
        // BotNamePool — release it so the slot returns to the pool.
        TC_LOG_ERROR("playerbot.v2", "[BotCharacterFactory] Player::Create refused {} (race {}, class {}, sex {}, {} customizations)",
                     normalized, race, charClass, gender, createInfo->Customizations.size());
        if (options.nameFromPool)
            Fleet::BotNamePool::Release(normalized);
        return {false, "Player::Create failed (race/class/appearance validation)", {}};
    }

    newChar->SetAtLoginFlag(AT_LOGIN_FIRST);   // grants starting items + cinematic on first login

    // The save commits asynchronously - the call returns before the
    // INSERT INTO characters has actually landed on the DB worker. Under
    // load (mass spawn after wipefleet), the caller's subsequent LoginBot
    // racing the async write produced "Player::LoadFromDB ... not found
    // in table characters". A previous fix attempted DirectCommitTransaction
    // for sync semantics but failed at runtime - several Player::SaveToDB
    // statements are flagged CONNECTION_ASYNC only and aren't loaded on the
    // sync connection (assertion failure: m_mStmt at MySQLConnection.cpp:224).
    //
    // The async path is the only one TC really supports for character save.
    // To avoid the LoginBot race, callers (BotPopulationManager::SpawnNew)
    // defer the LoginBot call by one world tick - by then the async worker
    // has committed and LoadFromDB sees the row. See BotPopulationManager
    // for the deferred-login queue.
    //
    // Built from the two-transaction SaveToDB overload (what SaveToDB(true)
    // does internally, what HandleCharCreateOpcode uses) so the surname
    // UPDATE rides the SAME transaction as the INSERT - ordering guaranteed
    // no matter how many DB workers the pool runs, where a separate
    // post-save Execute could land on a different connection first.
    //
    // Classic 1.60: surname from character creation ("Name Surname"), up to
    // 48 characters, same rule as the opcode handler (over-length cleared,
    // no CheckPlayerName).
    std::string sanitizedSurname = surname;
    if (utf8length(sanitizedSurname) > 48)
        sanitizedSurname.clear();
    CharacterDatabaseTransaction characterTransaction = CharacterDatabase.BeginTransaction();
    LoginDatabaseTransaction loginTransaction = LoginDatabase.BeginTransaction();
    newChar->SaveToDB(loginTransaction, characterTransaction, true);
    if (!sanitizedSurname.empty())
    {
        std::string escapedSurname = sanitizedSurname;
        CharacterDatabase.EscapeString(escapedSurname);
        characterTransaction->Append(Trinity::StringFormat(
            "UPDATE characters SET surname = '{}' WHERE guid = {}", escapedSurname, newGuidLow).c_str());
    }
    // The ForeverBot Creator waits for the database's answer (onCommitted) instead of a world tick, so it logs the bot in
    // only once the row is really stored and can report a failed commit.
    if (options.onCommitted)
        g_commitCallbacks.AddCallback(CharacterDatabase.AsyncCommitTransaction(characterTransaction))
            .AfterComplete([cb = options.onCommitted](bool success) { cb(success); });
    else
        CharacterDatabase.CommitTransaction(characterTransaction);
    LoginDatabase.CommitTransaction(loginTransaction);

    ObjectGuid newGuid = ObjectGuid::Create<HighGuid::Player>(newGuidLow);

    // Mirror the core's post-save bookkeeping (script hook + cache entry).
    sScriptMgr->OnPlayerCreate(newChar.get());
    sCharacterCache->AddCharacterCacheEntry(
        newGuid,
        botAccountId,                    // owner is the bot account, NOT the GM
        normalized,
        Gender(gender),
        race,
        charClass,
        newChar->GetLevel(),
        false /*isDeleted*/);
    if (!sanitizedSurname.empty())
        sCharacterCache->UpdateCharacterSurname(newGuid, sanitizedSurname);

    // Mark as a V2 bot. The shared_ptr deleter will run CleanupsBeforeDelete
    // on the Player when this function returns; the row in `characters` and
    // the entry in `playerbot_v2_character` persist.
    Services::Lifecycle().mark_as_bot(newGuidLow);

    // Bind the name pool entry to this character so future delete paths
    // (hygiene cron, .playerbot delete) can release the name on cleanup.
    // No-op if the name came from the syllable-gen fallback.
    if (options.nameFromPool)
        Fleet::BotNamePool::BindToCharacter(normalized, newGuidLow);

    // Update the pool's character-count cache so the next AcquireSlot
    // accounts for this new char (preventing 11+ chars on one account).
    Services::Accounts().note_character_added(botAccountId);

    // Update realmcharacters so this bot account's character count stays
    // accurate. Mirrors the LOGIN_REP_REALM_CHARACTERS query that core's
    // HandleCharCreateOpcode runs at the end of finalizeCharacterCreation.
    // Counts ALL chars on the account via a fresh SELECT (cheaper than
    // tracking deltas across our path which doesn't see core deletes).
    if (auto countResult = CharacterDatabase.PQuery(
            "SELECT COUNT(*) FROM characters WHERE account = {}", botAccountId))
    {
        const uint32 newCharCount = uint32(countResult->Fetch()[0].GetUInt64());
        LoginDatabase.PExecute(
            "REPLACE INTO realmcharacters (numchars, acctid, realmid) VALUES ({}, {}, {})",
            newCharCount, botAccountId, sRealmList->GetCurrentRealmId().Realm);
    }

    TC_LOG_INFO("playerbot.v2",
        "[BotCharacterFactory] Created bot character '{}' (guid {}, race {} class {} gender {}) on bot account '{}' (id {}) — requested by GM account {}",
        normalized, newGuid.ToString(), race, charClass, gender,
        botAccountName, botAccountId,
        ownerSession ? ownerSession->GetAccountId() : 0);

    return {true, {}, newGuid};
}

uint32 BotCharacterFactory::RepairAppearances()
{
    {
        std::lock_guard lock(g_templateLock);
        LoadAppearanceTemplates_locked();
    }

    QueryResult r = CharacterDatabase.Query(
        "SELECT c.guid, c.race, c.class, c.gender, cc.chrCustomizationOptionID, cc.chrCustomizationChoiceID "
        "FROM characters c JOIN playerbot_v2_account a ON a.account_id = c.account "
        "LEFT JOIN character_customizations cc ON cc.guid = c.guid ORDER BY c.guid");
    if (!r)
        return 0;

    struct BotAppearance
    {
        uint8 race = 0, cls = 0, gender = 0;
        std::vector<std::pair<uint32, uint32>> choices;
    };
    std::map<uint64, BotAppearance> bots;
    do
    {
        Field* f = r->Fetch();
        BotAppearance& b = bots[f[0].GetUInt64()];
        b.race = f[1].GetUInt8();
        b.cls = f[2].GetUInt8();
        b.gender = f[3].GetUInt8();
        if (!f[4].IsNull())
            b.choices.emplace_back(f[4].GetUInt32(), f[5].GetUInt32());
    } while (r->NextRow());

    uint32 repaired = 0;
    for (auto const& [guid, b] : bots)
    {
        if (IsBotAppearanceValid(b.race, b.gender, b.cls, b.choices))
            continue;
        std::vector<UF::ChrCustomizationChoice> fresh = RollCustomizations(b.race, b.gender, b.cls);
        // Runs at module init, before any bot logs in: write synchronously so a
        // login can never load the old rows.
        CharacterDatabase.DirectPExecute("DELETE FROM character_customizations WHERE guid = {}", guid);
        for (UF::ChrCustomizationChoice const& c : fresh)
            CharacterDatabase.DirectPExecute(
                "INSERT INTO character_customizations (guid, chrCustomizationOptionID, chrCustomizationChoiceID) VALUES ({}, {}, {})",
                guid, c.ChrCustomizationOptionID, c.ChrCustomizationChoiceID);
        ++repaired;
    }

    TC_LOG_INFO("server.loading", "[PlayerbotV2] Bot appearances: {} of {} bot characters repaired", repaired, uint32(bots.size()));
    return repaired;
}

} // namespace Playerbot::V2
