#include "log.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <pthread.h>
#include <sys/stat.h>
#include <sys/time.h>

namespace {

constexpr size_t kPathSize = 512;
constexpr size_t kPendingSize = 8192;

pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
FILE* g_file = nullptr;
char g_path[kPathSize] = {0};
char g_package[256] = {0};
bool g_openTried = false;

char g_pending[kPendingSize];
size_t g_pendingLen = 0;

void MakeDirs(const char* path) {
    char tmp[kPathSize];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char* p = tmp + 1; *p != '\0'; ++p) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

bool OpenFile(const char* path) {
    FILE* f = fopen(path, "ae");
    if (f == nullptr) return false;
    g_file = f;
    snprintf(g_path, sizeof(g_path), "%s", path);
    if (g_pendingLen > 0) {
        fwrite(g_pending, 1, g_pendingLen, g_file);
        g_pendingLen = 0;
    }
    fflush(g_file);
    return true;
}

void GuessPackage(char* out, size_t size) {
    out[0] = '\0';
    FILE* f = fopen("/proc/self/cmdline", "re");
    if (f == nullptr) return;
    char buf[256] = {0};
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (n == 0) return;
    if (buf[0] != '\0' && strchr(buf, '/') == nullptr) {
        snprintf(out, size, "%s", buf);
    }
}

bool EnsureOpen() {
    if (g_file != nullptr) return true;
    if (g_openTried) return false;
    g_openTried = true;

    if (g_package[0] == '\0') GuessPackage(g_package, sizeof(g_package));

    if (g_package[0] != '\0') {
        char dir[kPathSize];
        snprintf(dir, sizeof(dir), "/sdcard/Android/data/%s/files", g_package);
        MakeDirs(dir);
        char path[kPathSize];
        snprintf(path, sizeof(path), "%s/bbcr.log", dir);
        if (OpenFile(path)) return true;

        snprintf(dir, sizeof(dir), "/storage/emulated/0/Android/data/%s/files", g_package);
        MakeDirs(dir);
        snprintf(path, sizeof(path), "%s/bbcr.log", dir);
        if (OpenFile(path)) return true;
    }

    if (OpenFile("/data/local/tmp/bbcr.log")) return true;

    if (g_package[0] != '\0') {
        char dir[kPathSize];
        snprintf(dir, sizeof(dir), "/data/data/%s/files", g_package);
        MakeDirs(dir);
        char path[kPathSize];
        snprintf(path, sizeof(path), "%s/bbcr.log", dir);
        if (OpenFile(path)) return true;
    }

    return false;
}

const char* LevelName(int priority) {
    switch (priority) {
        case ANDROID_LOG_DEBUG:
            return "D";
        case ANDROID_LOG_INFO:
            return "I";
        case ANDROID_LOG_WARN:
            return "W";
        case ANDROID_LOG_ERROR:
            return "E";
        default:
            return "?";
    }
}

}

void bb_log_init(const char* packageName) {
    if (packageName == nullptr) return;
    pthread_mutex_lock(&g_lock);
    snprintf(g_package, sizeof(g_package), "%s", packageName);
    g_openTried = false;
    pthread_mutex_unlock(&g_lock);
    EnsureOpen();
}

void bb_log_flush() {
    pthread_mutex_lock(&g_lock);
    if (g_file != nullptr) fflush(g_file);
    pthread_mutex_unlock(&g_lock);
}

const char* bb_log_path() { return g_path; }

void bb_log_write(int priority, const char* fmt, ...) {
    char line[1024];
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    struct tm tmNow;
    time_t sec = tv.tv_sec;
    localtime_r(&sec, &tmNow);

    int offset = snprintf(line, sizeof(line), "%02d:%02d:%02d.%03d %s ", tmNow.tm_hour, tmNow.tm_min,
                          tmNow.tm_sec, (int)(tv.tv_usec / 1000), LevelName(priority));
    if (offset < 0) return;

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(line + offset, sizeof(line) - offset - 2, fmt, args);
    va_end(args);
    if (written > 0) offset += written;
    if (offset > (int)sizeof(line) - 2) offset = (int)sizeof(line) - 2;
    line[offset++] = '\n';
    line[offset] = '\0';

    pthread_mutex_lock(&g_lock);
    if (EnsureOpen()) {
        if (g_file != nullptr) {
            fwrite(line, 1, (size_t)offset, g_file);
            fflush(g_file);
        }
    } else if (g_pendingLen + (size_t)offset < kPendingSize) {
        memcpy(g_pending + g_pendingLen, line, (size_t)offset);
        g_pendingLen += (size_t)offset;
    }
    pthread_mutex_unlock(&g_lock);
}
