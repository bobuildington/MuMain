#pragma once

#include "MUHelper/HelperLootRule.h"

namespace MUHelper
{
struct HelperSettings
{
    std::vector<HelperLootRule> lootRules;
};

bool ValidSettings(const HelperSettings& settings);
} // namespace MUHelper
