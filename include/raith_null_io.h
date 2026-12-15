#pragma once
#include "raith_null_base.h"
#include "Filesystem.h"
#if __has_include("File.h")
#include "raith_file.h"
#endif
#include "Clock.h"
#include "Network.h"
#include "Socket.h"
#include "Http.h"
#include <map>
#include <deque>
#include <string>
#include <vector>

namespace raith {
namespace null_target {

class NullFilesystem final : public Filesystem
{
    std::map<std::string,std::vector<uint8_t>> files;
    uint32_t used=0;
#if __has_include("File.h")
    detail::PathLeases leases;
#endif
    static constexpr uint32_t LIMIT=1024*1024;
    static bool valid(const char* p) {
        if(!p||!*p||*p=='/'||std::strlen(p)>255)return false;
        std::string s(p);
        if(s.find('\\')!=std::string::npos)return false;
        size_t begin=0;
        for(;;){
            size_t end=s.find('/',begin);
            auto part=s.substr(begin,end-begin);
            if(part.empty()||part=="."||part=="..")return false;
            if(end==std::string::npos)return true;
            begin=end+1;
        }
    }
    bool directory(const std::string& p) const {
        if(p.empty())return true;
        auto it=files.lower_bound(p+"/");
        return it!=files.end()&&it->first.compare(0,p.size()+1,p+"/")==0;
    }
    bool parent_file(const std::string& p) const {
        for(size_t i=p.find('/');i!=std::string::npos;i=p.find('/',i+1))
            if(files.count(p.substr(0,i)))return true;
        return false;
    }
    Result put(const char* p,const void* d,uint32_t n,bool replace) {
        if(!valid(p)||(!d&&n))return Result::InvalidArgument;
        auto it=files.find(p);
        if(replace&&it==files.end())return Result::NotFound;
        if(!replace&&(it!=files.end()||directory(p)))return Result::AlreadyExists;
        if(parent_file(p))return Result::InvalidArgument;
        uint32_t old=it==files.end()?0:it->second.size();
        if(n>LIMIT-used+old||(!replace&&files.size()>=128))return Result::NoSpace;
        std::vector<uint8_t> v(n);
        if(n)std::memcpy(v.data(),d,n);
        files[p]=std::move(v);
        used=used-old+n;
        return Result::Ok;
    }
public:
    uint32_t free_bytes() const { return LIMIT-used; }
#if __has_include("File.h")
    Result acquire_path(const char* p,File::Mode mode) {
        if(!valid(p))return Result::InvalidArgument;
        if(!leases.acquire(p))return Result::AccessDenied;
        try {
            uint32_t size=0;
            auto r=get_size(p,size);
            if(mode==File::Mode::CreateNew)r=put(p,nullptr,0,false);
            else if(mode==File::Mode::Truncate) {
                if(r==Result::Ok)r=put(p,nullptr,0,true);
                else if(r==Result::NotFound)r=put(p,nullptr,0,false);
            }
            if(r!=Result::Ok)leases.release(p);
            return r;
        } catch(...) { leases.release(p); throw; }
    }
    void release_path(const std::string& p) { leases.release(p); }
    Result open(const char* p, File::Mode mode, File*& out) override {
        return detail::open_range(*this,p,mode,out);
    }
    Result read_at(const char* p,uint32_t offset,void* d,uint32_t cap,uint32_t& n) {
        n=0;
        if(!valid(p)||(!d&&cap))return Result::InvalidArgument;
        auto it=files.find(p);
        if(it==files.end())return Result::NotFound;
        if(offset>it->second.size())return Result::InvalidArgument;
        n=std::min<uint32_t>(cap,static_cast<uint32_t>(it->second.size())-offset);
        if(n)std::memcpy(d,it->second.data()+offset,n);
        return Result::Ok;
    }
    Result write_at(const char* p,uint32_t offset,const void* d,uint32_t count,uint32_t& n) {
        n=0;
        if(!valid(p)||(!d&&count))return Result::InvalidArgument;
        auto it=files.find(p);
        if(it==files.end())return Result::NotFound;
        auto& bytes=it->second;
        const auto old=static_cast<uint32_t>(bytes.size());
        if(offset>old)return Result::InvalidArgument;
        if(count>LIMIT-used+old-offset)return Result::NoSpace;
        const auto end=offset+count;
        if(end>old) {
            try { bytes.resize(end); }
            catch(const std::bad_alloc&) { return Result::NoSpace; }
            used+=end-old;
        }
        if(count)std::memcpy(bytes.data()+offset,d,count);
        n=count;
        return Result::Ok;
    }
#endif
    Result create(const char* p,const void* d,uint32_t n) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        return put(p,d,n,false);
    }
    Result update(const char* p,const void* d,uint32_t n) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        return put(p,d,n,true);
    }
    Result read(const char* p,void* d,uint32_t cap,uint32_t& n) override {
        if(!valid(p)||(!d&&cap))return Result::InvalidArgument;
        auto it=files.find(p);
        if(it==files.end())return Result::NotFound;
        n=it->second.size();
        if(cap<n)return Result::BufferTooSmall;
        if(n)std::memcpy(d,it->second.data(),n);
        return Result::Ok;
    }
    Result remove(const char* p) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        if(!valid(p))return Result::InvalidArgument;
        auto it=files.find(p);
        if(it==files.end())return Result::NotFound;
        used-=it->second.size();
        files.erase(it);
        return Result::Ok;
    }
    Result get_size(const char* p,uint32_t& n) const override {
        if(!valid(p))return Result::InvalidArgument;
        auto it=files.find(p);
        if(it==files.end())return Result::NotFound;
        n=it->second.size();
        return Result::Ok;
    }
    Result rename(const char* from,const char* to) override {
#if __has_include("File.h")
        if(leases.busy(from)||leases.busy(to))return Result::AccessDenied;
#endif
        if(!valid(from)||!valid(to)||parent_file(to))return Result::InvalidArgument;
        auto it=files.find(from);
        if(it==files.end())return Result::NotFound;
        if(files.count(to)||directory(to))return Result::AlreadyExists;
        files.emplace(to,std::move(it->second));
        files.erase(it);
        return Result::Ok;
    }
    Result list(const char* p,ListCallback cb,void* ctx) const override {
        if(!p||!cb||(*p&&!valid(p)))return Result::InvalidArgument;
        if(!directory(p))return Result::NotFound;
        std::string prefix=*p?std::string(p)+"/":"";
        std::map<std::string,bool> children;
        for(const auto& f:files)if(f.first.compare(0,prefix.size(),prefix)==0){
            auto child=f.first.substr(prefix.size());
            auto slash=child.find('/');
            children[child.substr(0,slash)]=slash!=std::string::npos;
        }
        for(const auto& c:children)if(!cb(c.first.c_str(),c.second,ctx))break;
        return Result::Ok;
    }
};

