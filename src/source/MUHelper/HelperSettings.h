#pragma once

#include "MUHelper/HelperLootRule.h"

#include <array>
#include <vector>

namespace MUHelper
{
struct HelperSettings
{
    std::vector<HelperLootRule> lootRules;
    bool restrictToRules = false;
    int reserveCells = 0;
    int scarcePriority = 1;
    bool smartCombat = false;
    std::array<int, 3> singlePriority{0, 1, 2};
    std::array<int, 3> areaPriority{2, 1, 0};
    int areaMonsterCount = 3;
    int manaReservePercent = 0;
    int agReservePercent = 0;
    bool manaPotion = false;
    int manaPotionPercent = 30;
    int potionIntervalMs = 250;
    int emergencyStopPercent = 0;
};

bool ValidSettings(const HelperSettings& settings);
bool CanSpendResource(double available, double maximum, double cost, int reservePercent);
// Admission rules; the caller still checks the native inventory rectangle and available potion item.
bool KeepsInventoryReserve(int emptyCells, int itemCells, int priority, const HelperSettings& settings);
bool AtResourceThreshold(double current, double maximum, int percent);
bool ValidHelperTile(double x, double y);
} // namespace MUHelper
