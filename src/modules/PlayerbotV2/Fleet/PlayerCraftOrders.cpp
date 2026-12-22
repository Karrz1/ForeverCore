#include "PlayerCraftOrders.h"

#include "../Api/BotTradeShop.h"
#include "../Bot/BotIntent.h"
#include "../Bot/BotIntentEmitter.h"
#include "../Bot/BotRegistry.h"
#include "../Bot/BotSnapshot.h"
#include "../Bot/ClassicUpkeep.h"
#include "../Bot/PlayerCraftOrder.h"
#include "../Bot/RecipeDifficulty.h"   // recipe colour: the best skill-up recipe first (craft what you have)
#include "../Services.h"
#include "../Threading/IntentQueue.h"
#include "../Threading/SnapshotPublisher.h"

#include "Creature.h"      // vendor creatures: reagent buying from a vendor within 40 yards
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TradeData.h"
#include "TradePackets.h"
#include "World.h"
#include "WorldSession.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"

#include <algorithm>
#include <cctype>
#include <cmath>      // std::hypot: the walk to the reagent vendor
#include <list>
#include <utility>
#include <fmt/format.h>
#include <vector>

namespace Playerbot::V2::PlayerCraftOrders {
namespace {

namespace pc = ::Playerbot::V2::PlayerCraft;

constexpr std::uint32_t kMaxItems = 20;            // per order (fits one mail stack of most crafts)
constexpr std::uint32_t kMaxListed = 12;
constexpr std::uint32_t kCastGapMs = 2500;         // between two casts, long enough for a profession cast to finish and report
constexpr std::uint32_t kOrderDeadlineMs = 10u * 60u * 1000u;
constexpr std::uint32_t kMailWaitMs = 15000;       // for the mail intent to take the items out of the bags
constexpr std::uint32_t kMaxDismounts = 3;         // a rule that mounts the bot again is not fought for ever
constexpr std::uint32_t kExtraCasts = 3;           // casts beyond the plan before the order is given up (a cast can fail and be retried)
constexpr std::uint32_t kRoomWaitMs = 4000;        // for the make-room intent to clear bag rot before a full bag ends the order

enum class Phase : std::uint8_t { Crafting, Mailing, Buying };

struct Job
{
    std::uint64_t bot = 0;                // guid counter
    std::string requester;
    ObjectGuid requester_guid;
    std::uint32_t spell = 0;
    std::uint32_t item = 0;
    std::uint32_t yield = 1;
    std::uint32_t wanted = 0;             // items the plan promised
    std::uint32_t baseline = 0;           // the bot's stock of the item when the order was taken
    std::uint32_t casts_planned = 0;
    std::uint32_t casts_pushed = 0;
    std::uint32_t dismounts = 0;          // times the bot was told to get off its mount (a mounted caster is refused)
    std::uint32_t started_ms = 0;
    std::uint32_t last_cast_ms = 0;
    std::uint32_t mail_ms = 0;
    std::uint32_t mailing = 0;            // items handed to the mail intents
    std::uint32_t before_mail = 0;        // the bot's stock when the mail intents were pushed
    bool told_mana = false;               // the requester was told the bot drinks first
    bool by_trade = false;                // handed over in a trade window, not mailed (conjured, or he stood next to the bot)
    bool deliver = true;                  // false: a plain craft for the bot's own training, the items stay in its bags
    bool levelup = false;                 // "craft what you have": the best skill-up recipe each cast until the reagents run out
    // Buying phase: the missing reagents come from the vendor beside the bot before the craft starts.
    ObjectGuid vendor;
    std::string vendor_name;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> buy;   // item entry, count to buy there
    std::vector<std::pair<std::uint32_t, std::uint32_t>> rest;  // missing and not sold there
    std::size_t buy_done = 0;             // entries of `buy` already asked for
    std::uint32_t wanted_casts = 0;       // casts the request asked for: the plan again once the reagents are in
    std::uint32_t started_buy = 0;
    std::uint32_t next_move_ms = 0;
    std::uint32_t last_buy_ms = 0;
    std::uint32_t walk_ms = 0;             // last move toward the fire / station of a focus recipe (0 = none)
    Phase phase = Phase::Crafting;
};

std::vector<Job> g_jobs;

template <class T>
bool Push(Player const* bot, T body)
{
    BotId const id = bot->GetGUID().GetCounter();
    IntentQueue* q = Services::Registry().intents(id);
    IntentId* next = Services::Registry().next_intent_id(id);
    if (!q || !next)
        return false;
    BotIntentEmitter emit(q, id, /*source*/ 0, next);
    return emit.emit(WrapForIntentBody(std::move(body)));
}

void Say(Player const* bot, std::string const& to, std::string text)
{
    Push(bot, WhisperIntent{ to, std::move(text) });
}

std::string Lower(std::string s)
{
    for (char& c : s)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string ItemLink(ItemTemplate const* t)
{
    return fmt::format("[{}]", t->GetName(sWorld->GetDefaultDbcLocale()));
}

// Casts the bot's bags allow for this recipe right now.
std::uint32_t CastsPossible(Player const* bot, SpellInfo const* si)
{
    std::uint32_t casts = 1000;
    bool any = false;
    for (std::size_t i = 0; i < si->Reagent.size(); ++i)
    {
        std::int32_t const entry = si->Reagent[i];
        std::int16_t const need = si->ReagentCount[i];
        if (entry <= 0 || need <= 0)
            continue;
        any = true;
        casts = std::min<std::uint32_t>(casts, bot->GetItemCount(std::uint32_t(entry), false) / std::uint32_t(need));
    }
    return any ? casts : 1000u;   // no reagents: bounded by the item cap in PlanOrder
}

// Every item the bot can make with a recipe it knows.
std::vector<pc::Option> Options(Player const* bot)
{
    std::vector<pc::Option> out;
    BotId const id = bot->GetGUID().GetCounter();
    auto snap = Services::Snapshots().latest(id);
    if (!snap)
        return out;
    for (std::uint32_t spell : snap->spellbook.known_recipes)
    {
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!si)
            continue;
        for (SpellEffectInfo const& eff : si->GetEffects())
        {
            if (eff.Effect != SPELL_EFFECT_CREATE_ITEM || eff.ItemType == 0)
                continue;
            ItemTemplate const* t = sObjectMgr->GetItemTemplate(eff.ItemType);
            if (!t)
                continue;
            pc::Option o;
            o.spell = spell;
            o.item = eff.ItemType;
            o.yield = std::max<std::uint32_t>(1u, std::uint32_t(std::max(eff.CalcValueAsInt(bot), 1)));
            o.name = Lower(t->GetName(sWorld->GetDefaultDbcLocale()));
            o.rank = std::uint32_t(std::max(t->GetBaseRequiredLevel(), 0)) * 1000u + std::min<std::uint32_t>(t->GetBaseItemLevel(), 999u);
            if (si->SpellName)
                o.spell_name = Lower(si->SpellName->Str[sWorld->GetDefaultDbcLocale()]);
            if (::Playerbot::Classic::ConsumableKind kind = {}; ::Playerbot::Classic::IsMageConjure(spell, kind))
                o.conjured = kind == ::Playerbot::Classic::ConsumableKind::Drink ? pc::Conjured::Water : pc::Conjured::Food;
            out.push_back(std::move(o));
            break;
        }
    }
    return out;
}

// An item that binds when made (conjured mana gems) can never be given to the requester: left out of the list, refused up front.
bool BindsWhenMade(ItemTemplate const* t)
{
    return t && pc::DeliveryFor(false, t->GetBonding() == BIND_ON_ACQUIRE) == pc::Delivery::Bound;
}

// How the bot's stock of `item` can reach the requester.
pc::Delivery DeliveryOf(Player const* bot, std::uint32_t item)
{
    ItemTemplate const* t = sObjectMgr->GetItemTemplate(item);
    std::vector<Item*> const held = bot->GetItemListByEntry(item, false);
    return pc::DeliveryFor(t && t->HasFlag(ITEM_FLAG_CONJURED), !held.empty() && held.front()->IsSoulBound());
}

// A food / drink aura is up (the drink rule sat the bot down).
bool Drinking(Player const* bot)
{
    for (auto const& [id, app] : bot->GetAppliedAuras())
    {
        SpellSpecificType const spec = app->GetBase()->GetSpellInfo()->GetSpellSpecific();
        if (spec == SPELL_SPECIFIC_DRINK || spec == SPELL_SPECIFIC_FOOD_AND_DRINK)
            return true;
    }
    return false;
}

// ---- a recipe that needs a fire or a station ------------------------------------------------------------------------------
// The spell's required spell focus (a cooking fire, an anvil...) is in reach: the PROVIDE_SPELL_FOCUS aura, or a spell focus
// gameobject whose focus type and radius fit the bot (the core's own CastSpell test).
bool FocusInReachNow(Player* bot, std::uint32_t focus_type)
{
    if (bot->HasAuraTypeWithMiscvalue(SPELL_AURA_PROVIDE_SPELL_FOCUS, focus_type))
        return true;
    GameObject* go = nullptr;
    Trinity::GameObjectFocusCheck check(bot, focus_type);
    Trinity::GameObjectSearcher<Trinity::GameObjectFocusCheck> searcher(bot, go, check);
    Cell::VisitGridObjects(bot, searcher, 40.0f);
    return go != nullptr;
}

// The nearest spell focus of `focus_type` within `range` and a standing spot 2.5 yd off it that no flame trap covers: the bot
// walks to the fire itself and keeps clear of the flames.
bool FireStandSpot(Player* bot, std::uint32_t focus_type, float range, float& ox, float& oy, float& oz)
{
    std::list<GameObject*> gos;
    Trinity::GameObjectInRangeCheck rcheck(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), range);
    Trinity::GameObjectListSearcher<Trinity::GameObjectInRangeCheck> searcher(bot, gos, rcheck);
    Cell::VisitGridObjects(bot, searcher, range);
    GameObject* fire = nullptr;
    float best_d = range + 1.0f;
    for (GameObject* go : gos)
    {
        if (!go || !go->isSpawned() || go->GetGoType() != GAMEOBJECT_TYPE_SPELL_FOCUS) continue;
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || std::uint32_t(info->GetSpellFocusType()) != focus_type) continue;
        float const d = bot->GetDistance(go);
        if (d < best_d) { best_d = d; fire = go; }
    }
    if (!fire)
        return false;
    std::list<GameObject*> traps;
    Trinity::GameObjectInRangeCheck tcheck(fire->GetPositionX(), fire->GetPositionY(), fire->GetPositionZ(), 12.0f);
    Trinity::GameObjectListSearcher<Trinity::GameObjectInRangeCheck> tsearcher(bot, traps, tcheck);
    Cell::VisitGridObjects(bot, tsearcher, 12.0f);
    float const fx = fire->GetPositionX(), fy = fire->GetPositionY(), fz = fire->GetPositionZ();
    float base = std::atan2(bot->GetPositionY() - fy, bot->GetPositionX() - fx);
    if (std::hypot(bot->GetPositionX() - fire->GetPositionX(), bot->GetPositionY() - fire->GetPositionY()) < 0.5f) base = 0.0f;
    ox = fx + 2.5f * std::cos(base);
    oy = fy + 2.5f * std::sin(base);
    oz = fz;
    for (int k = 0; k < 12; ++k)
    {
        float const a = base + float(k) * (float(M_PI) / 6.0f);
        float const px = fx + 2.5f * std::cos(a), py = fy + 2.5f * std::sin(a);
        bool bad = false;
        for (GameObject const* t : traps)
        {
            if (!t || t->GetGoType() != GAMEOBJECT_TYPE_TRAP) continue;
            GameObjectTemplate const* ti = t->GetGOInfo();
            if (!ti || !ti->trap.spell || !ti->trap.radius) continue;
            SpellInfo const* tsi = sSpellMgr->GetSpellInfo(ti->trap.spell, DIFFICULTY_NONE);
            if (!tsi || tsi->IsPositive()) continue;
            float const r = t->GetOwnerGUID().IsEmpty() ? float(ti->trap.radius) : ti->trap.radius / 2.0f;
            if (std::hypot(px - t->GetPositionX(), py - t->GetPositionY()) < r + 1.0f) { bad = true; break; }
        }
        if (bad) continue;
        float const z = fire->GetMapHeight(px, py, fz + 2.0f);
        ox = px; oy = py; oz = (z > INVALID_HEIGHT && std::fabs(z - fz) < 2.5f) ? z : fz;
        break;
    }
    return true;
}