class NullClock final : public Clock
{
    const Timer& timer;
    int64_t base=0;
    uint64_t anchor=0;
    static bool leap(unsigned y){return y%4==0&&(y%100!=0||y%400==0);}
    static unsigned days(unsigned y,unsigned m){
        constexpr unsigned table[]={31,28,31,30,31,30,31,31,30,31,30,31};
        return table[m-1]+(m==2&&leap(y));
    }
public:
    explicit NullClock(const Timer& t):timer(t){}
    int64_t now() const override {
        return base+static_cast<int64_t>((timer.micros()-anchor)/1000000);
    }
    bool set(const DateTime& d) override {
        if(d.date.year<1970||d.date.month<1||d.date.month>12||d.date.day<1||
           d.date.day>days(d.date.year,d.date.month)||d.time.hour>=24||
           d.time.minute>=60||d.time.second>=60)return false;
        int64_t day=0;
        for(unsigned y=1970;y<d.date.year;++y)day+=365+leap(y);
        for(unsigned m=1;m<d.date.month;++m)day+=days(d.date.year,m);
        base=(day+d.date.day-1)*86400+d.time.hour*3600+d.time.minute*60+d.time.second;
        anchor=timer.micros();
        return true;
    }
    bool get(DateTime& d) const override {
        int64_t seconds=now(),day=seconds/86400;
        unsigned y=1970,m=1;
        while(day>=365+leap(y)){day-=365+leap(y);if(++y>65535)return false;}
        while(day>=days(y,m)){day-=days(y,m);++m;}
        seconds%=86400;
        d={{static_cast<uint16_t>(y),static_cast<uint8_t>(m),static_cast<uint8_t>(day+1)},
           {static_cast<uint8_t>(seconds/3600),static_cast<uint8_t>(seconds/60%60),static_cast<uint8_t>(seconds%60)}};
        return true;
    }
    bool get_time(Time& t) const override {DateTime d;if(!get(d))return false;t=d.time;return true;}
    bool get_date(Date& t) const override {DateTime d;if(!get(d))return false;t=d.date;return true;}
    bool set_time(const Time& t) override {DateTime d;if(!get(d))return false;d.time=t;return set(d);}
    bool set_date(const Date& t) override {DateTime d;if(!get(d))return false;d.date=t;return set(d);}
};

