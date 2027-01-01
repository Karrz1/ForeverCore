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

#include "../../src/modules/PlayerbotV2/Api/GearSell.h"
#include <span>

using namespace Playerbot;

namespace
{
GearSellFacts BaseFacts()
{
    GearSellFacts f;
    f.in_bag = true;
    f.quality = 1;          // white
    f.item_class = 2;       // weapon
    f.inv_type = 13;        // one-hand weapon
    f.soulbound = false;
    return f;
}
}

TEST_CASE("GearSell: white gear sells when it is not worn and not an upgrade", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    CHECK(SellableGearCategory(f, GearSellCategory::White));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));

    f.upgrade = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.upgrade = false;
    f.beats_worn = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.beats_worn = false;
    f.in_bag = false;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
}

TEST_CASE("GearSell: protections keep quest, heirloom, refundable, tradeable and held gear", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    f.quest_protected = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.quest_protected = false;

    f.quality = 7;          // heirloom
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    f.quality = 1;

    f.guild_hold = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.guild_hold = false;

    f.refundable = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.refundable = false;

    f.bop_tradeable = true;
    f.soulbound = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
}

TEST_CASE("GearSell: class, slot and tool gates exclude non-gear and tools", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    f.item_class = 7;       // trade goods
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.item_class = 4;       // armor
    CHECK(SellableGearCategory(f, GearSellCategory::White));

    f.inv_type = 18;        // bag
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.inv_type = 19;        // tabard
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.inv_type = 4;         // shirt
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.inv_type = 0;         // non-equip
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.inv_type = 13;

    f.tool_exception = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    f.tool_exception = false;

    f.quality = 0;          // poor is grey junk, not a gear-sell category
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
}

TEST_CASE("GearSell: soulbound usable non-upgrade gear sells in its matching categories", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    f.soulbound = true;     // old sidegrade such as Weather-worn Boots or a replaced quest green
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::White));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));

    f.upgrade = true;       // an equip pick from the planner stays in the bags
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
    f.upgrade = false;

    f.quality = 2;          // BoE or soulbound green still sells when not a pick
    f.soulbound = false;
    CHECK(SellableGearCategory(f, GearSellCategory::Green));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    f.soulbound = true;
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::Green));

    f.quality = 3;          // soulbound rare stays a sell candidate when not a planner pick
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));

    f.quality = 4;          // soulbound epic is never a Bop or All sell candidate
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
    f.soulbound = false;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
}

TEST_CASE("GearSell: resist gear or fight cloak holds all gear sales regardless of bind state", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    CHECK(SellableGearCategory(f, GearSellCategory::White));
    f.gear_held = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));

    f.gear_held = false;
    f.soulbound = true;
    f.gear_held = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
}

TEST_CASE("GearSell: green sells both BoE and BoP non-upgrades and All is the union", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    f.quality = 2;
    CHECK(SellableGearCategory(f, GearSellCategory::Green));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));

    f.soulbound = true;
    CHECK(SellableGearCategory(f, GearSellCategory::Green));
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::All));

    f.tool_exception = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
}

TEST_CASE("GearSell: piece that beats worn gear ignoring level is kept at any category", "[gearsell]")
{
    // beats_worn is set live for current and future upgrades alike; required level does not narrow it.
    GearSellFacts f = BaseFacts();
    f.beats_worn = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));

    f.soulbound = true;     // soulbound future upgrade still beats worn gear
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));

    f.quality = 2;          // BoE green future upgrade also stays
    f.soulbound = false;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));

    // The current equip-pick fact and the future-upgrade fact block independently.
    f.quality = 1;
    f.upgrade = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.beats_worn = false;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.upgrade = false;
    CHECK(SellableGearCategory(f, GearSellCategory::White));
}

TEST_CASE("GearSell: no blanket near-level protection without beating worn gear", "[gearsell]")
{
    // The old for_later flag held every item up to 10 levels above the bot regardless of usefulness.
    // Required level is now judged live in BeatsWornIgnoringLevel; the pure rule sells non-upgrades.
    GearSellFacts f = BaseFacts();
    f.quality = 2;
    f.soulbound = true;
    CHECK(SellableGearCategory(f, GearSellCategory::Green));
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::All));
}

TEST_CASE("GearSell: an equip pick is kept only for the exact bag, slot and entry", "[gearsell]")
{
    GearSellKeepInfo const keep[] = { { 2, 5, 15933 } };
    std::span<GearSellKeepInfo const> const span(keep);
    CHECK(IsKeptEquipPick(span, 2, 5, 15933));
    CHECK_FALSE(IsKeptEquipPick(span, 2, 5, 6557));       // a displaced worn piece in the same slot
    CHECK_FALSE(IsKeptEquipPick(span, 2, 6, 15933));      // same entry moved to another slot
    CHECK_FALSE(IsKeptEquipPick(span, 3, 5, 15933));      // same slot in another bag
    CHECK_FALSE(IsKeptEquipPick(std::span<GearSellKeepInfo const>{}, 2, 5, 15933));
}
