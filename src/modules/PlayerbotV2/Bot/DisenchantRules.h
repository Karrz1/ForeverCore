// SPDX-License-Identifier: GPL-2.0-or-later
// DisenchantRules - what goes to the enchanter and how much of it (Session/EnchantDesk, Session/GroupOrders DISENCHANT_ALL).
// Pure, tested in tests/game/ClassicDisenchantRules.cpp.

#pragma once

#include <cstdint>

namespace Playerbot::V2::DisenchantRules {

// How many pieces the others may bring an enchanter with `free` bag slots: two stay open for what comes out.
constexpr std::uint32_t kDustSlots = 2;
constexpr std::uint32_t Room(std::uint32_t free) { return free > kDustSlots ? free - kDustSlots : 0; }
// A piece the game refuses to take apart this often is given up.
constexpr std::uint32_t kApartTries = 5;

struct Piece
{
    std::uint32_t quality = 0;        // 2 green, 3 blue, 4 purple
    bool gear = false;                // a weapon or armour
    bool bound = false;
    bool quest = false;
    std::uint32_t skill_needed = 0;   // Enchanting skill the disenchant takes
    bool can_be = false;              // the game has a disenchant result for it
    bool wanted = false;              // a bot of the group or the player would wear it, now or within a few levels
};

// `handed`: the piece changes hands for it (then it may not be soulbound). `max_quality`: Playerbot.Enchanter.MaxQuality.
constexpr bool ToDisenchant(Piece const& p, std::uint32_t skill, std::uint32_t max_quality, bool handed)
{
    return p.gear && p.can_be && !p.quest && !p.wanted && p.quality >= 2 && p.quality <= max_quality && p.quality <= 4 && skill >= p.skill_needed
        && !(handed && p.bound);
}

} // namespace Playerbot::V2::DisenchantRules
