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
    if(!Wire.begin(SDA_PIN,SCL_PIN,100000)){
        Serial.println("I2C begin FAIL");
        for(;;)delay(1000);
    }
    Wire.setTimeOut(20);
}
void loop(){
    scan(100000);
    delay(250);
    scan(50000);
    delay(250);
    scan(400000);
    delay(3000);
}
