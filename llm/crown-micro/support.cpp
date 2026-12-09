#include <stdint.h>
#include <stddef.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Bounded, reusable heap in WASM linear memory; no host allocation.
namespace {
struct alignas(16) Block { size_t size; Block* next; bool available; };
alignas(16) unsigned char storage[4*1024*1024];
Block* head;
void init(){
    if(!head){head=reinterpret_cast<Block*>(storage);head->size=sizeof storage-sizeof(Block);head->next=nullptr;head->available=true;}
}
void merge(Block* b){
    while(b->next && b->next->available){b->size+=sizeof(Block)+b->next->size;b->next=b->next->next;}
}
}
extern "C" void* malloc(size_t n){
    if(n>sizeof storage-sizeof(Block)-16)return nullptr;
    n=(n+15)&~size_t(15);if(!n)n=16;
    init();
    for(Block* b=head;b;b=b->next){
        if(!b->available||b->size<n)continue;
        if(b->size>=n+sizeof(Block)+16){
            auto* next=reinterpret_cast<Block*>(reinterpret_cast<unsigned char*>(b+1)+n);
            next->size=b->size-n-sizeof(Block);next->next=b->next;next->available=true;
            b->next=next;b->size=n;
        }
        b->available=false;return b+1;
    }
    return nullptr;
}
extern "C" void free(void* p){
    if(!p)return;
    auto* b=static_cast<Block*>(p)-1;b->available=true;
    for(Block* q=head;q;q=q->next)if(q->available)merge(q);
}
extern "C" void* calloc(size_t n,size_t size){
    if(size&&n>SIZE_MAX/size)return nullptr;
    auto* p=malloc(n*size);if(p)memset(p,0,n*size);return p;
}
extern "C" void* realloc(void* p,size_t n){
    if(!p)return malloc(n);if(!n){free(p);return nullptr;}
    auto* b=static_cast<Block*>(p)-1;if(b->size>=n)return p;
    auto* q=malloc(n);if(!q)return nullptr;memcpy(q,p,b->size);free(p);return q;
}
extern "C" void* memset(void* p,int c,size_t n){
    auto* a=static_cast<volatile unsigned char*>(p);while(n--)*a++=static_cast<unsigned char>(c);return p;
}
extern "C" void* memcpy(void* p,const void* q,size_t n){
    auto* a=static_cast<volatile unsigned char*>(p);auto* b=static_cast<const unsigned char*>(q);
    for(size_t i=0;i<n;++i)a[i]=b[i];return p;
}
extern "C" void* memmove(void* p,const void* q,size_t n){
    auto* a=static_cast<volatile unsigned char*>(p);auto* b=static_cast<const unsigned char*>(q);
    if(reinterpret_cast<uintptr_t>(p)<=reinterpret_cast<uintptr_t>(q))for(size_t i=0;i<n;++i)a[i]=b[i];
    else while(n){--n;a[n]=b[n];}return p;
}
// In-place Shell sort; the geometry comparators require no stable order.
extern "C" void qsort(void* p,size_t n,size_t w,int(*cmp)(const void*,const void*)){
    auto* a=static_cast<unsigned char*>(p);
    for(size_t gap=n/2;gap;gap/=2)for(size_t i=gap;i<n;++i)
        for(size_t j=i;j>=gap && cmp(a+(j-gap)*w,a+j*w)>0;j-=gap)
            for(size_t k=0;k<w;++k){auto t=a[(j-gap)*w+k];a[(j-gap)*w+k]=a[j*w+k];a[j*w+k]=t;}
}
void* operator new(size_t n,const std::nothrow_t&) noexcept{return malloc(n);}
void operator delete(void* p) noexcept{free(p);}
void operator delete(void* p,size_t) noexcept{free(p);}
extern "C" int __cxa_atexit(void(*)(void*),void*,void*){return 0;}
extern "C" void __cxa_pure_virtual(){__builtin_trap();}
void* __dso_handle=nullptr;

// Only finite, bounded angles from the KEHMRA geometry are used.
// Double intermediate precision, reduction to [-pi/2,pi/2].
namespace {
constexpr double pi=3.1415926535897932384626433832795;
double sine(double x){
    x-=2*pi*__builtin_floor((x+pi)/(2*pi));
    if(x>pi/2)x=pi-x;else if(x<-pi/2)x=-pi-x;
    const double z=x*x;
    double term=x,sum=x;
    for(int k=1;k<=9;++k){term*=-z/double((2*k)*(2*k+1));sum+=term;}
    return sum;
}
}
float sinf(float x){return float(sine(x));}
float cosf(float x){return float(sine(double(x)+pi/2));}
float acosf(float x){
    if(x>=1)return 0;if(x<=-1)return float(pi);
    double lo=0,hi=pi;
    for(int i=0;i<42;++i){double m=(lo+hi)*.5;if(sine(m+pi/2)>x)lo=m;else hi=m;}
    return float((lo+hi)*.5);
}
