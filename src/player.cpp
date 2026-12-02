#include "player.h"

#include <string.h>

#include "And64InlineHook.hpp"
#include "il2cpp.h"
#include "log.h"
#include "manager.h"

namespace bb {

const PlayerFeatureInfo kPlayerFeatures[kPlayerFeatureCount] = {
    {kFeatureIgnoreBaldi, "ignore_baldi", "Ignore Baldi"},
    {kFeatureIgnoreNull, "ignore_null", "Ignore Null"},
    {kFeatureIgnoreCrafters, "ignore_crafters", "Ignore Crafters"},
    {kFeatureIgnorePrincipal, "ignore_principal", "Ignore Principal"},
    {kFeatureIgnorePlaytime, "ignore_playtime", "Ignore Playtime"},
    {kFeatureInfiniteStamina, "infinite_stamina", "Infinite Stamina"},
};

constexpr int kMaxTargets = 4;

struct Target {
    void* klass;
    const char* className;
    const char* methodName;
    int paramCount;
    void* methodInfo;
    uintptr_t entry;
    void* trampoline;
    bool hooked;
};

Target g_targets[kPlayerFeatureCount][kMaxTargets];
int g_targetCount[kPlayerFeatureCount];
bool g_enabled[kPlayerFeatureCount];
int g_hookCount[kPlayerFeatureCount];
bool g_prepared;

int g_staminaOffset = -1;
bool g_staminaOn = false;

const char* const kIgnoredClasses[kPlayerFeatureCount] = {
    "Baldi",
    "NullNPC",
    "ArtsAndCrafters",
    "Principal",
    "Playtime",
};

const char* const kIgnoredMethods[kPlayerFeatureCount] = {
    "OnTriggerEnter",
    "OnTriggerEnter",
    "OnTriggerEnter",
    "OnTriggerStay",
    "OnTriggerEnter",
};

using TriggerFn = void (*)(void* self, void* other);

void IgnoreBaldi(void* self, void* other) {
    if (g_enabled[kFeatureIgnoreBaldi]) return;
    auto fn = (TriggerFn)g_targets[kFeatureIgnoreBaldi][0].trampoline;
    if (fn != nullptr) fn(self, other);
}

void IgnoreNull(void* self, void* other) {
    if (g_enabled[kFeatureIgnoreNull]) return;
    auto fn = (TriggerFn)g_targets[kFeatureIgnoreNull][0].trampoline;
    if (fn != nullptr) fn(self, other);
}

void IgnoreCrafters(void* self, void* other) {
    if (g_enabled[kFeatureIgnoreCrafters]) return;
    auto fn = (TriggerFn)g_targets[kFeatureIgnoreCrafters][0].trampoline;
    if (fn != nullptr) fn(self, other);
}

void IgnorePrincipal(void* self, void* other) {
    if (g_enabled[kFeatureIgnorePrincipal]) return;
    auto fn = (TriggerFn)g_targets[kFeatureIgnorePrincipal][0].trampoline;
    if (fn != nullptr) fn(self, other);
}

void IgnorePlaytime(void* self, void* other) {
    if (g_enabled[kFeatureIgnorePlaytime]) return;
    auto fn = (TriggerFn)g_targets[kFeatureIgnorePlaytime][0].trampoline;
    if (fn != nullptr) fn(self, other);
}

void* ReplacementFor(int id) {
    switch (id) {
        case kFeatureIgnoreBaldi:
            return (void*)&IgnoreBaldi;
        case kFeatureIgnoreNull:
            return (void*)&IgnoreNull;
        case kFeatureIgnoreCrafters:
            return (void*)&IgnoreCrafters;
        case kFeatureIgnorePrincipal:
            return (void*)&IgnorePrincipal;
        case kFeatureIgnorePlaytime:
            return (void*)&IgnorePlaytime;
        default:
            return nullptr;
    }
}

bool AddTarget(int id, const char* className, const char* methodName, int paramCount) {
    if (id < 0 || id >= kPlayerFeatureCount) return false;
    if (g_targetCount[id] >= kMaxTargets) return false;

    void* klass = GameClass(className);
    if (klass == nullptr) {
        LOGW("player: class not found: %s", className);
        return false;
    }
    void* methodInfo = Method(klass, methodName, paramCount);
    if (methodInfo == nullptr) {
        LOGW("player: method not found: %s.%s/%d", className, methodName, paramCount);
        return false;
    }
    const uintptr_t entry = MethodEntry(methodInfo);
    if (entry < 0x1000) {
        LOGW("player: %s.%s has no body (%p)", className, methodName, (void*)entry);
        return false;
    }

    Target& t = g_targets[id][g_targetCount[id]];
    memset(&t, 0, sizeof(t));
    t.klass = klass;
    t.className = className;
    t.methodName = methodName;
    t.paramCount = paramCount;
    t.methodInfo = methodInfo;
    t.entry = entry;
    ++g_targetCount[id];
    LOGI("player: target %s.%s/%d -> %p", className, methodName, paramCount, (void*)entry);
    return true;
}

void StaminaBefore(void* self) {
    if (self == nullptr || g_staminaOffset < 0 || !g_staminaOn) return;
    *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_staminaOffset) = 100.0f;
}

