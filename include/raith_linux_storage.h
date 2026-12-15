#pragma once
#include "raith_null_io.h"
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <filesystem>

namespace raith::linux_target {

// One bounded guest filesystem image. Guest paths never reach POSIX path APIs.
// Write a complete replacement in the same directory before publishing it.
class ImageFilesystem final : public Filesystem
{
    null_target::NullFilesystem contents;
    std::string path;
#if __has_include("File.h")
    detail::PathLeases leases;
#endif

    static void collect(const null_target::NullFilesystem& fs, const std::string& dir,
                        std::vector<std::string>& names)
    {
        std::vector<std::pair<std::string,bool>> children;
        auto cb=[](const char* name,bool directory,void* context) {
            static_cast<std::vector<std::pair<std::string,bool>>*>(context)->emplace_back(name,directory);
            return true;
        };
        if(fs.list(dir.c_str(),cb,&children)!=Result::Ok) throw std::runtime_error("storage enumeration");
        for(const auto& child:children) {
            auto name=dir.empty()?child.first:dir+"/"+child.first;
            if(child.second) collect(fs,name,names); else names.push_back(name);
        }
    }

    static void append_u32(std::vector<uint8_t>& out,uint32_t n)
    {
        for(unsigned i=0;i<4;++i) out.push_back(static_cast<uint8_t>(n>>(8*i)));
    }

    static uint32_t read_u32(std::istream& in)
    {
        uint32_t n=0;
        for(unsigned i=0;i<4;++i) {
            int b=in.get();
            if(b==EOF) throw std::runtime_error("truncated storage image");
            n|=uint32_t(b)<<(8*i);
        }
        return n;
    }

