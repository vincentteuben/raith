#include "raith_kernel.h"
#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/adapter.h"
using Adapter = WindowsBootloader;
#else
#include "target/posix/bootloader.h"
using Adapter = PosixBootloader;
#endif
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

struct Test {
    unsigned frames=0;
};
static int32_t render(void* user,uint16_t* dst,uint32_t w,uint32_t h)
{
    auto* t=static_cast<Test*>(user);
    if(t->frames==3)return 0;
    for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x)
        dst[y*w+x]=((x+t->frames)%4==0)?0x07e0:0xf800;
    return 1;
}
static int32_t present(void* user,const uint8_t* src,uint32_t w,uint32_t h)
{
    auto* t=static_cast<Test*>(user);
    for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){
        const uint16_t expected=((x+t->frames)%4==0)?0x07e0:0xf800;
        assert(src[2*(y*w+x)]==uint8_t(expected>>8));
        assert(src[2*(y*w+x)+1]==uint8_t(expected));
    }
    ++t->frames;
    return 0;
}
int main(int argc,char** argv)
{
    assert(argc==3);
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)),{});
    assert(image.size()>20);
    uint8_t pixels[16*12*2]{};
    uint16_t artwork[16*12]{};
    Test t;
    RaithKernelContext c{1,16,12,pixels,sizeof pixels,artwork,16*12,&t,render,present};
    Adapter loader(argv[2],&c);
    for(uint32_t i=0;i<image.size();++i)assert(loader.write(i,image[i]));
    int32_t result=-1;
    assert(loader.boot(0,&result)&&result==0&&t.frames==3);
    assert(loader.write(20,image[20]^255));
    assert(!loader.boot(0,&result)&&t.frames==3);
    std::puts("ATUM -> RAITH native PASS | 3 real frames; pixel-exact; corrupt image rejected");
}
