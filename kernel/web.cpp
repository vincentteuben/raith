#include "raith.h"

static constexpr int W=1280,H=720;
static uint8_t buffer[W*H*2];
static uint16_t artwork[W*H];
static bool ready;
extern "C" __attribute__((import_module("raith"), import_name("render")))
int32_t host_render(double seconds, uint16_t* output, uint32_t count);
extern "C" {
int32_t kernel()
{
    Framebuffer display(W,H,buffer);
    display.clear(0);
    ready=true;
    return 0;
}
int32_t raith_frame(double seconds)
{
    if (!ready || host_render(seconds,artwork,W*H)!=0) return 1;
    Framebuffer display(W,H,buffer);
    display.blit_rgb565(0,0,W,H,artwork);
    return 0;
}
uint32_t raith_width(){return W;}
uint32_t raith_height(){return H;}
const void* raith_pixels(){return buffer;}
void* memset(void* dst,int c,size_t n)
{
    auto p=static_cast<volatile unsigned char*>(dst);
    for(size_t i=0;i<n;++i)p[i]=static_cast<unsigned char>(c);
    return dst;
}
}
void operator delete(void*) noexcept {}
void operator delete(void*,size_t) noexcept {}
