#pragma once
#include "Filesystem.h"
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <climits>
#include <new>

namespace raith {

// Read-only view of a trusted mounted volume (e.g. embedded FAT VFS).
// No directory traversal, writes, formatting or whole-volume copies.
// One active stream per instance; serialized calls; owner outlives handles.
// Mount root and media must remain valid while a stream is open. This is
// not a sandbox for host symlinks or concurrent external media mutation.
class MountedReadOnlyFilesystem final : public Filesystem {
    class Stream final : public File {
        MountedReadOnlyFilesystem& owner_;
        std::FILE* fp_;
        uint32_t bytes_;
        uint32_t cursor_=0;
    public:
        Stream(MountedReadOnlyFilesystem& owner,std::FILE* fp,uint32_t bytes)
            :owner_(owner),fp_(fp),bytes_(bytes){}
        ~Stream() override { close(); }
        Result read(void* data,uint32_t capacity,uint32_t& n) override {
            n=0;
            if(!fp_||(!data&&capacity))return Result::InvalidArgument;
            if(!capacity)return Result::Ok;
            const auto remain=bytes_-cursor_;
            if(capacity>remain)capacity=remain;
            if(!capacity)return Result::Ok;
            n=static_cast<uint32_t>(std::fread(data,1,capacity,fp_));
            cursor_+=n;
            return std::ferror(fp_)||n!=capacity?Result::IoError:Result::Ok;
        }
        Result write(const void* data,uint32_t size,uint32_t& n) override {
            n=0;
            if(!fp_||(!data&&size))return Result::InvalidArgument;
            return size?Result::AccessDenied:Result::Ok;
        }
        Result seek(uint32_t offset) override {
            if(!fp_||offset>bytes_)
                return Result::InvalidArgument;
            if(std::fseek(fp_,static_cast<long>(offset),SEEK_SET)!=0)return Result::IoError;
            cursor_=offset;
            return Result::Ok;
        }
        Result tell(uint32_t& n) const override {
            if(!fp_)return Result::InvalidArgument;
            n=cursor_;return Result::Ok;
        }
        Result size(uint32_t& n) const override {
            if(!fp_)return Result::InvalidArgument;
            n=bytes_;return Result::Ok;
        }
        Result flush() override {return fp_?Result::Ok:Result::InvalidArgument;}
        Result close() override {
            // Read-only: there are no pending writes to flush. fclose consumes
            // the C handle even on error, so release the lease exactly once.
            if(fp_){std::fclose(fp_);fp_=nullptr;owner_.busy_=false;}
            return Result::Ok;
        }
    };
    const char* root_;
    bool busy_=false;

    bool resolve(const char* path,char (&out)[512]) const {
        if(!root_||!*root_||!path||!*path)return false;
        const size_t base=std::strlen(root_);
        if(base>=sizeof(out)-2)return false;
        std::memcpy(out,root_,base);
        size_t pos=base;
        if(out[pos-1]!='/')out[pos++]='/';
        size_t len=0;
        for(size_t i=0;;++i) {
            const char c=path[i];
            if(!c||c=='/') {
                if(!len||out[pos-1]=='.')return false;
                if(!c){out[pos]=0;return true;}
                len=0;
            } else {
                if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
                     (c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;
                ++len;
            }
            if(i>=255||pos>=sizeof(out)-1)return false;
            out[pos++]=c;
        }
    }
    Result inspect(const char* path,std::FILE*& fp,uint32_t& bytes) const {
        fp=nullptr;bytes=0;
        char full[512];
        if(!resolve(path,full))return Result::InvalidArgument;
        fp=std::fopen(full,"rb");
        if(!fp)return errno==ENOENT?Result::NotFound:Result::IoError;
        if(std::fseek(fp,0,SEEK_END)==0) {
            const auto end=std::ftell(fp);
            if(end>=0 && static_cast<unsigned long>(end)<=UINT32_MAX &&
               std::fseek(fp,0,SEEK_SET)==0) {
                bytes=static_cast<uint32_t>(end);return Result::Ok;
            }
        }
        std::fclose(fp);fp=nullptr;return Result::IoError;
    }
public:
    explicit MountedReadOnlyFilesystem(const char* root):root_(root){}
    MountedReadOnlyFilesystem(const MountedReadOnlyFilesystem&)=delete;
    MountedReadOnlyFilesystem& operator=(const MountedReadOnlyFilesystem&)=delete;
    Result open(const char* path,File::Mode mode,File*& file) override {
        file=nullptr;
        if(mode!=File::Mode::Read) {
            if(mode==File::Mode::ReadWrite||mode==File::Mode::CreateNew||mode==File::Mode::Truncate)
                return Result::AccessDenied;
            return Result::InvalidArgument;
        }
        if(busy_)return Result::AccessDenied;
        std::FILE* fp=nullptr;uint32_t bytes=0;
        const auto result=inspect(path,fp,bytes);
        if(result!=Result::Ok)return result;
        file=new(std::nothrow) Stream(*this,fp,bytes);
        if(!file){std::fclose(fp);return Result::NoSpace;}
        busy_=true;
        return Result::Ok;
    }
    Result get_size(const char* p,uint32_t& n) const override {
        n=0;
        if(busy_)return Result::AccessDenied;
        std::FILE* fp=nullptr;
        auto r=inspect(p,fp,n);
        if(fp)std::fclose(fp);
        return r;
    }
    Result read(const char* p,void* data,uint32_t capacity,uint32_t& n) override {
        n=0;
        if(!data&&capacity)return Result::InvalidArgument;
        File* f=nullptr;
        auto r=open(p,File::Mode::Read,f);
        if(r!=Result::Ok)return r;
        r=f->size(n);
        if(r==Result::Ok) {
            if(capacity<n)r=Result::BufferTooSmall;
            else {const auto requested=n;r=f->read(data,requested,n);}
        }
        f->close();delete f;
        return r;
    }
    Result create(const char*,const void*,uint32_t) override {return Result::AccessDenied;}
    Result update(const char*,const void*,uint32_t) override {return Result::AccessDenied;}
    Result remove(const char*) override {return Result::AccessDenied;}
    Result rename(const char*,const char*) override {return Result::AccessDenied;}
    Result list(const char*,ListCallback,void*) const override {return Result::NotSupported;}
};
}
