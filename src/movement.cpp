#include "movement.h"

#include <math.h>
#include <string.h>

#include <atomic>

#include "And64InlineHook.hpp"
#include "il2cpp.h"
#include "log.h"
#include "manager.h"

namespace bb {

void MovementBefore(void* self);
void MovementAfter(void* self);

namespace {

std::atomic<bool> g_speedOn(false);
std::atomic<float> g_speedMultiplier(1.0f);
std::atomic<bool> g_noclipOn(false);
std::atomic<bool> g_antiPushOn(false);

struct FrameState {
    bool speedApplied;
    float oldWalk;
    float oldRun;
    bool noclipActive;
    Vector3 positionBefore;
    void* playerManager;
};
FrameState g_frame;

bool g_registered = false;

bool AnyMovementOn() { return g_speedOn.load() || g_noclipOn.load() || g_antiPushOn.load(); }

void SyncRegistration() {
    if (AnyMovementOn()) {
        if (!g_registered) {
            g_registered = RegisterFrame(&MovementBefore, &MovementAfter);
            if (!g_registered) LOGE("movement: cannot register frame callbacks");
        }
    } else {
        if (g_registered) {
            UnregisterFrame(&MovementBefore, &MovementAfter);
            g_registered = false;
        }
    }
}

}

void MovementBefore(void* self) {
    if (self == nullptr) return;

    memset(&g_frame, 0, sizeof(g_frame));

    if (g_antiPushOn.load()) {
        if (g_game.addendImmuneOffset >= 0) {
            *reinterpret_cast<uint8_t*>(static_cast<uint8_t*>(self) + g_game.addendImmuneOffset) = 1;
        }
        if (g_game.amOffset >= 0 && g_game.amMoveModsOffset >= 0) {
            void* am = *reinterpret_cast<void**>(static_cast<uint8_t*>(self) + g_game.amOffset);
            if (am != nullptr) {
                void* list = *reinterpret_cast<void**>(static_cast<uint8_t*>(am) + g_game.amMoveModsOffset);
                if (list != nullptr) {
                    int32_t* size = reinterpret_cast<int32_t*>(static_cast<uint8_t*>(list) + 0x18);
                    if (*size > 0) *size = 0;

                    static int dbg = 0;
                    if (++dbg % 300 == 1) {
                        LOGI("anti push: am=%p list=%p size cleared", am, list);
                    }
                }
            }
        }
    }

    if (g_speedOn.load() && g_game.walkSpeedOffset >= 0 && g_game.runSpeedOffset >= 0) {
        const float mult = g_speedMultiplier.load();
        g_frame.oldWalk = *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.walkSpeedOffset);
        g_frame.oldRun = *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.runSpeedOffset);
        *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.walkSpeedOffset) = g_frame.oldWalk * mult;
        *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.runSpeedOffset) = g_frame.oldRun * mult;
        g_frame.speedApplied = true;
    }

    if (g_noclipOn.load()) {
        void* pm = PlayerManagerOf(self);
        if (pm != nullptr && g_game.getTransformMethod != nullptr && g_game.getPositionMethod != nullptr) {
            void* transform = Invoke(g_game.getTransformMethod, pm, nullptr);
            if (transform != nullptr) {
                void* boxed = Invoke(g_game.getPositionMethod, transform, nullptr);
                if (boxed != nullptr) {
                    Vector3* p = (Vector3*)Unbox(boxed);
                    if (p != nullptr) {
                        g_frame.positionBefore = *p;
                        g_frame.playerManager = pm;
                        g_frame.noclipActive = true;
                    }
                }
            }
        }
    }
}

void MovementAfter(void* self) {
    if (self == nullptr) return;

    if (g_frame.speedApplied) {
        *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.walkSpeedOffset) = g_frame.oldWalk;
        *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.runSpeedOffset) = g_frame.oldRun;
    }

    if (!g_frame.noclipActive) return;
    if (g_game.moveXOffset < 0 || g_game.moveZOffset < 0) return;
    if (g_game.teleportMethod == nullptr) return;

    float* moveX = reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.moveXOffset);
    float* moveZ = reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.moveZOffset);

    const float dz = moveX[2] + moveZ[2];
    const float dx = moveX[0] + moveZ[0];
    const float len = sqrtf(dz * dz + dx * dx);

    static int dbg = 0;
    if (++dbg % 120 == 0) {
        LOGI("noclip: len=%.3f pos=(%.2f,%.2f,%.2f)", len, g_frame.positionBefore.x, g_frame.positionBefore.y,
             g_frame.positionBefore.z);
    }

    if (len < 0.0001f) return;

    const float sensitivity = g_game.sensitivityOffset >= 0
                                  ? *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.sensitivityOffset)
                                  : 1.0f;
    const float walkSpeed = *reinterpret_cast<float*>(static_cast<uint8_t*>(self) + g_game.walkSpeedOffset);
    const float mult = g_speedOn.load() ? g_speedMultiplier.load() : 1.0f;

    float dt = 0.0166f;
    if (g_game.getDeltaTimeMethod != nullptr) {
        void* boxed = Invoke(g_game.getDeltaTimeMethod, nullptr, nullptr);
        if (boxed != nullptr) {
            float* v = (float*)Unbox(boxed);
            if (v != nullptr && *v > 0.0f) dt = *v;
        }
    }

    const float step = mult * ((sensitivity * walkSpeed) * dt);

    Vector3 target;
    target.x = g_frame.positionBefore.x + (dx / len) * step;
    target.y = g_frame.positionBefore.y;
    target.z = g_frame.positionBefore.z + (dz / len) * step;

    Vector3 param = target;
    void* params[1] = {&param};
    Invoke(g_game.teleportMethod, g_frame.playerManager, params);
}

