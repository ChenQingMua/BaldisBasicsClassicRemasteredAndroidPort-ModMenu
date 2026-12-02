#include "worker.h"

#include <pthread.h>
#include <unistd.h>

#include "il2cpp.h"
#include "log.h"
#include "manager.h"
#include "misc.h"
#include "player.h"

extern "C" void bb_ReplayPendingFeatures();

namespace {

pthread_mutex_t g_startLock = PTHREAD_MUTEX_INITIALIZER;
bool g_started = false;

void* WorkerMain(void*) {
    LOGI("worker: started");

    int waited = 0;
    while (!bb::InitIl2Cpp()) {
        if (++waited % 250 == 0) LOGI("worker: waiting for libil2cpp.so (%d s)", waited / 50);
        usleep(20 * 1000);
    }
    LOGI("worker: libil2cpp.so ready after %d ms", waited * 20);

    int polls = 0;
    while (!bb::RuntimeReady()) {
        if (++polls % 250 == 0) LOGI("worker: waiting for runtime (%d s)", polls / 50);
        usleep(20 * 1000);
    }
    LOGI("worker: runtime is up");

    bb::Attach();

    void* image = nullptr;
    for (int i = 0; i < 3000 && image == nullptr; ++i) {
        image = bb::GameImage();
        if (image == nullptr) {
            if (i % 250 == 0) LOGI("worker: waiting for Assembly-CSharp (%d s)", i / 50);
            usleep(20 * 1000);
        }
    }
    if (image == nullptr) {
        LOGE("worker: Assembly-CSharp never showed up");
        return nullptr;
    }
    LOGI("worker: Assembly-CSharp is ready");

    if (!bb::PrepareManager()) {
        LOGE("worker: PrepareManager failed");
        bb_log_flush();
        return nullptr;
    }

    bb::PreparePlayer();
    bb::PrepareItems();
    bb::PrepareText();

    bb::ReplayPendingItems();

    bb_log_flush();
    LOGI("worker: ready");

    bb_ReplayPendingFeatures();
    bb::ReapplyPending();
    return nullptr;

}

}

extern "C" void bb_StartWorker(void) {
    pthread_mutex_lock(&g_startLock);
    if (g_started) {
        pthread_mutex_unlock(&g_startLock);
        return;
    }
    g_started = true;

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attr, 512 * 1024);
    pthread_t tid;
    const int rc = pthread_create(&tid, &attr, WorkerMain, nullptr);
    pthread_attr_destroy(&attr);
    pthread_mutex_unlock(&g_startLock);
    if (rc != 0) LOGE("worker: pthread_create failed: %d", rc);
}
