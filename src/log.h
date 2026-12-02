#pragma once

#include <android/log.h>

#define BB_TAG "BBCR"

void bb_log_init(const char* packageName);
void bb_log_flush();
const char* bb_log_path();

void bb_log_write(int priority, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

#define LOGD(...) \
    ((void)__android_log_print(ANDROID_LOG_DEBUG, BB_TAG, __VA_ARGS__), bb_log_write(ANDROID_LOG_DEBUG, __VA_ARGS__))
#define LOGI(...) \
    ((void)__android_log_print(ANDROID_LOG_INFO, BB_TAG, __VA_ARGS__), bb_log_write(ANDROID_LOG_INFO, __VA_ARGS__))
#define LOGW(...) \
    ((void)__android_log_print(ANDROID_LOG_WARN, BB_TAG, __VA_ARGS__), bb_log_write(ANDROID_LOG_WARN, __VA_ARGS__))
#define LOGE(...) \
    ((void)__android_log_print(ANDROID_LOG_ERROR, BB_TAG, __VA_ARGS__), bb_log_write(ANDROID_LOG_ERROR, __VA_ARGS__))
