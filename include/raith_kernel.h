#pragma once
#include <stdint.h>

// Native runtime ABI. All buffers belong to the caller. The kernel manages
// the frame loop and writes the actual RAITH RGB565 framebuffer.
// No dependency on a particular bootloader or application.
struct RaithKernelContext
{
    uint32_t version;
    uint32_t width, height;
    uint8_t* pixels;
    uint32_t pixels_size;
    uint16_t* artwork;
    uint32_t artwork_count;
    void* user;

    // 1 = a new native-word frame, 0 = finished, negative = failure.
    int32_t (*render)(void* user, uint16_t* artwork, uint32_t width, uint32_t height);
    // 0 = presented, nonzero = failure. Pixels are big endian RGB565.
    int32_t (*present)(void* user, const uint8_t* pixels, uint32_t width, uint32_t height);
};
