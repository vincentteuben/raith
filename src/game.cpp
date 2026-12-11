#include "raith_game.h"

// RASTA and PocketOS both name their distinct Display interfaces Display.
// Keep the RASTA ABI private to the graphics adapter.
#define Display RastaDisplay
#include "kehmra.h"
#undef Display

namespace {
uint32_t pack(raith::Color c) {
    return ((c >> 16) & 0xF800u) | ((c >> 13) & 0x07E0u) | ((c >> 11) & 31u);
}
uint32_t unpack(uint32_t c) {
    const auto r = (c >> 11) & 31u, g = (c >> 5) & 63u, b = c & 31u;
    return ((r << 3 | r >> 2) << 24) | ((g << 2 | g >> 4) << 16)
         | ((b << 3 | b >> 2) << 8) | 255u;
}
class Surface final : public RastaDisplay {
    ::Display& target_;
public:
    explicit Surface(::Display& target)
        : RastaDisplay(target.get_resolution_x(), target.get_resolution_y(),
                       PixelFormat::RGBA8888), target_(target) {}
    void set_pixel(int x, int y, uint32_t c) override {
        target_.set_pixel(x, y, pack(c));
    }
    uint32_t get_pixel(int x, int y) const override {
        if (x < 0 || y < 0 || x >= get_resolution_x() || y >= get_resolution_y()) return 0;
        return unpack(target_.get_pixel(x, y));
    }
    void fill_span(int x, int y, int w, uint32_t c) override {
        target_.fill_span(x, y, w, pack(c));
    }
    void clear(uint32_t c) override { target_.clear(pack(c)); }
    const void* pixels() const override { return nullptr; }
};
}

namespace raith {
struct Game::Impl {
    Display& display;
    const Touch& input;
    Surface surface;
    Kehmra vector;
    Impl(Display& d, const Touch& t) : display(d), input(t), surface(d), vector(surface) {}
};

Game::Game(Display& display, const Touch& touch)
    : impl_(new Impl(display, touch)) {}
Game::~Game() = default;
int Game::width() const { return impl_->display.get_resolution_x(); }
int Game::height() const { return impl_->display.get_resolution_y(); }
const Touch& Game::touch() const { return impl_->input; }
void Game::clear(Color c) { impl_->surface.clear(c); }
void Game::pixel(int x, int y, Color c) { impl_->surface.set_pixel(x, y, c); }
void Game::rect(int x, int y, int w, int h, Color c) {
    impl_->display.fill_rect(x, y, w, h, pack(c));
}
bool Game::text(float x, float baseline, const char* value, float size, Color c) {
    return impl_->vector.text(x, baseline, value, size, c) == KehmraStatus::ok;
}
float Game::text_width(const char* value, float size) {
    return Kehmra::text_width(value, size);
}
}
