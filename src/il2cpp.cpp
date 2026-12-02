#include "il2cpp.h"

#include <dlfcn.h>
#include <string.h>
#include <time.h>

#include "log.h"

namespace bb {

namespace {

typedef void* (*fn_domain_get)();
typedef void* (*fn_domain_assembly_open)(void* domain, const char* name);
typedef void* (*fn_assembly_get_image)(void* assembly);
typedef void* (*fn_class_from_name)(void* image, const char* namespaze, const char* name);
typedef void* (*fn_class_get_method_from_name)(void* klass, const char* name, int argsCount);
typedef void* (*fn_class_get_field_from_name)(void* klass, const char* name);
typedef int (*fn_field_get_offset)(void* field);
typedef void (*fn_thread_attach)(void* domain);
typedef void* (*fn_runtime_invoke)(void* method, void* obj, void** params, void** exc);
typedef void* (*fn_object_unbox)(void* obj);
typedef void* (*fn_string_new)(const char* str);
typedef int32_t (*fn_string_length)(void* str);
typedef uint16_t* (*fn_string_chars)(void* str);

void* g_il2cpp = nullptr;

fn_domain_get p_domain_get = nullptr;
fn_domain_assembly_open p_domain_assembly_open = nullptr;
fn_assembly_get_image p_assembly_get_image = nullptr;
fn_class_from_name p_class_from_name = nullptr;
fn_class_get_method_from_name p_class_get_method_from_name = nullptr;
fn_class_get_field_from_name p_class_get_field_from_name = nullptr;
fn_field_get_offset p_field_get_offset = nullptr;
fn_thread_attach p_thread_attach = nullptr;
fn_runtime_invoke p_runtime_invoke = nullptr;
fn_object_unbox p_object_unbox = nullptr;
fn_string_new p_string_new = nullptr;
fn_string_length p_string_length = nullptr;
fn_string_chars p_string_chars = nullptr;

bool g_attached = false;
uint64_t g_loadedAt = 0;

uint64_t NowMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}

void* OpenImage(const char* assemblyName) {
    if (p_domain_assembly_open == nullptr || p_domain_get == nullptr || p_assembly_get_image == nullptr) {
        return nullptr;
    }
    void* domain = p_domain_get();
    if (domain == nullptr) return nullptr;
    void* asm_ = p_domain_assembly_open(domain, assemblyName);
    if (asm_ == nullptr) return nullptr;
    void* img = p_assembly_get_image(asm_);
    return (img != nullptr && (uintptr_t)img >= 0x1000) ? img : nullptr;
}

}

bool InitIl2Cpp() {
    if (g_il2cpp != nullptr) return true;

    g_il2cpp = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_LAZY | RTLD_LOCAL);
    if (g_il2cpp == nullptr) return false;

    p_domain_get = (fn_domain_get)dlsym(g_il2cpp, "il2cpp_domain_get");
    p_domain_assembly_open = (fn_domain_assembly_open)dlsym(g_il2cpp, "il2cpp_domain_assembly_open");
    p_assembly_get_image = (fn_assembly_get_image)dlsym(g_il2cpp, "il2cpp_assembly_get_image");
    p_class_from_name = (fn_class_from_name)dlsym(g_il2cpp, "il2cpp_class_from_name");
    p_class_get_method_from_name =
        (fn_class_get_method_from_name)dlsym(g_il2cpp, "il2cpp_class_get_method_from_name");
    p_class_get_field_from_name =
        (fn_class_get_field_from_name)dlsym(g_il2cpp, "il2cpp_class_get_field_from_name");
    p_field_get_offset = (fn_field_get_offset)dlsym(g_il2cpp, "il2cpp_field_get_offset");
    p_thread_attach = (fn_thread_attach)dlsym(g_il2cpp, "il2cpp_thread_attach");
    p_runtime_invoke = (fn_runtime_invoke)dlsym(g_il2cpp, "il2cpp_runtime_invoke");
    p_object_unbox = (fn_object_unbox)dlsym(g_il2cpp, "il2cpp_object_unbox");
    p_string_new = (fn_string_new)dlsym(g_il2cpp, "il2cpp_string_new");
    p_string_length = (fn_string_length)dlsym(g_il2cpp, "il2cpp_string_length");
    p_string_chars = (fn_string_chars)dlsym(g_il2cpp, "il2cpp_string_chars");

    if (p_class_get_method_from_name == nullptr || p_field_get_offset == nullptr) {
        LOGW("il2cpp: essential symbols missing");
        return false;
    }

    g_loadedAt = NowMs();
    LOGI("il2cpp: symbols ready");
    return true;
}

