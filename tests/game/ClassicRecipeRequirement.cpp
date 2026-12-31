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

#include "../../src/modules/PlayerbotV2/Bot/RecipeDifficulty.h"

using namespace Playerbot;

TEST_CASE("RecipeRequirement: the recipe item's own skill fields win over RecipeMeta", "[recipe]")
{
    RecipeMeta meta;
    meta.skill_line_id = 185;
    meta.min_skill_line_rank = 20;
    RecipeRequirement req = ResolveRecipeRequirement(185, 50, &meta);
    CHECK(req.from_item);
    CHECK(req.skill_line_id == 185);
    CHECK(req.min_rank == 50);
    // Cooking 50 beside a vendor: learnable; Cooking 49 is not, even though the stale meta row said 20.
    CHECK(RecipeRequirementSatisfied(req, true, 50, false, false));
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 49, false, false));
}

TEST_CASE("RecipeRequirement: zero item fields fall back to RecipeMeta", "[recipe]")
{
    RecipeMeta meta;
    meta.skill_line_id = 185;
    meta.min_skill_line_rank = 20;
    RecipeRequirement req = ResolveRecipeRequirement(0, 0, &meta);
    CHECK_FALSE(req.from_item);
    CHECK(req.skill_line_id == 185);
    CHECK(req.min_rank == 20);
    CHECK(RecipeRequirementSatisfied(req, true, 20, false, false));
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 19, false, false));
}

TEST_CASE("RecipeRequirement: no requirement is unknown, fails closed for vendors and open for bags", "[recipe]")
{
    RecipeRequirement req = ResolveRecipeRequirement(0, 0, nullptr);
    CHECK(req.skill_line_id == 0);
    CHECK_FALSE(RecipeRequirementSatisfied(req, false, 0, false, false));
    CHECK(RecipeRequirementSatisfied(req, false, 0, false, true));
    CHECK_FALSE(RecipeRequirementSatisfied(req, false, 0, true, true));
}

TEST_CASE("RecipeRequirement: learned skills, recipe knowledge and missing skill line", "[recipe]")
{
    RecipeRequirement req = ResolveRecipeRequirement(185, 50, nullptr);
    CHECK_FALSE(RecipeRequirementSatisfied(req, false, 60, false, false));   // profession not trained
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 60, true, false));     // already known
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 0, false, false));     // skill line known but value zero
    CHECK(RecipeRequirementSatisfied(req, true, 60, false, false));
}

TEST_CASE("RecipeRequirement: item effects resolve the taught spell like the core learn effect", "[recipe]")
{
    // Classic cooking recipe item 6325: shared ON_USE spell 402265 carries no LEARN_SPELL; ON_LEARN teaches 7751.
    RecipeEffectInfo const recipe_item[] = {
        { kRecipeTriggerOnUse, 402265, 0 },
        { kRecipeTriggerOnLearn, 7751, 0 },
    };
    CHECK(ResolveRecipeSpellFromEffects(recipe_item, 2) == 7751);

    // An ON_USE spell with a LEARN_SPELL TriggerSpell wins exclusively over ON_LEARN.
    RecipeEffectInfo const exclusive[] = {
        { kRecipeTriggerOnUse, 402265, 111 },
        { kRecipeTriggerOnLearn, 222, 0 },
    };
    CHECK(ResolveRecipeSpellFromEffects(exclusive, 2) == 111);

    // Legacy direct-recipe item whose ON_USE spell is the recipe itself.
    RecipeEffectInfo const legacy[] = { { kRecipeTriggerOnUse, 4242, 0 } };
    CHECK(ResolveRecipeSpellFromEffects(legacy, 1) == 4242);

    // Only the first ON_USE spell is cast by the item; a later ON_USE spell never overrides it.
    RecipeEffectInfo const second_use[] = {
        { kRecipeTriggerOnUse, 4242, 0 },
        { kRecipeTriggerOnUse, 4343, 555 },
    };
    CHECK(ResolveRecipeSpellFromEffects(second_use, 2) == 4242);
    RecipeEffectInfo const first_use_plus_learn[] = {
        { kRecipeTriggerOnUse, 4242, 0 },
        { kRecipeTriggerOnUse, 4343, 555 },
        { kRecipeTriggerOnLearn, 7751, 0 },
    };
    CHECK(ResolveRecipeSpellFromEffects(first_use_plus_learn, 3) == 7751);

    RecipeEffectInfo const use_target[] = { { kRecipeTriggerOnUse, 402265, 555 } };
    CHECK(ResolveRecipeSpellFromEffects(use_target, 1) == 555);

    RecipeEffectInfo const learn_only[] = { { kRecipeTriggerOnLearn, 7753, 0 } };
    CHECK(ResolveRecipeSpellFromEffects(learn_only, 1) == 7753);

    RecipeEffectInfo const multiple_learn[] = {
        { kRecipeTriggerOnLearn, 0, 0 },
        { kRecipeTriggerOnLearn, 7771, 0 },
        { kRecipeTriggerOnLearn, 7772, 0 },
    };
    CHECK(ResolveRecipeSpellFromEffects(multiple_learn, 3) == 7771);

    RecipeEffectInfo const zero_spell[] = { { kRecipeTriggerOnUse, 0, 0 }, { kRecipeTriggerOnLearn, 0, 0 } };
    CHECK(ResolveRecipeSpellFromEffects(zero_spell, 2) == 0);
    CHECK(ResolveRecipeSpellFromEffects(nullptr, 0) == 0);

    // Resolved 7751 is the known recipe, so both vendor and bag checks refuse it.
    RecipeMeta meta;
    meta.skill_line_id = 185;
    meta.min_skill_line_rank = 1;
    RecipeRequirement const req = ResolveRecipeRequirement(185, 1, &meta);
    bool const known = ResolveRecipeSpellFromEffects(recipe_item, 2) == 7751;
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 300, known, false));
    CHECK_FALSE(RecipeRequirementSatisfied(req, true, 300, known, true));
}
