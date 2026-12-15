#pragma once
#include "raith_null.h"
#include "raith_linux_storage.h"
#include <SDL3/SDL.h>
#ifdef _WIN32
#include <conio.h>
#else
#include <poll.h>
#endif
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#ifndef RAITH_HOST_WIDTH
#define RAITH_HOST_WIDTH 800
#endif
#ifndef RAITH_HOST_HEIGHT
#define RAITH_HOST_HEIGHT 480
#endif

namespace raith::linux_target {

class HostAudio final : public Audio
{
    SDL_AudioStream* stream=nullptr;
public:
    ~HostAudio() override { if(stream) SDL_DestroyAudioStream(stream); }
    bool open() {
        SDL_AudioSpec spec{SDL_AUDIO_S16,2,static_cast<int>(SAMPLE_RATE)};
        stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(!stream) return false;
        if(!SDL_ResumeAudioStreamDevice(stream)) { SDL_DestroyAudioStream(stream); stream=nullptr; }
        return stream!=nullptr;
    }
    void close() { if(stream) SDL_DestroyAudioStream(stream); stream=nullptr; }
    bool ready() const { return stream!=nullptr; }
    uint32_t available() const override {
        if(!stream) return 0;
        int n=SDL_GetAudioStreamQueued(stream);
        return n<0?0:4096u-std::min(4096u,static_cast<uint32_t>(n)/4);
    }
    uint32_t write(const int16_t* p,uint32_t n) override {
        n=std::min(n,available());
        return p&&n&&SDL_PutAudioStreamData(stream,p,static_cast<int>(n*4))?n:0;
    }
    void clear() override { if(stream) SDL_ClearAudioStream(stream); }
    void set_volume(uint8_t p) override { if(stream) SDL_SetAudioStreamGain(stream,std::min(100u,unsigned(p))/100.0f); }
};

class OfflineNetwork final : public Network {
public:
    bool is_connected() const override { return false; }
    bool get_ip_address(char*,uint32_t) const override { return false; }
    bool connect(const char*,const char*) override { return false; }
    void disconnect() override {}
};
class OfflineSocket final : public Socket {
public:
    Handle open(Protocol) override { return INVALID; }
    Result connect(Handle,const char*,uint16_t) override { return Result::Error; }
    Result write(Handle,const void*,uint32_t,uint32_t& n) override { n=0;return Result::Error; }
    Result read(Handle,void*,uint32_t,uint32_t& n) override { n=0;return Result::Error; }
    void close(Handle) override {}
};
class OfflineHttp final : public Http {
public:
    bool get(const char*,void*,uint32_t,uint32_t&,uint16_t&,uint32_t) override { return false; }
};
class UnavailableGPIO final : public GPIO {
public:
    bool set_mode(uint32_t,Mode) override { return false; }
    bool digital_read(uint32_t,bool&) const override { return false; }
    bool digital_write(uint32_t,bool) override { return false; }
    bool analog_read(uint32_t,uint32_t&) const override { return false; }
};
class UnavailableVibration final : public Vibration {
public:
    bool start(uint8_t,uint32_t) override { return false; }
    void stop() override {}
};

class HostKeyboard final : public Keyboard
{
    std::array<bool,65536> keys{};
    std::deque<Event> events;
public:
    bool is_down(uint16_t k) const override { return keys[k]; }
    bool read(Event& e) override {
        if(events.empty()) return false;
        e=events.front();events.pop_front();return true;
    }
    void inject(uint16_t k,bool down) {
        if(keys[k]==down) return;
        keys[k]=down;events.push_back({k,down});
    }
    void release() {
        for(size_t k=0;k<keys.size();++k) if(keys[k]) inject(static_cast<uint16_t>(k),false);
    }
};

// Hosted target, not a PocketOS application. Only the host sees SDL/POSIX.
class Computer
{
    static constexpr int W=RAITH_HOST_WIDTH,H=RAITH_HOST_HEIGHT;
    std::array<uint8_t,W*H*2> display_bytes{};
    std::array<uint16_t,W*H> native{};
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    SDL_Texture* texture=nullptr;
    SDL_Gamepad* controller=nullptr;
    uint64_t anchor=0;
    bool initialized=false, running=true, stdin_open=true;
    bool texture_valid=false;
    std::map<std::pair<SDL_TouchID,SDL_FingerID>,uint32_t> fingers;
    uint32_t next_finger=1;

