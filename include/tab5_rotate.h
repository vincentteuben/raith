#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
// Logical landscape (x,y) -> physical portrait (height-1-y,x).
// Distinct source/destination, tightly packed RGB565, positive dimensions.
// Tile in local SRAM: contiguous reads and writes to external RAM, avoiding
// one strided PSRAM access for every pixel. Handles partial edge tiles.
inline void raith_tab5_rotate_rgb565(const uint16_t* src,uint16_t* dst,int width,int height){
    constexpr int T=32;
    alignas(16) uint16_t tile[T][T];
    for(int y=0;y<height;y+=T){
        const int h=height-y<T?height-y:T;
        for(int x=0;x<width;x+=T){
            const int w=width-x<T?width-x:T;
            for(int j=0;j<h;++j){
                const auto* row=src+size_t(y+j)*width+x;
                for(int i=0;i<w;++i)tile[i][h-1-j]=row[i];
            }
            for(int i=0;i<w;++i)
                memcpy(dst+size_t(x+i)*height+height-y-h,tile[i],size_t(h)*sizeof(uint16_t));
        }
    }
}
