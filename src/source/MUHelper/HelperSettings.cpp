#include "MUHelper/HelperSettings.h"

#include <algorithm>

namespace MUHelper
{
bool ValidSettings(const HelperSettings& settings)
{
    constexpr std::size_t MaximumRules = 64;
    return settings.lootRules.size() <= MaximumRules &&
           std::all_of(settings.lootRules.begin(), settings.lootRules.end(), ValidRule);
}
} // namespace MUHelper
