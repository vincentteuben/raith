#include "game_vector.h"

// Only RASTA's Display is visible in this compilation unit.
// Never include the PocketOS Display.h (directly or transitively) here.
#define Display RastaDisplay
#include "kehmra.h"
#undef Display

namespace raith::detail {
namespace {
class Surface final : public RastaDisplay {
    VectorSurface target_;
public:
    explicit Surface(VectorSurface target)
        : RastaDisplay(target.width, target.height, PixelFormat::RGBA8888),
          target_(target) {}
    void set_pixel(int x, int y, uint32_t color) override {
        target_.set_pixel(target_.user, x, y, color);
    }
    uint32_t get_pixel(int x, int y) const override {
        return target_.get_pixel(target_.user, x, y);
    }
    void fill_span(int x, int y, int w, uint32_t color) override {
        target_.fill_span(target_.user, x, y, w, color);
    }
    void clear(uint32_t color) override { target_.clear(target_.user, color); }
    const void* pixels() const override { return nullptr; }
};
}

class VectorText {
public:
    Surface surface;
    Kehmra renderer;
    explicit VectorText(VectorSurface target) : surface(target), renderer(surface) {}
};

VectorText* create_vector(VectorSurface target) { return new VectorText(target); }
void destroy_vector(VectorText* vector) { delete vector; }
bool draw_text(VectorText* vector, float x, float baseline,
               const char* text, float size, uint32_t color) {
    return vector->renderer.text(x, baseline, text, size, color) == KehmraStatus::ok;
}
float text_width(const char* text, float size) { return Kehmra::text_width(text, size); }
}