// A recipe that asks for a spell focus this bot is not in reach of: this tick went to walking there instead of casting.
// `no_fire` is set when no focus of that type stands within 40 yd, so the order can say why it ends.
bool WalkToFocus(Player* bot, std::uint32_t spell, std::uint32_t now_ms, std::uint32_t& walk_ms, bool& no_fire)
{
    SpellInfo const* si = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!si || !si->RequiresSpellFocus)
        return false;
    if (FocusInReachNow(bot, si->RequiresSpellFocus))
        return false;
    float sx = 0.f, sy = 0.f, sz = 0.f;
    if (!FireStandSpot(bot, si->RequiresSpellFocus, 40.0f, sx, sy, sz))
    {
        no_fire = true;
        return true;
    }
    if (walk_ms == 0 || now_ms - walk_ms >= 1500u)
    {
        if (bot->IsMounted())
            Push(bot, DismountIntent{});
        Push(bot, MoveToIntent{ sx, sy, sz, true });
        walk_ms = now_ms ? now_ms : 1u;
    }
    return true;
}

// The mana one cast of `spell` costs the bot now, 0 for a spell without a mana cost.
std::uint32_t ManaCost(Player const* bot, std::uint32_t spell)
{
    SpellInfo const* si = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!si)
        return 0;
    for (SpellPowerCost const& cost : si->CalcPowerCost(bot, si->GetSchoolMask()))
        if (cost.Power == POWER_MANA)
            return std::uint32_t(std::max(cost.Amount, 0));
    return 0;
}