    static void teardown_trace(const char* stage) {
        if(std::getenv("RAITH_TRACE_TEARDOWN")) {
            std::fprintf(stderr,"RAITH TEARDOWN | %s\n",stage);
            std::fflush(stderr);
        }
    }
    void cleanup() {
        teardown_trace("audio");
        audio.close();
        teardown_trace("gamepad");
        if(controller) SDL_CloseGamepad(controller);
        teardown_trace("texture");
        if(texture) SDL_DestroyTexture(texture);
        teardown_trace("renderer");
        if(renderer) SDL_DestroyRenderer(renderer);
        teardown_trace("window");
        if(window) SDL_DestroyWindow(window);
        teardown_trace("SDL_Quit");
        SDL_Quit();
        teardown_trace("SDL complete; C++ members next");
    }
    static int pixel(float p,int extent) { return std::clamp(static_cast<int>(p),0,extent-1); }
    void gamepad_update() {
        if(controller&&!SDL_GamepadConnected(controller)) { SDL_CloseGamepad(controller);controller=nullptr; }
        if(!controller) {
            int count=0;auto ids=SDL_GetGamepads(&count);
            if(ids&&count>0) controller=SDL_OpenGamepad(ids[0]);
            SDL_free(ids);
        }
        gamepad.present=controller!=nullptr;
        if(!controller) return;
        auto& s=gamepad.state;
        s={};
        const std::pair<SDL_GamepadButton,uint32_t> buttons[]={
            {SDL_GAMEPAD_BUTTON_SOUTH,Gamepad::A},{SDL_GAMEPAD_BUTTON_EAST,Gamepad::B},
            {SDL_GAMEPAD_BUTTON_WEST,Gamepad::X},{SDL_GAMEPAD_BUTTON_NORTH,Gamepad::Y},
            {SDL_GAMEPAD_BUTTON_DPAD_UP,Gamepad::Up},{SDL_GAMEPAD_BUTTON_DPAD_DOWN,Gamepad::Down},
            {SDL_GAMEPAD_BUTTON_DPAD_LEFT,Gamepad::Left},{SDL_GAMEPAD_BUTTON_DPAD_RIGHT,Gamepad::Right},
            {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,Gamepad::L1},{SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,Gamepad::R1},
            {SDL_GAMEPAD_BUTTON_START,Gamepad::Start},{SDL_GAMEPAD_BUTTON_BACK,Gamepad::Select},
            {SDL_GAMEPAD_BUTTON_LEFT_STICK,Gamepad::L3},{SDL_GAMEPAD_BUTTON_RIGHT_STICK,Gamepad::R3}};
        for(auto b:buttons) if(SDL_GetGamepadButton(controller,b.first)) s.buttons|=b.second;
        auto axis=[&](SDL_GamepadAxis a){return std::clamp(int(SDL_GetGamepadAxis(controller,a)),-32767,32767);};
        s.left_x=axis(SDL_GAMEPAD_AXIS_LEFTX);s.left_y=-axis(SDL_GAMEPAD_AXIS_LEFTY);
        s.right_x=axis(SDL_GAMEPAD_AXIS_RIGHTX);s.right_y=-axis(SDL_GAMEPAD_AXIS_RIGHTY);
        s.left_trigger=std::max(0,axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER))*65535u/32767;
        s.right_trigger=std::max(0,axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER))*65535u/32767;
    }
    void console_update() {
        uint8_t bytes[256];
#ifdef _WIN32
        if(stdin_open && console.input.free() && _kbhit()) {
            int ch=_getch();
            if(ch==0 || ch==224) { (void)_getch(); }
            else {
                uint8_t c=static_cast<uint8_t>(ch=='\r'?'\n':ch);
                console.input.push(&c,1);
            }
        }
#else
        pollfd p{STDIN_FILENO,POLLIN,0};
        if(stdin_open&&console.input.free()&&::poll(&p,1,0)>0) {
            auto n=::read(STDIN_FILENO,bytes,std::min(sizeof bytes,console.input.free()));
            if(n>0) console.input.push(bytes,static_cast<size_t>(n));
            else if(n==0) stdin_open=false;
            else if(errno!=EINTR&&errno!=EAGAIN) stdin_open=false;
        }
#endif
        while(auto n=console.output.pop(bytes,sizeof bytes)) std::fwrite(bytes,1,n,stdout);
        std::fflush(stdout);
    }
