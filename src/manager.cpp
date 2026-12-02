#include "manager.h"

#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <string.h>

#include <atomic>

#include "And64InlineHook.hpp"
#include "il2cpp.h"
#include "log.h"
#include "movement.h"

namespace bb {

GameObjects g_game;

namespace {

void* g_playerMovement = nullptr;

pthread_mutex_t g_pendingLock = PTHREAD_MUTEX_INITIALIZER;
float g_pendingSpeed = 1.0f;
bool g_pendingNoclip = false;
bool g_pendingHasSpeed = false;
bool g_pendingHasNoclip = false;

void* g_updateMethodInfo = nullptr;
bool g_tickHooked = false;
typedef void (*UpdateFn)(void* self);
UpdateFn g_origUpdate = nullptr;

constexpr int kMaxFrames = 8;
struct FrameSlot {
    FrameCallback before;
    FrameCallback after;
};
FrameSlot g_frames[kMaxFrames];
pthread_mutex_t g_frameLock = PTHREAD_MUTEX_INITIALIZER;

void FireBefore(void* self) {
    FrameCallback local[kMaxFrames];
    int count = 0;
    pthread_mutex_lock(&g_frameLock);
    for (int i = 0; i < kMaxFrames; ++i) {
        if (g_frames[i].before != nullptr) local[count++] = g_frames[i].before;
    }
    pthread_mutex_unlock(&g_frameLock);
    for (int i = 0; i < count; ++i) local[i](self);
}

void FireAfter(void* self) {
    FrameCallback local[kMaxFrames];
    int count = 0;
    pthread_mutex_lock(&g_frameLock);
    for (int i = 0; i < kMaxFrames; ++i) {
        if (g_frames[i].after != nullptr) local[count++] = g_frames[i].after;
    }
    pthread_mutex_unlock(&g_frameLock);
    for (int i = 0; i < count; ++i) local[i](self);
}

void HookedUpdate(void* self) {
    if (self == nullptr || g_origUpdate == nullptr) return;

    g_playerMovement = self;

    static int ticks = 0;
    if (++ticks % 300 == 1) {
        int beforeCount = 0;
        int afterCount = 0;
        pthread_mutex_lock(&g_frameLock);
        for (int i = 0; i < kMaxFrames; ++i) {
            if (g_frames[i].before != nullptr) ++beforeCount;
            if (g_frames[i].after != nullptr) ++afterCount;
        }
        pthread_mutex_unlock(&g_frameLock);
        LOGI("tick #%d: %d before, %d after", ticks, beforeCount, afterCount);
    }

    FireBefore(self);
    g_origUpdate(self);
    FireAfter(self);
}

int OffsetOf(void* klass, const char* name) {
    void* field = Field(klass, name);
    if (field == nullptr) {
        LOGW("manager: field %s not found", name);
        return -1;
    }
    return FieldOffset(field);
}

bool ReadPosition(void* transform, Vector3* out) {
    if (transform == nullptr || out == nullptr) return false;
    void* boxed = Invoke(g_game.getPositionMethod, transform, nullptr);
    if (boxed == nullptr) return false;
    Vector3* p = (Vector3*)Unbox(boxed);
    if (p == nullptr) return false;
    *out = *p;
    return true;
}

}

bool PrepareManager() {
    if (g_game.ready) return true;
    memset(&g_game, 0, sizeof(g_game));
    g_game.pmOffset = -1;
    g_game.moveXOffset = -1;
    g_game.moveZOffset = -1;
    g_game.walkSpeedOffset = -1;
    g_game.runSpeedOffset = -1;
    g_game.staminaOffset = -1;
    g_game.heightOffset = -1;
    g_game.sensitivityOffset = -1;
    g_game.runningOffset = -1;
    g_game.addendImmuneOffset = -1;
    g_game.amOffset = -1;
    g_game.amMoveModsOffset = -1;
    g_game.plmOffset = -1;
    g_game.timeScaleOffset = -1;

    g_game.playerMovementClass = GameClass("PlayerMovement");
    g_game.playerManagerClass = GameClass("PlayerManager");
    if (g_game.playerMovementClass == nullptr || g_game.playerManagerClass == nullptr) {
        LOGE("manager: PlayerMovement / PlayerManager not found");
        return false;
    }

    g_game.updateMethod = Method(g_game.playerMovementClass, "Update", 0);
    g_game.teleportMethod = Method(g_game.playerManagerClass, "Teleport", 1);
    if (g_game.updateMethod == nullptr) {
        LOGE("manager: PlayerMovement.Update not found");
        return false;
    }

    g_game.pmOffset = OffsetOf(g_game.playerMovementClass, "pm");
    g_game.moveXOffset = OffsetOf(g_game.playerMovementClass, "_moveX");
    g_game.moveZOffset = OffsetOf(g_game.playerMovementClass, "_moveZ");
    g_game.walkSpeedOffset = OffsetOf(g_game.playerMovementClass, "walkSpeed");
    g_game.runSpeedOffset = OffsetOf(g_game.playerMovementClass, "runSpeed");
    g_game.staminaOffset = OffsetOf(g_game.playerMovementClass, "stamina");
    g_game.heightOffset = OffsetOf(g_game.playerMovementClass, "height");
    g_game.sensitivityOffset = OffsetOf(g_game.playerMovementClass, "sensitivity");
    g_game.runningOffset = OffsetOf(g_game.playerMovementClass, "running");
    g_game.addendImmuneOffset = OffsetOf(g_game.playerMovementClass, "addendImmune");
    g_game.amOffset = OffsetOf(g_game.playerMovementClass, "am");

    void* amClass = GameClass("ActivityModifier");
    if (amClass != nullptr) {
        g_game.amMoveModsOffset = OffsetOf(amClass, "moveMods");
    } else {
        LOGW("manager: ActivityModifier not found");
    }
    g_game.plmOffset = OffsetOf(g_game.playerManagerClass, "plm");
    g_game.itmOffset = OffsetOf(g_game.playerManagerClass, "itm");
    g_game.timeScaleOffset = OffsetOf(g_game.playerManagerClass, "playerTimeScale");

    void* unityImage = UnityImage();
    if (unityImage != nullptr) {
        void* compClass = ClassInImage(unityImage, "UnityEngine", "Component");
        void* transClass = ClassInImage(unityImage, "UnityEngine", "Transform");
        void* timeClass = ClassInImage(unityImage, "UnityEngine", "Time");
        if (compClass != nullptr) g_game.getTransformMethod = Method(compClass, "get_transform", 0);
        if (transClass != nullptr) g_game.getPositionMethod = Method(transClass, "get_position", 0);
        if (timeClass != nullptr) g_game.getDeltaTimeMethod = Method(timeClass, "get_deltaTime", 0);
    }

    g_game.ready = true;

    LOGI("manager: pm=%d moveX=%d moveZ=%d walk=%d run=%d stamina=%d", g_game.pmOffset, g_game.moveXOffset,
         g_game.moveZOffset, g_game.walkSpeedOffset, g_game.runSpeedOffset, g_game.staminaOffset);
    LOGI("manager: height=%d sensitivity=%d running=%d plm=%d timeScale=%d", g_game.heightOffset,
         g_game.sensitivityOffset, g_game.runningOffset, g_game.plmOffset, g_game.timeScaleOffset);
    LOGI("manager: Update=%p Teleport=%p transform=%p position=%p deltaTime=%p", g_game.updateMethod,
         g_game.teleportMethod, g_game.getTransformMethod, g_game.getPositionMethod, g_game.getDeltaTimeMethod);
    return true;
}

void* CurrentPlayerMovement() { return g_playerMovement; }

void* PlayerItemManager() {
    void* pm = PlayerManagerOf(CurrentPlayerMovement());
    if (pm == nullptr || g_game.itmOffset < 0) return nullptr;
    void* itm = *reinterpret_cast<void**>(static_cast<uint8_t*>(pm) + g_game.itmOffset);
    return ValidObject(itm) ? itm : nullptr;
}

void* PlayerManagerOf(void* movement) {
    if (movement == nullptr || g_game.pmOffset < 0) return nullptr;
    void* pm = *reinterpret_cast<void**>(static_cast<uint8_t*>(movement) + g_game.pmOffset);
    return ValidObject(pm) ? pm : nullptr;
}

bool EnsureTick() {
    if (g_tickHooked) return true;
    if (!g_game.ready) return false;

    const uintptr_t entry = MethodEntry(g_game.updateMethod);
    if (entry < 0x1000) {
        LOGE("manager: Update has no body (%p)", (void*)entry);
        return false;
    }

    LOGI("manager: hooking Update @ %p", (void*)entry);
    A64HookFunction((void*)entry, (void*)&HookedUpdate, (void**)&g_origUpdate);
    if (g_origUpdate == nullptr) {
        LOGE("manager: A64HookFunction failed for Update");
        return false;
    }

    g_tickHooked = true;
    g_updateMethodInfo = g_game.updateMethod;
    LOGI("manager: Update hooked, orig=%p", (void*)g_origUpdate);
    return true;
}

bool RegisterFrame(FrameCallback before, FrameCallback after) {
    if (before == nullptr && after == nullptr) return false;
    if (!EnsureTick()) return false;

    pthread_mutex_lock(&g_frameLock);
    for (int i = 0; i < kMaxFrames; ++i) {
        if (g_frames[i].before == before && g_frames[i].after == after) {
            pthread_mutex_unlock(&g_frameLock);
            return true;
        }
    }
    bool added = false;
    for (int i = 0; i < kMaxFrames; ++i) {
        if (g_frames[i].before == nullptr && g_frames[i].after == nullptr) {
            g_frames[i].before = before;
            g_frames[i].after = after;
            added = true;
            break;
        }
    }
    pthread_mutex_unlock(&g_frameLock);
    if (!added) LOGE("manager: too many frame callbacks");
    return added;
}

void UnregisterFrame(FrameCallback before, FrameCallback after) {
    pthread_mutex_lock(&g_frameLock);
    for (int i = 0; i < kMaxFrames; ++i) {
        if (g_frames[i].before == before && g_frames[i].after == after) {
            g_frames[i].before = nullptr;
            g_frames[i].after = nullptr;
        }
    }
    pthread_mutex_unlock(&g_frameLock);
}

void SetSpeed(float multiplier) {
    if (!g_game.ready) {
        pthread_mutex_lock(&g_pendingLock);
        g_pendingSpeed = multiplier;
        g_pendingHasSpeed = true;
        pthread_mutex_unlock(&g_pendingLock);
        LOGI("speed: %.2fx queued (native not ready)", multiplier);
        return;
    }
    MovementSetSpeed(multiplier);
}

float GetSpeed() { return MovementGetSpeed(); }

void SetNoclip(bool enabled) {
    if (!g_game.ready) {
        pthread_mutex_lock(&g_pendingLock);
        g_pendingNoclip = enabled;
        g_pendingHasNoclip = true;
        pthread_mutex_unlock(&g_pendingLock);
        LOGI("noclip: %s queued (native not ready)", enabled ? "ON" : "OFF");
        return;
    }
    MovementSetNoclip(enabled);
}

bool GetNoclip() {
    if (!g_game.ready) {
        pthread_mutex_lock(&g_pendingLock);
        const bool v = g_pendingNoclip;
        pthread_mutex_unlock(&g_pendingLock);
        return v;
    }
    return MovementGetNoclip();
}

void SetAntiPush(bool enabled) {
    if (!g_game.ready) {
        LOGW("anti push: native not ready");
        return;
    }
    MovementSetAntiPush(enabled);
}

bool GetAntiPush() { return MovementGetAntiPush(); }

bool FlyAdjust(float delta) {
    if (!g_game.ready) {
        LOGW("fly: native not ready");
        return false;
    }
    return MovementFlyAdjust(delta);
}

bool FlySetStep(float step) { return MovementFlySetStep(step); }
float FlyGetStep() { return MovementFlyGetStep(); }

float FlyHeight() {
    if (!g_game.ready) return 0.0f;
    return MovementFlyHeight();
}

void RestoreAll() { MovementRestore(); }

void ReapplyPending() {
    float speed = 1.0f;
    bool noclip = false;
    bool hasSpeed = false;
    bool hasNoclip = false;

    pthread_mutex_lock(&g_pendingLock);
    speed = g_pendingSpeed;
    noclip = g_pendingNoclip;
    hasSpeed = g_pendingHasSpeed;
    hasNoclip = g_pendingHasNoclip;
    g_pendingHasSpeed = false;
    g_pendingHasNoclip = false;
    pthread_mutex_unlock(&g_pendingLock);

    if (hasSpeed) {
        LOGI("reapply: speed %.2fx", speed);
        MovementSetSpeed(speed);
    }
    if (hasNoclip) {
        LOGI("reapply: noclip %s", noclip ? "ON" : "OFF");
        MovementSetNoclip(noclip);
    }
}

}