// One cast's items fit in the bags now. A cast whose item does not fit is refused before it goes out (CastBlockedByOwnState).
bool Fits(Player* bot, Job const& j)
{
    ItemPosCountVec dest;
    return bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, j.item, std::max<std::uint32_t>(1, j.yield)) == EQUIP_ERR_OK;
}

// The order is ready and goes by trade: when the requester stands within reach and neither is trading, the bot opens the window
// itself as a player would (CMSG_INITIATE_TRADE; the handler makes every check), and TradeShop puts the item in. True: it opened.
bool OpenTradeWith(Player* bot, Player* requester)
{
    if (!bot || !requester || bot->GetTradeData() || requester->GetTradeData() || requester->GetMap() != bot->GetMap()
        || !bot->IsWithinDistInMap(requester, TRADE_DISTANCE - 1.0f))
        return false;
    WorldPacket packet(CMSG_INITIATE_TRADE);
    WorldPackets::Trade::InitiateTrade init(std::move(packet));
    init.Guid = requester->GetGUID();
    bot->GetSession()->HandleInitiateTradeOpcode(init);
    return bot->GetTradeData() != nullptr;
}

void Finish(Job const& j, Player const* bot, std::string const& text)
{
    if (bot)
        Say(bot, j.requester, text);
    TC_LOG_INFO("playerbot.v2", "[craft_order] bot {} for {}: {}", j.bot, j.requester, text);
}

} // namespace

std::vector<pc::Option> KnownOptions(Player const* bot)
{
    return bot ? Options(bot) : std::vector<pc::Option>{};
}

std::uint32_t CastsNow(Player const* bot, std::uint32_t spell)
{
    SpellInfo const* si = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    return bot && si ? CastsPossible(bot, si) : 0u;
}

std::uint32_t MaxItems()
{
    return kMaxItems;
}

// ---- missing reagents and the vendor that sells them ----
// Reagents `casts` casts of `si` need that the bot does not carry (item entry, how many).
std::vector<std::pair<std::uint32_t, std::uint32_t>> MissingReagents(Player const* bot, SpellInfo const* si, std::uint32_t casts)
{
    std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
    if (!bot || !si)
        return out;
    for (std::size_t i = 0; i < si->Reagent.size(); ++i)
    {
        std::int32_t const entry = si->Reagent[i];
        std::int16_t const need = si->ReagentCount[i];
        if (entry <= 0 || need <= 0)
            continue;
        std::uint32_t const want = std::uint32_t(need) * casts;
        std::uint32_t const have = bot->GetItemCount(std::uint32_t(entry), false);
        if (have < want)
            out.emplace_back(std::uint32_t(entry), want - have);
    }
    return out;
}

