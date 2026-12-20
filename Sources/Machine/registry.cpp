#define _CRT_SECURE_NO_WARNINGS

#include "registry.h"

#include <cstdint>
#include <cstring>
#include <cstdio>

namespace Bambu
{
    constexpr auto kRegistryNameMax = 255;
    constexpr auto kRegistryValueMax = INT16_MAX;
    constexpr auto kRegistryCapacity = 510;

    struct RegistryEntry {
        char name[kRegistryNameMax];
        char value[INT16_MAX];
    };

    struct Registry {
        FILE* stream;
        RegistryEntry entries[kRegistryCapacity];
    };

    RegistryRef RegistryInit(const std::string& file_name)
    {
        auto registry_stream = fopen(file_name.c_str(), "wb+");

        if (registry_stream == nullptr) {
            return nullptr;
        }

        auto registry_object = new Registry { registry_stream };
        auto registry_size = sizeof(registry_object->entries);

        fread(registry_object->entries, registry_size, 1, registry_stream);

        return registry_object;
    }

    void RegistryRelease(RegistryRef self)
    {
        if (self->stream) {
            rewind(self->stream);
            fwrite(self->entries, sizeof(self->entries), 1, self->stream);
            fclose(self->stream);
        }

        delete self;
    }

    static bool checkRegistryName(const char* str1, const char* str2)
    {
        const auto string_length = strlen(str2);

        if (string_length > kRegistryNameMax) {
            return false;
        }

        while (*str1 == *str2++) {
            if (*str1++ == 0) {
                return true;
            }
        }

        return false;
    }

    short RegistryFetch(RegistryRef self, const char* name)
    {
        for (int index = 0; index < kRegistryCapacity; index++) {
            auto& entry = self->entries[index];

            if (checkRegistryName(entry.name, name)) {
                return index;
            }
        }

        return BAMBU_REGISTRY_INVALID;
    }

    short RegistryCreate(RegistryRef self, const char* name)
    {
        auto string_length = strlen(name);

        if (string_length >= kRegistryNameMax) {
            return BAMBU_REGISTRY_INVALID;
        }

        for (int index = 0; index < kRegistryCapacity; index++) {
            auto& entry = self->entries[index];

            if (entry.name[0] == 0) {
                memcpy(entry.name, name, string_length);
                return index;
            }
        }

        return BAMBU_REGISTRY_INVALID;
    }

    void RegistryRead(RegistryRef self, short index, void* buffer, int length)
    {
        if (index < kRegistryCapacity) {
            memcpy(buffer, self->entries[index].value, length);
        }
    }

    void RegistryUpdate(RegistryRef self, short index, const void* bytes, short length)
    {
        if (index < kRegistryCapacity && length <= kRegistryValueMax) {
            memcpy(self->entries[index].value, bytes, length);
        }
    }

    void RegistryDelete(RegistryRef self, short index)
    {
        if (index < kRegistryCapacity) {
            memset(self->entries[index].name, 0, kRegistryNameMax);
        }
    }
}
