// Standalone electrical diagnostic. No display, PSRAM, ATUM or RAITH.
#include <Arduino.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <soc/soc.h>
#include <soc/usb_serial_jtag_reg.h>

namespace {
constexpr int SDA_PIN=19,SCL_PIN=20;
bool read_register(uint8_t addr,uint16_t reg,uint8_t* out,size_t n,bool restart){
    Wire.beginTransmission(addr);
    Wire.write(uint8_t(reg>>8));Wire.write(uint8_t(reg));
    if(Wire.endTransmission(!restart)!=0)return false;
    const size_t got=Wire.requestFrom(addr,n);
    if(got!=n){while(Wire.available())Wire.read();return false;}
    for(size_t i=0;i<n;++i)out[i]=uint8_t(Wire.read());
    return true;
}
void identify(uint8_t addr){
    for(bool restart:{false,true}){
        uint8_t id[4]{};
        if(!read_register(addr,0x8140,id,4,restart)){
            Serial.printf("GT911 ID | 0x%02X | %s | read FAIL\n",unsigned(addr),restart?"restart":"STOP");
            continue;
        }
        Serial.printf("GT911 ID | 0x%02X | %s | %02X %02X %02X %02X | %s\n",
            unsigned(addr),restart?"restart":"STOP",unsigned(id[0]),unsigned(id[1]),unsigned(id[2]),unsigned(id[3]),
            id[0]=='9'&&id[1]=='1'&&id[2]=='1'?"GT911 CONFIRMED":"unexpected ID");
    }
}
void scan(uint32_t hz){
    if(!Wire.setClock(hz)){Serial.println("I2C setClock FAIL");return;}
    Serial.printf("\nSCAN | %u Hz | SDA=%d SCL=%d | USB pad=%u\n",unsigned(hz),
        gpio_get_level(GPIO_NUM_19),gpio_get_level(GPIO_NUM_20),
        unsigned(bool(REG_READ(USB_SERIAL_JTAG_CONF0_REG)&USB_SERIAL_JTAG_USB_PAD_ENABLE)));
    unsigned counts[6]{};
    unsigned found=0;
    for(unsigned a=0x08;a<=0x77;++a){
        Wire.beginTransmission(uint8_t(a));
        const uint8_t status=Wire.endTransmission(true);
        if(status<5)++counts[status];else ++counts[5];
        if(!status){
            ++found;
            Serial.printf("ACK | 7-bit 0x%02X | write 0x%02X | read 0x%02X\n",a,a<<1,(a<<1)|1);
        }else if(status!=2){
            Serial.printf("BUS ERROR | 0x%02X | status %u\n",a,unsigned(status));
        }
        delay(1);
    }
    Serial.printf("SCAN DONE | found=%u | address NACK=%u | other errors=%u\n",found,counts[2],counts[1]+counts[3]+counts[4]+counts[5]);
    // Try direct ID reads even if zero-length address probes failed.
    identify(0x5d);
    identify(0x14);
}
bool begin_wire(){
    if(!Wire.begin(SDA_PIN,SCL_PIN,100000)){
        Serial.println("I2C begin FAIL");return false;
    }
    Wire.setTimeOut(20);return true;
}
namespace Soft {
constexpr gpio_num_t SDA=GPIO_NUM_19,SCL=GPIO_NUM_20;
void tick(){delayMicroseconds(10);}
void drive(gpio_num_t pin,bool release){gpio_set_level(pin,release?1:0);}
bool high(gpio_num_t pin){return gpio_get_level(pin)!=0;}
bool clock_high(){
    drive(SCL,true);
    const uint32_t t=micros();
    while(!high(SCL))if(uint32_t(micros()-t)>2000)return false;
    tick();return true;
}
bool start(){
    drive(SDA,true);
    if(!clock_high()||!high(SDA))return false;
    drive(SDA,false);tick();drive(SCL,false);tick();return true;
}
bool stop(){
    drive(SCL,false);drive(SDA,false);tick();
    const bool ok=clock_high();
    drive(SDA,true);tick();
    return ok&&high(SDA);
}
int write(uint8_t value){
    for(int bit=7;bit>=0;--bit){
        drive(SDA,(value>>bit)&1);tick();
        if(!clock_high())return -1;
        drive(SCL,false);tick();
    }
    drive(SDA,true);tick();
    if(!clock_high())return -1;
    const bool ack=!high(SDA);
    drive(SCL,false);tick();
    return ack?1:0;
}
bool read(uint8_t& value,bool ack){
    value=0;drive(SDA,true);
    for(unsigned bit=0;bit<8;++bit){
        tick();if(!clock_high())return false;
        value=uint8_t((value<<1)|unsigned(high(SDA)));
        drive(SCL,false);tick();
    }
    drive(SDA,!ack);tick();
    if(!clock_high())return false;
    drive(SCL,false);tick();drive(SDA,true);
    return true;
}
bool read_id(uint8_t addr,uint8_t* id){
    bool ok=start();
    if(ok)ok=write(uint8_t(addr<<1))==1&&write(0x81)==1&&write(0x40)==1;
    if(ok)ok=start()&&write(uint8_t((addr<<1)|1))==1;
    for(unsigned i=0;ok&&i<4;++i)ok=read(id[i],i!=3);
    const bool stopped=stop();return ok&&stopped;
}
void scan(){
    // Both pins are open-drain with input enabled; never actively drive high.
    gpio_set_level(SDA,1);gpio_set_level(SCL,1);
    gpio_config_t c{};
    c.pin_bit_mask=(1ULL<<19)|(1ULL<<20);
    c.mode=GPIO_MODE_INPUT_OUTPUT_OD;
    c.pull_up_en=GPIO_PULLUP_ENABLE;
    c.pull_down_en=GPIO_PULLDOWN_DISABLE;
    c.intr_type=GPIO_INTR_DISABLE;
    if(gpio_config(&c)!=ESP_OK){Serial.println("SOFT GPIO CONFIG FAIL");return;}
    drive(SDA,true);drive(SCL,true);tick();
    const bool idle=high(SDA)&&high(SCL);
    drive(SCL,false);tick();
    const bool scl_low=!high(SCL);
    drive(SDA,false);tick();
    const bool sda_low=!high(SDA);
    drive(SDA,true);tick();
    const bool sda_release=high(SDA);
    const bool scl_release=clock_high();
    Serial.printf("\nSOFT GPIO | idle=%u SCL low=%u SDA low=%u SDA release=%u SCL release=%u\n",
        unsigned(idle),unsigned(scl_low),unsigned(sda_low),unsigned(sda_release),unsigned(scl_release));
    if(!(idle&&scl_low&&sda_low&&sda_release&&scl_release)){
        Serial.println("SOFT GPIO | line check FAIL");return;
    }
    unsigned found=0,nack=0,errors=0;
    for(unsigned a=0x08;a<=0x77;++a){
        int result=start()?write(uint8_t(a<<1)):-1;
        if(!stop())result=-1;
        if(result==1){
            ++found;Serial.printf("SOFT ACK | 0x%02X\n",a);
        }else if(result==0)++nack;
        else ++errors;
        delay(1);
    }
    Serial.printf("SOFT SCAN DONE | found=%u | address NACK=%u | other errors=%u\n",found,nack,errors);
    for(uint8_t addr:{uint8_t(0x5d),uint8_t(0x14)}){
        uint8_t id[4]{};
        if(read_id(addr,id))Serial.printf("SOFT GT911 ID | 0x%02X | %02X %02X %02X %02X\n",
            unsigned(addr),unsigned(id[0]),unsigned(id[1]),unsigned(id[2]),unsigned(id[3]));
        else Serial.printf("SOFT GT911 ID | 0x%02X | read FAIL\n",unsigned(addr));
    }
}
}

}
void setup(){
    Serial.begin(115200);
    delay(500);
    Serial.println("CrowPanel V2.0 | isolated I2C diagnostic | UART0");
    // Runtime only: the native USB PHY shares these pads.
    CLEAR_PERI_REG_MASK(USB_SERIAL_JTAG_CONF0_REG,USB_SERIAL_JTAG_USB_PAD_ENABLE);
    gpio_reset_pin(GPIO_NUM_19);gpio_reset_pin(GPIO_NUM_20);
    pinMode(SDA_PIN,INPUT_PULLUP);pinMode(SCL_PIN,INPUT_PULLUP);
    delay(100);
    Serial.printf("PRE I2C | SDA=%d SCL=%d\n",digitalRead(SDA_PIN),digitalRead(SCL_PIN));
    if(!begin_wire())for(;;)delay(1000);
}
void loop(){
    scan(100000);
    delay(250);
    scan(50000);
    delay(250);
    scan(400000);
    if(Wire.end()){
        delay(100);
        Soft::scan();
        gpio_reset_pin(GPIO_NUM_19);gpio_reset_pin(GPIO_NUM_20);
        if(!begin_wire())for(;;)delay(1000);
    }else Serial.println("Wire.end FAIL; skipped software scan");
    delay(3000);
}
