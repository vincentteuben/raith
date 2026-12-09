#pragma once
#include "Display.h"
#include "Touch.h"

class Framebuffer final : public Display {
    uint8_t* data;
public:
    Framebuffer(int w,int h,uint8_t* buffer): Display(w,h,PixelFormat::RGB565),data(buffer) {}
    void set_pixel(int x,int y,uint32_t c) override {
        if(x<0 || y<0 || x>=get_resolution_x() || y>=get_resolution_y()) return;
        auto p=data+2*(y*get_resolution_x()+x);
        p[0]=uint8_t(c>>8); p[1]=uint8_t(c);
    }
    uint32_t get_pixel(int x,int y) const override {
        if(x<0 || y<0 || x>=get_resolution_x() || y>=get_resolution_y()) return 0;
        auto p=data+2*(y*get_resolution_x()+x);
        return (uint32_t(p[0])<<8)|p[1];
    }
    const void* pixels() const override { return data; }
};
class Contacts final : public Touch {
    Contact active[10]{};
    uint32_t count=0;
public:
    uint32_t get(Contact* out,uint32_t capacity) const override {
        if(!out) return 0;
        uint32_t n=capacity<count?capacity:count;
        for(uint32_t i=0;i<n;++i) out[i]=active[i];
        return n;
    }
    void reset(){count=0;}
    void update(uint32_t id,int x,int y,bool down){
        for(uint32_t i=0;i<count;++i) if(active[i].id==id){
            if(down) active[i]={id,x,y}; else active[i]=active[--count];
            return;
        }
        if(down && count<10) active[count++]={id,x,y};
    }
};
