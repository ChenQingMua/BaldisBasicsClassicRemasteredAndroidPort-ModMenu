#include "misc.h"

#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include <atomic>

#include "And64InlineHook.hpp"
#include "il2cpp.h"
#include "log.h"
#include "manager.h"

namespace bb {

namespace {

void (*g_origRemoveItem)(void* self, int index) = nullptr;
void (*g_origClearItems)(void* self) = nullptr;
uintptr_t g_removeItemEntry = 0;
uintptr_t g_clearItemsEntry = 0;
std::atomic<bool> g_infiniteItems(false);
std::atomic<bool> g_hooked{false};

void HookedRemoveItem(void* self, int index) {
    if (g_infiniteItems.load()) return;
    if (g_origRemoveItem != nullptr) g_origRemoveItem(self, index);
}

void HookedClearItems(void* self) {
    if (g_infiniteItems.load()) return;
    if (g_origClearItems != nullptr) g_origClearItems(self);
}

std::atomic<bool> g_autoUse(false);
std::atomic<bool> g_autoThreadRunning(false);
std::atomic<bool> g_pendingUse(false);
pthread_t g_autoThread;

void* AutoUseLoop(void*) {
    while (g_autoThreadRunning.load()) {
        if (g_autoUse.load()) g_pendingUse.store(true);
        usleep(100 * 1000);
    }
    return nullptr;
}

void AutoUseFrame(void* self) {
    (void)self;
    if (!g_pendingUse.exchange(false)) return;
    void* itm = PlayerItemManager();
    if (itm == nullptr || g_game.useItemMethod == nullptr) return;
    Invoke(g_game.useItemMethod, itm, nullptr);
}

struct PendingToggle {
    bool valid;
    bool enabled;
};

pthread_mutex_t g_pendingLock = PTHREAD_MUTEX_INITIALIZER;
PendingToggle g_pendingInfinite;
PendingToggle g_pendingAutoUse;

}

bool PrepareItems() {
    void* itemManagerClass = GameClass("ItemManager");
    if (itemManagerClass != nullptr) {
        g_game.useItemMethod = Method(itemManagerClass, "UseItem", 0);
        g_game.addItemMethod = Method(itemManagerClass, "AddItem", 1);

        void* removeItem = Method(itemManagerClass, "RemoveItem", 1);
        void* clearItems = Method(itemManagerClass, "ClearItems", 0);
        g_removeItemEntry = MethodEntry(removeItem);
        g_clearItemsEntry = MethodEntry(clearItems);

        LOGI("items: UseItem=%p AddItem=%p RemoveItem=%p ClearItems=%p", g_game.useItemMethod,
             g_game.addItemMethod, (void*)g_removeItemEntry, (void*)g_clearItemsEntry);
    } else {
        LOGW("items: ItemManager not found");
    }
    return true;
}

bool SetInfiniteItems(bool enabled) {
    if (g_removeItemEntry == 0 || g_clearItemsEntry == 0) {
        pthread_mutex_lock(&g_pendingLock);
        g_pendingInfinite.valid = true;
        g_pendingInfinite.enabled = enabled;
        pthread_mutex_unlock(&g_pendingLock);
        LOGI("infinite items %s queued (native not ready)", enabled ? "ON" : "OFF");
        return true;
    }

    if (enabled) {
        if (!g_hooked.load()) {
            void* t1 = nullptr;
            void* t2 = nullptr;
            A64HookFunction((void*)g_removeItemEntry, (void*)&HookedRemoveItem, &t1);
            A64HookFunction((void*)g_clearItemsEntry, (void*)&HookedClearItems, &t2);
            if (t1 == nullptr || t2 == nullptr) {
                LOGE("infinite items: A64HookFunction failed");
                return false;
            }
            g_origRemoveItem = (void (*)(void*, int))t1;
            g_origClearItems = (void (*)(void*))t2;
            g_hooked.store(true);
            LOGI("infinite items: hooked RemoveItem/ClearItems");
        }
        g_infiniteItems.store(true);
        LOGI("infinite items ON");
    } else {
        g_infiniteItems.store(false);
        LOGI("infinite items OFF");
    }
    return true;
}

bool IsInfiniteItemsEnabled() { return g_infiniteItems.load(); }

bool SetAutoUseItem(bool enabled) {
    if (g_game.useItemMethod == nullptr) {
        pthread_mutex_lock(&g_pendingLock);
        g_pendingAutoUse.valid = true;
        g_pendingAutoUse.enabled = enabled;
        pthread_mutex_unlock(&g_pendingLock);
        LOGI("auto use %s queued (native not ready)", enabled ? "ON" : "OFF");
        return true;
    }

    if (enabled) {
        if (!RegisterFrame(&AutoUseFrame, nullptr)) {
            LOGE("auto use: cannot register the frame callback");
            return false;
        }
        g_autoUse.store(true);
        if (!g_autoThreadRunning.load()) {
            g_autoThreadRunning.store(true);
            if (pthread_create(&g_autoThread, nullptr, AutoUseLoop, nullptr) != 0) {
                g_autoThreadRunning.store(false);
                g_autoUse.store(false);
                UnregisterFrame(&AutoUseFrame, nullptr);
                LOGE("auto use: cannot start the timer thread");
                return false;
            }
        }
        LOGI("auto use ON");
    } else {
        g_autoUse.store(false);
        UnregisterFrame(&AutoUseFrame, nullptr);
        LOGI("auto use OFF");
    }
    return true;
}

bool IsAutoUseItemRunning() { return g_autoUse.load(); }

void ReplayPendingItems() {
    bool hasInfinite;
    bool infinite;
    bool hasAuto;
    bool autoUse;

    pthread_mutex_lock(&g_pendingLock);
    hasInfinite = g_pendingInfinite.valid;
    infinite = g_pendingInfinite.enabled;
    hasAuto = g_pendingAutoUse.valid;
    autoUse = g_pendingAutoUse.enabled;
    g_pendingInfinite.valid = false;
    g_pendingAutoUse.valid = false;
    pthread_mutex_unlock(&g_pendingLock);

    if (hasInfinite) {
        LOGI("replay: infinite items %s", infinite ? "ON" : "OFF");
        SetInfiniteItems(infinite);
    }
    if (hasAuto) {
        LOGI("replay: auto use %s", autoUse ? "ON" : "OFF");
        SetAutoUseItem(autoUse);
    }
}

}
