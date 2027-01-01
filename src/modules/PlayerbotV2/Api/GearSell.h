// SPDX-License-Identifier: GPL-2.0-or-later
// GearSell - pure decision logic for the explicit gear cleanup orders (sell bop, sell white, sell green, sell gear).
// Live facts are gathered for one bag item by the caller. Gear is only ever sold when it sits in a bag, is not a
// protected piece (quest, heirloom/account-bound, refundable, BOP-tradeable, guild order), is a real weapon or armour
// piece, is not a profession tool, is not an equip-pick or a piece that beats worn gear ignoring required level.
// Explicit cleanup orders sell unused soulbound gear too; the equip planner's picks are passed in so a piece the bot
// will not equip is not kept forever, and the live worn-gear comparison keeps a future upgrade until a better piece
// is equipped. Tested in tests/game/ClassicGearSell.cpp.
#pragma once

#include <cstdint>
#include <span>

namespace Playerbot {

enum class GearSellCategory : std::uint8_t
{
    Bop = 0,
    White = 1,
    Green = 2,
    All = 3,
};

struct GearSellFacts
{
    bool in_bag = false;
    bool quest_protected = false;   // quest item, quest-bound, starts a quest, heirloom, or account-bound
    bool guild_hold = false;        // held for a guild order
    bool soulbound = false;
    bool bop_tradeable = false;
    bool refundable = false;
    bool tool_exception = false;    // profession tools and fishing poles
    bool beats_worn = false;        // beats worn gear ignoring required level (current or future)
    bool upgrade = false;           // an equip pick the bot plans to wear first
    bool gear_held = false;         // raid resist gear or fight cloak hold gear sales (any bind state)
    std::uint32_t quality = 0;      // 0 poor, 1 normal, 2 uncommon, 3 rare, ... 7 heirloom
    std::uint32_t item_class = 0;   // 2 weapon, 4 armor
    std::uint32_t inv_type = 0;     // 0 non-equip, 4 body, 18 bag, 19 tabard
};

// One equip pick from Gear::PlanEquipOrder, identifying the bag item by bag, slot and entry. All three are needed:
// after a successful swap the displaced worn piece lands in the pick's bag slot, and it must not inherit the keep.
struct GearSellKeepInfo
{
    std::uint8_t bag = 0;
    std::uint8_t slot = 0;
    std::uint32_t entry = 0;
};

inline bool IsKeptEquipPick(std::span<GearSellKeepInfo const> keep, std::uint8_t bag, std::uint8_t slot, std::uint32_t entry)
{
    for (GearSellKeepInfo const& k : keep)
        if (k.bag == bag && k.slot == slot && k.entry == entry)
            return true;
    return false;
}

inline bool GearSellCommon(GearSellFacts const& f)
{
    if (!f.in_bag || f.guild_hold || f.quest_protected || f.bop_tradeable || f.refundable)
        return false;
    if (f.gear_held)
        return false;
    if (f.item_class != 2 && f.item_class != 4)
        return false;
    if (f.inv_type == 0 || f.inv_type == 4 || f.inv_type == 18 || f.inv_type == 19)
        return false;
    if (f.tool_exception || f.upgrade || f.beats_worn)
        return false;
    if (f.quality == 0 || f.quality == 7)
        return false;
    return true;
}

inline bool SellableGearCategory(GearSellFacts const& f, GearSellCategory category)
{
    bool const common = GearSellCommon(f);
    // Soulbound sales stay capped at Rare, as the old outclassed gate was; epics and legendaries are never explicit pickups.
    bool const bop = common && f.soulbound && f.quality >= 1 && f.quality <= 3;
    bool const white = common && f.quality == 1;
    bool const green = common && f.quality == 2;
    switch (category)
    {
        case GearSellCategory::Bop:   return bop;
        case GearSellCategory::White: return white;
        case GearSellCategory::Green: return green;
        case GearSellCategory::All:   return bop || white || green;
    }
    return false;
}

} // namespace Playerbot
