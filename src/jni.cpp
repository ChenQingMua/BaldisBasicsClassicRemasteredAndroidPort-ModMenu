#include <jni.h>
#include <string.h>

#include "log.h"
#include "manager.h"
#include "misc.h"
#include "player.h"

#include "worker.h"

namespace {

int IndexOfKey(JNIEnv* env, jstring key) {
    if (key == nullptr) return -1;
    const char* utf = env->GetStringUTFChars(key, nullptr);
    if (utf == nullptr) return -1;
    int found = -1;
    for (int i = 0; i < bb::kPlayerFeatureCount; ++i) {
        if (strcmp(bb::kPlayerFeatures[i].key, utf) == 0) {
            found = i;
            break;
        }
    }
    env->ReleaseStringUTFChars(key, utf);
    return found;
}

struct PendingFeature {
    bool valid;
    bool enabled;
};
PendingFeature g_pendingFeatures[bb::kPlayerFeatureCount];

}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("libModMenu.so loaded");
    bb_StartWorker();
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL Java_bbcr_mod_menu_Native_nInit(JNIEnv*, jclass) { bb_StartWorker(); }

extern "C" void bb_ReplayPendingFeatures() {
    for (int i = 0; i < bb::kPlayerFeatureCount; ++i) {
        if (!g_pendingFeatures[i].valid) continue;
        const bool on = g_pendingFeatures[i].enabled;
        LOGI("replay: feature %s %s", bb::kPlayerFeatures[i].key, on ? "ON" : "OFF");
        bb::SetPlayerFeature(i, on);
        g_pendingFeatures[i].valid = false;
    }
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsReady(JNIEnv*, jclass) {
    return bb::g_game.ready ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jstring JNICALL Java_bbcr_mod_menu_Native_nLogPath(JNIEnv* env, jclass) {
    return env->NewStringUTF(bb_log_path());
}

extern "C" JNIEXPORT void JNICALL Java_bbcr_mod_menu_Native_nSetLogPackage(JNIEnv* env, jclass,
                                                                           jstring packageName) {
    if (packageName == nullptr) return;
    const char* utf = env->GetStringUTFChars(packageName, nullptr);
    if (utf == nullptr) return;
    bb_log_init(utf);
    env->ReleaseStringUTFChars(packageName, utf);
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetFeature(JNIEnv* env, jclass, jstring key,
                                                                            jboolean enabled) {
    const int id = IndexOfKey(env, key);
    if (id < 0) return JNI_FALSE;

    const bool on = enabled == JNI_TRUE;
    if (!bb::g_game.ready) {
        g_pendingFeatures[id].valid = true;
        g_pendingFeatures[id].enabled = on;
        LOGI("feature %s queued (native not ready)", bb::kPlayerFeatures[id].key);
        return JNI_TRUE;
    }
    return bb::SetPlayerFeature(id, on) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsFeatureEnabled(JNIEnv* env, jclass,
                                                                                  jstring key) {
    const int id = IndexOfKey(env, key);
    if (id < 0) return JNI_FALSE;
    return bb::IsPlayerFeatureEnabled(id) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jint JNICALL Java_bbcr_mod_menu_Native_nFeatureHookCount(JNIEnv* env, jclass, jstring key) {
    const int id = IndexOfKey(env, key);
    if (id < 0) return 0;
    return (jint)bb::PlayerFeatureHookCount(id);
}

extern "C" JNIEXPORT jint JNICALL Java_bbcr_mod_menu_Native_nFeatureCount(JNIEnv*, jclass) {
    return (jint)bb::kPlayerFeatureCount;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetAutoUseItem(JNIEnv*, jclass,
                                                                                jboolean enabled) {
    return bb::SetAutoUseItem(enabled == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsAutoUseItem(JNIEnv*, jclass) {
    return bb::IsAutoUseItemRunning() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetInfiniteItems(JNIEnv*, jclass,
                                                                                  jboolean enabled) {
    return bb::SetInfiniteItems(enabled == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsInfiniteItems(JNIEnv*, jclass) {
    return bb::IsInfiniteItemsEnabled() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jobjectArray JNICALL Java_bbcr_mod_menu_Native_nItems(JNIEnv* env, jclass) {
    jclass stringCls = env->FindClass("java/lang/String");
    if (stringCls == nullptr) {
        env->ExceptionClear();
        return nullptr;
    }
    return env->NewObjectArray(0, stringCls, nullptr);
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nGiveItem(JNIEnv*, jclass, jint) { return JNI_FALSE; }

extern "C" JNIEXPORT jfloat JNICALL Java_bbcr_mod_menu_Native_nSetSpeed(JNIEnv*, jclass, jfloat multiplier) {
    bb::SetSpeed((float)multiplier);
    return (jfloat)bb::GetSpeed();
}

extern "C" JNIEXPORT jfloat JNICALL Java_bbcr_mod_menu_Native_nGetSpeed(JNIEnv*, jclass) {
    return (jfloat)bb::GetSpeed();
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetNoclip(JNIEnv*, jclass, jboolean enabled) {
    bb::SetNoclip(enabled == JNI_TRUE);
    return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsNoclip(JNIEnv*, jclass) {
    return bb::GetNoclip() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetAntiPush(JNIEnv*, jclass, jboolean enabled) {
    bb::SetAntiPush(enabled == JNI_TRUE);
    return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsAntiPush(JNIEnv*, jclass) {
    return bb::GetAntiPush() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jfloat JNICALL Java_bbcr_mod_menu_Native_nFlyHeight(JNIEnv*, jclass) {
    return (jfloat)bb::FlyHeight();
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nFlyAdjust(JNIEnv*, jclass, jfloat delta) {
    return bb::FlyAdjust((float)delta) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nFlyStep(JNIEnv*, jclass, jfloat step) {
    return bb::FlySetStep((float)step) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jfloat JNICALL Java_bbcr_mod_menu_Native_nFlyGetStep(JNIEnv*, jclass) {
    return (jfloat)bb::FlyGetStep();
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetRgbText(JNIEnv*, jclass, jboolean enabled) {
    return bb::SetRgbText(enabled == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsRgbText(JNIEnv*, jclass) {
    return bb::IsRgbText() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nSetForceUppercase(JNIEnv*, jclass,
                                                                                   jboolean enabled) {
    return bb::SetForceUppercase(enabled == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL Java_bbcr_mod_menu_Native_nIsForceUppercase(JNIEnv*, jclass) {
    return bb::IsForceUppercase() ? JNI_TRUE : JNI_FALSE;
}
