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
    // Exercise the long-lived hosted computer without PocketOS or its adapter.
    // Preserve RGB565 presentation, PCM backpressure and actual device teardown.
    for(unsigned session=0;session<2;++session) {
        raith::linux_target::Computer machine(boot,argv[2]);
        assert(machine.audio.ready());
        std::array<int16_t,8192> samples{};
        for(size_t i=0;i<samples.size();++i)
            samples[i]=static_cast<int16_t>(int(i%200)-100);
        uint64_t frames=0;
        // SDL 3.2.0 could corrupt memory converting S16 at non-unity gain.
        machine.audio.set_volume(70);
        for(unsigned i=0;i<841;++i) {
            assert(machine.poll());
            machine.display.clear(i&1?0xf800:0x001f);
            machine.display.set_pixel(10,10,0x07e0);
            assert(machine.present());
            if(i%120==0) machine.audio.set_volume((i/120)%2 ? 35 : 70);
            if(i<180 || (i%10)==0)
                frames+=machine.audio.write(samples.data(),std::min(1024u,machine.audio.available()));
            machine.delay(20);
        }
        assert(frames>10000);
        machine.system.reset();
        assert(!machine.poll());
        std::fprintf(stderr,"STRESS | session %u | 841 presents | %llu PCM frames | teardown\n",
                     session+1,static_cast<unsigned long long>(frames));
    }
    const std::string bad=std::string(argv[2])+".bad";
    { std::ofstream out(bad,std::ios::binary);out<<"RFS1"; }
    bool rejected=false;
    try { raith::linux_target::ImageFilesystem invalid(bad); }
    catch(const std::runtime_error&) { rejected=true; }
    assert(rejected);
    std::puts("RAITH Linux hosted smoke PASS | input, PCM, persistence, invalid image rejection");
}
