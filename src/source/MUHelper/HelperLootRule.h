#pragma once

#include <vector>
#include <string>

namespace MUHelper
{
inline constexpr int HelperItemGroupSize = 512;
inline constexpr int HelperItemGroupCount = 16;
struct HelperLootRule
{
    // Explicit lookup results, e.g. all five Grand Soul pieces. Empty retains legacy selectors.
    std::vector<int> types;
    std::string label;
    // -1 means any. Type is the stable client item id, group is its item family.
    int type = -1;
    int group = -1;
    int slot = -1;
    int minimumLevel = 0;
    int exactLevel = -1;
    // -1 any, 0 absent, 1 present.
    int luck = -1;
    int excellent = -1;
    int ancient = -1;
    int priority = 1;
    bool exclude = false;
};

struct HelperLootItem
{
    int type;
    int group;
    int slot;
    int level;
    bool luck;
    bool excellent;
    bool ancient;
};

bool Matches(const HelperLootRule& rule, const HelperLootItem& item);
bool MatchesIdentity(const HelperLootRule& rule, const HelperLootItem& item);
// -1 rejects. Exclusions win even over pick-all; a matching inclusion supplies its priority.
int PickupPriority(const HelperLootItem& item, const std::vector<HelperLootRule>& rules, bool restrictToRules,
                   bool legacyAccepts);
bool ValidRule(const HelperLootRule& rule);
} // namespace MUHelper