bool RuntimeReady() {
    if (g_loadedAt == 0) return false;
    return NowMs() - g_loadedAt > 2500;
}

void Attach() {
    if (g_attached) return;
    if (p_domain_get == nullptr || p_thread_attach == nullptr) return;
    void* domain = p_domain_get();
    if (domain == nullptr) return;
    p_thread_attach(domain);
    g_attached = true;
    LOGI("il2cpp: thread attached");
}

void* GameImage() { return OpenImage("Assembly-CSharp"); }

void* ImageByName(const char* assemblyName) {
    if (assemblyName == nullptr) return nullptr;
    return OpenImage(assemblyName);
}

void* UnityImage() {
    void* image = OpenImage("UnityEngine.CoreModule");
    if (image != nullptr) return image;
    return OpenImage("UnityEngine");
}

void* ClassInImage(void* image, const char* namespaze, const char* name) {
    if (image == nullptr || p_class_from_name == nullptr) return nullptr;
    return p_class_from_name(image, namespaze, name);
}

void* GameClass(const char* name) {
    if (name == nullptr) return nullptr;
    void* image = GameImage();
    if (image == nullptr) return nullptr;

    void* klass = p_class_from_name(image, "", name);
    if (klass != nullptr) return klass;
    return p_class_from_name(image, "BaldiScripts", name);
}

void* Method(void* klass, const char* name, int paramCount) {
    if (klass == nullptr || name == nullptr || p_class_get_method_from_name == nullptr) return nullptr;
    return p_class_get_method_from_name(klass, name, paramCount);
}

uintptr_t MethodEntry(void* methodInfo) {
    if (methodInfo == nullptr) return 0;
    uintptr_t entry = 0;
    memcpy(&entry, methodInfo, sizeof(entry));
    return entry;
}

void* Field(void* klass, const char* name) {
    if (klass == nullptr || name == nullptr || p_class_get_field_from_name == nullptr) return nullptr;
    return p_class_get_field_from_name(klass, name);
}

int FieldOffset(void* field) {
    if (field == nullptr || p_field_get_offset == nullptr) return -1;
    return p_field_get_offset(field);
}

void* Invoke(void* methodInfo, void* self, void** params) {
    if (methodInfo == nullptr || p_runtime_invoke == nullptr) return nullptr;
    void* exc = nullptr;
    void* result = p_runtime_invoke(methodInfo, self, params, &exc);
    return exc != nullptr ? nullptr : result;
}

void* Unbox(void* boxed) {
    if (boxed == nullptr || p_object_unbox == nullptr) return nullptr;
    return p_object_unbox(boxed);
}

void* NewString(const char* utf8) {
    if (utf8 == nullptr || p_string_new == nullptr) return nullptr;
    return p_string_new(utf8);
}

int StringLength(void* managedString) {
    if (managedString == nullptr || p_string_length == nullptr) return -1;
    const int32_t len = p_string_length(managedString);
    return (len < 0 || len > 65536) ? -1 : len;
}

const uint16_t* StringChars(void* managedString) {
    if (managedString == nullptr || p_string_chars == nullptr) return nullptr;
    return p_string_chars(managedString);
}

bool ValidObject(void* object) {
    if (object == nullptr) return false;
    if (((uintptr_t)object & 7) != 0) return false;

    const void* klassPtr = *reinterpret_cast<void**>(object);
    if (klassPtr == nullptr || ((uintptr_t)klassPtr & 7) != 0) return false;

    const char* name = nullptr;
    memcpy(&name, static_cast<const uint8_t*>(klassPtr) + 0x10, sizeof(name));
    if (name == nullptr) return false;

    for (int i = 0; i < 96; ++i) {
        const unsigned char c = (unsigned char)name[i];
        if (c == '\0') return i > 0;
        if (c < 0x20 || c > 0x7E) return false;
    }
    return false;
}

}
