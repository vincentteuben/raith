#include "application.h"
static uint8_t buffer[800*480*2];
static Framebuffer display(800,480,buffer);
static Contacts touch;
extern "C" {
void frame(){application(display,touch);}
const void* pixels(){return buffer;}
void pointer(int id,int x,int y,int down){touch.update(id,x,y,down!=0);}
}
