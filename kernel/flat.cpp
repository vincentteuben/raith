#include "raith_kernel.h"
#include "raith_pixels.h"

// A flat, freestanding, position-independent native kernel.
// No libc, OS APIs, imported symbols, dynamic library or relocation.
extern "C" __attribute__((section(".text.kernel"), used, noinline))
int32_t kernel(void* raw)
{
    auto* c = static_cast<RaithKernelContext*>(raw);
    if (!c || c->version != 1 || !c->width || !c->height ||
        c->width > 4096 || c->height > 4096 || !c->pixels ||
        !c->artwork || !c->render || !c->present) return -1;
    const uint32_t count = c->width * c->height;
    if (c->pixels_size < count*2 || c->artwork_count < count) return -2;

    for (;;) {
        const int32_t status = c->render(c->user, c->artwork, c->width, c->height);
        if (status <= 0) return status;
        if (status != 1) return -3;
        RaithPixels::write_span(c->pixels, c->artwork, count);
        if (c->present(c->user, c->pixels, c->width, c->height)) return -4;
    }
}
