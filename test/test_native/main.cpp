#include <unity.h>
#include "raith.h"

static uint8_t bytes[8*6*2];
static Framebuffer fb(8,6,bytes);
void setUp(){fb.clear(0);}
void tearDown(){}
static void pixel(){
    fb.set_pixel(2,3,0x1234);
    TEST_ASSERT_EQUAL_HEX16(0x1234,fb.get_pixel(2,3));
    TEST_ASSERT_EQUAL_HEX8(0x12,bytes[2*(3*8+2)]);
    TEST_ASSERT_EQUAL_HEX8(0x34,bytes[2*(3*8+2)+1]);
    fb.set_pixel(-1,0,0xffff);
    TEST_ASSERT_EQUAL(0,fb.get_pixel(-1,0));
}
static void fill(){
    fb.clear(0x1234);
    TEST_ASSERT_EQUAL_HEX16(0x1234,fb.get_pixel(7,5));
    fb.fill_span(-2,1,4,0xffff);
    TEST_ASSERT_EQUAL_HEX16(0xffff,fb.get_pixel(0,1));
    TEST_ASSERT_EQUAL_HEX16(0xffff,fb.get_pixel(1,1));
    TEST_ASSERT_EQUAL_HEX16(0x1234,fb.get_pixel(2,1));
    fb.fill_rect(6,4,2,2,0xf800);
    TEST_ASSERT_EQUAL_HEX16(0xf800,fb.get_pixel(7,5));
}
static void blit(){
    const uint16_t src[]={1,2,3,4,5,6};
    fb.blit_rgb565(-1,4,3,2,src);
    TEST_ASSERT_EQUAL(2,fb.get_pixel(0,4));
    TEST_ASSERT_EQUAL(6,fb.get_pixel(1,5));
    TEST_ASSERT_EQUAL(0,fb.get_pixel(2,5));
}
static void contacts(){
    Contacts t;Touch::Contact c[2];
    t.update(1,2,3,true);t.update(1,4,5,true);
    TEST_ASSERT_EQUAL(1,t.get(c,2));
    TEST_ASSERT_EQUAL(4,c[0].x);
    t.update(1,0,0,false);TEST_ASSERT_EQUAL(0,t.get(c,2));
}
int main(){UNITY_BEGIN();RUN_TEST(pixel);RUN_TEST(fill);RUN_TEST(blit);RUN_TEST(contacts);return UNITY_END();}
