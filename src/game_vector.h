#pragma once
#include <stdint.h>

// Private bridge: neither Display ABI crosses this boundary.
// The callbacks exchange opaque RGBA8888 pixels.
namespace raith::detail {
struct VectorSurface {
    int width, height;
    void* user;
    void (*set_pixel)(void*, int, int, uint32_t);
    uint32_t (*get_pixel)(void*, int, int);
    void (*fill_span)(void*, int, int, int, uint32_t);
    void (*clear)(void*, uint32_t);
};
class VectorText;
VectorText* create_vector(VectorSurface surface);
void destroy_vector(VectorText* vector);
bool draw_text(VectorText* vector, float x, float baseline,
               const char* text, float size, uint32_t color);
float text_width(const char* text, float size);
}
