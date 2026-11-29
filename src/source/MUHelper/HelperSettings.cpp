#include "MUHelper/HelperSettings.h"

#include <algorithm>
#include <cmath>

namespace MUHelper
{
bool ValidSettings(const HelperSettings& settings)
{
    constexpr std::size_t MaximumRules = 64;
    constexpr int MaximumCells = 240;
    const auto percent = [](int value) { return value >= 0 && value <= 100; };
    const auto order = [](std::array<int, 3> value)
    {
        std::sort(value.begin(), value.end());
        return value == std::array<int, 3>{0, 1, 2};
    };
    return settings.lootRules.size() <= MaximumRules &&
           std::all_of(settings.lootRules.begin(), settings.lootRules.end(), ValidRule) && settings.reserveCells >= 0 &&
           settings.reserveCells <= MaximumCells && settings.scarcePriority >= 0 && settings.scarcePriority <= 9 &&
           order(settings.singlePriority) && order(settings.areaPriority) && settings.areaMonsterCount >= 2 &&
           settings.areaMonsterCount <= 20 && percent(settings.manaReservePercent) &&
           percent(settings.agReservePercent) && percent(settings.manaPotionPercent) &&
           settings.potionIntervalMs >= 250 && settings.potionIntervalMs <= 10000 &&
           settings.emergencyStopPercent >= 0 && settings.emergencyStopPercent <= 50;
}

bool CanSpendResource(double available, double maximum, double cost, int reservePercent)
{
    if (!std::isfinite(available) || !std::isfinite(maximum) || !std::isfinite(cost) || available < 0 || maximum < 0 ||
        cost < 0 || reservePercent < 0 || reservePercent > 100)
        return false;
    return available >= cost && available - cost >= maximum * reservePercent / 100.0;
}

bool KeepsInventoryReserve(int emptyCells, int itemCells, int priority, const HelperSettings& settings)
{
    if (emptyCells < 0 || itemCells <= 0 || itemCells > emptyCells || priority < 0)
        return false;
    return priority >= settings.scarcePriority || emptyCells - itemCells >= settings.reserveCells;
}

bool AtResourceThreshold(double current, double maximum, int percent)
{
    return std::isfinite(current) && std::isfinite(maximum) && current >= 0 && maximum > 0 && percent >= 0 &&
           percent <= 100 && current * 100 <= maximum * percent;
}

bool ValidHelperTile(double x, double y)
{
    constexpr double MapTiles = 256;
    return std::isfinite(x) && std::isfinite(y) && x >= 0 && y >= 0 && x < MapTiles && y < MapTiles;
}
} // namespace MUHelper
