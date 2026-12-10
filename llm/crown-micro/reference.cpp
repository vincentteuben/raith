#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
extern "C" int llm_crown(float,float),llm_crown_reference(float,float);
extern "C" const void* llm_pixels();
extern "C" void llm_clear(unsigned);
extern "C" char* llm_input();
extern "C" int llm_vector_text(int,int,int,unsigned,unsigned);
extern "C" int llm_vector_text_reference(int,int,int,unsigned,unsigned);
int main(int argc,char** argv){
    if(argc!=2)return 1;
    constexpr size_t n=800*480*2;
    const float positions[][2]={{0,0},{24,-12},{-100,60}};
    FILE* f=std::fopen(argv[1],"wb");if(!f)return 1;
    for(auto& pos:positions){
        if(llm_crown_reference(pos[0],pos[1]))return 2;
        auto* p=static_cast<const unsigned char*>(llm_pixels());
        std::vector<unsigned char> expected(p,p+n);
        if(llm_crown(pos[0],pos[1]))return 3;
        if(std::memcmp(expected.data(),llm_pixels(),n)){
            size_t diff=0;for(size_t i=0;i<n;i+=2)if(std::memcmp(expected.data()+i,p+i,2))++diff;
            std::fprintf(stderr,"Original SVG vs compiled commands: %zu differing pixels\n",diff);
            return 4;
        }
        if(std::fwrite(expected.data(),1,n,f)!=n)return 5;
    }
    auto render_text=[](auto draw){
        llm_clear(0);
        const char hello[]="Hello World!";
        std::memcpy(llm_input(),hello,sizeof hello);
        if(draw(24,105,60,0xffffffffu,sizeof hello-1))return false;
        for(int row=0;row<3;++row){
            unsigned count=row==2?31:32;
            for(unsigned col=0;col<count;++col)llm_input()[col]=char(32+row*32+col);
            if(draw(24,190+row*48,22,0x33ddffffu,count))return false;
        }
        return true;
    };
    if(!render_text(llm_vector_text_reference))return 6;
    auto* p=static_cast<const unsigned char*>(llm_pixels());
    std::vector<unsigned char> expected(p,p+n);
    if(!render_text(llm_vector_text))return 7;
    if(std::memcmp(expected.data(),llm_pixels(),n)){
        std::fputs("Original KEHMRA font vs compiled outlines differs\n",stderr);return 8;
    }
    if(std::fwrite(expected.data(),1,n,f)!=n)return 9;
    std::fclose(f);std::puts("Original SVG and vector font vs compiled KEHMRA commands: bitwise PASS (4 frames)");
}