class NullNetwork final : public Network
{
    bool online=false;
public:
    bool is_connected() const override {return online;}
    bool connect(const char* ssid,const char* password) override {
        if(!ssid||!password||std::strcmp(ssid,"RAITH-NULL"))return false;
        online=true;
        return true;
    }
    void disconnect() override {online=false;}
    bool get_ip_address(char* p,uint32_t n) const override {
        constexpr char ip[]="127.0.0.1";
        if(!online||!p||n<sizeof ip)return false;
        std::memcpy(p,ip,sizeof ip);
        return true;
    }
};

class NullSocket final : public Socket
{
    struct Connection {
        Protocol protocol;
        bool connected=false;
        std::deque<std::vector<uint8_t>> pending;
        size_t bytes=0;
        explicit Connection(Protocol p):protocol(p){}
    };
    const Network& network;
    std::map<Handle,Connection> connections;
    Handle next=1;
public:
    explicit NullSocket(const Network& n):network(n){}
    Handle open(Protocol p) override {
        if(connections.size()>=16||!next||(p!=Protocol::TCP&&p!=Protocol::UDP))return INVALID;
        const Handle h=next++;
        connections.emplace(h,Connection(p));
        return h;
    }
    Result connect(Handle h,const char* address,uint16_t port) override {
        auto i=connections.find(h);
        if(i==connections.end()||!network.is_connected()||!address||port!=7||
           (std::strcmp(address,"127.0.0.1")&&std::strcmp(address,"::1")))return Result::Error;
        i->second.connected=true;
        return Result::Ok;
    }
    Result write(Handle h,const void* data,uint32_t n,uint32_t& transferred) override {
        transferred=0;
        auto i=connections.find(h);
        if(i==connections.end()||(!data&&n))return Result::Error;
        auto& c=i->second;
        if(!c.connected||!network.is_connected())return Result::Closed;
        if(c.protocol==Protocol::UDP&&n>4096)return Result::Error;
        if(c.pending.size()>=64||(c.protocol==Protocol::UDP&&n>4096-c.bytes))return Result::WouldBlock;
        n=std::min<uint32_t>(n,4096-c.bytes);
        if(!n&&c.protocol==Protocol::TCP)return Result::WouldBlock;
        std::vector<uint8_t> v(n);
        if(n)std::memcpy(v.data(),data,n);
        c.pending.push_back(std::move(v));
        c.bytes+=n;
        transferred=n;
        return Result::Ok;
    }
    Result read(Handle h,void* data,uint32_t cap,uint32_t& transferred) override {
        transferred=0;
        auto i=connections.find(h);
        if(i==connections.end()||(!data&&cap))return Result::Error;
        auto& c=i->second;
        if(!c.connected||!network.is_connected())return Result::Closed;
        if(c.pending.empty())return Result::WouldBlock;
        auto& v=c.pending.front();
        if(c.protocol==Protocol::UDP&&v.size()>cap){
            c.bytes-=v.size();c.pending.pop_front();return Result::Error;
        }
        size_t n=std::min<size_t>(cap,v.size());
        if(n)std::memcpy(data,v.data(),n);
        transferred=n;
        c.bytes-=n;
        if(n==v.size())c.pending.pop_front();else v.erase(v.begin(),v.begin()+n);
        return Result::Ok;
    }
    void close(Handle h) override {connections.erase(h);}
};

class NullHttp final : public Http
{
    struct Response {uint16_t status;std::string body;uint32_t latency;};
    const Network& network;
    std::map<std::string,Response> fixtures;
public:
    explicit NullHttp(const Network& n):network(n){}
    bool fixture(const std::string& url,uint16_t status,const std::string& body,uint32_t latency=0) {
        if(url.size()>255||body.size()>65536||status<100||status>599||
           (!fixtures.count(url)&&fixtures.size()>=16))return false;
        fixtures.insert_or_assign(url,Response{status,body,latency});
        return true;
    }
    bool get(const char* url,void* data,uint32_t cap,uint32_t& size,uint16_t& status,uint32_t timeout) override {
        if(!network.is_connected()||!url||(!data&&cap))return false;
        auto i=fixtures.find(url);
        if(i==fixtures.end()||i->second.latency>timeout||i->second.body.size()>cap)return false;
        const auto& r=i->second;
        if(!r.body.empty())std::memcpy(data,r.body.data(),r.body.size());
        size=r.body.size();
        status=r.status;
        return true;
    }
};
}
}
