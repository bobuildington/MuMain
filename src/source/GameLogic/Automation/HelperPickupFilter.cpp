#include "stdafx.h"
#include "GameLogic/Automation/HelperPickupFilter.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/ItemCategories.h"
#include "MUHelper/MuHelperData.h"
#include "Data/GameData/ItemData/ItemDatabase.h"

namespace GameLogic::Automation
{
namespace
{
bool LegacyPickup(const MUHelper::ConfigData& config, ITEM* item)
{
    // Preserve legacy and offline behavior for saves containing both mode bits.
    if (config.bPickAllItems)
    {
        return true;
    }
    if (!config.bPickSelectItems)
    {
        return false;
    }

    if ((config.bPickZen && IsMoneyItem(item)) || (config.bPickJewel && GameLogic::Items::IsJewelItem(item)) ||
        (config.bPickAncient && IsAncientItem(item)) || (config.bPickExcellent && IsExcellentItem(item)))
    {
        return true;
    }

    if (config.bPickExtraItems)
    {
        const std::wstring displayName = GetItemDisplayName(item);
        for (const auto& keyword : config.aExtraItems)
        {
            if (displayName.find(keyword) != std::wstring::npos)
            {
                return true;
            }
        }
    }

    return false;
}
} // namespace

int HelperItemPriority(const MUHelper::ConfigData& config, ITEM* item)
{
    if (item == nullptr || !Data::Items::IsValidItemType(item->Type))
        return -1;
    static_assert(MUHelper::HelperItemGroupSize == MAX_ITEM_INDEX);
    const MUHelper::HelperLootItem facts{item->Type,
                                         item->Type / MAX_ITEM_INDEX,
                                         static_cast<int>(g_ItemDatabase.GetSlot(item->Type)),
                                         item->Level,
                                         item->HasLuck,
                                         IsExcellentItem(item),
                                         IsAncientItem(item)};
    return MUHelper::PickupPriority(facts, config.advanced.lootRules, config.advanced.restrictToRules,
                                    LegacyPickup(config, item));
}

bool ShouldPickUpHelperItem(const MUHelper::ConfigData& config, ITEM* item)
{
    return HelperItemPriority(config, item) >= 0;
}
} // namespace GameLogic::Automation
