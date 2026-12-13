#pragma once
#include "raith.h"
#include "Bootloader.h"
#include "System.h"
#include "Memory.h"
#include "Timer.h"
#include "Random.h"
#include "Console.h"
#include "Keyboard.h"
#include "Mouse.h"
#include "Audio.h"
#include "Gamepad.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>

namespace raith {
namespace null_target {

template<class T, size_t N>
class Queue
{
    std::array<T,N> data{};
    size_t head=0, count=0;
public:
    size_t size() const { return count; }
    size_t free() const { return N-count; }
    size_t push(const T* p,size_t n) {
        if (!p) return 0;
        n=std::min(n,free());
        for(size_t i=0;i<n;++i) data[(head+count+i)%N]=p[i];
        count+=n;
        return n;
    }
    size_t pop(T* p,size_t n) {
        if(!p) return 0;
        n=std::min(n,count);
        for(size_t i=0;i<n;++i) p[i]=data[(head+i)%N];
        head=(head+n)%N;
        count-=n;
        return n;
    }
    void clear() { head=count=0; }
};

class NullSystem final : public System
{
public:
    enum class Request { None, Reset, Shutdown };
    Request request=Request::None;
    const char* get_version() const override { return "RAITH NULL 1"; }
    bool reset() override { request=Request::Reset; return true; }
    bool shutdown() override { request=Request::Shutdown; return true; }
};

class NullMemory final : public Memory
{
    uint64_t total, used=0;
public:
    explicit NullMemory(uint64_t bytes=16u*1024u*1024u):total(bytes){}
    uint64_t get_total() const override { return total; }
    uint64_t get_free() const override { return total-used; }
    bool reserve(uint64_t n) { if(n>get_free())return false;used+=n;return true; }
    bool release(uint64_t n) { if(n>used)return false;used-=n;return true; }
};

class NullTimer final : public Timer
{
    uint64_t us=0;
public:
    uint64_t micros() const override { return us; }
    uint64_t millis() const override { return us/1000; }
    void advance(uint64_t n) { us+=std::min(n,UINT64_MAX-us); }
};

class NullRandom final : public Random
{
    uint32_t state=1;
public:
    void seed(uint32_t s) override { state=s; }
    uint32_t get() override { state=state*1664525u+1013904223u;return state; }
};

class NullConsole final : public Console
{
public:
    Queue<uint8_t,4096> input,output;
    uint32_t available() const override { return input.size(); }
    uint32_t read(void* p,uint32_t n) override { return input.pop(static_cast<uint8_t*>(p),n); }
    uint32_t write(const void* p,uint32_t n) override { return output.push(static_cast<const uint8_t*>(p),n); }
};

class NullKeyboard final : public Keyboard
{
    std::array<bool,65536> keys{};
    Queue<Event,256> events;
public:
    bool is_down(uint16_t k) const override { return keys[k]; }
    bool read(Event& e) override { return events.pop(&e,1)==1; }
    bool inject(uint16_t k,bool down) {
        if(keys[k]==down)return true;
        Event e{k,down};
        if(!events.push(&e,1))return false;
        keys[k]=down;
        return true;
    }
};

class NullMouse final : public Mouse
{
public:
    bool present=true;
    State state{};
    bool get(State& s) const override { if(!present)return false;s=state;return true; }
};

class NullGamepad final : public Gamepad
{
public:
    bool present=true;
    State state{};
    bool get(State& s) const override { if(!present)return false;s=state;return true; }
};

class NullAudio final : public Audio
{
public:
    struct Frame { int16_t l,r; };
    Queue<Frame,4096> frames;
    uint8_t volume=100;
    uint32_t available() const override { return frames.free(); }
    uint32_t write(const int16_t* p,uint32_t n) override {
        if(!p)return 0;
        n=std::min(n,available());
        for(uint32_t i=0;i<n;++i){Frame f{p[2*i],p[2*i+1]};frames.push(&f,1);}
        return n;
    }
    void clear() override { frames.clear(); }
    void set_volume(uint8_t p) override { volume=std::min<uint8_t>(p,100); }
};
}
}
