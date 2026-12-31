// SPDX-License-Identifier: GPL-2.0-or-later
// GearSell - pure decision logic for the explicit gear cleanup orders (sell bop, sell white, sell green, sell gear).
// Live facts are gathered for one bag item by the caller. Gear is only ever sold when it sits in a bag, is not a
// protected piece (quest, heirloom/account-bound, refundable, BOP-tradeable, guild order), is a real weapon or armour
// piece, is not a profession tool, is not an upgrade or a near-level piece, and either is not soulbound, cannot be worn
// at all, or is outclassed by what the bot wears in every slot it could go in. Tested in tests/game/ClassicGearSell.cpp.
#pragma once

#include <cstdint>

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
    bool can_use = false;           // bot can equip it now
    bool for_later = false;         // usable once the bot gains the level, within 10 levels
    bool upgrade = false;           // would beat or fill the worn slot
    bool gear_held = false;         // raid resist gear or fight cloak hold gear sales (any bind state)
    bool outclassed = false;        // worn gear beats it by a clear margin in every slot it could go in
    std::uint32_t quality = 0;      // 0 poor, 1 normal, 2 uncommon, 3 rare, ... 7 heirloom
    std::uint32_t item_class = 0;   // 2 weapon, 4 armor
    std::uint32_t inv_type = 0;     // 0 non-equip, 4 body, 18 bag, 19 tabard
};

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
    if (f.tool_exception || f.upgrade || f.for_later)
        return false;
    if (f.quality == 0 || f.quality == 7)
        return false;
    if (f.soulbound && f.can_use && !f.outclassed)
        return false;
    return true;
}

inline bool SellableGearCategory(GearSellFacts const& f, GearSellCategory category)
{
    bool const common = GearSellCommon(f);
    bool const bop = common && f.soulbound && f.quality >= 1;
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
