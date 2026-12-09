#include <M5Unified.h>
#include "application.h"
#include "tab5_framebuffer.h"
#include <stdlib.h>

static Display* display=nullptr;
static Tab5Framebuffer* accelerated=nullptr;
static Contacts touch;

void setup(){
    M5.begin(M5.config());
    Serial.begin(115200);
    M5.Display.setRotation(1);
    accelerated=new Tab5Framebuffer();
    if(accelerated->valid()){
        display=accelerated;
        Serial.println("RAITH incremental TAB5 framebuffer");
    } else {
        delete accelerated;accelerated=nullptr;
        int w=M5.Display.width(),h=M5.Display.height();
        auto b=static_cast<uint8_t*>(ps_malloc(size_t(w)*h*2));
        if(b)display=new Framebuffer(w,h,b);
        Serial.println(display?"RAITH fallback framebuffer":"Framebuffer allocation failed");
    }
}
void loop(){
    if(!display){delay(100);return;}
    M5.update();touch.reset();
    for(int i=0;i<M5.Touch.getCount();++i){
        auto t=M5.Touch.getDetail(i);
        if(t.isPressed())touch.update(t.id,t.x,t.y,true);
    }
    application(*display,touch);
    if(accelerated){
        if(accelerated->present()!=ESP_OK){Serial.println("RAITH present failed");delay(100);}
    } else {
        M5.Display.startWrite();
        M5.Display.setSwapBytes(true);
        M5.Display.pushImage(0,0,display->get_resolution_x(),display->get_resolution_y(),
            reinterpret_cast<const uint16_t*>(display->pixels()));
        M5.Display.endWrite();
    }
    delay(16);
}
