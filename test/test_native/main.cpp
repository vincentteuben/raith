#include <unity.h>
#include "raith.h"
#include "native565_framebuffer.h"
#include "crowpanel_touch.h"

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

static void native_words(){
    uint16_t words[48]{};
    uint8_t snapshot[96]{};
    Native565Framebuffer target(8,6,words,snapshot);
    target.clear(0x1234);
    target.fill_span(-2,1,4,0xffff);
    target.fill_span(7,5,20,0xf800);
    target.fill_span(-20,0,2,0);
    target.set_pixel(2,3,0x07e0);
    TEST_ASSERT_EQUAL_HEX16(0x07e0,words[26]);
    TEST_ASSERT_EQUAL_HEX16(0xffff,target.get_pixel(1,1));
    TEST_ASSERT_EQUAL_HEX16(0x1234,target.get_pixel(2,1));
    TEST_ASSERT_EQUAL_HEX16(0xf800,target.get_pixel(7,5));
    TEST_ASSERT_EQUAL(0,target.get_pixel(-1,0));
    const auto* p=static_cast<const uint8_t*>(target.pixels());
    TEST_ASSERT_EQUAL_HEX8(0x07,p[52]);
    TEST_ASSERT_EQUAL_HEX8(0xe0,p[53]);
    TEST_ASSERT_EQUAL_HEX8(0xf8,p[94]);
    TEST_ASSERT_EQUAL_HEX8(0x00,p[95]);
}
static void gt911_report(){
    Contacts t;Touch::Contact c[5]{};
    const uint8_t report[]={1,0x20,0x03,0xe0,0x01,0,0,0,
                            2,0,0,0,0,0,0,0};
    TEST_ASSERT_TRUE(CrowPanelTouch::decode(t,report,2));
    TEST_ASSERT_EQUAL(2,t.get(c,5));
    TEST_ASSERT_EQUAL(1,c[0].id);
    TEST_ASSERT_EQUAL(799,c[0].x);
    TEST_ASSERT_EQUAL(479,c[0].y);
    TEST_ASSERT_EQUAL(0,c[1].x);
    TEST_ASSERT_EQUAL(0,c[1].y);
    TEST_ASSERT_FALSE(CrowPanelTouch::decode(t,report,6));
    TEST_ASSERT_EQUAL(2,t.get(c,5));
    const uint8_t bad[]={3,0xff,0xff,0,0,0,0,0};
    TEST_ASSERT_FALSE(CrowPanelTouch::decode(t,bad,1));
    TEST_ASSERT_EQUAL(2,t.get(c,5));
    TEST_ASSERT_TRUE(CrowPanelTouch::decode(t,nullptr,0));
    TEST_ASSERT_EQUAL(0,t.get(c,5));
}
static void gt911_axes(){
    Contacts t;Touch::Contact c[5]{};
    const uint8_t report[]={
        0,0,0,0,0,0,0,0, // top left
        1,0x1f,0x03,0,0,0,0,0, // top right
        2,0,0,0xdf,0x01,0,0,0, // bottom left
        3,0x1f,0x03,0xdf,0x01,0,0,0, // bottom right
        4,0x90,0x01,0xf0,0,0,0,0 // center
    };
    TEST_ASSERT_TRUE(CrowPanelTouch::decode(t,report,5));
    TEST_ASSERT_EQUAL(5,t.get(c,5));
    const int xs[]={0,799,0,799,400};
    const int ys[]={0,0,479,479,240};
    for(unsigned i=0;i<5;++i){
        TEST_ASSERT_EQUAL(i,c[i].id);
        TEST_ASSERT_EQUAL(xs[i],c[i].x);
        TEST_ASSERT_EQUAL(ys[i],c[i].y);
    }
}
int main(){UNITY_BEGIN();RUN_TEST(pixel);RUN_TEST(fill);RUN_TEST(blit);RUN_TEST(contacts);RUN_TEST(native_words);RUN_TEST(gt911_report);RUN_TEST(gt911_axes);return UNITY_END();}
