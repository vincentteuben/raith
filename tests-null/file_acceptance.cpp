#include "raith_linux_storage.h"
#include <cassert>
#include <cstdio>
#include <memory>

using R=File::Result;
static void check(Filesystem& fs)
{
    File* raw=nullptr;
    assert(fs.open("stream",File::Mode::CreateNew,raw)==R::Ok && raw);
    std::unique_ptr<File> f(raw);
    File* blocked=nullptr;
    assert(fs.open("stream",File::Mode::Read,blocked)==R::AccessDenied && !blocked);
    assert(fs.open("stream",File::Mode::Truncate,blocked)==R::AccessDenied && !blocked);
    assert(fs.update("stream","bad",3)==R::AccessDenied);
    assert(fs.remove("stream")==R::AccessDenied);
    assert(fs.rename("stream","moved")==R::AccessDenied);
    assert(fs.create("other","x",1)==R::Ok);
    assert(fs.rename("other","stream")==R::AccessDenied);
    assert(fs.remove("other")==R::Ok);
    uint32_t n=99;
    assert(f->write("abc",3,n)==R::Ok && n==3);
    assert(f->seek(1)==R::Ok && f->write("Z",1,n)==R::Ok && n==1);
    assert(f->seek(4)==R::InvalidArgument && f->tell(n)==R::Ok && n==2);
    assert(f->size(n)==R::Ok && n==3);
    assert(f->seek(0)==R::Ok);
    char b[4]={};
    assert(f->read(b,2,n)==R::Ok && n==2 && b[0]=='a' && b[1]=='Z');
    assert(f->read(b+2,2,n)==R::Ok && n==1 && b[2]=='c');
    assert(f->read(b,1,n)==R::Ok && n==0);
    assert(f->write("x",UINT32_MAX,n)==R::NoSpace && n==0);
    assert(f->flush()==R::Ok && f->close()==R::Ok && f->close()==R::Ok);
    assert(f->read(b,1,n)==R::InvalidArgument && n==0);
    f.reset();
    assert(fs.open("stream",File::Mode::CreateNew,raw)==R::AlreadyExists && !raw);
    assert(fs.open("missing",File::Mode::Read,raw)==R::NotFound && !raw);
    assert(fs.open("../bad",File::Mode::Read,raw)==R::InvalidArgument && !raw);
    assert(fs.open("stream",File::Mode::Read,raw)==R::Ok);
    f.reset(raw);
    assert(f->write("x",1,n)==R::AccessDenied && n==0);
    assert(f->read(b,3,n)==R::Ok && n==3 && !std::memcmp(b,"aZc",3));
    f.reset(); // destructor releases the lease even without explicit close
    assert(fs.open("stream",File::Mode::Read,raw)==R::Ok);
    f.reset(raw);
    assert(f->close()==R::Ok);
    assert(fs.open("stream",File::Mode::Read,raw)==R::Ok);
    std::unique_ptr<File> next(raw);
    f.reset(); // destruction of an already closed handle cannot release next
    assert(fs.open("stream",File::Mode::Read,blocked)==R::AccessDenied && !blocked);
    assert(next->close()==R::Ok);
}
int main(int argc,char** argv)
{
    assert(argc==2);
    raith::null_target::NullFilesystem memory;
    check(memory);
    std::remove(argv[1]);
    { raith::linux_target::ImageFilesystem disk(argv[1]); check(disk); }
    {
        raith::linux_target::ImageFilesystem disk(argv[1]);
        File* raw=nullptr;
        assert(disk.open("stream",File::Mode::ReadWrite,raw)==R::Ok);
        std::unique_ptr<File> f(raw);
        uint32_t n=0;
        char b[3]={};
        assert(f->read(b,3,n)==R::Ok && n==3 && !std::memcmp(b,"aZc",3));
        assert(f->close()==R::Ok);
        f.reset();
        assert(disk.open("stream",File::Mode::Truncate,raw)==R::Ok);
        f.reset(raw);
        assert(f->size(n)==R::Ok && n==0 && f->close()==R::Ok);
    }
    std::remove(argv[1]);
    std::puts("RAITH FILE | range, modes, EOF, capacity and persistence PASS");
}
