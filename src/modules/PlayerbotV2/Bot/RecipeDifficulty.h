// RecipeDifficulty - Per-recipe skill-color resolver. One-time index built at
// module init from sSkillLineAbilityStore so bot logic rules can ask "is this recipe
// orange/yellow/green/gray for my current skill?" in O(1) without re-scanning
// the dbc on every tick.

#pragma once

#include "BotTypes.h"
#include <cstddef>
#include <cstdint>

namespace Playerbot {

enum class RecipeColor : uint8_t
{
    Unknown = 0,   // recipe not present in SkillLineAbility — treat as unknown skill gain
    Orange  = 1,   // 100% chance of skill-up
    Yellow  = 2,   // diminishing chance — sweet spot for skilling
    Green   = 3,   // low chance, last useful tier
    Gray    = 4    // no skill-up possible (current_skill >= TrivialSkillLineRankHigh)
};

struct RecipeMeta
{
    uint16 skill_line_id        = 0;
    int16  min_skill_line_rank  = 0;   // recipe locked below this skill
    int16  trivial_low          = 0;   // boundary between Yellow and Green
    int16  trivial_high         = 0;   // boundary between Green and Gray
};

// Lazily builds the spell_id → RecipeMeta index on first call. Safe to call
// repeatedly. Returns nullptr when the spell is not a profession recipe.
RecipeMeta const* FindRecipeMeta(uint32 spell_id);

// What a recipe item actually requires: the item's own RequiredSkill / RequiredSkillRank (what Player::CanUseItem checks)
// first, with RecipeMeta (SkillLineAbility) only as the fallback when the item carries no requirement of its own.
struct RecipeRequirement
{
    uint16 skill_line_id = 0;
    int32  min_rank      = 0;
    bool   from_item     = false;
};

inline RecipeRequirement ResolveRecipeRequirement(uint32 item_skill, uint32 item_rank, RecipeMeta const* meta)
{
    if (item_skill != 0)
        return RecipeRequirement{ uint16(item_skill), int32(item_rank), true };
    if (meta && meta->skill_line_id != 0)
        return RecipeRequirement{ meta->skill_line_id, int32(meta->min_skill_line_rank), false };
    return RecipeRequirement{};
}

// Unknown requirement: fail closed for vendor buying, fail open for bag learning (one try per lockout).
inline bool RecipeRequirementSatisfied(RecipeRequirement const& req, bool has_skill_line, uint16 skill_value,
                                       bool knows_recipe, bool fail_open_unknown)
{
    if (knows_recipe)
        return false;
    if (req.skill_line_id == 0)
        return fail_open_unknown;
    if (!has_skill_line)
        return false;
    return int32(skill_value) >= req.min_rank;
}

// Item effect facts used to resolve which recipe spell an item teaches, mirroring Spell::EffectLearnSpell.
inline constexpr uint32 kRecipeTriggerOnUse = 0;
inline constexpr uint32 kRecipeTriggerOnLearn = 6;

struct RecipeEffectInfo
{
    uint32 trigger_type = 0;
    uint32 spell_id = 0;
    uint32 use_learn_spell = 0;   // first LEARN_SPELL TriggerSpell on the ON_USE spell, 0 when none
};

// Resolution order matches the core learn effect: the first ON_USE spell's LEARN_SPELL TriggerSpell wins; otherwise an
// ON_LEARN effect supplies the recipe; otherwise that first ON_USE spell itself is treated as the recipe.
inline uint32 ResolveRecipeSpellFromEffects(RecipeEffectInfo const* effects, std::size_t count)
{
    if (!effects)
        return 0;
    uint32 fallback_on_use = 0;
    for (std::size_t i = 0; i < count; ++i)
        if (effects[i].trigger_type == kRecipeTriggerOnUse && effects[i].spell_id != 0)
        {
            if (effects[i].use_learn_spell != 0)
                return effects[i].use_learn_spell;
            fallback_on_use = effects[i].spell_id;
            break;
        }
    for (std::size_t i = 0; i < count; ++i)
        if (effects[i].trigger_type == kRecipeTriggerOnLearn && effects[i].spell_id != 0)
            return effects[i].spell_id;
    return fallback_on_use;
}

// The recipe spell a recipe item teaches (ON_USE LEARN_SPELL target, else ON_LEARN effect, else ON_USE spell); 0 = none known.
// Cached per item entry.
uint32 RecipeTeachesSpellFromItem(uint32 item_entry);

// Resolves the recipe a recipe item teaches and its requirement. False when the item teaches no recipe.
bool ItemRecipeRequirement(uint32 item_entry, RecipeRequirement& out_req, uint32* out_recipe = nullptr);

// Returns the recipe's color relative to the bot's current skill level. The
// thresholds in SkillLineAbility.dbc work like:
//   skill < min_skill_line_rank      → Unknown (recipe not yet learnable)
//   skill < trivial_low              → Orange  (between min and trivial_low)
//   skill < trivial_high             → Yellow  (low cap of trivial range)
//   skill < trivial_high + diff      → Green   (rough — TC uses ~25-rank window)
//   skill >= trivial_high            → Gray    (no skill-up)
// When trivial_low == trivial_high == 0 (degenerate envelope — typical for
// non-skill-up recipes like Glyph patterns or unauthored max-level recipes),
// returns Gray so skill-up rules skip it (a recipe with no envelope can never
// grant a point). Produce-item rules don't gate on color and can still fire it.
RecipeColor ResolveRecipeColor(uint32 spell_id, uint16 current_skill);

} // namespace Playerbot
