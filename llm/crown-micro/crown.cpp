// The same RGB565 adapter as the existing full RAITH graphics target.
// The pinned original SVG is compiled into KEHMRA drawing commands at build time.
#define Display RastaDisplay
#include "rasta.h"
#include "kehmra.h"
#include "system_font.h"
extern "C" {
int llm_width();int llm_height();const void* llm_pixels();
void llm_clear(unsigned);void llm_rect(int,int,int,int,unsigned);
}
namespace {
uint16_t rgb565(uint32_t c){return uint16_t(((c>>16)&0xf800)|((c>>13)&0x07e0)|((c>>11)&31));}
class Surface final:public Display {
    int w,h;
    uint8_t* bytes()const{return static_cast<uint8_t*>(const_cast<void*>(llm_pixels()));}
public:
    Surface():Display(llm_width(),llm_height(),PixelFormat::RGBA8888),w(llm_width()),h(llm_height()){}
    void set_pixel(int x,int y,uint32_t c)override{
        if(x<0||y<0||x>=w||y>=h)return;
        auto p=rgb565(c);auto b=bytes()+2*(size_t(y)*w+x);b[0]=p>>8;b[1]=p;
    }
    uint32_t get_pixel(int x,int y)const override{
        if(x<0||y<0||x>=w||y>=h)return 0;
        auto b=bytes()+2*(size_t(y)*w+x);
        unsigned p=(unsigned(b[0])<<8)|b[1],r=p>>11,g=(p>>5)&63,bl=p&31;
        return ((r<<3|r>>2)<<24)|((g<<2|g>>4)<<16)|((bl<<3|bl>>2)<<8)|255;
    }
    void clear(uint32_t c)override{llm_clear(rgb565(c));}
    void fill_span(int x,int y,int n,uint32_t c)override{llm_rect(x,y,n,1,rgb565(c));}
    const void* pixels()const override{return nullptr;}
};
Surface surface;
Rasta raster(surface);
Kehmra vector(surface);
char text_input[1025];
#include "font_commands.inc"
bool text_coord(int v){return v>=-8192&&v<=8192;}
// Original font outlines, rendered by KEHMRA itself, with its fixed em advance.
KehmraStatus draw_text(Kehmra& k,int x,int y,const char* value,int size,uint32_t color){
    k.reset_view_box();k.begin_path();
    if(k.status()!=KehmraStatus::ok)return k.status();
    const float left=float(x),scale=float(size)/32.f;
    float pen=left,baseline=float(y);
    for(;*value;++value){
        unsigned ch=static_cast<unsigned char>(*value);
        if(ch=='\n'){pen=left;baseline+=float(size)*1.25f;continue;}
        if(ch<32||ch>126)ch='?';
        unsigned index=ch-32,begin=font_op_offsets[index],end=font_op_offsets[index+1],p=font_coord_offsets[index];
        if(begin!=end){
            k.begin_path();
            auto X=[&](unsigned i){return font_coords[p+i]*scale+pen;};
            auto Y=[&](unsigned i){return font_coords[p+i]*scale+baseline;};
            for(unsigned i=begin;i<end;++i){
                switch(font_ops[i]){
                case 0:k.move_to(X(0),Y(1));p+=2;break;
                case 1:k.line_to(X(0),Y(1));p+=2;break;
                case 2:k.cubic_to(X(0),Y(1),X(2),Y(3),X(4),Y(5));p+=6;break;
                case 3:k.close_path();break;
                }
                if(k.status()!=KehmraStatus::ok)return k.status();
            }
            k.draw_path(KehmraPaint{color});
            if(k.status()!=KehmraStatus::ok)return k.status();
        }
        pen+=float(size);
    }
    return k.status();
}
struct P{float x,y;};
constexpr double vw=800./3.,vh=480./3.;
float vx(float dx){return float((122.50537-vw)/2-double(dx)/3.);}
float vy(float dy){return float((122.5051-vh)/2-double(dy)/3.);}
KehmraStatus draw(Kehmra& k,float dx,float dy){
    k.begin_path();k.reset_view_box();k.view_box(vx(dx),vy(dy),float(vw),float(vh));
    // Original SVG group matrix composed with the outer translation.
    constexpr float a=.37016786f,b=.37016786f,c=-.37016786f,d=.37016786f;
    constexpr float e=168.81358f-34.481243f,f=-46.441236f-43.306101f;
    auto point=[&](float x,float y){return P{a*x+c*y+e,b*x+d*y+f};};
    auto move=[&](float x,float y){auto p=point(x,y);k.move_to(p.x,p.y);};
    auto cubic=[&](float x,float y,float a,float b,float X,float Y){auto p=point(x,y),q=point(a,b),r=point(X,Y);k.cubic_to(p.x,p.y,q.x,q.y,r.x,r.y);};
    auto ellipse=[&](float x,float y,float r,uint32_t color){auto p=point(x,y);float scale=float(__builtin_sqrt(double(a)*a+double(b)*b));k.ellipse(p.x,p.y,r*scale,r*scale,KehmraPaint{color});};
#include "crown_commands.inc"
    k.reset_view_box();return k.status();
}
}
extern "C" {
char* llm_input(){return text_input;}
unsigned llm_input_capacity(){return sizeof text_input;}
int llm_bitmap_text(int x,int y,int scale,unsigned rgba,unsigned n){
    if(n>=sizeof text_input||scale<1||scale>16||!text_coord(x)||!text_coord(y))return 1;
    text_input[n]=0;raster.text(x,y,text_input,rgba,font_system,scale);return 0;
}
int llm_vector_text(int x,int y,int size,unsigned rgba,unsigned n){
    if(n>=sizeof text_input||size<1||size>512||!text_coord(x)||!text_coord(y))return 1;
    text_input[n]=0;return int(draw_text(vector,x,y,text_input,size,rgba));
}
int llm_crown(float dx,float dy){
    if(!__builtin_isfinite(dx)||!__builtin_isfinite(dy)||dx < -200||dx > 200||dy < -150||dy > 150)return 1;
    raster.clear(0xffffffffu);return int(draw(vector,dx,dy));
}
void llm_rasta_line(int x,int y,int X,int Y,unsigned rgba){
    if(x>=0&&x<800&&X>=0&&X<800&&y>=0&&y<480&&Y>=0&&Y<480)raster.line(x,y,X,Y,rgba);
}
}
#ifdef RAITH_CROWN_NATIVE_REFERENCE
#include <string>
#include <cstdio>
extern "C" int llm_crown_reference(float dx,float dy){
    std::string svg=
#include "crown_svg.inc"
    ;
    auto p=svg.find("viewBox=\"");p+=9;auto q=svg.find('"',p);
    char box[160];std::snprintf(box,sizeof box,"%.9g %.9g %.9g %.9g",double(vx(dx)),double(vy(dy)),double(float(vw)),double(float(vh)));
    svg.replace(p,q-p,box);raster.clear(0xffffffffu);
    return int(vector.render_svg(svg.data(),svg.size()));
}
#endif

#ifdef RAITH_CROWN_NATIVE_REFERENCE
extern "C" int llm_vector_text_reference(int x,int y,int size,unsigned rgba,unsigned n){
    if(n>=sizeof text_input)return 1;
    text_input[n]=0;vector.reset_view_box();return int(vector.text(x,y,text_input,float(size),rgba));
}
#endif
