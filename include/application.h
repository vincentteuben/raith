#pragma once
#include "raith.h"
inline void application(Display& display, const Touch& touch){
    display.clear(0x0000);
    int w=display.get_resolution_x(),h=display.get_resolution_y();
    display.fill_rect(w/4,h/4,w/2,h/2,0x07E0);
    Touch::Contact contacts[10];
    auto n=touch.get(contacts,10);
    for(uint32_t i=0;i<n;++i)
        for(int y=-5;y<=5;++y)
            for(int x=-5;x<=5;++x)
                display.set_pixel(contacts[i].x+x,contacts[i].y+y,0xF800);
}
