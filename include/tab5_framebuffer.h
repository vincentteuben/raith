#pragma once
#include "raith.h"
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
#include <freertos/task.h>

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
    // Optional full-frame pipeline. Only the producer accesses data/tiles;
    // the worker owns the submitted buffer until it signals completion.
    uint16_t* spare=nullptr;
    const uint16_t* queued=nullptr;
    SemaphoreHandle_t work_ready=nullptr,work_done=nullptr;
    TaskHandle_t worker=nullptr;
    bool in_flight=false,stop_worker=false;
    unsigned pipeline_chunk=16384,pipeline_pause=80;
    esp_err_t worker_result=ESP_OK;
    static void worker_entry(void* arg){
        auto self=static_cast<Tab5Framebuffer*>(arg);
        for(;;){
            xSemaphoreTake(self->work_ready,portMAX_DELAY);
            if(self->stop_worker){
                xSemaphoreGive(self->work_done);
                vTaskDelete(nullptr);
                return;
            }
            // Producer has already written back the submitted source.
            auto err=esp_cache_msync(const_cast<uint16_t*>(self->queued),Bytes,ESP_CACHE_MSYNC_FLAG_DIR_M2C);
            if(err==ESP_OK){
                auto* dst=reinterpret_cast<uint8_t*>(self->scanout);
                auto* src=reinterpret_cast<const uint8_t*>(self->queued);
                for(size_t offset=0;offset<Bytes;offset+=self->pipeline_chunk){
                    size_t n=Bytes-offset;
                    if(n>self->pipeline_chunk)n=self->pipeline_chunk;
                    memcpy(dst+offset,src+offset,n);
                    err=esp_cache_msync(dst+offset,n,ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
                    if(err!=ESP_OK)break;
                    if(offset+n<Bytes && self->pipeline_pause)delayMicroseconds(self->pipeline_pause);
                }
            }
            self->worker_result=err;
            xSemaphoreGive(self->work_done);
        }
    }
    esp_err_t wait_worker(){
        if(!in_flight)return ESP_OK;
        xSemaphoreTake(work_done,portMAX_DELAY);
        in_flight=false;
        return worker_result;
    }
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
    ~Tab5Framebuffer() override {disable_native_pipeline();if(copy_client)esp_async_memcpy_uninstall(copy_client);if(copy_done)vSemaphoreDelete(copy_done);if(rotate_client)ppa_unregister_client(rotate_client);if(fill_client)ppa_unregister_client(fill_client);free(snapshot);free(data);}
    // Native portrait staging buffer. Caller must overwrite the complete frame
    // before end_native_frame(); no other drawing calls while it is borrowed.
    uint16_t* begin_native_frame() {return valid()?data:nullptr;}
    // Opt-in native-only mode: acquire, overwrite the entire frame, submit.
    // No logical drawing or synchronous present until disable_native_pipeline.
    bool enable_native_pipeline(unsigned chunk=16384,unsigned pause_us=80){
        if(worker)return true;
        if(!valid() || native_pending || chunk<128 || chunk%128)return false;
        pipeline_chunk=chunk;pipeline_pause=pause_us;
        spare=static_cast<uint16_t*>(heap_caps_aligned_alloc(128,Bytes,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if(!spare)return false;
        work_ready=xSemaphoreCreateBinary();
        work_done=xSemaphoreCreateBinary();
        if(!work_ready || !work_done ||
           xTaskCreatePinnedToCore(worker_entry,"raith-present",4096,this,2,&worker,1-xPortGetCoreID())!=pdPASS){
            if(work_ready)vSemaphoreDelete(work_ready);
            if(work_done)vSemaphoreDelete(work_done);
            work_ready=work_done=nullptr;worker=nullptr;
            free(spare);spare=nullptr;return false;
        }
        return true;
    }
    esp_err_t drain_native_pipeline(){return wait_worker();}
    esp_err_t submit_native_frame(){
        if(!worker)return ESP_ERR_INVALID_STATE;
        auto err=wait_worker();
        if(err!=ESP_OK)return err;
        // Publish source writes before handing ownership to the other core.
        err=esp_cache_msync(data,Bytes,ESP_CACHE_MSYNC_FLAG_DIR_C2M);
        if(err!=ESP_OK)return err;
        queued=data;
        data=spare;spare=const_cast<uint16_t*>(queued);
        in_flight=true;
        xSemaphoreGive(work_ready);
        return ESP_OK;
    }
    void disable_native_pipeline(){
        if(!worker)return;
        wait_worker();
        stop_worker=true;xSemaphoreGive(work_ready);
        xSemaphoreTake(work_done,portMAX_DELAY);
        worker=nullptr;stop_worker=false;
        vSemaphoreDelete(work_ready);vSemaphoreDelete(work_done);
        work_ready=work_done=nullptr;
        // Restore the last submitted frame for the logical Display API.
        if(queued){
            auto tmp=data;data=spare;spare=tmp;
            for(auto& row:tiles)for(auto& t:row){t.initialized=true;t.dirty=true;}
        }
        queued=nullptr;free(spare);spare=nullptr;
    }
    bool clear_native_frame(uint16_t c) {
        return valid() && hardware_fill(0,0,W,H,c);
    }
    void enable_native_dma(bool enabled){native_dma_enabled=enabled;}
    bool last_present_dma() const {return last_dma;}
    void end_native_frame() {
        native_pending=true;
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
        return tiles[x/T][(H-1-y)/T].initialized ? data[index(x,y)] : background;
    }
    void clear(uint32_t c) override {
        if(!data) return;
        const bool changed=background!=uint16_t(c);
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
    esp_err_t present() {
        if(!data)return ESP_ERR_INVALID_STATE;
        last_bytes=0;last_tiles=0;last_dma=false;
        if(native_pending){
            // Native caller produced a complete frame. Copy contiguous memory,
            // not hundreds of tiles. Incremental callers retain the old path.
            native_pending=false;
            last_dma=native_dma_enabled && copy_native_dma();
            if(!last_dma){
                memcpy(scanout,data,Bytes);
                auto err=esp_cache_msync(scanout,Bytes,ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
                if(err!=ESP_OK)return err;
            }
            for(auto& row:tiles)for(auto& t:row)t.dirty=false;
            last_bytes=Bytes;last_tiles=TX*TY;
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