void MovementSetSpeed(float multiplier) {
    if (multiplier <= 1.0f) {
        g_speedOn.store(false);
        LOGI("speed: off");
        SyncRegistration();
        return;
    }
    g_speedMultiplier.store(multiplier);
    g_speedOn.store(true);
    LOGI("speed: %.2fx", multiplier);
    SyncRegistration();
}

float MovementGetSpeed() { return g_speedOn.load() ? g_speedMultiplier.load() : 1.0f; }

void MovementSetNoclip(bool enabled) {
    g_noclipOn.store(enabled);
    LOGI("noclip: %s", enabled ? "ON" : "OFF");
    SyncRegistration();
}

bool MovementGetNoclip() { return g_noclipOn.load(); }

namespace {
float g_flyStep = 0.5f;
}

bool MovementFlyAdjust(float delta) {
    if (g_game.heightOffset < 0) {
        LOGW("fly: PlayerMovement.height not resolved");
        return false;
    }

    void* movement = CurrentPlayerMovement();
    if (movement == nullptr) {
        void* pm = PlayerManagerOf(movement);
        if (pm != nullptr && g_game.plmOffset >= 0) {
            void* plm = *reinterpret_cast<void**>(static_cast<uint8_t*>(pm) + g_game.plmOffset);
            if (ValidObject(plm)) movement = plm;
        }
    }
    if (movement == nullptr) {
        LOGW("fly: PlayerMovement not available");
        return false;
    }

    float* height = reinterpret_cast<float*>(static_cast<uint8_t*>(movement) + g_game.heightOffset);
    const float before = *height;
    *height = before + delta;
    LOGI("fly: height %.3f -> %.3f", before, *height);
    return true;
}

bool MovementFlySetStep(float step) {
    if (step < 0.1f) step = 0.1f;
    if (step > 1.0f) step = 1.0f;
    g_flyStep = step;
    return true;
}

float MovementFlyGetStep() { return g_flyStep; }

float MovementFlyHeight() {
    void* movement = CurrentPlayerMovement();
    if (movement == nullptr || g_game.heightOffset < 0) return 0.0f;
    return *reinterpret_cast<float*>(static_cast<uint8_t*>(movement) + g_game.heightOffset);
}

namespace {

void* g_firstPrizeEntry = 0;
void* g_firstPrizeTrampoline = nullptr;
bool g_firstPrizeHooked = false;

void HookedFirstPrizeTrigger(void* self, void* other) {
    if (g_antiPushOn.load()) return;
    auto fn = (void (*)(void*, void*))g_firstPrizeTrampoline;
    if (fn != nullptr) fn(self, other);
}

bool EnsureFirstPrizeHooked() {
    if (g_firstPrizeHooked) return true;

    void* klass = GameClass("FirstPrize");
    if (klass == nullptr) {
        LOGW("anti push: FirstPrize not found");
        return false;
    }
    void* methodInfo = Method(klass, "OnTriggerEnter", 1);
    if (methodInfo == nullptr) {
        LOGW("anti push: FirstPrize.OnTriggerEnter not found");
        return false;
    }
    const uintptr_t entry = MethodEntry(methodInfo);
    if (entry < 0x1000) {
        LOGW("anti push: FirstPrize.OnTriggerEnter has no body");
        return false;
    }

    void* trampoline = nullptr;
    A64HookFunction((void*)entry, (void*)&HookedFirstPrizeTrigger, &trampoline);
    if (trampoline == nullptr) {
        LOGE("anti push: A64HookFunction failed for FirstPrize.OnTriggerEnter");
        return false;
    }
    g_firstPrizeEntry = (void*)entry;
    g_firstPrizeTrampoline = trampoline;
    g_firstPrizeHooked = true;
    LOGI("anti push: FirstPrize.OnTriggerEnter hooked -> %p", (void*)entry);
    return true;
}

}

void MovementSetAntiPush(bool enabled) {
    if (enabled) {
        if (g_game.addendImmuneOffset < 0) {
            LOGW("anti push: addendImmune not resolved");
            return;
        }
        if (!EnsureTick()) {
            LOGW("anti push: cannot install the Update hook");
            return;
        }
        EnsureFirstPrizeHooked();

        void* movement = CurrentPlayerMovement();
        if (movement != nullptr) {
            *reinterpret_cast<uint8_t*>(static_cast<uint8_t*>(movement) + g_game.addendImmuneOffset) = 1;
        }
    } else {
        void* movement = CurrentPlayerMovement();
        if (movement != nullptr && g_game.addendImmuneOffset >= 0) {
            *reinterpret_cast<uint8_t*>(static_cast<uint8_t*>(movement) + g_game.addendImmuneOffset) = 0;
        }
        if (g_firstPrizeTrampoline != nullptr) {
        }
    }

    g_antiPushOn.store(enabled);
    SyncRegistration();
    LOGI("anti push %s", enabled ? "ON" : "OFF");
}

bool MovementGetAntiPush() { return g_antiPushOn.load(); }

void MovementRestore() {
    g_speedOn.store(false);
    g_noclipOn.store(false);
    MovementSetAntiPush(false);
    SyncRegistration();
}

}
