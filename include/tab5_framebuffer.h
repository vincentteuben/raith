#pragma once
#include "raith.h"
#include "tab5_rotate.h"
#include <M5Unified.h>
#include <esp_cache.h>
#include <driver/ppa.h>
#include <esp_log.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>
#include <stdlib.h>
#include <esp_heap_caps.h>
#include <esp_async_memcpy.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// TAB5: logical landscape 1280x720, physical portrait 720x1280.
// M5GFX rotation 1 maps (x,y) to (719-y,x). The DSI buffer is
// native little-endian RGB565. The public Display contract remains logical
// big-endian RGB565; pixels() materializes a snapshot only if requested.
// A lazy-clear staging surface commits only dirty 32x32 physical tiles.
// This avoids presenting a blank intermediate frame; it is not VSYNC page flipping.
class Tab5Framebuffer final : public Display {
    static constexpr int W=1280,H=720;
    static constexpr size_t N=size_t(W)*H, Bytes=N*2;
    // Physical layout in both buffers; only scanout is read by the LCD.
    static constexpr int T=32, TX=(H+T-1)/T, TY=(W+T-1)/T;
    struct Tile { bool initialized=false, dirty=true; };
    Tile tiles[TY][TX]{};
    uint16_t* data=nullptr;
    uint16_t* scanout=nullptr;
    uint16_t background=0;
    bool staging_stale=false;
    void sync_staging(){
        if(!staging_stale)return;
        memcpy(data,scanout,Bytes);
        for(auto& row:tiles)for(auto& t:row){t.initialized=true;t.dirty=false;}
        staging_stale=false;
    }
    size_t last_bytes=0;
    unsigned last_tiles=0;
    static int smaller(int a,int b){return a<b?a:b;}
    void init_tile(int tx,int ty){
        auto& t=tiles[ty][tx];
        if(t.initialized)return;
        int x=tx*T,y=ty*T, w=smaller(T,H-x),h=smaller(T,W-y);
        for(int j=0;j<h;++j){
            auto p=data+size_t(y+j)*H+x;
            if(uint8_t(background>>8)==uint8_t(background))memset(p,uint8_t(background),size_t(w)*2);
            else for(int i=0;i<w;++i)p[i]=background;
        }
        t.initialized=true;
    }
    void touch(int x,int y,int w,int h){
        sync_staging();
        // Logical rectangle mapped to physical portrait tiles.
        int px=H-y-h,py=x;
        for(int ty=py/T;ty<=(py+w-1)/T;++ty)
            for(int tx=px/T;tx<=(px+h-1)/T;++tx){
                init_tile(tx,ty);
                tiles[ty][tx].dirty=true;
            }
    }
    mutable uint8_t* snapshot=nullptr;
    ppa_client_handle_t fill_client=nullptr;
    bool ppa_failed=false;
    ppa_client_handle_t rotate_client=nullptr;
    bool rotate_failed=false;
    bool native_pending=false;
    int native_first_row=0,native_end_row=W;
    bool dma_failed=false;
    bool last_dma=false;
    bool native_dma_enabled=false;
    async_memcpy_handle_t copy_client=nullptr;
    SemaphoreHandle_t copy_done=nullptr;
    static bool copy_callback(async_memcpy_handle_t,async_memcpy_event_t*,void* arg){
        BaseType_t woken=pdFALSE;
        xSemaphoreGiveFromISR(static_cast<SemaphoreHandle_t>(arg),&woken);
        return woken==pdTRUE;
    }
    bool copy_native_dma(){
        if(!copy_client || !copy_done || dma_failed)return false;
        // The driver writes back the source and handles destination cache coherence.
        auto err=esp_async_memcpy(copy_client,scanout,data,Bytes,copy_callback,copy_done);
        if(err!=ESP_OK){
            dma_failed=true;
            ESP_LOGW("RAITH","DMA present rejected: %s; CPU fallback",esp_err_to_name(err));
            return false;
        }
        // Never reuse either buffer while the DMA transaction is in flight.
        xSemaphoreTake(copy_done,portMAX_DELAY);
        return true;
    }
    bool hardware_full_blit(const uint16_t* src) {
        if(!rotate_client || rotate_failed)return false;
        ppa_srm_oper_config_t op{};
        op.in.buffer=src;
        op.in.pic_w=W;op.in.pic_h=H;
        op.in.block_w=W;op.in.block_h=H;
        op.in.srm_cm=PPA_SRM_COLOR_MODE_RGB565;
        op.out.buffer=data;op.out.buffer_size=Bytes;
        op.out.pic_w=H;op.out.pic_h=W;
        op.out.srm_cm=PPA_SRM_COLOR_MODE_RGB565;
        op.rotation_angle=PPA_SRM_ROTATION_ANGLE_270;
        op.scale_x=1;op.scale_y=1;
        op.mode=PPA_TRANS_MODE_BLOCKING;
        auto err=ppa_do_scale_rotate_mirror(rotate_client,&op);
        if(err!=ESP_OK){
            rotate_failed=true;
            ESP_LOGW("RAITH","PPA rotation failed: %s; CPU fallback",esp_err_to_name(err));
            return false;
        }
        staging_stale=false;
        for(auto& row:tiles)for(auto& t:row){t.initialized=true;t.dirty=true;}
        return true;
    }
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
        scanout=static_cast<uint16_t*>(cfg.buffer);
        data=static_cast<uint16_t*>(heap_caps_aligned_alloc(128,Bytes,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if(!data)return;
        ppa_client_config_t client{};
        client.oper_type=PPA_OPERATION_FILL;
        client.max_pending_trans_num=1;
        if(ppa_register_client(&client,&fill_client)!=ESP_OK) fill_client=nullptr;
        client.oper_type=PPA_OPERATION_SRM;
        if(ppa_register_client(&client,&rotate_client)!=ESP_OK)rotate_client=nullptr;
        copy_done=xSemaphoreCreateBinary();
        async_memcpy_config_t config=ASYNC_MEMCPY_DEFAULT_CONFIG();
        config.backlog=1;
#if SOC_AXI_GDMA_SUPPORTED
        if(copy_done && esp_async_memcpy_install_gdma_axi(&config,&copy_client)!=ESP_OK)copy_client=nullptr;
#endif
    }
    ~Tab5Framebuffer() override {if(copy_client)esp_async_memcpy_uninstall(copy_client);if(copy_done)vSemaphoreDelete(copy_done);if(rotate_client)ppa_unregister_client(rotate_client);if(fill_client)ppa_unregister_client(fill_client);free(snapshot);free(data);}
    // Native portrait staging buffer. Caller must overwrite the complete frame
    // before end_native_frame(); no other drawing calls while it is borrowed.
    uint16_t* begin_native_frame() {if(!valid())return nullptr;sync_staging();return data;}
    bool clear_native_frame(uint16_t c) {
        if(!valid())return false;
        sync_staging();return hardware_fill(0,0,W,H,c);
    }
    // Native portrait row coordinates; the caller owns the complete staging frame.
    bool clear_native_rows(uint16_t c,int first,int end) {
        if(!valid()||first<0||first>end||end>W)return false;
        sync_staging();return first==end || hardware_fill(first,0,end-first,H,c);
    }
    void enable_native_dma(bool enabled){native_dma_enabled=enabled;}
    bool last_present_dma() const {return last_dma;}
    // Rows outside this range must match the last successful presentation.
    void end_native_frame() {end_native_rows(0,W);}
    void end_native_rows(int first,int end) {
        if(first<0 || first>end || end>W){first=0;end=W;}
        if(native_pending){first=first<native_first_row?first:native_first_row;end=end>native_end_row?end:native_end_row;}
        native_pending=true;
        native_first_row=first;native_end_row=end;
        for(auto& row:tiles)for(auto& t:row){t.initialized=true;t.dirty=true;}
    }
    bool rotation_active() const {return rotate_client && !rotate_failed;}
    bool ppa_active() const {return fill_client && !ppa_failed;}
    Tab5Framebuffer(const Tab5Framebuffer&)=delete;
    Tab5Framebuffer& operator=(const Tab5Framebuffer&)=delete;
    bool valid() const {return data && scanout;}
    size_t presented_bytes() const {return last_bytes;}
    unsigned presented_tiles() const {return last_tiles;}
    void set_pixel(int x,int y,uint32_t c) override {
        if(data && x>=0 && x<W && y>=0 && y<H) {
            touch(x,y,1,1);data[index(x,y)]=uint16_t(c);
        }
    }
    uint32_t get_pixel(int x,int y) const override {
        if(!data || x<0 || x>=W || y<0 || y>=H)return 0;
        if(staging_stale)return scanout[index(x,y)];
        return tiles[x/T][(H-1-y)/T].initialized ? data[index(x,y)] : background;
    }
    void clear(uint32_t c) override {
        if(!data) return;
        const bool changed=staging_stale||background!=uint16_t(c);
        staging_stale=false;
        background=uint16_t(c);
        for(auto& row:tiles)for(auto& t:row){
            if(changed || t.initialized)t.dirty=true;
            t.initialized=false;
        }
    }
    void fill_rect(int x,int y,int w,int h,uint32_t c) override {
        if(!data || w<=0 || h<=0) return;
        if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
        if(x>=W || y>=H || w<=0 || h<=0) return;
        if(w>W-x)w=W-x; if(h>H-y)h=H-y;
        touch(x,y,w,h);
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
        if(x==0 && y==0 && w==W && h==H && hardware_full_blit(src))return;
        int i0=x<0?-x:0,j0=y<0?-y:0,i1=w,j1=h;
        if(i1>W-x)i1=W-x; if(j1>H-y)j1=H-y;
        if(i0>=i1 || j0>=j1)return;
        touch(x+i0,y+j0,i1-i0,j1-j0);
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
            uint16_t c=uint16_t(get_pixel(x,y));auto p=snapshot+2*(size_t(y)*W+x);
            p[0]=uint8_t(c>>8);p[1]=uint8_t(c);
        }
        return snapshot;
    }
    // Full landscape source, separate from the DSI buffer. CPU writes rotated
    // tiles directly to scanout: no PPA staging or second frame copy. Like
    // present(), this is not VSYNC page flipping; tearing remains possible.
    // Do not call with outstanding staging writes; caller must own full frame.
    esp_err_t present_full_direct(const uint16_t* src){
        if(!valid()||!src||src==scanout||src==data||native_pending)return ESP_ERR_INVALID_ARG;
        last_bytes=0;last_tiles=0;last_dma=false;
        raith_tab5_rotate_rgb565(src,scanout,W,H);
        const auto err=esp_cache_msync(scanout,Bytes,ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
        // Even a cache-sync failure leaves CPU-visible scanout overwritten;
        // force a full staging refresh before any later partial operation.
        staging_stale=true;
        if(err!=ESP_OK)return err;
        last_bytes=Bytes;last_tiles=TX*TY;
        return ESP_OK;
    }
    esp_err_t present() {
        if(!data)return ESP_ERR_INVALID_STATE;
        sync_staging();
        last_bytes=0;last_tiles=0;last_dma=false;
        if(native_pending){
            // Native caller produced a complete frame. Copy contiguous memory,
            // not hundreds of tiles. Incremental callers retain the old path.
            const size_t offset=size_t(native_first_row)*H;
            const size_t bytes=size_t(native_end_row-native_first_row)*H*2;
            last_dma=bytes==Bytes && native_dma_enabled && copy_native_dma();
            if(bytes && !last_dma){
                memcpy(scanout+offset,data+offset,bytes);
                auto err=esp_cache_msync(scanout+offset,bytes,ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
                if(err!=ESP_OK){native_first_row=0;native_end_row=W;return err;}
            }
            native_pending=false;
            for(auto& row:tiles)for(auto& t:row)t.dirty=false;
            last_bytes=bytes;
            last_tiles=bytes?TX*((native_end_row+T-1)/T-native_first_row/T):0;
            return ESP_OK;
        }
        // Copy final, composited tiles only. No clear of the live framebuffer.
        // Flush each changed physical row band once; unchanged bands untouched.
        for(int ty=0;ty<TY;++ty){
            bool changed=false;
            int y=ty*T,h=smaller(T,W-y);
            for(int tx=0;tx<TX;++tx){
                auto& t=tiles[ty][tx];
                if(!t.dirty)continue;
                int x=tx*T,w=smaller(T,H-x);
                for(int j=0;j<h;++j){
                    auto dst=scanout+size_t(y+j)*H+x;
                    if(t.initialized)memcpy(dst,data+size_t(y+j)*H+x,size_t(w)*2);
                    else if(uint8_t(background>>8)==uint8_t(background))memset(dst,uint8_t(background),size_t(w)*2);
                    else for(int i=0;i<w;++i)dst[i]=background;
                }
                last_bytes+=size_t(w)*h*2;++last_tiles;
                changed=true;
            }
            if(changed){
                auto err=esp_cache_msync(scanout+size_t(y)*H,size_t(h)*H*2,
                    ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
                if(err!=ESP_OK)return err;
                for(auto& t:tiles[ty])t.dirty=false;
            }
        }
        return ESP_OK;
    }
};
