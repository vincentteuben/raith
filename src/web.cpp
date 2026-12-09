#include "application.h"
static uint8_t buffer[800*480*2];
static Framebuffer display(800,480,buffer);
static Contacts touch;
extern "C" {
void frame(){application(display,touch);}
const void* pixels(){return buffer;}
void pointer(int id,int x,int y,int down){touch.update(id,x,y,down!=0);}
}

// Freestanding WASM has no libc; accelerated Framebuffer::clear uses memset.
extern "C" void* memset(void* dst,int c,size_t n){
    auto p=static_cast<volatile unsigned char*>(dst);
    for(size_t i=0;i<n;++i)p[i]=static_cast<unsigned char>(c);
    return dst;
}
