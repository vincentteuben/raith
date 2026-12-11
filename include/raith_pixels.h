#pragma once
#include <stdint.h>

namespace RaithPixels {
// Shared RGB565 native-word -> contract big-endian byte conversion.
inline __attribute__((always_inline)) void write_span(uint8_t* dst, const uint16_t* src, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        const uint16_t c = src[i];
        dst[i*2] = uint8_t(c >> 8);
        dst[i*2+1] = uint8_t(c);
    }
}
}
