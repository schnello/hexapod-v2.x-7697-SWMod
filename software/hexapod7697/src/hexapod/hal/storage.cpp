#include <LFlash.h>

#include "storage.h"

namespace hexapod { namespace hal {

    namespace {
        const char* const kSection = "HEXAPOD";
    }

    void storageBegin() {
        LFlash.begin();
    }

    int storageRead(const char* key, void* buffer, uint32_t& size) {
        return LFlash.read(kSection, key, (uint8_t*)buffer, &size);
    }

    bool storageWrite(const char* key, const void* data, uint32_t size) {
        return LFlash.write(kSection, key, LFLASH_RAW_DATA, (const uint8_t*)data, size) == LFLASH_OK;
    }

}}
