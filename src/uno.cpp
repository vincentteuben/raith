#include <Arduino.h>
#include <Wire.h>
#include <U8x8lib.h>
#include "application.h"

// The Display contract uses row-major, MSB-first native pixels.
class MonoDisplay final : public Display {
    uint8_t data[128 * 64 / 8]{};
public:
    MonoDisplay() : Display(128, 64, PixelFormat::BPP1) {}
    void set_pixel(int x, int y, uint32_t color) override {
        if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
        uint8_t& b = data[y * 16 + x / 8];
        uint8_t mask = uint8_t(0x80 >> (x & 7));
        // Map nonzero demo RGB565 colors to white.
        if (color) b |= mask;
        else b &= uint8_t(~mask);
    }
    uint32_t get_pixel(int x, int y) const override {
        if (x < 0 || x >= 128 || y < 0 || y >= 64) return 0;
        return (data[y * 16 + x / 8] >> (7 - (x & 7))) & 1;
    }
    const void* pixels() const override { return data; }
};

class NoTouch final : public Touch {
public:
    uint32_t get(Contact*, uint32_t) const override { return 0; }
};

#ifdef RAITH_OLED_SH1106
static U8X8_SH1106_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);
#else
static U8X8_SSD1306_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);
#endif

static MonoDisplay display;
static NoTouch touch;

// U8x8 sends tiles directly: only eight bytes of temporary storage.
// Convert the contract's horizontal bits to the OLED's vertical bits.
static void present() {
    uint8_t tile[8];
    for (uint8_t ty = 0; ty < 8; ++ty) {
        for (uint8_t tx = 0; tx < 16; ++tx) {
            for (uint8_t x = 0; x < 8; ++x) {
                uint8_t column = 0;
                for (uint8_t y = 0; y < 8; ++y)
                    if (display.get_pixel(tx * 8 + x, ty * 8 + y))
                        column |= uint8_t(1 << y);
                tile[x] = column;
            }
            oled.drawTile(tx, ty, 1, tile);
        }
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println(F("RAITH UNO 128x64"));
    Wire.begin();
    uint8_t address = 0;
    for (uint8_t a = 0x3c; a <= 0x3d; ++a) {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0) { address = a; break; }
    }
    if (!address) {
        Serial.println(F("OLED not found at 0x3C or 0x3D"));
        return;
    }
    Serial.print(F("OLED I2C address: 0x"));
    Serial.println(address, HEX);
    oled.setI2CAddress(address << 1);
    oled.begin();
    application(display, touch);
    present();
    Serial.println(F("RAITH frame displayed"));
}

void loop() {
    // The common demo is static on a display without touch.
}
