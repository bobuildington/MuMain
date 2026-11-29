#pragma once

typedef struct tagITEM ITEM;
namespace MUHelper
{
struct HelperSettings;
bool InventoryAllowsPickup(ITEM* item, int priority, const HelperSettings& settings);
} // namespace MUHelper