public:
    Bootloader& bootloader;
    null_target::NullSystem system;
    null_target::NullMemory memory;
    null_target::NullTimer timer;
    null_target::NullRandom random;
    null_target::NullConsole console;
    Framebuffer display{W,H,display_bytes.data()};
    Contacts touch;
    HostKeyboard keyboard;
    null_target::NullMouse mouse;
    HostAudio audio;
    null_target::NullGamepad gamepad;
    ImageFilesystem filesystem;
    null_target::NullClock clock{timer};
    OfflineNetwork network;
    OfflineSocket socket;
    OfflineHttp http;
    UnavailableGPIO gpio;
    null_target::NullPower power;
    null_target::NullVectorSensor<Accelerometer> accelerometer;
    null_target::NullVectorSensor<Gyroscope> gyroscope;
    null_target::NullOrientation orientation;
    null_target::NullLight light;
    null_target::NullMicrophone microphone;
    null_target::NullCamera camera;
    UnavailableVibration vibration;

    explicit Computer(Bootloader& boot,const std::string& image="pocketos-files.rfs"):bootloader(boot),filesystem(image) {
        power.present=accelerometer.present=gyroscope.present=orientation.present=light.present=false;
        mouse.present=false;gamepad.present=false;
        if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) { cleanup();throw std::runtime_error(SDL_GetError()); }
        window=SDL_CreateWindow("RAITH",W,H,SDL_WINDOW_RESIZABLE);
        renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
        texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,W,H):nullptr;
        if(!texture) { std::string error=SDL_GetError();cleanup();throw std::runtime_error(error); }
        if(!SDL_SetRenderLogicalPresentation(renderer,W,H,SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
            std::string error=SDL_GetError();cleanup();throw std::runtime_error(error);
        }
        SDL_SetRenderVSync(renderer,1);
        initialized=true;
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)) audio.open();
        anchor=SDL_GetTicksNS();
        const auto now=std::time(nullptr);
        std::tm utc{};
#ifdef _WIN32
        const bool utc_ok=gmtime_s(&utc,&now)==0;
#else
        const bool utc_ok=gmtime_r(&now,&utc)!=nullptr;
