#include "MUHelper/HelperLootRule.h"

#include <algorithm>

namespace MUHelper
{
namespace
{
bool OptionMatches(int requirement, bool present)
{
    return requirement == -1 || (requirement == 1) == present;
}
} // namespace

bool MatchesIdentity(const HelperLootRule& rule, const HelperLootItem& item)
{
    return (rule.types.empty() || std::binary_search(rule.types.begin(), rule.types.end(), item.type)) &&
           (rule.type == -1 || rule.type == item.type) && (rule.group == -1 || rule.group == item.group) &&
           (rule.slot == -1 || rule.slot == item.slot);
}

bool Matches(const HelperLootRule& rule, const HelperLootItem& item)
{
    return MatchesIdentity(rule, item) && item.level >= rule.minimumLevel &&
           (rule.exactLevel == -1 || rule.exactLevel == item.level) && OptionMatches(rule.luck, item.luck) &&
           OptionMatches(rule.excellent, item.excellent) && OptionMatches(rule.ancient, item.ancient);
}

int PickupPriority(const HelperLootItem& item, const std::vector<HelperLootRule>& rules, bool restrictToRules,
                   bool legacyAccepts)
{
    int priority = -1;
    bool hasItemRule = false;
    for (const auto& rule : rules)
    {
        hasItemRule |= !rule.exclude && MatchesIdentity(rule, item);
        if (!Matches(rule, item))
            continue;
        if (rule.exclude)
            return -1;
        priority = std::max(priority, rule.priority);
    }
    return priority >= 0 ? priority : (!restrictToRules && legacyAccepts && !hasItemRule ? 0 : -1);
}

bool ValidRule(const HelperLootRule& rule)
{
    constexpr int EquipmentSlots = 11;
    constexpr int MaximumLevel = 15;
    constexpr int MaximumPriority = 9;
    constexpr std::size_t MaximumTypes = 200;
    constexpr std::size_t MaximumLabelBytes = 96;
    const auto option = [](int value) { return value >= -1 && value <= 1; };
    return rule.types.size() <= MaximumTypes && rule.label.size() <= MaximumLabelBytes &&
           std::all_of(rule.label.begin(), rule.label.end(), [](unsigned char c) { return c >= 32 && c != 127; }) &&
           std::is_sorted(rule.types.begin(), rule.types.end()) &&
           std::adjacent_find(rule.types.begin(), rule.types.end()) == rule.types.end() &&
           std::all_of(rule.types.begin(), rule.types.end(),
                       [](int type) { return type >= 0 && type < HelperItemGroupSize * HelperItemGroupCount; }) &&
           rule.type >= -1 && rule.type < HelperItemGroupSize * HelperItemGroupCount && rule.group >= -1 &&
           rule.group < HelperItemGroupCount && rule.slot >= -1 && rule.slot < EquipmentSlots &&
           rule.minimumLevel >= 0 && rule.minimumLevel <= MaximumLevel && rule.exactLevel >= -1 &&
           rule.exactLevel <= MaximumLevel && (rule.exactLevel < 0 || rule.exactLevel >= rule.minimumLevel) &&
           option(rule.luck) && option(rule.excellent) && option(rule.ancient) && rule.priority >= 0 &&
           rule.priority <= MaximumPriority;
}
} // namespace MUHelper
