// PetTrainingBudget - Classic hunter pet training point arithmetic shared by the pet trainer pass and its unit tests.
#pragma once

#include <cstdint>

namespace Playerbot {

// A rank costs its price minus what the lower rank of the same chain already cost, so upgrading pays only the difference.
inline std::uint32_t PetTrainingIncrementalCost(std::uint32_t new_cost, std::uint32_t known_chain_cost)
{
    return new_cost > known_chain_cost ? new_cost - known_chain_cost : 0u;
}

inline bool PetTrainingFits(std::uint32_t used, std::uint32_t total, std::uint32_t incremental)
{
    return used <= total && incremental <= total - used;
}

} // namespace Playerbot