void StaminaAfter(void* self) {
    if (self == nullptr || g_staminaOffset < 0 || !g_staminaOn) return;
    *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_staminaOffset) = 100.0f;
}

bool PreparePlayer() {
    if (g_prepared) return true;

    memset(g_targetCount, 0, sizeof(g_targetCount));
    memset(g_hookCount, 0, sizeof(g_hookCount));
    memset(g_enabled, 0, sizeof(g_enabled));

    for (int i = 0; i < kFeatureIgnorePlaytime + 1; ++i) {
        AddTarget(i, kIgnoredClasses[i], kIgnoredMethods[i], 1);
    }

    void* movementClass = GameClass("PlayerMovement");
    if (movementClass != nullptr) {
        void* field = Field(movementClass, "stamina");
        g_staminaOffset = FieldOffset(field);
        if (g_staminaOffset >= 0) {
            LOGI("player: infinite_stamina = stamina @ +0x%x", g_staminaOffset);
        } else {
            LOGW("player: PlayerMovement.stamina not resolved");
        }
    }

    g_prepared = true;
    int total = 0;
    for (int i = 0; i < kPlayerFeatureCount; ++i) total += g_targetCount[i];
    LOGI("player: %d target(s) prepared", total);
    return true;
}

bool ApplyIgnoreFeature(int id, bool enabled) {
    const int count = g_targetCount[id];
    if (count == 0) {
        LOGW("player: %s has no target", kPlayerFeatures[id].key);
        return false;
    }

    void* replacement = ReplacementFor(id);
    if (replacement == nullptr) return false;

    int installed = 0;
    for (int i = 0; i < count; ++i) {
        Target& t = g_targets[id][i];
        if (t.hooked) {
            ++installed;
            continue;
        }
        void* trampoline = nullptr;
        A64HookFunction((void*)t.entry, replacement, &trampoline);
        if (trampoline != nullptr) {
            t.trampoline = trampoline;
            t.hooked = true;
            ++installed;
            LOGI("player: hooked %s.%s -> %p", t.className, t.methodName, (void*)t.entry);
        } else {
            LOGE("player: A64HookFunction failed for %s.%s", t.className, t.methodName);
        }
    }

    if (installed == 0) return false;

    g_enabled[id] = enabled;
    g_hookCount[id] = enabled ? installed : 0;
    LOGI("player: %s %s (%d/%d hooks)", kPlayerFeatures[id].key, enabled ? "ON" : "OFF", installed, count);
    return true;
}

bool SetPlayerFeature(int id, bool enabled) {
    if (id < 0 || id >= kPlayerFeatureCount || !g_prepared) return false;

    bool ok;
    if (id == kFeatureInfiniteStamina) {
        if (g_staminaOffset < 0) {
            LOGW("player: infinite_stamina not resolved");
            return false;
        }
        if (enabled) {
            g_staminaOn = true;
            if (!RegisterFrame(&StaminaBefore, &StaminaAfter)) {
                g_staminaOn = false;
                LOGE("player: cannot register the stamina frame callback");
                return false;
            }
        } else {
            g_staminaOn = false;
            UnregisterFrame(&StaminaBefore, &StaminaAfter);
        }
        ok = true;
        LOGI("player: infinite_stamina %s", enabled ? "ON" : "OFF");
    } else {
        ok = ApplyIgnoreFeature(id, enabled);
    }

    if (ok) g_enabled[id] = enabled;
    return ok;
}

bool IsPlayerFeatureEnabled(int id) {
    if (id < 0 || id >= kPlayerFeatureCount) return false;
    return g_enabled[id];
}

int PlayerFeatureHookCount(int id) {
    if (id < 0 || id >= kPlayerFeatureCount) return 0;
    return g_hookCount[id];
}

}
