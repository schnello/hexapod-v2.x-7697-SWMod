#pragma once

#include <stdint.h>

namespace hexapod { namespace hal {

    //
    // Named values in the flash of the board, they survive a restart and a
    // firmware update.
    //

    // call once at the start of setup()
    void storageBegin();

    // size: in: size of the buffer, out: size of the value. Returns 0 if ok,
    // otherwise the error code of the flash library.
    int storageRead(const char* key, void* buffer, uint32_t& size);

    bool storageWrite(const char* key, const void* data, uint32_t size);

}}
