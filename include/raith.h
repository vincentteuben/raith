#pragma once
#include "Display.h"
#include "Touch.h"
#include "raith_pixels.h"
#include <string.h>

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
    void fill_span(int x,int y,int w,uint32_t c) override {
        if(y<0 || y>=get_resolution_y() || w<=0) return;
        if(x<0){w+=x;x=0;}
        if(x>=get_resolution_x() || w<=0) return;
        if(w>get_resolution_x()-x) w=get_resolution_x()-x;
        auto p=data+2*(y*get_resolution_x()+x);
        uint8_t hi=c>>8,lo=c;
        if(hi==lo) {memset(p,hi,size_t(w)*2);return;}
        for(int i=0;i<w;++i){*p++=hi;*p++=lo;}
    }
    void clear(uint32_t c) override {
        if(uint8_t(c>>8)==uint8_t(c)) {
            memset(data,uint8_t(c),size_t(get_resolution_x())*get_resolution_y()*2);
        } else Display::clear(c);
    }
    void blit_rgb565(int x,int y,int w,int h,const uint16_t* src) {
        if(!src || w<=0 || h<=0) return;
        for(int j=0;j<h;++j){
            if(y+j<0 || y+j>=get_resolution_y()) continue;
            int first=x<0?-x:0, last=w;
            if(last>get_resolution_x()-x) last=get_resolution_x()-x;
            if(first>=last) continue;
            auto p=data+2*((y+j)*get_resolution_x()+x+first);
            RaithPixels::write_span(p,src+j*w+first,uint32_t(last-first));
        }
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
