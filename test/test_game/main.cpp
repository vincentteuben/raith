#include <unity.h>
#include "raith_game.h"

static uint8_t bytes[800*480*2];
static Framebuffer fb(800, 480, bytes);
static Contacts contacts;
static raith::Game game(fb, contacts);

void setUp() { game.clear(raith::Black); }
void tearDown() {}
static void primitives() {
    TEST_ASSERT_EQUAL(800, game.width());
    TEST_ASSERT_EQUAL(480, game.height());
    game.clear(0x0000FFFFu);
    TEST_ASSERT_EQUAL_HEX16(0x001F, fb.get_pixel(799,479));
    game.rect(-2, 1, 4, 2, 0x00FF00FFu);
    TEST_ASSERT_EQUAL_HEX16(0x07E0, fb.get_pixel(0,1));
    TEST_ASSERT_EQUAL_HEX16(0x001F, fb.get_pixel(2,1));
    game.pixel(10,20,0xFF0000FFu);
    TEST_ASSERT_EQUAL_HEX16(0xF800, fb.get_pixel(10,20));
    game.pixel(-1,20,raith::White);
    TEST_ASSERT_EQUAL_HEX16(0x001F, fb.get_pixel(0,20));
}
static void hello_world() {
    TEST_ASSERT_TRUE(game.text(100,260,"Hello World!",48,raith::White));
    unsigned lit=0, white=0, outside=0, partial=0;
    for(int y=0;y<480;++y) for(int x=0;x<800;++x) {
        const auto color=fb.get_pixel(x,y);
        if(!color) continue;
        ++lit;
        if(color==0xFFFF) ++white; else ++partial;
        if(x<90 || x>=700 || y<180 || y>280) ++outside;
    }
    TEST_ASSERT_TRUE(lit>100);
    TEST_ASSERT_TRUE(white>0);
    TEST_ASSERT_TRUE(partial>0);
    TEST_ASSERT_EQUAL(0,outside);
    frame(game); // The actual starter must draw the same frame.
    unsigned again=0;
    for(int y=0;y<480;++y) for(int x=0;x<800;++x)
        if(fb.get_pixel(x,y)) ++again;
    TEST_ASSERT_EQUAL(lit,again);
    game.clear(raith::Black);
    TEST_ASSERT_TRUE(game.text(-15,20,"H",48,raith::White));
}
int main() {
    UNITY_BEGIN();
    RUN_TEST(primitives);
    RUN_TEST(hello_world);
    return UNITY_END();
}
