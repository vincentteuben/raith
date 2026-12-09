#pragma once
#include "raith.h"
#include <M5Unified.h>
#include <esp_cache.h>
#include <driver/ppa.h>
#include <esp_log.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>
#include <stdlib.h>

// TAB5: logical landscape 1280x720, physical portrait 720x1280.
// M5GFX rotation 1 maps (x,y) to (719-y,x). The DSI buffer is
// native little-endian RGB565. The public Display contract remains logical
// big-endian RGB565; pixels() materializes a snapshot only if requested.
class Tab5Framebuffer final : public Display {
    static constexpr int W=1280,H=720;
    static constexpr size_t N=size_t(W)*H, Bytes=N*2;
    uint16_t* data=nullptr;
    mutable uint8_t* snapshot=nullptr;
    ppa_client_handle_t fill_client=nullptr;
    bool ppa_failed=false;
    bool hardware_fill(int x,int y,int w,int h,uint32_t c) {
        if(!fill_client || ppa_failed) return false;
        ppa_fill_oper_config_t op{};
        op.out.buffer=data;
        op.out.buffer_size=Bytes;
        op.out.pic_w=H; op.out.pic_h=W;
        op.out.block_offset_x=H-y-h;
        op.out.block_offset_y=x;
        op.out.fill_cm=PPA_FILL_COLOR_MODE_RGB565;
        op.fill_block_w=h; op.fill_block_h=w;
        op.fill_argb_color.a=255;
        op.fill_argb_color.r=((c>>11)&31)*255/31;
        op.fill_argb_color.g=((c>>5)&63)*255/63;
        op.fill_argb_color.b=(c&31)*255/31;
        op.mode=PPA_TRANS_MODE_BLOCKING;
        // IDF driver writes back and invalidates the output cache window
        // before starting DMA; blocking mode waits for completion.
        esp_err_t err=ppa_do_fill(fill_client,&op);
        if(err!=ESP_OK){
            ppa_failed=true;
            ESP_LOGW("RAITH","PPA fill failed: %s; CPU fallback",esp_err_to_name(err));
            return false;
        }
        return true;
    }
    static size_t index(int x,int y){return size_t(x)*H+(H-1-y);}
public:
    Tab5Framebuffer():Display(W,H,PixelFormat::RGB565) {
        if(M5.Display.width()!=W || M5.Display.height()!=H || M5.Display.getRotation()!=1) return;
        auto panel=static_cast<lgfx::Panel_DSI*>(M5.Display.panel());
        if(!panel) return;
        const auto pc=panel->config();
        const auto& cfg=panel->config_detail();
        if(pc.panel_width!=H || pc.panel_height!=W || pc.offset_rotation!=0 ||
           M5.Display.getColorDepth()!=lgfx::rgb565_nonswapped ||
           !cfg.buffer || (cfg.buffer_length && cfg.buffer_length<Bytes)) return;
        data=static_cast<uint16_t*>(cfg.buffer);
        ppa_client_config_t client{};
        client.oper_type=PPA_OPERATION_FILL;
        client.max_pending_trans_num=1;
        if(ppa_register_client(&client,&fill_client)!=ESP_OK) fill_client=nullptr;
    }
    ~Tab5Framebuffer() override {if(fill_client)ppa_unregister_client(fill_client);free(snapshot);}
    bool ppa_active() const {return fill_client && !ppa_failed;}
    Tab5Framebuffer(const Tab5Framebuffer&)=delete;
    Tab5Framebuffer& operator=(const Tab5Framebuffer&)=delete;
    bool valid() const {return data!=nullptr;}
    void set_pixel(int x,int y,uint32_t c) override {
        if(data && x>=0 && x<W && y>=0 && y<H) data[index(x,y)]=uint16_t(c);
    }
    uint32_t get_pixel(int x,int y) const override {
        return data && x>=0 && x<W && y>=0 && y<H ? data[index(x,y)] : 0;
    }
    void clear(uint32_t c) override {
        if(!data) return;
        if(hardware_fill(0,0,W,H,c)) return;
        if(uint8_t(c>>8)==uint8_t(c)) memset(data,uint8_t(c),Bytes);
        else for(size_t i=0;i<N;++i) data[i]=uint16_t(c);
    }
    void fill_rect(int x,int y,int w,int h,uint32_t c) override {
        if(!data || w<=0 || h<=0) return;
        if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
        if(x>=W || y>=H || w<=0 || h<=0) return;
        if(w>W-x)w=W-x; if(h>H-y)h=H-y;
        if(size_t(w)*h>=1024 && hardware_fill(x,y,w,h,c))return;
        for(int i=0;i<w;++i){
            auto p=data+index(x+i,y+h-1);
            for(int j=0;j<h;++j) p[j]=uint16_t(c);
        }
    }
    void fill_span(int x,int y,int w,uint32_t c) override {fill_rect(x,y,w,1,c);}
    // Write contiguous physical rows, reading a column of the logical sprite.
    void blit_rgb565(int x,int y,int w,int h,const uint16_t* src) {
        if(!data || !src || w<=0 || h<=0) return;
        int i0=x<0?-x:0,j0=y<0?-y:0,i1=w,j1=h;
        if(i1>W-x)i1=W-x; if(j1>H-y)j1=H-y;
        if(i0>=i1 || j0>=j1)return;
        for(int i=i0;i<i1;++i){
            auto dst=data+index(x+i,y+j1-1);
            for(int j=j1-1;j>=j0;--j) *dst++=src[size_t(j)*w+i];
        }
    }
    const void* pixels() const override {
        if(!data)return nullptr;
        if(!snapshot)snapshot=static_cast<uint8_t*>(ps_malloc(Bytes));
        if(!snapshot)return nullptr;
        for(int y=0;y<H;++y)for(int x=0;x<W;++x){
            uint16_t c=data[index(x,y)];auto p=snapshot+2*(size_t(y)*W+x);
            p[0]=uint8_t(c>>8);p[1]=uint8_t(c);
        }
        return snapshot;
    }
    esp_err_t present() {
        if(!data)return ESP_ERR_INVALID_STATE;
        return esp_cache_msync(data,Bytes,ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }
};
