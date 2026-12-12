#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_ST7789.h>
#include <esp_heap_caps.h>
#include "raith_kernel.h"
#include "target/esp32s3/bootloader.h"
#include "cardputer_raith_image.h"

#define Display RastaDisplay
#include "kehmra.h"
#undef Display



namespace
{
    constexpr uint32_t W = 240, H = 135, COUNT = W * H, BYTES = COUNT * 2;
    constexpr uint32_t SLOT = 2048, SLOT_SIZE = 1024;
    static_assert(sizeof(cardputer_raith_image) <= SLOT_SIZE, "RAITH slot");
    Adafruit_ST7789 lcd(&SPI, 37, 34, 33);
    uint16_t* artwork = nullptr;
    uint8_t* pixels = nullptr;
    bool shown = false;

    // KEHMRA renders the original vector artwork into native RGB565 words.
    class CrownSurface final : public RastaDisplay
    {
    public:
        CrownSurface() : RastaDisplay(W, H, PixelFormat::RGBA8888) {}
        void set_pixel(int x, int y, uint32_t c) override
        {
            if (x >= 0 && y >= 0 && x < int(W) && y < int(H))
                artwork[y * W + x] = ((c >> 16) & 0xf800) | ((c >> 13) & 0x07e0) | ((c >> 11) & 31);
        }
        uint32_t get_pixel(int x, int y) const override
        {
            if (x < 0 || y < 0 || x >= int(W) || y >= int(H)) return 0;
            uint16_t c = artwork[y * W + x];
            uint32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31;
            return ((r << 3 | r >> 2) << 24) | ((g << 2 | g >> 4) << 16) |
                   ((b << 3 | b >> 2) << 8) | 255;
        }
        void fill_span(int x, int y, int w, uint32_t c) override
        {
            for (int i = 0; i < w; ++i) set_pixel(x + i, y, c);
        }
        void clear(uint32_t c) override
        {
            for (unsigned y = 0; y < H; ++y) fill_span(0, y, W, c);
        }
        const void* pixels() const override { return nullptr; }
    };

    struct P{float x,y;};
    KehmraStatus draw(Kehmra& k){
        k.begin_path();k.reset_view_box();k.view_box(0,0,122.50537f,122.5051f);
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

    int32_t render(void*, uint16_t* dst, uint32_t w, uint32_t h)
    {
        if (dst != artwork || w != W || h != H) return -1;
        if (shown) return 0;
        Serial.printf("RENDER ENTER | heap %u | largest %u\n", unsigned(ESP.getFreeHeap()), unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
        CrownSurface surface;
        surface.clear(0xffffffff);
        Kehmra renderer(surface);
        const auto status = draw(renderer);
        Serial.printf("KEHMRA COMMANDS | status %d | heap %u\n", int(status), unsigned(ESP.getFreeHeap()));
        if (status != KehmraStatus::ok) return -2;
        return 1;
    }

    int32_t present(void*, const uint8_t* src, uint32_t w, uint32_t h)
    {
        if (src != pixels || w != W || h != H) return -1;
        unsigned nonwhite = 0;
        for (unsigned i = 0; i < COUNT; ++i)
        {
            if ((uint16_t(src[2*i]) << 8 | src[2*i+1]) != artwork[i]) return -2;
            if (artwork[i] != 0xffff) ++nonwhite;
        }
        Serial.printf("PRESENT | nonwhite %u / %u\n", nonwhite, unsigned(COUNT));
        if (!nonwhite || nonwhite == COUNT) return -3;
        lcd.drawRGBBitmap(0, 0, artwork, W, H);
        shown = true;
        Serial.printf("RAITH CROWN PASS | RGB565 | %u pixels | %u nonwhite\n", unsigned(COUNT), nonwhite);
        return 0;
    }

    bool boot()
    {
        constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
        artwork = static_cast<uint16_t*>(heap_caps_malloc(BYTES, caps));
        pixels = static_cast<uint8_t*>(heap_caps_malloc(BYTES, caps));
        if (!artwork || !pixels) return false;

        RaithKernelContext ctx{1, W, H, pixels, BYTES, artwork, COUNT, nullptr, render, present};
        Esp32S3Bootloader loader(&ctx);
        if (loader.capacity() < SLOT + SLOT_SIZE) return false;
        unsigned writes = 0;
        for (unsigned i = 0; i < sizeof(cardputer_raith_image); ++i)
        {
            uint8_t old;
            if (!loader.read(SLOT+i, &old)) return false;
            if (old != cardputer_raith_image[i])
            {
                if (!loader.write(SLOT+i, cardputer_raith_image[i])) return false;
                ++writes;
            }
            if (!loader.read(SLOT+i, &old) || old != cardputer_raith_image[i]) return false;
            if (i % 16 == 15) delay(1);
        }
        Serial.printf("ATUM | RAITH | %u NVS writes\n", writes);
        int32_t result = -99;
        Serial.printf("ATUM BOOT ENTER | heap %u | exec largest %u\n", unsigned(ESP.getFreeHeap()), unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_EXEC | MALLOC_CAP_INTERNAL | MALLOC_CAP_32BIT)));
        const bool ok = loader.boot(SLOT, &result);
        Serial.printf("ATUM BOOT RETURN | ok %u | kernel %d | shown %u\n", unsigned(ok), int(result), unsigned(shown));
        return ok && result == 0 && shown;
    }
}

void setup()
{
    Serial.begin(115200);
    pinMode(38, OUTPUT);
    digitalWrite(38, LOW);
    SPI.begin(36, -1, 35, 37);
    lcd.init(135, 240);
    lcd.setRotation(1);
    lcd.fillScreen(ST77XX_BLACK);
    digitalWrite(38, HIGH);
    if (lcd.width() != W || lcd.height() != H || !boot())
    {
        shown = false;
        lcd.fillScreen(ST77XX_RED);
        Serial.println("RAITH CROWN FAIL");
    }
    if (artwork) heap_caps_free(artwork);
    if (pixels) heap_caps_free(pixels);
}

void loop()
{
    Serial.println(shown ? "RAITH CROWN PASS | inspect LCD" : "RAITH CROWN FAIL");
    delay(3000);
}
