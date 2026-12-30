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

#include "../../src/modules/PlayerbotV2/Api/PetTrainingBudget.h"

using namespace Playerbot;

TEST_CASE("PetTrainingBudget: upgrading a rank costs only the difference", "[pettraining]")
{
    CHECK(PetTrainingIncrementalCost(60, 10) == 50);   // new rank 60, chain already paid 10
    CHECK(PetTrainingIncrementalCost(25, 25) == 0);    // same rank re-teach is free
    CHECK(PetTrainingIncrementalCost(10, 25) == 0);    // lower rank never costs
    CHECK(PetTrainingIncrementalCost(10, 0) == 10);    // first rank of the chain
}

TEST_CASE("PetTrainingBudget: a teach fits only within the free points", "[pettraining]")
{
    CHECK(PetTrainingFits(19, 60, 41));   // exactly the free points
    CHECK_FALSE(PetTrainingFits(19, 60, 42));
    CHECK(PetTrainingFits(60, 60, 0));    // free spell at a full budget
    CHECK_FALSE(PetTrainingFits(61, 60, 0));   // over budget already: no teach
    CHECK(PetTrainingFits(0, 60, 60));
}
