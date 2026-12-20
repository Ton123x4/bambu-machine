#pragma once

#include <string>

#define BAMBU_REGISTRY_INVALID -1

namespace Bambu
{
    typedef struct Registry Registry, *RegistryRef;

    RegistryRef RegistryInit(const std::string& file_name);

    void RegistryRelease(RegistryRef self);

    short RegistryFetch(RegistryRef self, const char* name);

    short RegistryCreate(RegistryRef self, const char* name);

    void RegistryRead(RegistryRef self, short index, void* buffer, int length);

    void RegistryUpdate(RegistryRef self, short index, const void* bytes, short length);

    void RegistryDelete(RegistryRef self, short index);
}
