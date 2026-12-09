#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
extern "C" int llm_crown(float,float),llm_crown_reference(float,float);
extern "C" const void* llm_pixels();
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
    std::fclose(f);std::puts("Original SVG vs compiled KEHMRA commands: bitwise PASS (3 frames)");
}
