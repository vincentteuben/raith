// Separate TU: the RASTA Display ABI is intentionally not RAITH's ABI.
#define Display RastaDisplay
#include "rasta.h"
#include "kehmra.h"
#include "system_font.h"
#include <algorithm>
#include <cstdint>
#include <cstring>

extern "C" {
int llm_width();
int llm_height();
const void* llm_pixels();
}
namespace {
class GraphicsDisplay final:public Display {
    int w,h;
    uint8_t* bytes() const {return static_cast<uint8_t*>(const_cast<void*>(llm_pixels()));}
public:
    GraphicsDisplay():Display(llm_width(),llm_height(),PixelFormat::RGBA8888),w(llm_width()),h(llm_height()){}
    void set_pixel(int x,int y,uint32_t c)override{
        if(x<0||y<0||x>=w||y>=h)return;
        uint16_t p=uint16_t(((c>>16)&0xf800)|((c>>13)&0x07e0)|((c>>11)&31));
        auto b=bytes()+2*(size_t(y)*w+x);b[0]=p>>8;b[1]=p;
    }
    uint32_t get_pixel(int x,int y)const override{
        if(x<0||y<0||x>=w||y>=h)return 0;
        auto b=bytes()+2*(size_t(y)*w+x);
        unsigned p=(unsigned(b[0])<<8)|b[1],r=p>>11,g=(p>>5)&63,bl=p&31;
        return ((r<<3|r>>2)<<24)|((g<<2|g>>4)<<16)|((bl<<3|bl>>2)<<8)|255;
    }
    const void* pixels()const override{return nullptr;}
};
GraphicsDisplay surface;
Rasta raster(surface);
Kehmra vector(surface);
char input[65536];
bool coord(int x){return x>=-8192&&x<=8192;}
}
extern "C" {
char* llm_input(){return input;}
unsigned llm_input_capacity(){return sizeof input;}
void llm_line(int x,int y,int X,int Y,unsigned c){if(coord(x)&&coord(y)&&coord(X)&&coord(Y))raster.line(x,y,X,Y,c);}
void llm_circle(int x,int y,int r,unsigned c){if(coord(x)&&coord(y)&&r>=0&&r<=2048)raster.fill_circle(x,y,r,c);}
int llm_bitmap_text(int x,int y,int scale,unsigned c,unsigned n){
    if(n>=sizeof input||n>1024||scale<1||scale>16||!coord(x)||!coord(y))return 1;
    input[n]=0;raster.text(x,y,input,c,font_system,scale);return 0;
}
int llm_vector_text(int x,int y,int size,unsigned c,unsigned n){
    if(n>=sizeof input||n>1024||size<1||size>512||!coord(x)||!coord(y))return 1;
    input[n]=0;vector.reset_view_box();return int(vector.text(x,y,input,float(size),c));
}
int llm_svg(unsigned n){
    if(n>=sizeof input)return 1;
    return int(vector.render_svg(input,n));
}
}
