#pragma once

#include <stdint.h>

namespace bb {

bool InitIl2Cpp();

bool RuntimeReady();

void Attach();

void* GameImage();
void* UnityImage();
void* ImageByName(const char* assemblyName);

void* GameClass(const char* name);
void* ClassInImage(void* image, const char* namespaze, const char* name);

void* Method(void* klass, const char* name, int paramCount);
uintptr_t MethodEntry(void* methodInfo);
void* Field(void* klass, const char* name);
int FieldOffset(void* field);

void* Invoke(void* methodInfo, void* self, void** params);
void* Unbox(void* boxed);

void* NewString(const char* utf8);
int StringLength(void* managedString);
const uint16_t* StringChars(void* managedString);

bool ValidObject(void* object);

}
