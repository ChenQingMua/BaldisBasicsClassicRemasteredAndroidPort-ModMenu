#pragma once

namespace bb {

bool PrepareItems();
bool PrepareText();

void ReplayPendingItems();

bool SetAutoUseItem(bool enabled);
bool IsAutoUseItemRunning();

bool SetInfiniteItems(bool enabled);
bool IsInfiniteItemsEnabled();

bool SetRgbText(bool enabled);
bool IsRgbText();

bool SetForceUppercase(bool enabled);
bool IsForceUppercase();

}