// The nearest vendor within `yards` that sells at least one item of `missing`; `sells` is the affordable part it sells and `paid` the
// coin for it. A vendor further than `yards` is not considered (the bot walks to the one found).
Creature* NearestReagentVendor(Player* bot, std::vector<std::pair<std::uint32_t, std::uint32_t>> const& missing, float yards,
                               std::vector<std::pair<std::uint32_t, std::uint32_t>>& sells, std::uint32_t& paid)
{
    sells.clear();
    paid = 0;
    if (!bot || missing.empty())
        return nullptr;
    std::list<Creature*> pcreatures;
    FindCreatureOptions opt;
    opt.IgnorePhases = false;
    bot->GetCreatureListWithOptionsInGrid(pcreatures, yards, opt);
    Creature* best = nullptr;
    float best_d = yards + 1.0f;
    std::uint64_t const money = bot->GetMoney();
    for (Creature* c : pcreatures)
    {
        if (!c || !c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_VENDOR) || c->IsHostileTo(bot) || c->GetMap() != bot->GetMap())
            continue;
        VendorItemData const* goods = c->GetVendorItems();
        if (!goods || goods->Empty())
            continue;
        std::vector<std::pair<std::uint32_t, std::uint32_t>> can;
        std::uint64_t cost_total = 0;
        for (auto const& m : missing)
        {
            for (std::uint32_t slot = 0; slot < goods->GetItemCount(); ++slot)
            {
                VendorItem const* vi = goods->GetItem(slot);
                if (!vi || vi->item != m.first || vi->ExtendedCost || vi->PlayerConditionId)
                    continue;
                ItemTemplate const* tmpl = sObjectMgr->GetItemTemplate(vi->item);
                if (!tmpl || !tmpl->GetBuyPrice())
                    continue;
                std::uint64_t const cost = std::uint64_t(tmpl->GetBuyPrice()) * m.second;
                if (cost_total + cost > money)
                    break;   // cannot afford that one: try the next missing item
                can.emplace_back(m.first, m.second);
                cost_total += cost;
                break;
            }
        }
        if (can.empty())
            continue;
        float const d = bot->GetDistance(c);
        if (d < best_d)
        {
            best_d = d;
            best = c;
            sells = can;
            paid = std::uint32_t(cost_total);
        }
    }
    return best;
}

// The best skill-up recipe the bot can cast now: Orange first, then Yellow, then Green; Gray gives no skill and is skipped. Every
// profession alike (cooking, alchemy, leatherworking, smelting...): a recipe is a recipe in known_recipes.
pc::Option const* PickLevelUpRecipe(Player* bot, std::vector<pc::Option> const& opts)
{
    pc::Option const* pick = nullptr;
    RecipeColor best = RecipeColor::Gray;
    for (pc::Option const& o : opts)
    {
        SpellInfo const* si = sSpellMgr->GetSpellInfo(o.spell, DIFFICULTY_NONE);
        if (!si || CastsPossible(bot, si) == 0)
            continue;
        ::Playerbot::RecipeMeta const* meta = ::Playerbot::FindRecipeMeta(o.spell);
        if (!meta || !meta->skill_line_id)
            continue;
        RecipeColor const c = ::Playerbot::ResolveRecipeColor(o.spell, std::uint16_t(bot->GetSkillValue(meta->skill_line_id)));
        if (c == RecipeColor::Gray || c == RecipeColor::Unknown)
            continue;
        if (!pick || std::uint8_t(c) < std::uint8_t(best))
        {
            pick = &o;
            best = c;
        }
    }
    return pick;
}

