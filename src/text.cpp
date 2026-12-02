#include "misc.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <atomic>

#include "And64InlineHook.hpp"
#include "il2cpp.h"
#include "log.h"
#include "manager.h"

namespace bb {

namespace {

std::atomic<bool> g_rgbText(false);
std::atomic<bool> g_uppercase(false);

void* g_setTextMethod = nullptr;
uintptr_t g_setTextEntry = 0;
void* g_setTextTrampoline = nullptr;
bool g_hooked = false;

typedef void (*SetTextFn)(void* self, void* value);
SetTextFn g_origSetText = nullptr;

uint32_t HsvToRgb(float hue) {
    hue = fmodf(hue, 360.0f);
    if (hue < 0.0f) hue += 360.0f;

    const float x = 1.0f - fabsf(fmodf(hue / 60.0f, 2.0f) - 1.0f);
    float r = 0, g = 0, b = 0;
    if (hue < 60.0f) {
        r = 1;
        g = x;
    } else if (hue < 120.0f) {
        r = x;
        g = 1;
    } else if (hue < 180.0f) {
        g = 1;
        b = x;
    } else if (hue < 240.0f) {
        g = x;
        b = 1;
    } else if (hue < 300.0f) {
        r = x;
        b = 1;
    } else {
        r = 1;
        b = x;
    }
    return (((uint32_t)(r * 255.0f + 0.5f)) << 16) | (((uint32_t)(g * 255.0f + 0.5f)) << 8) |
           ((uint32_t)(b * 255.0f + 0.5f));
}

bool IsSpaceChar(uint16_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

size_t AppendUtf8(char* out, uint16_t wc) {
    if (wc < 0x80) {
        out[0] = (char)wc;
        return 1;
    }
    if (wc < 0x800) {
        out[0] = (char)(0xC0 | (wc >> 6));
        out[1] = (char)(0x80 | (wc & 0x3F));
        return 2;
    }
    out[0] = (char)(0xE0 | (wc >> 12));
    out[1] = (char)(0x80 | ((wc >> 6) & 0x3F));
    out[2] = (char)(0x80 | (wc & 0x3F));
    return 3;
}

void* TransformText(void* original) {
    const bool wantUpper = g_uppercase.load();
    const bool wantColor = g_rgbText.load();
    if (!wantUpper && !wantColor) return nullptr;

    const int len = StringLength(original);
    if (len <= 0) return nullptr;

    const uint16_t* chars = StringChars(original);
    if (chars == nullptr) return nullptr;

    int colorable = 0;
    if (wantColor) {
        bool inTag = false;
        for (int i = 0; i < len; ++i) {
            const uint16_t c = chars[i];
            if (c == '<') inTag = true;
            if (inTag) {
                if (c == '>') inTag = false;
                continue;
            }
            if (!IsSpaceChar(c)) ++colorable;
        }
        if (colorable == 0) return nullptr;
    }

    const size_t capacity = (size_t)len * 4 + (size_t)colorable * 20 + 16;
    char* buffer = static_cast<char*>(malloc(capacity));
    if (buffer == nullptr) return nullptr;

    size_t out = 0;
    int index = 0;
    bool inTag = false;

    for (int i = 0; i < len && out + 24 < capacity; ++i) {
        uint16_t wc = chars[i];

        if (wc == '<') inTag = true;
        if (inTag) {
            if (wc < 0x80) buffer[out++] = (char)wc;
            if (wc == '>') inTag = false;
            continue;
        }

        if (wantUpper && wc >= 'a' && wc <= 'z') wc = (uint16_t)(wc - 'a' + 'A');

        if (IsSpaceChar(wc)) {
            out += AppendUtf8(buffer + out, wc);
            continue;
        }

        if (wantColor) {
            const uint32_t rgb = HsvToRgb((float)index * 360.0f / (float)colorable);
            const int n = snprintf(buffer + out, capacity - out, "<color=#%06X>", rgb);
            if (n > 0) out += (size_t)n;
            ++index;
        }
        out += AppendUtf8(buffer + out, wc);
    }
    buffer[out] = '\0';

    void* result = NewString(buffer);
    free(buffer);
    return result;
}

void HookedSetText(void* self, void* value) {
    if (g_origSetText == nullptr) return;

    if (value != nullptr) {
        void* transformed = TransformText(value);
        if (transformed != nullptr) {
            g_origSetText(self, transformed);
            return;
        }
    }
    g_origSetText(self, value);
}

bool EnsureTextHook() {
    if (g_hooked) return true;

    static const char* kAssemblies[] = {"Unity.TextMeshPro", "Unity.TextMeshPro.dll", "TextMeshPro", nullptr};

    void* tmpClass = nullptr;
    const char* used = nullptr;
    for (int i = 0; kAssemblies[i] != nullptr; ++i) {
        void* image = ImageByName(kAssemblies[i]);
        if (image == nullptr) continue;
        tmpClass = ClassInImage(image, "TMPro", "TMP_Text");
        if (tmpClass != nullptr) {
            used = kAssemblies[i];
            break;
        }
    }
    if (tmpClass == nullptr) {
        static const char* kFallback[] = {"Unity.TextMeshPro", "Unity.TextMeshPro.Core", "TextMeshPro"};
        for (int i = 0; i < 3; ++i) {
            void* image = ImageByName(kFallback[i]);
            if (image == nullptr) continue;
            tmpClass = ClassInImage(image, "TMPro", "TMP_Text");
            if (tmpClass != nullptr) {
                used = kFallback[i];
                break;
            }
        }
    }
    if (tmpClass == nullptr) {
        LOGW("text: TMPro.TMP_Text not found");
        return false;
    }

    g_setTextMethod = Method(tmpClass, "set_text", 1);
    if (g_setTextMethod == nullptr) {
        LOGW("text: TMP_Text.set_text not found");
        return false;
    }
    g_setTextEntry = MethodEntry(g_setTextMethod);
    if (g_setTextEntry < 0x1000) {
        LOGE("text: set_text has no body (%p)", (void*)g_setTextEntry);
        return false;
    }

    void* trampoline = nullptr;
    A64HookFunction((void*)g_setTextEntry, (void*)&HookedSetText, &trampoline);
    if (trampoline == nullptr) {
        LOGE("text: A64HookFunction failed for set_text");
        return false;
    }

    g_setTextTrampoline = trampoline;
    g_origSetText = (SetTextFn)trampoline;
    g_hooked = true;
    LOGI("text: TMP_Text found in %s, set_text=%p hooked", used != nullptr ? used : "?", (void*)g_setTextEntry);
    return true;
}

}

bool PrepareText() {
    EnsureTextHook();
    return true;
}

bool SetRgbText(bool enabled) {
    g_rgbText.store(enabled);
    if (enabled && !EnsureTextHook()) {
        g_rgbText.store(false);
        return false;
    }
    LOGI("rgb text %s", enabled ? "ON" : "OFF");
    return true;
}

bool IsRgbText() { return g_rgbText.load(); }

bool SetForceUppercase(bool enabled) {
    g_uppercase.store(enabled);
    if (enabled && !EnsureTextHook()) {
        g_uppercase.store(false);
        return false;
    }
    LOGI("force uppercase %s", enabled ? "ON" : "OFF");
    return true;
}

bool IsForceUppercase() { return g_uppercase.load(); }

}
