#include "stdafx.h"
#include "MUHelper/HelperInventory.h"

#include "MUHelper/HelperSettings.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/InventoryExtension.h"
#include "Data/GameData/ItemData/ItemDatabase.h"

namespace MUHelper
{
namespace
{
int FreeCells()
{
    auto* control = g_pMyInventory->GetInventoryCtrl();
    int count = control ? control->GetEmptySlotCount() : 0;
    if (g_pMyInventoryExt && CharacterAttribute)
        for (int page = 0; page < std::min<int>(CharacterAttribute->InventoryExtensions, MAX_INVENTORY_EXT_COUNT);
             ++page)
            if (auto* extension = g_pMyInventoryExt->TryGetExtensionByInventoryIndex(MAX_MY_INVENTORY_INDEX +
                                                                                     page * MAX_INVENTORY_EXT_ONE))
                count += extension->GetEmptySlotCount();
    return count;
}
} // namespace

bool InventoryAllowsPickup(ITEM* item, int priority, const HelperSettings& settings)
{
    if (IsMoneyItem(item))
        return true;
    if (!g_pMyInventory)
        return settings.reserveCells == 0; // Headless callers retain legacy behavior.
    if (g_pMyInventory->FindEmptySlotIncludingExtensions(item) == -1)
        return false;
    const auto* definition = g_ItemDatabase.Find(item->Type);
    if (settings.reserveCells > 0 && priority < settings.scarcePriority && definition)
        return KeepsInventoryReserve(FreeCells(), definition->width * definition->height, priority, settings);
    return true;
}
} // namespace MUHelper
