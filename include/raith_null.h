#pragma once
#include "raith_null_io.h"
#include "GPIO.h"
#include "Power.h"
#include "Accelerometer.h"
#include "Gyroscope.h"
#include "Orientation.h"
#include "LightSensor.h"
#include "Microphone.h"
#include "Camera.h"
#include "Vibration.h"

namespace raith {
namespace null_target {

class NullGPIO final : public GPIO
{
public:
    std::array<Mode,32> modes{};
    std::array<bool,32> levels{};
    std::array<uint32_t,32> mv{};
    bool set_mode(uint32_t p,Mode m) override {
        if(p>=modes.size()||static_cast<unsigned>(m)>3)return false;
        modes[p]=m;
        if(m==Mode::InputPullUp)levels[p]=true;
        if(m==Mode::InputPullDown)levels[p]=false;
        return true;
    }
    bool digital_read(uint32_t p,bool& v) const override {if(p>=levels.size())return false;v=levels[p];return true;}
    bool digital_write(uint32_t p,bool v) override {if(p>=modes.size()||modes[p]!=Mode::Output)return false;levels[p]=v;return true;}
    bool analog_read(uint32_t p,uint32_t& v) const override {if(p>=mv.size())return false;v=mv[p];return true;}
};

template<class Contract>
class NullVectorSensor final : public Contract
{
public:
    bool present=true;
    float x=0,y=0,z=0;
    bool get(float& a,float& b,float& c) const override {if(!present)return false;a=x;b=y;c=z;return true;}
};

class NullOrientation final : public Orientation
{
public:
    bool present=true;
    Rotation rotation=Rotation::Deg0;
    bool get(Rotation& v) const override {if(!present)return false;v=rotation;return true;}
};

class NullLight final : public LightSensor
{
public:
    bool present=true;
    float lux=100;
    bool get(float& v) const override {if(!present)return false;v=lux;return true;}
};

class NullPower final : public Power
{
public:
    bool present=true, charging=false, external=true;
    uint8_t percent=100;
    bool get_battery_percent(uint8_t& p) const override {if(!present)return false;p=std::min<uint8_t>(100,percent);return true;}
    bool is_charging() const override {return charging;}
    bool is_external_power() const override {return external;}
};

class NullMicrophone final : public Microphone
{
public:
    Queue<int16_t,4096> samples;
    uint32_t available() const override {return samples.size();}
    uint32_t read(int16_t* p,uint32_t n) override {return samples.pop(p,n);}
};

class NullCamera final : public Camera
{
public:
    static constexpr uint32_t W=160,H=120;
    std::array<uint8_t,W*H*3> pixels{};
    bool ready=false;
    uint32_t get_resolution_x() const override {return W;}
    uint32_t get_resolution_y() const override {return H;}
    bool capture(uint8_t* p,uint32_t n) override {
        if(!ready||!p||n<pixels.size())return false;
        std::memcpy(p,pixels.data(),pixels.size());
        ready=false;
        return true;
    }
};

class NullVibration final : public Vibration
{
    const Timer& timer;
    uint64_t until=0;
    uint8_t strength=0;
public:
    explicit NullVibration(const Timer& t):timer(t){}
    bool start(uint8_t s,uint32_t ms) override {
        if(s>100)return false;
        if(!s||!ms){stop();return true;}
        strength=s;
        until=timer.micros()+std::min<uint64_t>(uint64_t(ms)*1000,UINT64_MAX-timer.micros());
        return true;
    }
    void stop() override {strength=0;until=0;}
    uint8_t active_strength() const {return timer.micros()<until?strength:0;}
};

class Computer
{
    std::array<uint8_t,800*480*2> display_bytes{};
public:
    Bootloader& bootloader;
    NullSystem system;
    NullMemory memory;
    NullTimer timer;
    NullRandom random;
    NullConsole console;
    Framebuffer display{800,480,display_bytes.data()};
    Contacts touch;
    NullKeyboard keyboard;
    NullMouse mouse;
    NullAudio audio;
    NullGamepad gamepad;
    NullFilesystem filesystem;
    NullClock clock{timer};
    NullNetwork network;
    NullSocket socket{network};
    NullHttp http{network};
    NullGPIO gpio;
    NullPower power;
    NullVectorSensor<Accelerometer> accelerometer;
    NullVectorSensor<Gyroscope> gyroscope;
    NullOrientation orientation;
    NullLight light;
    NullMicrophone microphone;
    NullCamera camera;
    NullVibration vibration{timer};

    explicit Computer(Bootloader& boot):bootloader(boot){accelerometer.z=9.80665f;}
    Computer(const Computer&)=delete;
    Computer& operator=(const Computer&)=delete;
};
}
}
