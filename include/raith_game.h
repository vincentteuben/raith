#pragma once
#include "raith.h"
#include <memory>

namespace raith {
using Color = uint32_t; // 0xRRGGBBAA
inline constexpr Color Black = 0x000000FFu;
inline constexpr Color White = 0xFFFFFFFFu;

// Optional game-facing layer; the RAITH display core remains independent.
class Game {
public:
    Game(Display& display, const Touch& touch);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    int width() const;
    int height() const;
    const Touch& touch() const;
    void clear(Color color);
    void pixel(int x, int y, Color color);
    void rect(int x, int y, int w, int h, Color color);
    bool text(float x, float baseline, const char* value, float size,
              Color color = White);
    static float text_width(const char* value, float size);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}

// Called once per frame by the host. Edit src/application.cpp.
void frame(raith::Game& game);
