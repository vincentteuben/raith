#include "raith.h"

// Stable, bounded virtual graphics card ABI. No host imports for drawing.
static constexpr int W=800,H=480;
alignas(4) static uint8_t buffer[W*H*2];
static Framebuffer display(W,H,buffer);
static Contacts contacts;
static uint32_t keys=0;
extern "C" {
unsigned llm_version(){return 1;}
int llm_width(){return W;}
int llm_height(){return H;}
const void* llm_pixels(){return buffer;}
void llm_clear(unsigned color){display.clear(color);}
void llm_pixel(int x,int y,unsigned color){display.set_pixel(x,y,color);}
unsigned llm_get_pixel(int x,int y){return display.get_pixel(x,y);}
void llm_rect(int x,int y,int w,int h,unsigned color){
    // Clip in a wider type before handing coordinates to the driver.
    if(w<=0||h<=0)return;
    int64_t x2=int64_t(x)+w,y2=int64_t(y)+h;
    if(x2>W)x2=W;if(y2>H)y2=H;
    if(x<0)x=0;if(y<0)y=0;
    if(x2<=x||y2<=y)return;
    display.fill_rect(x,y,int(x2-x),int(y2-y),color);
}
void llm_pointer(unsigned id,int x,int y,int down){
    if(x<0)x=0;if(x>=W)x=W-1;if(y<0)y=0;if(y>=H)y=H-1;
    contacts.update(id,x,y,down!=0);
}
unsigned llm_contact_count(){Touch::Contact c[10];return contacts.get(c,10);}
int llm_contact(unsigned index,unsigned field){
    Touch::Contact c[10];auto count=contacts.get(c,10);
    if(index>=count)return -1;
    return field==0?int(c[index].id):field==1?c[index].x:field==2?c[index].y:-1;
}
void llm_keys(unsigned mask){keys=mask;}
unsigned llm_key_state(){return keys;}
void llm_reset_input(){contacts.reset();keys=0;}
}
#ifdef RAITH_LLM_FREESTANDING
extern "C" void* memset(void* dst,int c,size_t n){
    auto p=static_cast<volatile unsigned char*>(dst);
    for(size_t i=0;i<n;++i)p[i]=static_cast<unsigned char>(c);
    return dst;
}
void operator delete(void*) noexcept {}
void operator delete(void*,size_t) noexcept {}
extern "C" int __cxa_atexit(void(*)(void*),void*,void*){return 0;}
void* __dso_handle=nullptr;
#endif
