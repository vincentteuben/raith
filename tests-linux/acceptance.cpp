#include "raith_linux.h"
#include "target/posix/bootloader.h"
#include <cassert>
#include <cstdio>

int main(int argc,char** argv)
{
    if(argc!=3) return 1;
    PosixBootloader boot(argv[1]);
    {
        raith::linux_target::Computer machine(boot,argv[2]);
        machine.display.set_pixel(10,10,0xf800);
        assert(machine.display.get_pixel(10,10)==0xf800);
        assert(machine.present());
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_SPACE;
        assert(SDL_PushEvent(&e));
        assert(machine.poll());
        Keyboard::Event key{};
        assert(machine.keyboard.read(key)&&key.key==44&&key.pressed);
        e={};e.type=SDL_EVENT_KEY_UP;e.key.scancode=SDL_SCANCODE_SPACE;
        assert(SDL_PushEvent(&e));
        assert(machine.poll());
        assert(machine.keyboard.read(key)&&key.key==44&&!key.pressed);
        e={};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.button=SDL_BUTTON_LEFT;e.button.x=123;e.button.y=45;
        assert(SDL_PushEvent(&e));
        assert(machine.poll());
        Touch::Contact contact{};
        assert(machine.touch.get(&contact,1)==1&&contact.x==123&&contact.y==45);
        e={};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_SPACE;
        assert(SDL_PushEvent(&e));
        e={};e.type=SDL_EVENT_WINDOW_FOCUS_LOST;
        assert(SDL_PushEvent(&e));
        assert(machine.poll());
        assert(!machine.keyboard.is_down(44)&&machine.touch.get(&contact,1)==0);
        auto before=machine.timer.micros();
        machine.delay(5);
        assert(machine.timer.micros()>before);
        const char data[]="RAITH";
        assert(machine.filesystem.create("apps/probe",data,sizeof data)==Filesystem::Result::Ok);
        assert(machine.filesystem.create("../escape",data,sizeof data)==Filesystem::Result::InvalidArgument);
        assert(machine.filesystem.create("apps/temporary",data,sizeof data)==Filesystem::Result::Ok);
        assert(machine.filesystem.rename("apps/temporary","apps/renamed")==Filesystem::Result::Ok);
        assert(machine.filesystem.remove("apps/renamed")==Filesystem::Result::Ok);
        assert(!machine.network.connect("RAITH-NULL",""));
        assert(machine.socket.open(Socket::Protocol::TCP)==Socket::INVALID);
        assert(!machine.power.present);
        // The workflow explicitly requests a dummy audio device. Absence is a failure.
        assert(machine.audio.ready());
        int16_t sample[2]{100,-100};
        assert(machine.audio.write(sample,1)==1);
        machine.audio.clear();
        machine.system.reset();
        assert(!machine.poll());
    }
    {
        raith::linux_target::Computer machine(boot,argv[2]);
        char data[8]{};
        uint32_t n=0;
        assert(machine.filesystem.read("apps/probe",data,sizeof data,n)==Filesystem::Result::Ok);
        assert(n==6&&!std::strcmp(data,"RAITH"));
        assert(machine.system.request==raith::null_target::NullSystem::Request::None);
    }
    const std::string bad=std::string(argv[2])+".bad";
    { std::ofstream out(bad,std::ios::binary);out<<"RFS1"; }
    bool rejected=false;
    try { raith::linux_target::ImageFilesystem invalid(bad); }
    catch(const std::runtime_error&) { rejected=true; }
    assert(rejected);
    std::puts("RAITH Linux hosted smoke PASS | input, PCM, persistence, invalid image rejection");
}
