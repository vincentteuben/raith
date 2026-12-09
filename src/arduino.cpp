#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include "application.h"
// Arduino Due, SPI ILI9341 and XPT2046. 160x120 logical framebuffer.
static Adafruit_ILI9341 lcd(10,9,8);
static XPT2046_Touchscreen panel(7);
static uint8_t pixels[160*120*2];
static Framebuffer display(160,120,pixels);
static Contacts touch;
static uint16_t row[320];
void setup(){lcd.begin();lcd.setRotation(1);panel.begin();panel.setRotation(1);}
void loop(){
    if(panel.touched()){
        auto p=panel.getPoint();
        touch.update(0,constrain(map(p.x,200,3800,0,159),0,159),constrain(map(p.y,200,3800,0,119),0,119),true);
    }else touch.reset();
    application(display,touch);
    for(int y=0;y<120;++y){
        for(int x=0;x<160;++x) row[2*x]=row[2*x+1]=display.get_pixel(x,y);
        lcd.drawRGBBitmap(0,2*y,row,320,1);
        lcd.drawRGBBitmap(0,2*y+1,row,320,1);
    }
}