bool Order(Player* requester, Player* bot, std::string const& text)
{
    // Order words: "craft for me X" / "make for me X" hand the result over; "craft X", "craft all",
    // "craft what you have" are for the bot's own training and keep the items; "all" or "what you have" means as many as the
    // reagents and the bags allow. "make X" is "craft X".
    std::string norm = Lower(text);
    bool deliver = false;
    for (char const* sfx : { " for me", " for us" })
        if (std::size_t const p = norm.find(sfx); p != std::string::npos)
        {
            deliver = true;
            norm.erase(p, std::string(sfx).size());
        }
    if (norm.rfind("make ", 0) == 0)
        norm = "craft " + norm.substr(5);
    bool const what_you_have = norm.find("what you have") != std::string::npos || norm.find("what i have") != std::string::npos
        || norm.find("what you've got") != std::string::npos || norm.find("what u have") != std::string::npos
        || norm.find("what you got") != std::string::npos;
    if (what_you_have)
        norm = "craft";
    bool all_word = false;
    for (std::size_t p = 0; (p = norm.find("all", p)) != std::string::npos;)
    {
        bool const lb = p == 0 || norm[p - 1] == ' ';
        bool const rb = p + 3 >= norm.size() || norm[p + 3] == ' ';
        if (lb && rb)
        {
            all_word = true;
            norm.erase(p, 3);
            while (p < norm.size() && norm[p] == ' ') norm.erase(p, 1);
        }
        else
            p += 3;
    }
    while (!norm.empty() && norm.back() == ' ') norm.pop_back();
    bool const levelup = norm == "craft";
    if (all_word && !levelup)
        norm += " 999";   // as many as the reagents allow: ParseRequest clamps the count to kMaxItems
    pc::Request req = pc::ParseRequest(norm, kMaxItems);
    if (levelup)
    {
        req.type = pc::Kind::Craft;
        req.count = kMaxItems;
        req.name.clear();
    }
    if (req.type == pc::Kind::None)
        return false;
    std::string const to = requester->GetName();

    std::vector<pc::Option> const opts = Options(bot);
    if (levelup)
    {
        // "craft what you have" / "craft all": the best skill-up recipe the bags can cast now, Orange then Yellow then Green,
        // every profession; no hand-over — the items stay in the bot's bags (idle loop in Tick).
        pc::Option const* pick = PickLevelUpRecipe(bot, opts);
        if (!pick)
        {
            Say(bot, to, "Nothing to craft: no recipe whose reagents are in my bags still gives skill.");
            return true;
        }
        ItemTemplate const* const lt = sObjectMgr->GetItemTemplate(pick->item);
        Job j;
        j.bot = bot->GetGUID().GetCounter();
        j.requester = to;
        j.requester_guid = requester->GetGUID();
        j.spell = pick->spell;
        j.item = pick->item;
        j.yield = pick->yield;
        j.deliver = false;
        j.levelup = true;
        j.wanted = 40;   // casts per order
        j.started_ms = GameTime::GetGameTimeMS();
        g_jobs.push_back(j);
        Say(bot, to, fmt::format("crafting what I have to skill up: making {} while the reagents last",
                                 lt ? ItemLink(lt) : std::string("the recipe")));
        TC_LOG_INFO("playerbot.v2", "[craft_order] level-up order for {}: spell {} item {}", bot->GetName(), pick->spell, pick->item);
        return true;
    }
    if (req.type == pc::Kind::List)
    {
        std::uint32_t listed = 0, total = 0;
        for (pc::Option const& o : opts)
        {
            SpellInfo const* si = sSpellMgr->GetSpellInfo(o.spell, DIFFICULTY_NONE);
            if (!si || CastsPossible(bot, si) == 0 || BindsWhenMade(sObjectMgr->GetItemTemplate(o.item)))
                continue;
            ++total;
            if (listed >= kMaxListed)
                continue;
            ItemTemplate const* t = sObjectMgr->GetItemTemplate(o.item);
            Say(bot, to, fmt::format("I can make {} (up to {} now)", t ? ItemLink(t) : std::string("?"), std::min(CastsPossible(bot, si) * o.yield, kMaxItems)));
            ++listed;
        }
        if (total == 0)
            Say(bot, to, "I can't make anything with what I carry.");
        else if (total > listed)
            Say(bot, to, fmt::format("...and {} more", total - listed));
        return true;
    }

    int const idx = pc::Match(req, opts, requester->GetLevel());
    if (idx < 0)
    {
        Say(bot, to, "I don't know a recipe for that.");
        return true;
    }
    pc::Option const& o = opts[std::size_t(idx)];
    SpellInfo const* si = sSpellMgr->GetSpellInfo(o.spell, DIFFICULTY_NONE);
    ItemTemplate const* t = sObjectMgr->GetItemTemplate(o.item);
    if (!si || !t)
    {
        Say(bot, to, "I can't make that right now.");
        return true;
    }
    if (BindsWhenMade(t))
    {
        Say(bot, to, fmt::format("{} is soulbound once it is made, I can't give it to you.", ItemLink(t)));
        return true;
    }
    for (Job const& j : g_jobs)
        if (j.bot == bot->GetGUID().GetCounter())
        {
            Say(bot, to, "I'm still busy with an order, ask me again in a moment.");
            return true;
        }

    std::uint32_t const carried = bot->GetItemCount(o.item, false);
    pc::Plan const plan = pc::PlanOrder({ req.count, o.yield, kMaxItems, CastsPossible(bot, si), pc::CarryRoom(t->GetMaxCount(), carried) });
    if (plan.refusal)
    {
        if (std::string_view(plan.refusal) == "already_carried")
        {
            // A unique item (a conjured Mana Jade): a second cast would make nothing, so the one it carries is handed over by trade.
            if (carried > 0 && pc::DeliveryFor(t->HasFlag(ITEM_FLAG_CONJURED), false) == pc::Delivery::Trade)
            {
                TradeShop::StoreDelivery(bot, requester->GetGUID(), o.item);
                Say(bot, to, fmt::format("I already carry {}, I can only hold one. Open a trade with me and I'll hand it over.", ItemLink(t)));
            }
            else
                Say(bot, to, fmt::format("I already carry {} and can only hold one.", ItemLink(t)));
            return true;
        }
        if (std::string_view(plan.refusal) == "no_reagents")
        {
            // Missing reagents: a vendor within 40 yards that sells them is walked to and bought from, then the
            // craft starts; when no vendor sells them, the names of what is missing go back to the requester.
            std::uint32_t const casts_wanted = std::max<std::uint32_t>(1u, (req.count + o.yield - 1u) / o.yield);
            std::vector<std::pair<std::uint32_t, std::uint32_t>> const missing = MissingReagents(bot, si, casts_wanted);
            std::vector<std::pair<std::uint32_t, std::uint32_t>> sells;
            std::uint32_t paid = 0;
            Creature* const vendor = NearestReagentVendor(bot, missing, 40.0f, sells, paid);
            auto const names = [](std::vector<std::pair<std::uint32_t, std::uint32_t>> const& list) -> std::string
            {
                std::string out;
                for (auto const& m : list)
                    if (ItemTemplate const* r = sObjectMgr->GetItemTemplate(m.first))
                        out += fmt::format("{}{} x{}", out.empty() ? "" : ", ", ItemLink(r), m.second);
                return out;
            };
            if (!vendor)
            {
                Say(bot, to, fmt::format("I'm missing reagents for {}: {}. No vendor sells them close by; trade them to me and ask again.",
                                         ItemLink(t), names(missing)));
                return true;
            }
            Job j;
            j.bot = bot->GetGUID().GetCounter();
            j.requester = to;
            j.requester_guid = requester->GetGUID();
            j.spell = o.spell;
            j.item = o.item;
            j.yield = o.yield;
            j.deliver = deliver;
            j.wanted_casts = casts_wanted;
            j.phase = Phase::Buying;
            j.vendor = vendor->GetGUID();
            j.vendor_name = vendor->GetName();
            j.buy = sells;
            for (auto const& m : missing)
            {
                bool sold = false;
                for (auto const& b : sells)
                    if (b.first == m.first) { sold = true; break; }
                if (!sold)
                    j.rest.emplace_back(m);
            }
            j.started_ms = GameTime::GetGameTimeMS();
            g_jobs.push_back(j);
            std::string msg = fmt::format("buying reagents from {}: {}", vendor->GetName(), names(sells));
            if (!j.rest.empty())
                msg += fmt::format(" (still need {} after that)", names(j.rest));
            Say(bot, to, msg);
            TC_LOG_INFO("playerbot.v2", "[craft_order] {} buys reagents for {} from {} ({}): {}", bot->GetName(), ItemLink(t),
                        vendor->GetName(), vendor->GetEntry(), msg);
            return true;
        }
        else
            Say(bot, to, "That's more than I make in one order.");
        return true;
    }

    // Will the bags take it? A cast whose item does not fit is refused before it goes out (API CastBlockedByOwnState,
    // API_ITEM_AT_LIMIT), and the order used to end in "no item came out" with no reason (Gun's water, 2026-11-08).
    bool room_first = false;   // the bags are full: the bot clears what it may first, and says only that
    {
        ItemPosCountVec dest;
        InventoryResult const room = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, o.item, std::max<std::uint32_t>(1, o.yield));
        if (room != EQUIP_ERR_OK)
        {
            TC_LOG_INFO("playerbot.v2", "[craft_order] {} can't store item {} x{}: InventoryResult {} (limit category {}, max count {}, "
                        "free slots {})", bot->GetName(), o.item, o.yield, uint32(room), t->GetItemLimitCategory(), t->GetMaxCount(),
                        bot->GetFreeInventorySlotCount());
            if (room == EQUIP_ERR_INV_FULL || room == EQUIP_ERR_BAG_FULL)
            {
                Push(bot, MakeBagRoomIntent{ 2 });
                Say(bot, to, fmt::format("My bags are full, let me make some room first for {}.", ItemLink(t)));
                room_first = true;
            }
            else
            {
                Say(bot, to, fmt::format("I can't carry any more {} right now.", ItemLink(t)));
                return true;
            }
        }
    }

    // A conjured item can't be mailed, and a player standing next to the bot wants it now: those go by trade, and the bot says so.
    // Only a "for me" order hands anything over: a plain craft keeps the items for the bot's own training.
    bool const by_trade = deliver && (DeliveryOf(bot, o.item) != pc::Delivery::Mail || t->HasFlag(ITEM_FLAG_CONJURED)
        || (requester->GetMap() == bot->GetMap() && bot->IsWithinDistInMap(requester, 30.0f)));

    Job j;
    j.bot = bot->GetGUID().GetCounter();
    j.requester = to;
    j.requester_guid = requester->GetGUID();
    j.spell = o.spell;
    j.item = o.item;
    j.yield = o.yield;
    j.wanted = plan.items;
    j.baseline = bot->GetItemCount(o.item, false);
    j.casts_planned = plan.casts;
    j.by_trade = by_trade;
    j.deliver = deliver;
    j.started_ms = GameTime::GetGameTimeMS();
    g_jobs.push_back(j);
    char const* const how = by_trade ? "trade it to you" : "mail it to you";
    if (!room_first)
    {
        if (!deliver)
            Say(bot, to, fmt::format("Making {} x{} for my own training, I keep it.", ItemLink(t), plan.items));
        else
            Say(bot, to, plan.items > req.count
            ? fmt::format("One cast makes {}, so I'm making {} x{} and will hand them over when done.", o.yield, ItemLink(t), plan.items)
            : plan.trimmed
            ? fmt::format("I can make {} of the {} you asked for with my reagents; I'll {} when done.", plan.items, ItemLink(t), how)
            : fmt::format("Making {} x{}, I'll {} when done.", ItemLink(t), plan.items, how));
    }
    TC_LOG_INFO("playerbot.v2", "[craft_order] queued: {} for {} item {} x{} (spell {}, {} casts, {} per cast)", bot->GetName(), to, o.item, plan.items, o.spell, plan.casts, o.yield);
    return true;
}

