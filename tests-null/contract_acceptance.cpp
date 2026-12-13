#include "raith_null.h"
#include "target/posix/bootloader.h"
#include <cassert>
#include <cstdio>

using namespace raith::null_target;
int main(int argc,char** argv)
{
    assert(argc==2);
    PosixBootloader boot(argv[1]);
    Computer c(boot);
    assert(c.bootloader.capacity()==1048576);
    uint8_t byte=0;
    assert(c.bootloader.tx(0x13)&&!c.bootloader.tx(0)&&c.bootloader.rx(&byte)&&byte==0x13);
    assert(c.bootloader.write(0,0x37)&&c.bootloader.read(0,&byte)&&byte==0x37);
    int32_t result=-1;assert(!c.bootloader.boot(1,&result)&&result==-1);
    assert(c.system.get_version()[0]=='R'&&c.system.reset()&&c.system.request==NullSystem::Request::Reset);
    assert(c.system.shutdown()&&c.system.request==NullSystem::Request::Shutdown);
    const auto total=c.memory.get_total();
    assert(c.memory.reserve(total)&&c.memory.get_free()==0&&!c.memory.reserve(1));
    assert(c.memory.release(total)&&!c.memory.release(1));
    c.timer.advance(1234);assert(c.timer.millis()==1&&c.timer.micros()==1234);
    c.random.seed(0);auto r=c.random.get();c.random.seed(0);assert(c.random.get()==r);
    const char a[]="abc";char b[4]={};
    assert(c.console.input.push(reinterpret_cast<const uint8_t*>(a),3)==3);
    assert(c.console.available()==3&&c.console.read(b,3)==3&&!std::strcmp(a,b));
    assert(c.console.write(a,3)==3&&c.console.output.size()==3);
    std::puts("P0 PASS | six interfaces");
    assert(c.display.get_resolution_x()==800&&c.display.get_resolution_y()==480&&c.display.get_pixel_format()==Display::PixelFormat::RGB565);
    c.display.clear(0);c.display.set_pixel(1,1,0xf800);c.display.fill_span(2,1,2,0x07e0);
    c.display.fill_rect(5,5,2,2,0x001f);
    assert(c.display.get_pixel(1,1)==0xf800&&c.display.get_pixel(-1,0)==0&&c.display.get_pixel(6,6)==0x001f);
    const auto* p=static_cast<const uint8_t*>(c.display.pixels());assert(p[1602]==0xf8&&p[1603]==0);
    Touch::Contact contact{};c.touch.update(1,42,37,true);assert(c.touch.get(&contact,1)==1&&contact.x==42);
    c.touch.update(1,0,0,false);assert(c.touch.get(&contact,1)==0);
    Keyboard::Event e{};assert(c.keyboard.inject(4,true)&&c.keyboard.is_down(4)&&c.keyboard.read(e)&&e.key==4&&e.pressed);
    assert(c.keyboard.inject(4,false)&&c.keyboard.read(e)&&!e.pressed&&!c.keyboard.read(e));
    Mouse::State mouse{};c.mouse.state.x=7;assert(c.mouse.get(mouse)&&mouse.x==7);c.mouse.present=false;assert(!c.mouse.get(mouse));
    const int16_t pcm[]={1,-1,2,-2};
    assert(c.audio.available()==4096&&c.audio.write(pcm,2)==2&&c.audio.available()==4094);
    c.audio.set_volume(44);assert(c.audio.volume==44);c.audio.clear();assert(c.audio.available()==4096);
    Gamepad::State game{};c.gamepad.state.buttons=Gamepad::A;assert(c.gamepad.get(game)&&game.buttons==Gamepad::A);
    std::puts("P1 PASS | six interfaces");
    using F=Filesystem::Result;uint32_t n=0;
    assert(c.filesystem.create("a/x",a,3)==F::Ok&&c.filesystem.create("a/x",a,3)==F::AlreadyExists);
    assert(c.filesystem.get_size("a/x",n)==F::Ok&&n==3&&c.filesystem.read("a/x",b,2,n)==F::BufferTooSmall&&n==3);
    assert(c.filesystem.read("a/x",b,3,n)==F::Ok&&!std::memcmp(a,b,3));
    assert(c.filesystem.update("a/x",a,1)==F::Ok&&c.filesystem.rename("a/x","a/y")==F::Ok);
    unsigned listed=0;
    assert(c.filesystem.list("a",[](const char* name,bool dir,void* ctx){assert(!dir&&!std::strcmp(name,"y"));++*static_cast<unsigned*>(ctx);return true;},&listed)==F::Ok&&listed==1);
    assert(c.filesystem.remove("a/y")==F::Ok&&c.filesystem.create("../bad",a,3)==F::InvalidArgument);
    Clock::DateTime dt{{2024,2,29},{23,59,59}};
    assert(c.clock.set(dt));c.timer.advance(1000000);
    assert(c.clock.get(dt)&&dt.date.month==3&&dt.date.day==1&&dt.time.hour==0);
    Clock::Time time{};Clock::Date date{};
    assert(c.clock.get_time(time)&&c.clock.get_date(date)&&c.clock.now()>0);
    assert(c.clock.set_time({12,0,0})&&c.clock.set_date({2025,1,1})&&!c.clock.set_date({2025,2,29}));
    char ip[16];assert(!c.network.is_connected()&&c.network.connect("RAITH-NULL","")&&c.network.get_ip_address(ip,sizeof ip));
    auto h=c.socket.open(Socket::Protocol::TCP);using S=Socket::Result;
    assert(h&&c.socket.connect(h,ip,7)==S::Ok&&c.socket.write(h,a,3,n)==S::Ok&&n==3);
    assert(c.socket.read(h,b,2,n)==S::Ok&&n==2&&c.socket.read(h,b,2,n)==S::Ok&&n==1);
    assert(c.socket.read(h,b,2,n)==S::WouldBlock&&n==0);c.socket.close(h);
    h=c.socket.open(Socket::Protocol::UDP);assert(c.socket.connect(h,"::1",7)==S::Ok);
    assert(c.socket.write(h,a,3,n)==S::Ok&&c.socket.read(h,b,2,n)==S::Error&&n==0);
    assert(c.socket.read(h,b,3,n)==S::WouldBlock);c.socket.close(h);
    uint16_t status=0;assert(c.http.fixture("http://null/test",404,"abc",5));
    assert(!c.http.get("http://null/test",b,3,n,status,4)&&c.http.get("http://null/test",b,3,n,status,5)&&status==404&&n==3);
    c.network.disconnect();assert(!c.network.is_connected());
    std::puts("P2 PASS | five interfaces");
    bool pin=false;uint32_t mv=0;
    assert(c.gpio.set_mode(1,GPIO::Mode::Output)&&c.gpio.digital_write(1,true)&&c.gpio.digital_read(1,pin)&&pin);
    c.gpio.mv[2]=1234;assert(c.gpio.analog_read(2,mv)&&mv==1234&&!c.gpio.digital_write(32,true));
    uint8_t percent=0;assert(c.power.get_battery_percent(percent)&&percent==100&&!c.power.is_charging()&&c.power.is_external_power());
    float x=0,y=0,z=0;assert(c.accelerometer.get(x,y,z)&&z>9.8f&&c.gyroscope.get(x,y,z)&&z==0);
    Orientation::Rotation rotation{};assert(c.orientation.get(rotation)&&rotation==Orientation::Rotation::Deg0);
    assert(c.light.get(x)&&x==100);
    assert(c.microphone.samples.push(pcm,2)==2&&c.microphone.available()==2);
    int16_t mic[2];assert(c.microphone.read(mic,2)==2&&mic[1]==-1);
    std::array<uint8_t,160*120*3> image{};assert(c.camera.get_resolution_x()==160&&c.camera.get_resolution_y()==120);
    c.camera.pixels[0]=42;c.camera.ready=true;
    assert(!c.camera.capture(image.data(),1)&&c.camera.capture(image.data(),image.size())&&image[0]==42&&!c.camera.capture(image.data(),image.size()));
    assert(c.vibration.start(50,1)&&c.vibration.active_strength()==50);c.timer.advance(1000);assert(c.vibration.active_strength()==0);
    c.vibration.stop();assert(!c.vibration.start(101,1));
    std::puts("P3 PASS | nine interfaces");
    std::puts("RAITH NULL | 26/26 interfaces exercised | deterministic laboratory fixtures");
}
