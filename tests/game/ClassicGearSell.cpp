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
    f.can_use = true;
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
    f.for_later = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    f.for_later = false;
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
    f.can_use = false;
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

TEST_CASE("GearSell: soulbound gear is sold only when unusable or outclassed", "[gearsell]")
{
    GearSellFacts f = BaseFacts();
    f.soulbound = true;
    f.can_use = true;
    f.outclassed = false;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));

    f.outclassed = true;
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::White));

    f.outclassed = false;
    f.can_use = false;
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::White));

    f.quality = 4;          // epic, unusable
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::White));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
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
    f.outclassed = true;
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
    f.outclassed = true;
    CHECK(SellableGearCategory(f, GearSellCategory::Green));
    CHECK(SellableGearCategory(f, GearSellCategory::Bop));
    CHECK(SellableGearCategory(f, GearSellCategory::All));

    f.tool_exception = true;
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::Green));
    CHECK_FALSE(SellableGearCategory(f, GearSellCategory::All));
}
