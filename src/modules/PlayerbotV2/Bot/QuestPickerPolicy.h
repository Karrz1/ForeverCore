#pragma once

#include <algorithm>

namespace Playerbot::QuestPickerPolicy
{
    // A same-map turn-in is worth a small detour over repeatable local work.
    inline constexpr float kTurnInBiasYards = 250.0f;

    // How much nearer a challenger has to be before a previously picked local
    // objective is abandoned. The distance-proportional floor also covers long
    // flights whose cheap straight-line estimates change quickly while moving.
    inline float StickyAdvantageYards(float heldDistance)
    {
        return std::max(150.0f, heldDistance * 0.25f);
    }

    // Decide between the nearest same-map completed-quest turn-in and the
    // nearest same-map actionable objective. A turn-in kept from the previous
    // build gets the same asymmetric hysteresis as a kept work objective.
    // Without it, the threshold T <= W + 250 wiped the remembered choice on
    // the turn-in tick, so the next slightly different estimate flipped back
    // to work and the bot ran between the two objectives.
    inline bool PreferSameMapTurnIn(bool haveTurnIn, float turnInDistance,
                                    bool haveLocalWork, float localWorkDistance,
                                    bool heldTurnIn)
    {
        if (!haveTurnIn)
            return false;
        if (!haveLocalWork)
            return true;

        float bias = kTurnInBiasYards;
        if (heldTurnIn)
            bias += StickyAdvantageYards(turnInDistance);
        return turnInDistance <= localWorkDistance + bias;
    }
}
