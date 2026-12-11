#include "raith_game.h"
#include "game_vector.h"

// Only the PocketOS Display is visible here. The private vector bridge
// converts between the two independent display ABIs without sharing types.
namespace {
uint32_t pack(raith::Color c) {
    return ((c >> 16) & 0xF800u) | ((c >> 13) & 0x07E0u) | ((c >> 11) & 31u);
}
uint32_t unpack(uint32_t c) {
    const auto r = (c >> 11) & 31u, g = (c >> 5) & 63u, b = c & 31u;
    return ((r << 3 | r >> 2) << 24) | ((g << 2 | g >> 4) << 16)
         | ((b << 3 | b >> 2) << 8) | 255u;
}
Display& target(void* user) { return *static_cast<Display*>(user); }
raith::detail::VectorSurface make_surface(Display& display) {
    return {
        display.get_resolution_x(), display.get_resolution_y(), &display,
        [](void* user, int x, int y, uint32_t c) {
            target(user).set_pixel(x, y, pack(c));
        },
        [](void* user, int x, int y) -> uint32_t {
            auto& d = target(user);
            if (x < 0 || y < 0 || x >= d.get_resolution_x() || y >= d.get_resolution_y()) return 0;
            return unpack(d.get_pixel(x, y));
        },
        [](void* user, int x, int y, int w, uint32_t c) {
            target(user).fill_span(x, y, w, pack(c));
        },
        [](void* user, uint32_t c) { target(user).clear(pack(c)); }
    };
}
}

namespace raith {
struct Game::Impl {
    Display& display;
    const Touch& input;
    std::unique_ptr<detail::VectorText, decltype(&detail::destroy_vector)> vector;
    Impl(Display& d, const Touch& t)
        : display(d), input(t),
          vector(detail::create_vector(make_surface(d)), detail::destroy_vector) {}
};

Game::Game(Display& display, const Touch& touch)
    : impl_(new Impl(display, touch)) {}
Game::~Game() = default;
int Game::width() const { return impl_->display.get_resolution_x(); }
int Game::height() const { return impl_->display.get_resolution_y(); }
const Touch& Game::touch() const { return impl_->input; }
void Game::clear(Color c) { impl_->display.clear(pack(c)); }
void Game::pixel(int x, int y, Color c) { impl_->display.set_pixel(x, y, pack(c)); }
void Game::rect(int x, int y, int w, int h, Color c) {
    impl_->display.fill_rect(x, y, w, h, pack(c));
}
bool Game::text(float x, float baseline, const char* value, float size, Color c) {
    return detail::draw_text(impl_->vector.get(), x, baseline, value, size, c);
}
float Game::text_width(const char* value, float size) {
    return detail::text_width(value, size);
}
}