void Tick(std::uint32_t now_ms)
{
    for (std::size_t i = 0; i < g_jobs.size();)
    {
        Job& j = g_jobs[i];
        Player* bot = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(j.bot));
        bool done = false;
        if (!bot)
        {
            if (now_ms - j.started_ms > kOrderDeadlineMs)
            {
                Finish(j, nullptr, "bot gone, order dropped");
                done = true;
            }
        }
        else
        {
            std::uint32_t const have = bot->GetItemCount(j.item, false);
            std::uint32_t const crafted = have > j.baseline ? have - j.baseline : 0;
            if (j.levelup)
            {
                // "craft what you have": each cast the best skill-up recipe the bags can cast now (colour can change as the skill
                // rises); every profession; done when no recipe still gives skill or the order's casts are spent.
                bool const out_of_time = now_ms - j.started_ms > kOrderDeadlineMs;
                if (out_of_time || j.casts_pushed >= j.wanted)
                {
                    Finish(j, bot, fmt::format("done, I made {} cast(s) for skill", j.casts_pushed));
                    done = true;
                }
                else if (!bot->IsNonMeleeSpellCast(false) && !bot->IsInCombat() && bot->IsAlive()
                    && now_ms - j.last_cast_ms >= kCastGapMs)
                {
                    std::vector<pc::Option> const lvl_opts = Options(bot);
                    pc::Option const* pick = PickLevelUpRecipe(bot, lvl_opts);
                    if (!pick)
                    {
                        Finish(j, bot, fmt::format("done, made {} cast(s); nothing left that still gives skill", j.casts_pushed));
                        done = true;
                    }
                    else
                    {
                        j.spell = pick->spell;
                        j.item = pick->item;
                        j.yield = pick->yield;
                        if (!Fits(bot, j))
                        {
                            Finish(j, bot, "my bags are full");
                            done = true;
                        }
                        else if (bool no_fire = false; WalkToFocus(bot, j.spell, now_ms, j.walk_ms, no_fire))
                        {
                            if (no_fire)
                            {
                                Finish(j, bot, "I need a cooking fire for that.");
                                done = true;
                            }
                        }
                        else
                        {
                            if (bot->IsMounted())
                                Push(bot, DismountIntent{});
                            if (Push(bot, CastSpellIntent{ j.spell, ObjectGuid::Empty, true }))
                            {
                                ++j.casts_pushed;
                                j.last_cast_ms = now_ms ? now_ms : 1u;
                            }
                        }
                    }
                }
            }
            else if (j.phase == Phase::Buying)
            {
                // Missing reagents bought from the vendor found at order time: walk to him, buy each missing item, then craft.
                bool const out_of_time = now_ms - j.started_ms > kOrderDeadlineMs;
                Creature* vendor = bot->GetMap() ? bot->GetMap()->GetCreature(j.vendor) : nullptr;
                if (out_of_time || !vendor || !vendor->IsAlive())
                {
                    Finish(j, bot, "I couldn't reach the vendor for the reagents.");
                    done = true;
                }
                else if (bot->GetDistance(vendor) > 5.0f)
                {
                    if (now_ms - j.next_move_ms >= 2500u)
                    {
                        j.next_move_ms = now_ms ? now_ms : 1u;
                        float const dx = bot->GetPositionX() - vendor->GetPositionX();
                        float const dy = bot->GetPositionY() - vendor->GetPositionY();
                        float const len = std::max(0.01f, std::hypot(dx, dy));
                        Push(bot, MoveToIntent{ vendor->GetPositionX() + dx / len * 3.0f,
                                                vendor->GetPositionY() + dy / len * 3.0f, vendor->GetPositionZ(), true });
                    }
                }
                else if (j.buy_done < j.buy.size())
                {
                    if (now_ms - j.last_buy_ms >= 1500u)
                    {
                        auto const& b = j.buy[j.buy_done];
                        Push(bot, VendorBuyByEntryIntent{ j.vendor, b.first, b.second });
                        j.last_buy_ms = now_ms ? now_ms : 1u;
                        ++j.buy_done;
                    }
                }
                else if (now_ms - j.last_buy_ms >= 2000u)
                {
                    // bought (the vendor had his time to answer): plan the craft with what the bags hold now
                    SpellInfo const* const bsi = sSpellMgr->GetSpellInfo(j.spell, DIFFICULTY_NONE);
                    ItemTemplate const* const bt = sObjectMgr->GetItemTemplate(j.item);
                    std::uint32_t const casts_now = bsi ? CastsPossible(bot, bsi) : 0u;
                    if (casts_now == 0 || !bt)
                    {
                        Finish(j, bot, "I couldn't buy the reagents (the vendor would not sell them).");
                        done = true;
                    }
                    else
                    {
                        Player* const reqp = ObjectAccessor::FindConnectedPlayer(j.requester_guid);
                        j.phase = Phase::Crafting;
                        j.casts_planned = std::min(j.wanted_casts, casts_now);
                        j.wanted = j.casts_planned * j.yield;
                        j.baseline = bot->GetItemCount(j.item, false);
                        j.started_ms = now_ms;
                        j.last_cast_ms = 0;
                        j.by_trade = j.deliver && (DeliveryOf(bot, j.item) != pc::Delivery::Mail || bt->HasFlag(ITEM_FLAG_CONJURED)
                            || (reqp && reqp->GetMap() == bot->GetMap() && bot->IsWithinDistInMap(reqp, 30.0f)));
                        Say(bot, j.requester, fmt::format("got the reagents, making {} x{} now", ItemLink(bt), j.wanted));
                        TC_LOG_INFO("playerbot.v2", "[craft_order] {} got reagents from {}, making {} x{}", bot->GetName(),
                                    j.vendor_name, j.item, j.wanted);
                    }
                }
            }
            else if (j.phase == Phase::Crafting)
            {
                bool const out_of_time = now_ms - j.started_ms > kOrderDeadlineMs;
                bool const gave_up = j.casts_pushed >= j.casts_planned + kExtraCasts && !bot->IsNonMeleeSpellCast(false)
                    && now_ms - j.last_cast_ms >= kCastGapMs;
                if (crafted >= j.wanted || out_of_time || gave_up)
                {
                    if (crafted == 0)
                    {
                        ItemTemplate const* t = sObjectMgr->GetItemTemplate(j.item);
                        TC_LOG_INFO("playerbot.v2",
                            "[craft_order] no item came out: bot {} spell {} known {} casts {} carried {} maxcount {} mounted {} mana {} dismounts {}",
                            j.bot, j.spell, bot->HasSpell(j.spell), j.casts_pushed, have, t ? t->GetMaxCount() : 0u, bot->IsMounted(),
                            bot->GetPower(POWER_MANA), j.dismounts);
                        if (have > 0 && DeliveryOf(bot, j.item) == pc::Delivery::Trade)
                        {
                            // The bot already carries one and the data does not call it unique: the cast made nothing, so that one goes over by trade.
                            TradeShop::StoreDelivery(bot, j.requester_guid, j.item);
                            Finish(j, bot, fmt::format("I already carry {} and can't make another. Open a trade with me and I'll hand it over.", ItemLink(t)));
                        }
                        else
                            Finish(j, bot, "I couldn't make that (no item came out), sorry.");
                        done = true;
                    }
                    else if (!j.deliver)
                    {
                        ItemTemplate const* const dt = sObjectMgr->GetItemTemplate(j.item);
                        Finish(j, bot, fmt::format("done, I made {} x{}", dt ? ItemLink(dt) : std::string("the item"), crafted));
                        done = true;
                    }
                    else if (pc::Delivery const how = DeliveryOf(bot, j.item); how != pc::Delivery::Mail || j.by_trade)
                    {
                        // The mail refuses a conjured item, and a requester at hand gets it now: it goes over in a trade window,
                        // which the bot opens itself when he is within reach.
                        std::string const link = ItemLink(sObjectMgr->GetItemTemplate(j.item));
                        if (how == pc::Delivery::Bound)
                            Finish(j, bot, fmt::format("I made {}, but it is soulbound to me and I cannot give it away.", link));
                        else
                        {
                            TradeShop::StoreDelivery(bot, j.requester_guid, j.item);
                            if (OpenTradeWith(bot, ObjectAccessor::FindConnectedPlayer(j.requester_guid)))
                                Finish(j, bot, fmt::format("Here you go, {}.", link));
                            else
                                Finish(j, bot, fmt::format("I made {}. Open a trade with me and I'll hand it over.", link));
                        }
                        done = true;
                    }
                    else
                    {
                        // mail exactly what was made, stack by stack
                        std::uint32_t left = std::min(crafted, j.wanted);
                        j.before_mail = have;
                        for (Item* it : bot->GetItemListByEntry(j.item, false))
                        {
                            if (!left)
                                break;
                            std::uint32_t const n = std::min(left, it->GetCount());
                            if (Push(bot, MailSendItemIntent{ j.requester, it->GetGUID(), n, 0, 0, "Your crafted order", "Made to order." }))
                            {
                                left -= n;
                                j.mailing += n;
                            }
                        }
                        j.phase = Phase::Mailing;
                        j.mail_ms = now_ms;
                    }
                }
                else if (!bot->IsNonMeleeSpellCast(false) && !bot->IsInCombat() && bot->IsAlive() && now_ms - j.last_cast_ms >= kCastGapMs)
                {
                    if (!Fits(bot, j))
                    {
                        // Full bags: every cast would be refused, and the order used to end in "no item came out" after four of
                        // them (Gun's water, 2026-11-09). The make-room intent had its chance; nothing it may throw away was left.
                        if (now_ms - j.started_ms >= kRoomWaitMs)
                        {
                            ItemTemplate const* t = sObjectMgr->GetItemTemplate(j.item);
                            TC_LOG_INFO("playerbot.v2", "[craft_order] {} bags full for item {} x{} (free slots {}): order ended before a cast",
                                        bot->GetName(), j.item, j.yield, bot->GetFreeInventorySlotCount());
                            Finish(j, bot, fmt::format("My bags are full, so I can't make {}. I need to sell or drop something first.",
                                                       t ? ItemLink(t) : std::string("that")));
                            g_jobs.erase(g_jobs.begin() + std::ptrdiff_t(i));
                            continue;
                        }
                    }
                    else if (pc::WaitForMana(Drinking(bot), bot->GetPower(POWER_MANA), bot->GetMaxPower(POWER_MANA), ManaCost(bot, j.spell)))
                    {
                        // Not a cast: the give-up count stands still while the bot drinks (the order deadline still runs).
                        if (!j.told_mana)
                        {
                            Say(bot, j.requester, "I'm out of mana, I'll drink first and then finish your order.");
                            j.told_mana = true;
                        }
                    }
                    else if (bool no_fire = false; WalkToFocus(bot, j.spell, now_ms, j.walk_ms, no_fire))
                    {
                        // Out of the fire's / station's reach: walking there (WalkToFocus pushed the move); no cast this tick.
                        if (no_fire)
                        {
                            Finish(j, bot, "I need a cooking fire for that.");
                            done = true;
                        }
                    }
                    else if (bot->IsMounted() && j.dismounts < kMaxDismounts)
                    {
                        // The spell code refuses every cast of a mounted caster (NOT_MOUNTED): get off first.
                        Push(bot, DismountIntent{});
                        ++j.dismounts;
                    }
                    else
                    {
                        // exact rank: the recipe asked for, not the highest rank the bot knows (that one makes another item and the order would never see it)
                        Push(bot, CastSpellIntent{ j.spell, ObjectGuid::Empty, true });
                        ++j.casts_pushed;
                    }
                    j.last_cast_ms = now_ms;
                }
            }
            else
            {
                std::uint32_t const gone = j.before_mail > have ? j.before_mail - have : 0;
                if (gone >= j.mailing)
                {
                    Finish(j, bot, fmt::format("Mailed {} to you.", j.mailing));
                    done = true;
                }
                else if (now_ms - j.mail_ms > kMailWaitMs)
                {
                    TradeShop::StoreDelivery(bot, j.requester_guid, j.item);
                    Finish(j, bot, fmt::format("I made it but the mail failed ({} of {} left my bags); open a trade with me and I'll hand it over.", gone, j.mailing));
                    done = true;
                }
            }
        }
        if (done)
            g_jobs.erase(g_jobs.begin() + std::ptrdiff_t(i));
        else
            ++i;
    }
}

std::uint32_t Pending()
{
    return std::uint32_t(g_jobs.size());
}

std::uint32_t PendingFor(std::uint64_t bot_low)
{
    return std::uint32_t(std::count_if(g_jobs.begin(), g_jobs.end(), [bot_low](Job const& j) { return j.bot == bot_low; }));
}

} // namespace Playerbot::V2::PlayerCraftOrders
