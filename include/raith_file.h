#pragma once
#include "Filesystem.h"
#include <new>
#include <string>

namespace raith {
namespace detail {

// Backends provide byte-range access. Writes are committed before returning.
template<class Backend>
class RangeFile final : public File
{
    Backend& backend;
    std::string path;
    uint32_t cursor = 0;
    bool writable;
    bool closed = false;
public:
    RangeFile(Backend& fs, const char* p, bool write)
        : backend(fs), path(p), writable(write) {}
    Result read(void* data, uint32_t cap, uint32_t& n) override {
        n = 0;
        if(closed || (!data && cap)) return Result::InvalidArgument;
        if(!cap) return Result::Ok;
        auto r = backend.read_at(path.c_str(), cursor, data, cap, n);
        cursor += n;
        return r;
    }
    Result write(const void* data, uint32_t size, uint32_t& n) override {
        n = 0;
        if(closed || (!data && size)) return Result::InvalidArgument;
        if(!size) return Result::Ok;
        if(!writable) return Result::AccessDenied;
        auto r = backend.write_at(path.c_str(), cursor, data, size, n);
        cursor += n;
        return r;
    }
    Result seek(uint32_t offset) override {
        uint32_t bytes = 0;
        auto r = size(bytes);
        if(r != Result::Ok) return r;
        if(offset > bytes) return Result::InvalidArgument;
        cursor = offset;
        return Result::Ok;
    }
    Result tell(uint32_t& offset) const override {
        if(closed) return Result::InvalidArgument;
        offset = cursor;
        return Result::Ok;
    }
    Result size(uint32_t& bytes) const override {
        if(closed) return Result::InvalidArgument;
        return backend.get_size(path.c_str(), bytes);
    }
    Result flush() override {
        return closed ? Result::InvalidArgument : Result::Ok;
    }
    Result close() override {
        closed = true;
        return Result::Ok;
    }
};

template<class Backend>
File::Result open_range(Backend& fs, const char* path, File::Mode mode, File*& out)
{
    using R = File::Result;
    out = nullptr;
    if(!path || !*path) return R::InvalidArgument;
    if(mode != File::Mode::Read && mode != File::Mode::ReadWrite &&
       mode != File::Mode::CreateNew && mode != File::Mode::Truncate)
        return R::InvalidArgument;
    // Allocate before any create/truncate so allocation failure cannot
    // change the filesystem.
    RangeFile<Backend>* handle = nullptr;
    try {
        handle = new RangeFile<Backend>(fs, path, mode != File::Mode::Read);
        uint32_t size = 0;
        auto r = fs.get_size(path, size);
        if(mode == File::Mode::CreateNew) r = fs.create(path, nullptr, 0);
        else if(mode == File::Mode::Truncate) {
            if(r == R::Ok) r = fs.update(path, nullptr, 0);
            else if(r == R::NotFound) r = fs.create(path, nullptr, 0);
        }
        if(r != R::Ok) { delete handle; return r; }
    } catch(const std::bad_alloc&) {
        delete handle;
        return R::NoSpace;
    }
    out = handle;
    return R::Ok;
}

}
}
