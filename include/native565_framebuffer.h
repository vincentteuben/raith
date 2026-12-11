#pragma once
#include "raith.h"
#include <algorithm>
#include <stddef.h>
// Native RGB565 words for DMA-compatible rendering. pixels() preserves
// the big-endian Display contract in caller-owned snapshot storage.
class Native565Framebuffer final : public Display {
    uint16_t* words_;
    uint8_t* snapshot_;
public:
    Native565Framebuffer(int w,int h,uint16_t* words,uint8_t* snapshot)
        : Display(w,h,PixelFormat::RGB565),words_(words),snapshot_(snapshot) {}
    void set_pixel(int x,int y,uint32_t c) override {
        if(x<0||y<0||x>=get_resolution_x()||y>=get_resolution_y())return;
        words_[size_t(y)*get_resolution_x()+x]=uint16_t(c);
    }
    uint32_t get_pixel(int x,int y) const override {
        if(x<0||y<0||x>=get_resolution_x()||y>=get_resolution_y())return 0;
        return words_[size_t(y)*get_resolution_x()+x];
    }
    void fill_span(int x,int y,int w,uint32_t c) override {
        const int W=get_resolution_x();
        if(y<0||y>=get_resolution_y()||w<=0||x>=W)return;
        const int64_t end=int64_t(x)+w;
        if(end<=0)return;
        const int a=std::max(0,x),b=int(std::min<int64_t>(W,end));
        auto* p=words_+size_t(y)*W;
        std::fill(p+a,p+b,uint16_t(c));
    }
    void clear(uint32_t c) override {
        std::fill(words_,words_+size_t(get_resolution_x())*get_resolution_y(),uint16_t(c));
    }
    const void* pixels() const override {
        RaithPixels::write_span(snapshot_,words_,uint32_t(get_resolution_x())*get_resolution_y());
        return snapshot_;
    }
};