#endif
        if(utc_ok) clock.set({{static_cast<uint16_t>(utc.tm_year+1900),static_cast<uint8_t>(utc.tm_mon+1),static_cast<uint8_t>(utc.tm_mday)},
                                           {static_cast<uint8_t>(utc.tm_hour),static_cast<uint8_t>(utc.tm_min),static_cast<uint8_t>(utc.tm_sec)}});
    }
    ~Computer() { if(initialized) cleanup(); }
    Computer(const Computer&)=delete;
    Computer& operator=(const Computer&)=delete;
    void sync_time() {
        auto now=SDL_GetTicksNS();auto us=(now-anchor)/1000;
        timer.advance(us);anchor+=us*1000;
    }
    void delay(uint32_t ms) { SDL_Delay(ms);sync_time(); }
    bool fullscreen() const { return (SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0; }
    bool toggle_fullscreen() { return SDL_SetWindowFullscreen(window,!fullscreen()); }
    bool poll() {
        sync_time();
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            // SDL converts mouse and normalized touch events to logical coordinates.
            if(e.type==SDL_EVENT_MOUSE_MOTION||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP||
               e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION||e.type==SDL_EVENT_FINGER_UP)
                SDL_ConvertEventToRenderCoordinates(renderer,&e);
            if(e.type==SDL_EVENT_QUIT||e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) running=false;
            if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST) { keyboard.release();touch.reset();fingers.clear();mouse.state.buttons=0; }
            if(e.type==SDL_EVENT_KEY_DOWN||e.type==SDL_EVENT_KEY_UP) {
                if(e.key.scancode==SDL_SCANCODE_F10) {
                    if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat) {
                        if(!toggle_fullscreen())
                            std::fprintf(stderr,"RAITH fullscreen: %s\n",SDL_GetError());
                    }
                    continue;
                }
                keyboard.inject(static_cast<uint16_t>(e.key.scancode),e.type==SDL_EVENT_KEY_DOWN);
            }
            if(e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which!=SDL_TOUCH_MOUSEID) {
                mouse.present=true;mouse.state.x=pixel(e.motion.x,W);mouse.state.y=pixel(e.motion.y,H);
                if(mouse.state.buttons&Mouse::Left) touch.update(0,mouse.state.x,mouse.state.y,true);
            }
            if((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which!=SDL_TOUCH_MOUSEID) {
                mouse.present=true;mouse.state.x=pixel(e.button.x,W);mouse.state.y=pixel(e.button.y,H);
                bool down=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN;
                uint8_t mask=e.button.button==SDL_BUTTON_LEFT?Mouse::Left:e.button.button==SDL_BUTTON_RIGHT?Mouse::Right:e.button.button==SDL_BUTTON_MIDDLE?Mouse::Middle:0;
                if(down) mouse.state.buttons|=mask;else mouse.state.buttons&=static_cast<uint8_t>(~mask);
                if(mask==Mouse::Left) touch.update(0,mouse.state.x,mouse.state.y,down);
            }
            if(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION||e.type==SDL_EVENT_FINGER_UP) {
                auto key=std::make_pair(e.tfinger.touchID,e.tfinger.fingerID);
                auto it=fingers.find(key);
                if(e.type==SDL_EVENT_FINGER_DOWN&&it==fingers.end()&&fingers.size()<9)
                    it=fingers.emplace(key,next_finger++).first;
                if(it!=fingers.end()) {
                    touch.update(it->second,pixel(e.tfinger.x,W),pixel(e.tfinger.y,H),e.type!=SDL_EVENT_FINGER_UP);
                    if(e.type==SDL_EVENT_FINGER_UP) fingers.erase(it);
                }
            }
        }
        gamepad_update();console_update();
        return running&&system.request==null_target::NullSystem::Request::None;
    }
    bool present() {
        const auto* p=static_cast<const uint8_t*>(display.pixels());
        int left=W,top=H,right=0,bottom=0;
        // The native buffer is also the shadow of the last successful upload.
        // Discover damage even when callers write directly through Display.
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
            const size_t i=size_t(y)*W+x;
            const uint16_t value=(uint16_t(p[2*i])<<8)|p[2*i+1];
            if(native[i]==value && texture_valid) continue;
            native[i]=value;
            left=std::min(left,x); top=std::min(top,y);
            right=std::max(right,x+1); bottom=std::max(bottom,y+1);
        }
        if(right>left && bottom>top) {
            const SDL_Rect damage{left,top,right-left,bottom-top};
            if(!SDL_UpdateTexture(texture,&damage,native.data()+size_t(top)*W+left,W*2)){
                texture_valid=false;
                return false;
            }
            texture_valid=true;
        }
        return SDL_RenderClear(renderer)&&SDL_RenderTexture(renderer,texture,nullptr,nullptr)&&SDL_RenderPresent(renderer);
    }
};
}
