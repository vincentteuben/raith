#include <Arduino.h>
#include <unity.h>
#include "tab5_framebuffer.h"
static Tab5Framebuffer* fb;
void setUp(){}
void tearDown(){}
static void driver(){
    TEST_ASSERT_NOT_NULL(fb);TEST_ASSERT_TRUE(fb->valid());
    TEST_ASSERT_EQUAL(1280,fb->get_resolution_x());
    TEST_ASSERT_EQUAL(720,fb->get_resolution_y());
}
static void lazy_clear(){
    TEST_ASSERT_TRUE(fb->valid());
    fb->clear(0xffff);TEST_ASSERT_EQUAL_HEX16(0xffff,fb->get_pixel(1279,719));
    TEST_ASSERT_EQUAL(ESP_OK,fb->present());
    TEST_ASSERT_EQUAL(ESP_OK,fb->present());
    TEST_ASSERT_EQUAL(0,fb->presented_bytes());
    fb->set_pixel(10,10,0x1234);
    TEST_ASSERT_EQUAL_HEX16(0x1234,fb->get_pixel(10,10));
    TEST_ASSERT_EQUAL(ESP_OK,fb->present());
    TEST_ASSERT_EQUAL(1,fb->presented_tiles());
    fb->clear(0xffff);
    TEST_ASSERT_EQUAL_HEX16(0xffff,fb->get_pixel(10,10));
    TEST_ASSERT_EQUAL(ESP_OK,fb->present());
    TEST_ASSERT_EQUAL(1,fb->presented_tiles());
}
static void primitives(){
    TEST_ASSERT_TRUE(fb->valid());
    fb->clear(0);
    fb->fill_rect(30,30,70,70,0x07e0);
    TEST_ASSERT_EQUAL_HEX16(0x07e0,fb->get_pixel(99,99));
    TEST_ASSERT_EQUAL(0,fb->get_pixel(100,99));
    fb->fill_span(-2,1,4,0xf800);
    TEST_ASSERT_EQUAL_HEX16(0xf800,fb->get_pixel(1,1));
    TEST_ASSERT_EQUAL(0,fb->get_pixel(2,1));
    const uint16_t src[]={1,2,3,4};
    fb->blit_rgb565(1278,719,2,2,src);
    TEST_ASSERT_EQUAL(2,fb->get_pixel(1279,719));
    TEST_ASSERT_EQUAL(ESP_OK,fb->present());
    const auto p=static_cast<const uint8_t*>(fb->pixels());
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_EQUAL_HEX8(0xf8,p[2*(1280+1)]);
    TEST_ASSERT_EQUAL_HEX8(0,p[2*(1280+1)+1]);
}
void setup(){
    M5.begin(M5.config());M5.Display.setRotation(1);
    Serial.begin(115200);delay(2000);
    fb=new Tab5Framebuffer();
    UNITY_BEGIN();RUN_TEST(driver);RUN_TEST(lazy_clear);RUN_TEST(primitives);UNITY_END();
    delete fb;fb=nullptr;
}
void loop(){delay(1000);}
