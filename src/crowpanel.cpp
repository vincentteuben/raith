#include "crowpanel.h"
#include "native565_framebuffer.h"
#include "crowpanel_touch.h"
#include "raith_kernel.h"
#include "target/esp32s3/bootloader.h"
#include "crowpanel_raith_image.h"
#include <Arduino.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <soc/soc.h>
#include <soc/usb_serial_jtag_reg.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <new>
#include <memory>

namespace {
constexpr int W=800,H=480;
constexpr size_t COUNT=size_t(W)*H,BYTES=COUNT*2;
constexpr uint32_t image_address=2048,slot_size=1024;
static_assert(sizeof(crowpanel_raith_image)<=slot_size,"RAITH image exceeds reserved storage slot");
esp_lcd_panel_handle_t panel=nullptr;
uint16_t* artwork=nullptr;
uint8_t* pixels=nullptr;
Contacts contacts;
uint8_t touch_addr=0;
uint32_t last_touch_ok=0,last_touch_log=0;
unsigned last_count=0;
std::unique_ptr<Native565Framebuffer> display;
std::unique_ptr<raith::Game> game;
void (*app_frame)(raith::Game&)=nullptr;
uint64_t last=0,render_us=0,present_us=0;
unsigned frames=0;
bool first=true;

bool check(esp_err_t err,const char* operation){
    if(err==ESP_OK)return true;
    Serial.printf("%s | FAIL | %s\n",operation,esp_err_to_name(err));
    return false;
}

bool present_native(const uint16_t* frame){
    // ESP-IDF 4.4 copies into its own DMA scanout buffer. RGB565 native words.
    return check(esp_lcd_panel_draw_bitmap(panel,0,0,W,H,frame),"LCD present");
}

bool lcd_init(){
    pinMode(2,OUTPUT);digitalWrite(2,LOW);
    // GPIO38 is the display-enable line on CrowPanel revisions that use it.
    pinMode(38,OUTPUT);digitalWrite(38,HIGH);
    esp_lcd_rgb_panel_config_t c{};
    c.clk_src=LCD_CLK_SRC_PLL160M;
    c.data_width=16;
    c.sram_trans_align=64;
    c.psram_trans_align=64;
    c.hsync_gpio_num=39;c.vsync_gpio_num=41;
    c.de_gpio_num=40;c.pclk_gpio_num=0;c.disp_gpio_num=-1;
    const int data[]={8,3,46,9,1,5,6,7,15,16,4,45,48,47,21,14};
    for(unsigned i=0;i<16;++i)c.data_gpio_nums[i]=data[i];
    c.flags.fb_in_psram=1;
    c.timings.pclk_hz=10000000;
    c.timings.h_res=W;c.timings.v_res=H;
    c.timings.hsync_front_porch=8;c.timings.hsync_pulse_width=4;c.timings.hsync_back_porch=43;
    c.timings.vsync_front_porch=8;c.timings.vsync_pulse_width=4;c.timings.vsync_back_porch=12;
    c.timings.flags.pclk_active_neg=1;
    if(!check(esp_lcd_new_rgb_panel(&c,&panel),"LCD create") ||
       !check(esp_lcd_panel_reset(panel),"LCD reset") ||
       !check(esp_lcd_panel_init(panel),"LCD init"))return false;
    digitalWrite(2,HIGH);
    Serial.println("LCD RGB565 | 800x480 | 10 MHz | initialized");
    return true;
}

bool color_test(){
    const uint16_t colors[]={0xf800,0x07e0,0x001f,0xffff,0x0000};
    for(unsigned x=0;x<W;++x){
        const auto color=colors[x*5/W];
        for(unsigned y=0;y<H;++y)artwork[y*W+x]=color;
    }
    if(!present_native(artwork))return false;
    Serial.println("LCD | RGB / white / black bars submitted; inspect panel");
    delay(1800);
    return true;
}


// GPIO19/20 are also native USB pads. This board uses the UART0 bridge,
// so it is safe to release the USB Serial/JTAG PHY at runtime (no eFuses).
bool repeated_start=false;
bool read_transaction(uint16_t reg,uint8_t* data,size_t n,bool repeated){
    Wire.beginTransmission(touch_addr);
    Wire.write(uint8_t(reg>>8));Wire.write(uint8_t(reg));
    if(Wire.endTransmission(!repeated)!=0)return false;
    if(Wire.requestFrom(touch_addr,n)!=n){
        while(Wire.available())Wire.read();
        return false;
    }
    for(size_t i=0;i<n;++i)data[i]=uint8_t(Wire.read());
    return true;
}
bool read_reg(uint16_t reg,uint8_t* data,size_t n){
    return read_transaction(reg,data,n,repeated_start);
}
bool clear_status(){
    Wire.beginTransmission(touch_addr);
    Wire.write(uint8_t(0x81));Wire.write(uint8_t(0x4e));Wire.write(uint8_t(0));
    return Wire.endTransmission(true)==0;
}
bool touch_bus=false;
uint32_t last_probe=0;
unsigned touch_errors=0;
unsigned probes=0;
bool touch_probe(){
    last_probe=millis();
    const bool verbose=(probes++%5)==0;
    for(uint8_t addr:{uint8_t(0x5d),uint8_t(0x14)}){
        touch_addr=addr;
        Wire.beginTransmission(addr);
        const uint8_t ack=Wire.endTransmission(true);
        if(verbose)Serial.printf("GT911 probe | 0x%02X | ACK status %u\n",unsigned(addr),unsigned(ack));
        if(ack)continue;
        for(bool combined:{false,true}){
            uint8_t id[4]{};
            const bool read=read_transaction(0x8140,id,sizeof id,combined);
            if(verbose||read)Serial.printf("GT911 ID | %s | read=%u | %02X %02X %02X %02X\n",combined?"restart":"STOP",unsigned(read),unsigned(id[0]),unsigned(id[1]),unsigned(id[2]),unsigned(id[3]));
            if(read&&id[0]=='9'&&id[1]=='1'&&id[2]=='1'){
                repeated_start=combined;
                Serial.printf("GT911 | address 0x%02X | product %.4s | 100 kHz | %s\n",unsigned(addr),reinterpret_cast<char*>(id),combined?"restart":"STOP");
                last_touch_ok=millis();touch_errors=0;
                uint8_t dimensions[4]{};
                if(read_reg(0x8048,dimensions,sizeof dimensions)){
                    Serial.printf("GT911 | configured raw size %u x %u\n",CrowPanelTouch::le16(dimensions),CrowPanelTouch::le16(dimensions+2));
                }
                return true;
            }
        }
    }
    if(verbose)Serial.printf("I2C idle | SDA=%d SCL=%d | USB pad=%u\n",gpio_get_level(GPIO_NUM_19),gpio_get_level(GPIO_NUM_20),unsigned(bool(REG_READ(USB_SERIAL_JTAG_CONF0_REG)&USB_SERIAL_JTAG_USB_PAD_ENABLE)));
    touch_addr=0;return false;
}
bool touch_init(){
    CLEAR_PERI_REG_MASK(USB_SERIAL_JTAG_CONF0_REG,USB_SERIAL_JTAG_USB_PAD_ENABLE);
    gpio_reset_pin(GPIO_NUM_19);
    gpio_reset_pin(GPIO_NUM_20);
    pinMode(19,INPUT_PULLUP);pinMode(20,INPUT_PULLUP);
    delay(100);
    Serial.printf("GT911 before I2C | SDA=%d SCL=%d | USB pad=%u\n",digitalRead(19),digitalRead(20),unsigned(bool(REG_READ(USB_SERIAL_JTAG_CONF0_REG)&USB_SERIAL_JTAG_USB_PAD_ENABLE)));
    touch_bus=Wire.begin(19,20,100000);
    if(!touch_bus){Serial.println("GT911 | I2C begin FAIL");return false;}
    Wire.setTimeOut(20);
    delay(100);
    for(unsigned attempt=0;attempt<3;++attempt){
        if(touch_probe())return true;
        delay(100);
    }
    return false;
}
void touch_poll(){
    if(!touch_bus)return;
    const uint32_t now=millis();
    if(!touch_addr){
        if(now-last_probe>=1000)touch_probe();
        if(!touch_addr)return;
    }
    uint8_t status=0;
    bool ok=read_reg(0x814e,&status,1);
    if(ok&&(status&0x80u)){
        const unsigned n=status&15u;
        uint8_t data[CrowPanelTouch::max_points*8]{};
        bool got=n<=CrowPanelTouch::max_points;
        // Match reference driver: read seven bytes per eight-byte record.
        for(unsigned i=0;got&&i<n;++i)
            got=read_reg(uint16_t(0x814f+8*i),data+i*8,7);
        const bool ack=clear_status();
        const bool decoded=got&&ack&&CrowPanelTouch::decode(contacts,data,n);
        if(got&&ack&&!decoded){
            Serial.printf("GT911 | invalid report | status=0x%02X | count=%u\n",unsigned(status),n);
            for(unsigned i=0;i<n&&i<CrowPanelTouch::max_points;++i)
                Serial.printf("GT911 raw | id=%u x=%u y=%u\n",unsigned(data[8*i]),CrowPanelTouch::le16(data+8*i+1),CrowPanelTouch::le16(data+8*i+3));
        }
        ok=decoded;
    }
    if(ok){last_touch_ok=now;touch_errors=0;}
    else {
        ++touch_errors;
        if(now-last_touch_ok>200)contacts.reset();
        if(touch_errors>=3){
            Serial.println("GT911 | communication lost; retrying detection");
            contacts.reset();touch_addr=0;last_probe=now;touch_errors=0;
        }
    }
    Touch::Contact active[10]{};
    const unsigned n=contacts.get(active,10);
    if(n!=last_count||(n&&now-last_touch_log>=100)){
        Serial.printf("TOUCH | %u",n);
        for(unsigned i=0;i<n;++i)Serial.printf(" | id=%u x=%d y=%d",unsigned(active[i].id),active[i].x,active[i].y);
        Serial.println();last_count=n;last_touch_log=now;
    }
}
int32_t render(void*,uint16_t* dst,uint32_t w,uint32_t h){
    if(w!=W||h!=H||dst!=artwork)return -1;
    const int64_t a=esp_timer_get_time();
    touch_poll();
    app_frame(*game);
#ifdef RAITH_CROWPANEL_TOUCH_DIAGNOSTIC
    Touch::Contact active[10]{};
    unsigned n=contacts.get(active,10);
    for(unsigned i=0;i<n;++i){
        display->fill_rect(active[i].x-10,active[i].y-2,21,5,0xf800);
        display->fill_rect(active[i].x-2,active[i].y-10,5,21,0xf800);
    }
#endif
    render_us+=esp_timer_get_time()-a;
    return 1;
}
int32_t present(void*,const uint8_t* src,uint32_t w,uint32_t h){
    if(w!=W||h!=H||src!=pixels)return -1;
    const uint64_t a=uint64_t(esp_timer_get_time());
    if(first){
        for(size_t i=0;i<COUNT;++i)
            if((uint16_t(src[2*i])<<8|src[2*i+1])!=artwork[i]){
                Serial.println("RAITH RGB565 contract | FAIL");return -2;
            }
        Serial.println("RAITH RGB565 contract | PASS | 384000 pixels");
    }
    if(!present_native(artwork))return -3;
    if(first){
        unsigned lit=0;
        for(size_t i=0;i<COUNT;++i)if(artwork[i])++lit;
        Serial.printf("RAITH first application frame submitted | %u nonblack pixels\n",lit);
        first=false;
    }
    const uint64_t now=uint64_t(esp_timer_get_time());
    present_us+=now-a;++frames;
    if(now-last>=1000000){
        Serial.printf("RAITH | %.2f FPS | app+touch %.2f ms | present %.2f ms | PSRAM free %u KiB\n",
            frames*1e6/double(now-last),render_us/1000.0/frames,present_us/1000.0/frames,
            unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)/1024));
        last=now;frames=0;render_us=present_us=0;
    }
    delay(1);return 0;
}
bool boot(){
    RaithKernelContext ctx{1,W,H,pixels,uint32_t(BYTES),artwork,uint32_t(COUNT),nullptr,render,present};
    Esp32S3Bootloader loader(&ctx);
    if(loader.capacity()<image_address+slot_size)return false;
    unsigned writes=0;
    for(size_t i=0;i<sizeof(crowpanel_raith_image);++i){
        uint8_t old=0;
        if(!loader.read(image_address+i,&old))return false;
        if(old!=crowpanel_raith_image[i]){
            if(!loader.write(image_address+i,crowpanel_raith_image[i]))return false;
            ++writes;
        }
        if((i%16)==15)delay(1);
    }
    Serial.printf("ATUM | RAITH image %u bytes | NVS changes %u | booting\n",unsigned(sizeof(crowpanel_raith_image)),writes);
    last=uint64_t(esp_timer_get_time());
    int32_t result=-99;
    const bool ok=loader.boot(image_address,&result);
    Serial.printf("RAITH kernel returned | %d | %s\n",int(result),ok?"OK":"FAIL");
    return ok&&result==0;
}
}
namespace raith {
bool run_crowpanel(void (*application_frame)(Game&)){
    if(!application_frame||!psramFound()){Serial.println("CrowPanel PSRAM/application | FAIL");return false;}
    artwork=static_cast<uint16_t*>(heap_caps_malloc(BYTES,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    pixels=static_cast<uint8_t*>(heap_caps_malloc(BYTES,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!artwork||!pixels){Serial.println("CrowPanel frame allocation | FAIL");return false;}
    // Probe before DMA starts to distinguish electrical from scanout-related failures.
    Serial.println("GT911 | pre-LCD probe");
    if(!touch_init())Serial.println("GT911 | not detected; retrying in background");
    if(!lcd_init()||!color_test())return false;
    if(touch_bus){
        Serial.println("GT911 | post-LCD probe");
        touch_probe();
    }
    display.reset(new(std::nothrow) Native565Framebuffer(W,H,artwork,pixels));
    if(!display)return false;
    game.reset(new(std::nothrow) Game(*display,contacts));
    if(!game)return false;
    app_frame=application_frame;
    return boot();
}
}
