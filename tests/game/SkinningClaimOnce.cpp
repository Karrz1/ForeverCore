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

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
std::string ReadSourceFile(char const* relative)
{
    std::ifstream in(std::filesystem::path(TC_SOURCE_DIR) / relative, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}
}

TEST_CASE("Skinning: cast start rejects a corpse already marked as skinned", "[SkinningClaimOnce]")
{
    std::string const spell = ReadSourceFile("src/server/game/Spells/Spell.cpp");
    std::size_t const start = spell.find("case SPELL_EFFECT_SKINNING:");
    std::size_t const end = spell.find("case SPELL_EFFECT_OPEN_LOCK:", start);
    REQUIRE(start != std::string::npos);
    REQUIRE(end != std::string::npos);
    std::string const block = spell.substr(start, end - start);

    std::size_t const already = block.find("UNIT_FLAG3_ALREADY_SKINNED");
    std::size_t const unskinnable = block.find("SPELL_FAILED_TARGET_UNSKINNABLE");
    std::size_t const not_looted = block.find("SPELL_FAILED_TARGET_NOT_LOOTED");
    REQUIRE(already != std::string::npos);
    REQUIRE(unskinnable != std::string::npos);
    REQUIRE(not_looted != std::string::npos);
    CHECK(already < unskinnable);
    CHECK(already < not_looted);
    CHECK(unskinnable < not_looted);
}

TEST_CASE("Skinning: in-flight completion returns before claiming the corpse and creating loot", "[SkinningClaimOnce]")
{
    std::string const effects = ReadSourceFile("src/server/game/Spells/SpellEffects.cpp");
    std::size_t const start = effects.find("void Spell::EffectSkinning()");
    std::size_t const end = effects.find("\nvoid Spell::", start + 1);
    REQUIRE(start != std::string::npos);
    REQUIRE(end != std::string::npos);
    std::string const body = effects.substr(start, end - start);

    std::size_t const already = body.find("HasUnitFlag3(UNIT_FLAG3_ALREADY_SKINNED)");
    std::size_t const claim = body.find("SetUnitFlag3(UNIT_FLAG3_ALREADY_SKINNED)");
    std::size_t const loot = body.find("m_personalLoot");
    std::size_t const guard_return = body.find("return;", already);
    REQUIRE(already != std::string::npos);
    REQUIRE(claim != std::string::npos);
    REQUIRE(loot != std::string::npos);
    REQUIRE(guard_return != std::string::npos);
    CHECK(already < guard_return);
    CHECK(guard_return < claim);
    CHECK(already < loot);
}