    bool publish(null_target::NullFilesystem& next)
    {
        std::vector<std::string> names;
        collect(next,"",names);
        std::vector<uint8_t> bytes{'R','F','S','1'};
        append_u32(bytes,static_cast<uint32_t>(names.size()));
        for(const auto& name:names) {
            uint32_t size=0;
            if(next.get_size(name.c_str(),size)!=Result::Ok) return false;
            append_u32(bytes,static_cast<uint32_t>(name.size()));
            append_u32(bytes,size);
            bytes.insert(bytes.end(),name.begin(),name.end());
            auto offset=bytes.size();
            bytes.resize(offset+size);
            if(next.read(name.c_str(),bytes.data()+offset,size,size)!=Result::Ok) return false;
        }
#ifdef _WIN32
        const auto temp=path+".tmp";
        HANDLE file=CreateFileA(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE) return false;
        size_t offset=0;
        bool ok=true;
        while(offset<bytes.size()) {
            DWORD written=0;
            DWORD count=static_cast<DWORD>(std::min<size_t>(bytes.size()-offset,65536));
            if(!WriteFile(file,bytes.data()+offset,count,&written,nullptr)||!written) {ok=false;break;}
            offset+=written;
        }
        if(ok&&!FlushFileBuffers(file)) ok=false;
        if(!CloseHandle(file)) ok=false;
        if(ok&&!MoveFileExA(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) ok=false;
        if(!ok) DeleteFileA(temp.c_str());
        return ok;
#else
        std::string temp=path+".tmp.XXXXXX";
        std::vector<char> filename(temp.begin(),temp.end());
        filename.push_back(0);
        const int fd=mkstemp(filename.data());
        if(fd<0) return false;
        size_t offset=0;
        bool ok=true;
        while(offset<bytes.size()) {
            auto n=::write(fd,bytes.data()+offset,bytes.size()-offset);
            if(n<0&&errno==EINTR) continue;
            if(n<=0) { ok=false; break; }
            offset+=static_cast<size_t>(n);
        }
        if(ok&&::fsync(fd)!=0) ok=false;
        if(::close(fd)!=0) ok=false;
        if(ok&&::rename(filename.data(),path.c_str())!=0) ok=false;
        if(!ok) ::unlink(filename.data());
        return ok;
#endif
    }

    template<class Change> Result mutate(Change change)
    {
        auto next=contents;
        auto result=change(next);
        if(result!=Result::Ok) return result;
        if(!publish(next)) return Result::IoError;
        contents=std::move(next);
        return Result::Ok;
    }

public:
    explicit ImageFilesystem(std::string image):path(std::move(image))
    {
        std::error_code ec;
        const bool exists=std::filesystem::exists(path,ec);
        if(ec) throw std::runtime_error("cannot access storage image");
        if(!exists) return;
        std::ifstream in(path,std::ios::binary);
        char magic[4]{};
        if(!in.read(magic,4)||std::memcmp(magic,"RFS1",4)) throw std::runtime_error("invalid storage image");
        auto count=read_u32(in);
        if(count>128) throw std::runtime_error("too many files");
        for(uint32_t i=0;i<count;++i) {
            auto len=read_u32(in),size=read_u32(in);
            if(!len||len>255||size>contents.free_bytes()) throw std::runtime_error("invalid storage record");
            std::string name(len,'\0');
            std::vector<uint8_t> data(size);
            if(!in.read(name.data(),len)||name.find('\0')!=std::string::npos||
               (size&&!in.read(reinterpret_cast<char*>(data.data()),size))||
               contents.create(name.c_str(),data.data(),size)!=Result::Ok)
                throw std::runtime_error("invalid storage record");
        }
        if(in.get()!=EOF||in.bad()) throw std::runtime_error("trailing storage data");
    }

    uint32_t free_bytes() const { return contents.free_bytes(); }
#if __has_include("File.h")
    Result acquire_path(const char* p,File::Mode mode) {
        uint32_t size=0;
        auto r=contents.get_size(p,size);
        if(r!=Result::Ok && r!=Result::NotFound)return r;
        if(!leases.acquire(p))return Result::AccessDenied;
        try {
            if(mode==File::Mode::CreateNew)
                r=mutate([&](auto& fs){return fs.create(p,nullptr,0);});
            else if(mode==File::Mode::Truncate) {
                if(r==Result::Ok)r=mutate([&](auto& fs){return fs.update(p,nullptr,0);});
                else if(r==Result::NotFound)r=mutate([&](auto& fs){return fs.create(p,nullptr,0);});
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
        return contents.read_at(p,offset,d,cap,n);
    }
    Result write_at(const char* p,uint32_t offset,const void* d,uint32_t count,uint32_t& n) {
        n=0;
        uint32_t accepted=0;
        try {
            auto r=mutate([&](auto& fs){return fs.write_at(p,offset,d,count,accepted);});
            if(r==Result::Ok)n=accepted;
            return r;
        } catch(const std::bad_alloc&) { return Result::NoSpace; }
          catch(const std::exception&) { return Result::IoError; }
    }
#endif
    Result create(const char* p,const void* d,uint32_t n) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        return mutate([&](auto& fs){return fs.create(p,d,n);}); }
    Result update(const char* p,const void* d,uint32_t n) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        return mutate([&](auto& fs){return fs.update(p,d,n);}); }
    Result remove(const char* p) override {
#if __has_include("File.h")
        if(leases.busy(p))return Result::AccessDenied;
#endif
        return mutate([&](auto& fs){return fs.remove(p);}); }
    Result rename(const char* p,const char* q) override {
#if __has_include("File.h")
        if(leases.busy(p)||leases.busy(q))return Result::AccessDenied;
#endif
        return mutate([&](auto& fs){return fs.rename(p,q);}); }
    Result read(const char* p,void* d,uint32_t c,uint32_t& n) override
        { return contents.read(p,d,c,n); }
    Result get_size(const char* p,uint32_t& n) const override
        { return contents.get_size(p,n); }
    Result list(const char* p,ListCallback cb,void* ctx) const override
        { return contents.list(p,cb,ctx); }
};
}
