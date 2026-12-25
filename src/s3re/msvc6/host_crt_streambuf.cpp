// Host versions (S3RE_HOST_CRT, installed only in host mode; the injected
// build runs the original) of the old iostream library's stream buffers:
// streambuf, filebuf and strstreambuf (MSVCIRT, statically linked into
// S3.EXE; layouts in msvc6/host_crt_iostream.h), plus the C runtime's lock
// wrappers the library uses (_mtlockinit / _mtlockterm / _mtlock /
// _mtunlock 0x61d19f..0x61d1c0, around the Win32 critical sections).
//
// Same calling conventions, return values and object bytes as the
// originals. Memory comes from the game's operator new / delete (0x61efb9 /
// 0x61e4ef, ours).
//
// The functions are members of the classes (Streambuf, Filebuf,
// Strstreambuf); the hooked ones (Host_*) call them. The members call each
// other directly, or virtually where the original does; only the lock
// wrappers and the C runtime go through their S3.EXE addresses.
//
// filebuf's file descriptors come from today's C runtime (_sopen_s, _read,
// _write, _lseek, _close of our DLL): they never leave these functions, and
// the original C runtime's file table is not set up in the host. One
// difference follows: filebuf::sync reads the descriptor's flags from the
// original's table (__pioinfo 0x7e9980): FTEXT (text mode: each '\n' left
// in the get area stands for two bytes of the file) and FEOFLAG (a Ctrl-Z
// ended the last text-mode read: one byte more). Today's C runtime tells
// the text mode (_setmode), not FEOFLAG, so the host treats it as clear:
// the position sync leaves differs by one byte only after a text-mode read
// stopped at a Ctrl-Z.

#include "msvc6/host_crt_iostream.h"

#include "game/globals.h"
#include "game/vtables.h"
#include "host/host_mode.h"
#include "msvc6/game_heap.h"

#include <windows.h>

#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>

#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
std::size_t __cdecl Crt_strlen(const char* s);
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::msvc6::old_ios {

#if S3RE_WITH_TESTS
std::vector<HostEntry>& HostEntries() {
    static std::vector<HostEntry> entries;
    return entries;
}
#endif  // S3RE_WITH_TESTS

namespace {

static_assert(sizeof(CRITICAL_SECTION) == kCriticalSectionSize);

constexpr std::int32_t kDefaultBufferSize = 0x200;  // streambuf::doallocate's and filebuf::open's buffer (x64-ok)
constexpr std::int32_t kFileMode = _S_IREAD | _S_IWRITE;  // 0x180: filebuf::open's pmode (prot is not used)

// MSVC 6 _open flags (the same values today).
constexpr int kOpenReadOnly = _O_RDONLY;
constexpr int kOpenWriteOnly = _O_WRONLY;
constexpr int kOpenReadWrite = _O_RDWR;
constexpr int kOpenAppend = _O_APPEND;
constexpr int kOpenCreate = _O_CREAT;
constexpr int kOpenTruncate = _O_TRUNC;
constexpr int kOpenExclusive = _O_EXCL;
constexpr int kOpenText = _O_TEXT;
constexpr int kOpenBinary = _O_BINARY;

// filebuf::open's share modes in prot (the values of filebuf::sh_none /
// sh_read / sh_write, 0x65da50..0x65da58), compared as constants.
constexpr std::int32_t kShareNone = 0x800;
constexpr std::int32_t kShareRead = 0xa00;
constexpr std::int32_t kShareWrite = 0xc00;
constexpr std::int32_t kShareReadWrite = 0xe00;  // sh_read | sh_write

std::int32_t Unsigned(char c) {
    return static_cast<std::uint8_t>(c);
}

// Today's C runtime: whether a descriptor is in text mode.
bool DescriptorIsText(int fd) {
    const int previous = _setmode(fd, _O_BINARY);
    if (previous == -1) {
        return false;
    }
    _setmode(fd, previous);
    return previous == _O_TEXT;
}

}  // namespace

// ---------------------------------------------------------------------------
// The C runtime's lock wrappers
// ---------------------------------------------------------------------------

// Purpose: Old iostream: creates a stream's lock (_mtlockinit).
void __cdecl Host_MtLockInit(void* lock) {
    InitializeCriticalSection(static_cast<CRITICAL_SECTION*>(lock));
}

// Purpose: Old iostream: destroys a stream's lock (_mtlockterm).
void __cdecl Host_MtLockTerm(void* lock) {
    DeleteCriticalSection(static_cast<CRITICAL_SECTION*>(lock));
}

// Purpose: Old iostream: locks a stream (_mtlock).
void __cdecl Host_MtLock(void* lock) {
    EnterCriticalSection(static_cast<CRITICAL_SECTION*>(lock));
}

// Purpose: Old iostream: unlocks a stream (_mtunlock).
void __cdecl Host_MtUnlock(void* lock) {
    LeaveCriticalSection(static_cast<CRITICAL_SECTION*>(lock));
}

S3RE_HOST_IOS(0x0061d19f, mtlockinit, Host_MtLockInit);
S3RE_HOST_IOS(0x0061d1aa, mtlockterm, Host_MtLockTerm);
S3RE_HOST_IOS(0x0061d1b5, mtlock, Host_MtLock);
S3RE_HOST_IOS(0x0061d1c0, mtunlock, Host_MtUnlock);

// ---------------------------------------------------------------------------
// streambuf
// ---------------------------------------------------------------------------

Streambuf::Streambuf() {
    lastChar = kEof;
    lockFlag = -1;
    allocated = 0;
    unbuffered = 0;
    base = nullptr;
    ebuf = nullptr;
    pbase = nullptr;
    pptr = nullptr;
    epptr = nullptr;
    eback = nullptr;
    gptr = nullptr;
    egptr = nullptr;
    S3RE_ORIGINAL_VTABLE(this, kOldStreambuf);
    S3RE_CALL(addr::kMtLockInit, Host_MtLockInit)(lock);
}

Streambuf::~Streambuf() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kOldStreambuf);
    S3RE_CALL(addr::kMtLockTerm, Host_MtLockTerm)(lock);
    Streambuf::Sync();
    if (allocated != 0 && base != nullptr) {
        GameOperatorDelete(base);
    }
}

std::int32_t Streambuf::BufferLength() const {
    return ebuf > base ? static_cast<std::int32_t>(ebuf - base) : 0;  // 0 when ebuf is not above base
}

void Streambuf::Lock() {
    if (lockFlag < 0) {
        S3RE_CALL(addr::kMtLock, Host_MtLock)(lock);
    }
}

void Streambuf::Unlock() {
    if (lockFlag < 0) {
        S3RE_CALL(addr::kMtUnlock, Host_MtUnlock)(lock);
    }
}

namespace {

// Stands for the derived class of a streambuf that is built alone (streambuf
// is abstract).
struct __declspec(novtable) StreambufPart : Streambuf {
    std::int32_t Overflow(std::int32_t) override { return kEof; }
    std::int32_t Underflow() override { return kEof; }
};

}  // namespace

// Purpose: Old iostream: constructs an empty stream buffer (no buffer yet,
// locking on).
Streambuf* __fastcall Host_Streambuf_Ctor(Streambuf* self, void*) {
    return ::new (self) StreambufPart;
}

// Purpose: Old iostream: destroys a stream buffer (its lock, and the buffer
// if it allocated it).
void __fastcall Host_Streambuf_Dtor(Streambuf* self, void*) {
    self->Streambuf::~Streambuf();
}

// Purpose: Old iostream: streambuf's deleting destructor (vtable slot 0).
Streambuf* __fastcall Host_Streambuf_DeletingDtor(Streambuf* self, void*, std::uint32_t flags) {
    S3RE_CALL(addr::kStreambufDtor, Host_Streambuf_Dtor)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

Streambuf* Streambuf::Setbuf(char* buffer, std::int32_t length) {
    if (base != nullptr) {
        return nullptr;
    }
    if (buffer != nullptr && length != 0) {
        base = buffer;
        unbuffered = 0;
        ebuf = buffer + length;
    } else {
        unbuffered = 1;
    }
    return this;
}

// Purpose: Old iostream: gives a stream buffer a caller's buffer (or none:
// unbuffered); refused once it has one.
Streambuf* __fastcall Host_Streambuf_Setbuf(Streambuf* self, void*, char* buffer, std::int32_t length) {
    return self->Streambuf::Setbuf(buffer, length);
}

std::int32_t Streambuf::Xsputn(const char* text, std::int32_t count) {
    std::int32_t written = 0;
    for (std::int32_t left = count; left-- != 0; ++text, ++written) {
        if (unbuffered == 0 && pptr < epptr) {
            *pptr++ = *text;
        } else if (Overflow(Unsigned(*text)) == kEof) {
            break;
        }
    }
    return written;
}

// Purpose: Old iostream: writes characters into the put area, overflowing
// through the virtual overflow when it is full or the buffer unbuffered.
std::int32_t __fastcall Host_Streambuf_Xsputn(Streambuf* self, void*, const char* text, std::int32_t count) {
    return self->Streambuf::Xsputn(text, count);
}

std::int32_t Streambuf::Xsgetn(char* out, std::int32_t count) {
    std::int32_t read = 0;
    if (unbuffered != 0) {
        if (lastChar == kEof) {
            lastChar = Underflow();
        }
        for (std::int32_t left = count; left-- != 0 && lastChar != kEof;) {
            *out++ = static_cast<char>(lastChar);
            ++read;
            lastChar = Underflow();
        }
        return read;
    }
    std::int32_t left = count;
    while (left != 0) {
        if (Underflow() == kEof) {
            break;
        }
        std::int32_t chunk = static_cast<std::int32_t>(egptr - gptr);
        if (chunk >= left) {
            chunk = left;
        }
        if (chunk <= 0) {
            continue;  // as the original: underflow again
        }
        std::memcpy(out, gptr, static_cast<std::size_t>(chunk));  // memcpy 0x623470
        out += chunk;
        gptr += chunk;
        read += chunk;
        left -= chunk;
    }
    return read;
}

// Purpose: Old iostream: reads characters out of the get area, refilling
// it through the virtual underflow (one character at a time when
// unbuffered).
std::int32_t __fastcall Host_Streambuf_Xsgetn(Streambuf* self, void*, char* out, std::int32_t count) {
    return self->Streambuf::Xsgetn(out, count);
}

std::int32_t Streambuf::Sync() {
    if (gptr < egptr || pptr > pbase) {
        return kEof;
    }
    return 0;
}

// Purpose: Old iostream: streambuf::sync: EOF while characters wait in the
// get or put area, else 0.
std::int32_t __fastcall Host_Streambuf_Sync(Streambuf* self, void*) {
    return self->Streambuf::Sync();
}

std::int32_t Streambuf::Allocate() {
    if (unbuffered != 0 || base != nullptr) {
        return 0;
    }
    return Doallocate() == kEof ? kEof : 1;
}

// Purpose: Old iostream: gives a buffered stream buffer its buffer on first
// use (1 allocated, 0 nothing to do, EOF failed).
std::int32_t __fastcall Host_Streambuf_Allocate(Streambuf* self, void*) {
    return self->Streambuf::Allocate();
}

std::int32_t Streambuf::Doallocate() {
    auto* buffer = static_cast<char*>(GameOperatorNew(kDefaultBufferSize));
    if (buffer == nullptr) {
        return kEof;
    }
    Setb(buffer, buffer + kDefaultBufferSize, 1);
    return 1;
}

// Purpose: Old iostream: allocates a stream buffer's default buffer
// (0x200 bytes).
std::int32_t __fastcall Host_Streambuf_Doallocate(Streambuf* self, void*) {
    return self->Streambuf::Doallocate();
}

void Streambuf::Setb(char* begin, char* end, std::int32_t ownsBuffer) {
    if (allocated != 0 && base != nullptr) {
        GameOperatorDelete(base);
    }
    base = begin;
    allocated = ownsBuffer;
    ebuf = end;
}

// Purpose: Old iostream: sets a stream buffer's buffer (freeing an
// allocated old one).
void __fastcall Host_Streambuf_Setb(Streambuf* self, void*, char* begin, char* end, std::int32_t ownsBuffer) {
    self->Streambuf::Setb(begin, end, ownsBuffer);
}

std::int32_t Streambuf::Seekoff(std::int32_t /*offset*/, std::int32_t /*direction*/, std::int32_t /*mode*/) {
    return kEof;
}

// Purpose: Old iostream: streambuf::seekoff: a plain stream buffer can't
// seek (EOF).
std::int32_t __fastcall Host_Streambuf_Seekoff(Streambuf* self, void*, std::int32_t offset, std::int32_t direction, std::int32_t mode) {
    return self->Streambuf::Seekoff(offset, direction, mode);
}

std::int32_t Streambuf::Seekpos(std::int32_t position, std::int32_t mode) {
    return Seekoff(position, kSeekBeg, mode);
}

// Purpose: Old iostream: seeks to an absolute position (the virtual
// seekoff from the beginning).
std::int32_t __fastcall Host_Streambuf_Seekpos(Streambuf* self, void*, std::int32_t position, std::int32_t mode) {
    return self->Streambuf::Seekpos(position, mode);
}

std::int32_t Streambuf::Pbackfail(std::int32_t c) {
    if (eback < gptr) {
        return Sputbackc(c);
    }
    if (Seekoff(-1, kSeekCur, kModeIn) == kEof) {
        return kEof;
    }
    if (unbuffered == 0 && egptr != nullptr) {
        S3RE_CALL(addr::kMemmove, Crt_memmove)(gptr + 1, gptr,
                         static_cast<std::uint32_t>(egptr - gptr - 1));
        *gptr = static_cast<char>(c);
    }
    return c;
}

// Purpose: Old iostream: puts a character back in front of the get area
// (seeking the file back one byte when there is no room).
std::int32_t __fastcall Host_Streambuf_Pbackfail(Streambuf* self, void*, std::int32_t c) {
    return self->Streambuf::Pbackfail(c);
}

std::int32_t Streambuf::Sputbackc(std::int32_t c) {
    const auto character = static_cast<signed char>(c);
    if (eback < gptr) {
        *--gptr = character;
        return character;
    }
    return Pbackfail(static_cast<std::int32_t>(character));
}

// Purpose: Old iostream: puts a character back into the get area.
std::int32_t __fastcall Host_Streambuf_Sputbackc(Streambuf* self, void*, std::int32_t c) {
    return self->Streambuf::Sputbackc(c);
}

std::int32_t Streambuf::Snextc() {
    if (unbuffered != 0) {
        if (lastChar == kEof) {
            Underflow();  // result not kept, as the original
        }
        lastChar = Underflow();
        return lastChar;
    }
    if (egptr == nullptr || gptr >= egptr) {
        Underflow();
    }
    ++gptr;
    if (gptr < egptr) {
        return Unsigned(*gptr);
    }
    return Underflow();
}

// Purpose: Old iostream: advances to the next character and returns it.
std::int32_t __fastcall Host_Streambuf_Snextc(Streambuf* self, void*) {
    return self->Streambuf::Snextc();
}

std::int32_t Streambuf::Sgetc() {
    if (unbuffered != 0) {
        if (lastChar == kEof) {
            lastChar = Underflow();
        }
        return lastChar;
    }
    return Underflow();
}

// Purpose: Old iostream: the current character, without taking it.
std::int32_t __fastcall Host_Streambuf_Sgetc(Streambuf* self, void*) {
    return self->Streambuf::Sgetc();
}

std::int32_t Streambuf::Sputc(std::int32_t c) {
    if (pptr < epptr) {
        const char character = static_cast<char>(c);
        *pptr++ = character;
        return Unsigned(character);
    }
    return Overflow(c);
}

// Purpose: Old iostream: puts one character (overflowing when the put area
// is full).
std::int32_t __fastcall Host_Streambuf_Sputc(Streambuf* self, void*, std::int32_t c) {
    return self->Streambuf::Sputc(c);
}

std::int32_t Streambuf::InAvail() const {
    return gptr < egptr ? static_cast<std::int32_t>(egptr - gptr) : 0;
}

// Purpose: Old iostream: how many characters wait in the get area.
std::int32_t __fastcall Host_Streambuf_InAvail(Streambuf* self, void*) {
    return self->Streambuf::InAvail();
}

S3RE_HOST_IOS(0x0061deb0, streambuf_ctor, Host_Streambuf_Ctor);
S3RE_HOST_IOS(0x0061df0b, streambuf_dtor, Host_Streambuf_Dtor);
S3RE_HOST_IOS(0x0061deef, streambuf_deleting_dtor, Host_Streambuf_DeletingDtor);
S3RE_HOST_IOS(0x0061df3b, streambuf_setbuf, Host_Streambuf_Setbuf);
S3RE_HOST_IOS(0x0061df6f, streambuf_xsputn, Host_Streambuf_Xsputn);
S3RE_HOST_IOS(0x0061dfc5, streambuf_xsgetn, Host_Streambuf_Xsgetn);
S3RE_HOST_IOS(0x0061e05c, streambuf_sync, Host_Streambuf_Sync);
S3RE_HOST_IOS(0x0061e073, streambuf_allocate, Host_Streambuf_Allocate);
S3RE_HOST_IOS(0x0061e091, streambuf_doallocate, Host_Streambuf_Doallocate);
S3RE_HOST_IOS(0x0061e0be, streambuf_setb, Host_Streambuf_Setb);
S3RE_HOST_IOS(0x0061e0ee, streambuf_seekoff, Host_Streambuf_Seekoff);
S3RE_HOST_IOS(0x0061e0f4, streambuf_seekpos, Host_Streambuf_Seekpos);
S3RE_HOST_IOS(0x0061e106, streambuf_pbackfail, Host_Streambuf_Pbackfail);
S3RE_HOST_IOS(0x0061e162, streambuf_sputbackc, Host_Streambuf_Sputbackc);
S3RE_HOST_IOS(0x0061e274, streambuf_snextc, Host_Streambuf_Snextc);
S3RE_HOST_IOS(0x0061e2c0, streambuf_sgetc, Host_Streambuf_Sgetc);
S3RE_HOST_IOS(0x0061c56c, streambuf_sputc, Host_Streambuf_Sputc);
S3RE_HOST_IOS(0x0061d00c, streambuf_in_avail, Host_Streambuf_InAvail);

// ---------------------------------------------------------------------------
// filebuf
// ---------------------------------------------------------------------------

Filebuf::Filebuf() {
    opened = 0;
    fd = -1;
    S3RE_ORIGINAL_VTABLE(this, kOldFilebuf);
}

Filebuf::Filebuf(std::int32_t descriptor) {
    opened = 0;
    fd = descriptor;
    S3RE_ORIGINAL_VTABLE(this, kOldFilebuf);
}

Filebuf::~Filebuf() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kOldFilebuf);
    Lock();  // not unlocked: ~streambuf deletes the lock
    if (opened != 0) {
        Close();
    } else {
        Filebuf::Sync();
    }
}

// Purpose: Old iostream: constructs a closed file buffer.
Filebuf* __fastcall Host_Filebuf_Ctor(Filebuf* self, void*) {
    return ::new (self) Filebuf();
}

// Purpose: Old iostream: constructs a file buffer on an open descriptor
// (cout's 1, cerr's 2).
Filebuf* __fastcall Host_Filebuf_CtorFd(Filebuf* self, void*, std::int32_t fd) {
    return ::new (self) Filebuf(fd);
}

// Purpose: Old iostream: destroys a file buffer: closes the file it opened,
// else writes out what is buffered.
void __fastcall Host_Filebuf_Dtor(Filebuf* self, void*) {
    self->Filebuf::~Filebuf();
}

// Purpose: Old iostream: filebuf's deleting destructor (vtable slot 0).
Filebuf* __fastcall Host_Filebuf_DeletingDtor(Filebuf* self, void*, std::uint32_t flags) {
    S3RE_CALL(addr::kFilebufDtor, Host_Filebuf_Dtor)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

Filebuf* Filebuf::Close() {
    if (fd == -1) {
        return nullptr;
    }
    Lock();
    const std::int32_t synced = Sync();
    if (_close(fd) != -1 && synced != kEof) {
        fd = -1;
        Unlock();
        return this;
    }
    Unlock();
    return nullptr;
}

// Purpose: Old iostream: writes out the buffer and closes the file (this,
// or null if it was not open or the close failed).
Filebuf* __fastcall Host_Filebuf_Close(Filebuf* self, void*) {
    return self->Filebuf::Close();
}

std::int32_t Filebuf::Overflow(std::int32_t c) {
    if (Allocate() == kEof) {
        return kEof;
    }
    if (Filebuf::Sync() == kEof) {
        return kEof;
    }
    const bool buffered = unbuffered == 0;
    if (buffered) {
        pbase = base;  // setp(base, ebuf)
        pptr = base;
        epptr = ebuf;
    }
    if (c != kEof) {
        if (buffered && pptr < epptr) {
            Sputc(c);
        } else {
            const char character = static_cast<char>(c);
            if (_write(fd, &character, 1) != 1) {
                return kEof;
            }
        }
    }
    return 1;
}

// Purpose: Old iostream: makes room in a file buffer's put area (writing it
// out) and puts the character there, or straight into the file when
// unbuffered.
std::int32_t __fastcall Host_Filebuf_Overflow(Filebuf* self, void*, std::int32_t c) {
    return self->Filebuf::Overflow(c);
}

std::int32_t Filebuf::Underflow() {
    if (InAvail() != 0) {
        return Unsigned(*gptr);
    }
    if (Allocate() == kEof) {
        return kEof;
    }
    if (Filebuf::Sync() == kEof) {
        return kEof;
    }
    if (unbuffered != 0) {
        char character;
        if (_read(fd, &character, 1) <= 0) {
            return kEof;
        }
        return Unsigned(character);
    }
    const int read = _read(fd, base, static_cast<unsigned>(BufferLength()));
    if (read <= 0) {
        return kEof;
    }
    lastChar = kEof;
    eback = base;  // setg(base, base, base + read)
    gptr = base;
    egptr = base + read;
    return Unsigned(*base);
}

// Purpose: Old iostream: refills a file buffer's get area from the file
// (one character when unbuffered); the next character or EOF.
std::int32_t __fastcall Host_Filebuf_Underflow(Filebuf* self, void*) {
    return self->Filebuf::Underflow();
}

std::int32_t Filebuf::Seekoff(std::int32_t offset, std::int32_t direction, std::int32_t /*mode*/) {
    int origin;
    switch (direction) {
    case kSeekBeg: origin = SEEK_SET; break;
    case kSeekCur: origin = SEEK_CUR; break;
    case kSeekEnd: origin = SEEK_END; break;
    default: return kEof;
    }
    if (Filebuf::Sync() == kEof) {
        return kEof;
    }
    const long position = _lseek(fd, offset, origin);
    return position == -1 ? kEof : position;
}

// Purpose: Old iostream: moves a file's position (after writing out the
// buffer); the new position or EOF.
std::int32_t __fastcall Host_Filebuf_Seekoff(Filebuf* self, void*, std::int32_t offset, std::int32_t direction, std::int32_t mode) {
    return self->Filebuf::Seekoff(offset, direction, mode);
}

std::int32_t Filebuf::Sync() {
    if (fd == -1) {
        return kEof;
    }
    if (unbuffered != 0) {
        return 0;
    }
    const std::int32_t pending =
        pptr >= pbase ? static_cast<std::int32_t>(pptr - pbase) : 0;
    if (pending != 0) {
        const int written = _write(fd, pbase, static_cast<unsigned>(pending));
        if (written != pending) {
            if (written > 0) {
                // 0x61d0a5: keep what was not written at the front of the put area.
                if (epptr != nullptr) {
                    pptr -= written;
                }
                S3RE_CALL(addr::kMemmove, Crt_memmove)(pbase, pbase + written,
                                 static_cast<std::uint32_t>(pending - written));
            }
            return kEof;
        }
    }
    pbase = nullptr;  // setp(0, 0)
    pptr = nullptr;
    epptr = nullptr;
    std::int32_t unread = InAvail();
    if (unread > 0) {
        if (DescriptorIsText(fd)) {  // FTEXT of the original's _osfile (FEOFLAG: see the file comment)
            for (const char* p = gptr; p < egptr; ++p) {
                if (*p == '\n') {
                    ++unread;
                }
            }
        }
        if (_lseek(fd, -unread, SEEK_CUR) == -1) {
            return kEof;
        }
    }
    lastChar = kEof;
    eback = nullptr;  // setg(0, 0, 0)
    gptr = nullptr;
    egptr = nullptr;
    return 0;
}

// Purpose: Old iostream: writes the put area to the file and gives back the
// unread part of the get area (seeking the file back); 0 or EOF.
std::int32_t __fastcall Host_Filebuf_Sync(Filebuf* self, void*) {
    return self->Filebuf::Sync();
}

Streambuf* Filebuf::Setbuf(char* buffer, std::int32_t length) {
    if (fd != -1 && ebuf != nullptr) {
        return nullptr;
    }
    if (buffer != nullptr && length > 0) {
        Lock();
        Setb(buffer, buffer + length, 0);
        Unlock();
    } else {
        unbuffered = 1;
    }
    return this;
}

// Purpose: Old iostream: gives a file buffer a caller's buffer (or makes it
// unbuffered); refused while a file is open with a buffer.
Streambuf* __fastcall Host_Filebuf_Setbuf(Filebuf* self, void*, char* buffer, std::int32_t length) {
    return self->Filebuf::Setbuf(buffer, length);
}

Filebuf* Filebuf::Open(const char* name, std::int32_t mode, std::int32_t prot) {
    if (fd != -1) {
        return nullptr;
    }
    int flags = (mode & kModeBinary) != 0 ? kOpenBinary : kOpenText;
    if ((mode & kModeNocreate) == 0) {
        flags |= kOpenCreate;
    }
    if ((mode & kModeNoreplace) != 0) {
        flags |= kOpenExclusive;
    }
    if ((mode & kModeApp) != 0) {
        mode |= kModeOut;
        flags |= kOpenAppend;
    }
    if ((mode & kModeTrunc) != 0) {
        mode |= kModeOut;
        flags |= kOpenTruncate;
    }
    if ((mode & kModeOut) != 0) {
        flags |= (mode & kModeIn) != 0 ? kOpenReadWrite : kOpenWriteOnly;
        if ((mode & (kModeIn | kModeAte | kModeApp | kModeNoreplace)) == 0) {
            mode |= kModeTrunc;  // output only: truncate
            flags |= kOpenTruncate;
        }
    } else if ((mode & kModeIn) == 0) {
        return nullptr;
    } else {
        flags |= kOpenReadOnly;
    }
    int share = _SH_DENYNO;
    const std::int32_t shareMask = game::g_filebufShNone.get() | game::g_filebufShWrite.get() |
                                   game::g_filebufShRead.get();
    switch (prot & shareMask) {
    case kShareNone: share = _SH_DENYRW; break;
    case kShareRead: share = _SH_DENYWR; break;
    case kShareWrite: share = _SH_DENYRD; break;
    case kShareReadWrite: share = _SH_DENYNO; break;
    default: break;
    }
    int descriptor = -1;
    _sopen_s(&descriptor, name, flags, share, kFileMode);
    fd = descriptor;
    if (fd == -1) {
        return nullptr;
    }
    Lock();
    opened = 1;
    if (unbuffered == 0 && ebuf == nullptr) {
        auto* buffer = static_cast<char*>(GameOperatorNew(kDefaultBufferSize));
        if (buffer == nullptr) {
            unbuffered = 1;
        } else {
            Setb(buffer, buffer + kDefaultBufferSize, 1);
        }
    }
    if ((mode & kModeAte) != 0 && Seekoff(0, kSeekEnd, mode) == kEof) {
        Close();
        Unlock();
        return nullptr;
    }
    Unlock();
    return this;
}

// Purpose: Old iostream: opens a file for a file buffer (ios::open_mode
// translated to _open flags, the share flags of prot; ios::ate seeks to the
// end); this, or null.
Filebuf* __fastcall Host_Filebuf_Open(Filebuf* self, void*, const char* name, std::int32_t mode, std::int32_t prot) {
    return self->Filebuf::Open(name, mode, prot);
}

S3RE_HOST_IOS(0x0061cdfc, filebuf_ctor, Host_Filebuf_Ctor);
S3RE_HOST_IOS(0x0061ce32, filebuf_ctor_fd, Host_Filebuf_CtorFd);
S3RE_HOST_IOS(0x0061ce51, filebuf_dtor, Host_Filebuf_Dtor);
S3RE_HOST_IOS(0x0061ce16, filebuf_deleting_dtor, Host_Filebuf_DeletingDtor);
S3RE_HOST_IOS(0x0061cea8, filebuf_close, Host_Filebuf_Close);
S3RE_HOST_IOS(0x0061cf0b, filebuf_overflow, Host_Filebuf_Overflow);
S3RE_HOST_IOS(0x0061cf7c, filebuf_underflow, Host_Filebuf_Underflow);
S3RE_HOST_IOS(0x0061d01c, filebuf_seekoff, Host_Filebuf_Seekoff);
S3RE_HOST_IOS(0x0061d060, filebuf_sync, Host_Filebuf_Sync);
S3RE_HOST_IOS(0x0061d13b, filebuf_setbuf, Host_Filebuf_Setbuf);
S3RE_HOST_IOS(0x0061dd3a, filebuf_open, Host_Filebuf_Open);

// ---------------------------------------------------------------------------
// strstreambuf
// ---------------------------------------------------------------------------

void Strstreambuf::FreeBuffer(char* block) {
    if (free != nullptr) {
        free(block);
    } else {
        GameOperatorDelete(block);
    }
}

// The end of a text buffer without a known size: the last address, as the
// original's library has it.
static char* UnboundedEnd() noexcept { return reinterpret_cast<char*>(-1); }

Strstreambuf::Strstreambuf(char* text, std::int32_t size, char* putStart) {
    dynamic = 0;
    S3RE_ORIGINAL_VTABLE(this, kOldStrstreambuf);
    isStatic = 1;
    char* end;
    if (size == 0) {
        end = text + S3RE_CALL(addr::kStrlen, Crt_strlen)(text);
    } else if (size < 0) {
        end = UnboundedEnd();
    } else {
        end = text + size;
    }
    Setb(text, end, 0);
    eback = text;
    gptr = text;
    lastChar = kEof;
    if (putStart != nullptr) {
        egptr = putStart;  // setg(text, text, putStart)
        pbase = putStart;  // setp(putStart, end)
        pptr = putStart;
        epptr = end;
    } else {
        egptr = end;
        pbase = nullptr;
        pptr = nullptr;
        epptr = nullptr;
    }
}

Strstreambuf::~Strstreambuf() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kOldStrstreambuf);
    if (dynamic != 0 && base != nullptr) {
        FreeBuffer(base);
    }
}

// Purpose: Old iostream: a string buffer over a caller's array (size 0: up
// to its NUL, negative: unbounded); with pstart the put area starts there
// (ostrstream passes the array itself).
Strstreambuf* __fastcall Host_Strstreambuf_Ctor(Strstreambuf* self, void*, char* text, std::int32_t size,
                                                char* putStart) {
    return ::new (self) Strstreambuf(text, size, putStart);
}

// Purpose: Old iostream: destroys a string buffer (freeing a grown buffer
// unless frozen by str()).
void __fastcall Host_Strstreambuf_Dtor(Strstreambuf* self, void*) {
    self->Strstreambuf::~Strstreambuf();
}

// Purpose: Old iostream: strstreambuf's deleting destructor (vtable slot 0).
Strstreambuf* __fastcall Host_Strstreambuf_DeletingDtor(Strstreambuf* self, void*, std::uint32_t flags) {
    S3RE_CALL(addr::kStrstreambufDtor, Host_Strstreambuf_Dtor)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

char* Strstreambuf::Str() {
    dynamic = 0;
    return base;
}

// Purpose: Old iostream: the string buffer's text (freezing it: the
// buffer is no longer freed); e.g. the crash report's text.
char* __fastcall Host_Strstreambuf_Str(Strstreambuf* self, void*) {
    return self->Strstreambuf::Str();
}

std::int32_t Strstreambuf::Doallocate() {
    const std::int32_t minimum = bufferMin;
    const std::int32_t growth = minimum > 1 ? minimum : 1;
    std::int32_t size;
    if (minimum > BufferLength() + growth) {
        size = minimum;
    } else {
        size = BufferLength() + growth;
    }
    char* buffer = static_cast<char*>(alloc != nullptr ? alloc(size) : GameOperatorNew(size));
    if (buffer == nullptr) {
        return kEof;
    }
    std::int32_t moved = 0;
    if (BufferLength() != 0) {
        std::memcpy(buffer, base, static_cast<std::size_t>(BufferLength()));  // memcpy 0x623470
        moved = static_cast<std::int32_t>(buffer - base);
    }
    FreeBuffer(base);  // also when there was none (null)
    Setb(buffer, buffer + size, 0);
    if (moved != 0 && egptr != nullptr) {
        eback += moved;
        gptr += moved;
        lastChar = kEof;
        egptr += moved;
    }
    if (epptr != nullptr) {
        // 0x61d8c0: setp(pbase + moved, epptr + moved), then pptr moves along.
        char* const oldPbase = pbase;
        char* const oldPptr = pptr;
        epptr += moved;
        pbase = oldPbase + moved;
        pptr = pbase;
        if (epptr != nullptr) {
            pptr = pbase - oldPbase + oldPptr;
        }
    }
    return 1;
}

// Purpose: Old iostream: grows a dynamic string buffer (at least x_bufmin
// more), moving the get and put areas along.
std::int32_t __fastcall Host_Strstreambuf_Doallocate(Strstreambuf* self, void*) {
    return self->Strstreambuf::Doallocate();
}

Streambuf* Strstreambuf::Setbuf(char* /*buffer*/, std::int32_t length) {
    if (length != 0) {
        bufferMin = length;
    }
    return this;
}

// Purpose: Old iostream: strstreambuf::setbuf: sets the minimum growth.
Streambuf* __fastcall Host_Strstreambuf_Setbuf(Strstreambuf* self, void*, char* buffer, std::int32_t length) {
    return self->Strstreambuf::Setbuf(buffer, length);
}

std::int32_t Strstreambuf::Overflow(std::int32_t c) {
    if (pptr >= epptr) {
        if (dynamic == 0 || Strstreambuf::Doallocate() == kEof) {
            return kEof;
        }
        if (epptr == nullptr) {
            // 0x61d924: the put area starts after the get area.
            char* const start = egptr - eback + base;
            pbase = start;
            pptr = start;
            epptr = ebuf;
        } else {
            char* const oldPptr = pptr;
            pptr = pbase;  // setp(pbase, ebuf), then pptr back where it was
            epptr = ebuf;
            if (ebuf != nullptr) {
                pptr = oldPptr;
            }
        }
    }
    if (c != kEof) {
        *pptr = static_cast<char>(c);
        if (epptr != nullptr) {
            ++pptr;
        }
    }
    return 1;
}

// Purpose: Old iostream: a full string buffer's put area grows (dynamic
// buffers only), then takes the character.
std::int32_t __fastcall Host_Strstreambuf_Overflow(Strstreambuf* self, void*, std::int32_t c) {
    return self->Strstreambuf::Overflow(c);
}

std::int32_t Strstreambuf::Underflow() {
    if (gptr < egptr) {
        return Unsigned(*gptr);
    }
    if (egptr < pptr) {
        char* const oldEback = eback;
        eback = base;  // setg(base, base + (gptr - eback), pptr)
        egptr = pptr;
        lastChar = kEof;
        gptr = base - oldEback + gptr;
    }
    if (gptr >= egptr) {
        return kEof;
    }
    return Unsigned(*gptr);
}

// Purpose: Old iostream: a string buffer's get area grows to what was put
// since; the next character or EOF.
std::int32_t __fastcall Host_Strstreambuf_Underflow(Strstreambuf* self, void*) {
    return self->Strstreambuf::Underflow();
}

std::int32_t Strstreambuf::Sync() {
    return 0;
}

// Purpose: Old iostream: strstreambuf::sync: nothing to write out (0).
std::int32_t __fastcall Host_Strstreambuf_Sync(Strstreambuf* self, void*) {
    return self->Strstreambuf::Sync();
}

std::int32_t Strstreambuf::Seekoff(std::int32_t offset, std::int32_t direction, std::int32_t mode) {
    std::int32_t result = kEof;
    if ((mode & kModeIn) != 0) {
        Strstreambuf::Underflow();
        char* target;
        switch (direction) {
        case kSeekBeg: target = eback; break;
        case kSeekCur: target = gptr; break;
        case kSeekEnd: target = egptr; break;
        default: return kEof;
        }
        target += offset;
        result = static_cast<std::int32_t>(target - eback);
        if (target < eback || target > egptr) {
            return kEof;
        }
        if (egptr != nullptr) {
            gptr = target;
        }
    }
    if ((mode & kModeOut) != 0) {
        if (epptr == nullptr &&
            Strstreambuf::Overflow(kEof) == kEof) {
            return kEof;
        }
        char* target;
        switch (direction) {
        case kSeekBeg: target = pbase; break;
        case kSeekCur: target = pptr; break;
        case kSeekEnd: target = epptr; break;
        default: return kEof;
        }
        target += offset;
        result = static_cast<std::int32_t>(target - pbase);
        if (target < pbase) {
            return kEof;
        }
        if (target > epptr) {
            if (dynamic == 0) {
                return kEof;
            }
            if (bufferMin <= result) {
                bufferMin = result;
            }
            if (Strstreambuf::Doallocate() == kEof) {
                return kEof;
            }
        }
        if (epptr != nullptr) {
            pptr = target;
        }
    }
    return result;
}

// Purpose: Old iostream: moves a string buffer's get and/or put position
// (growing a dynamic buffer for the put position); the position from the
// start of the area, or EOF.
std::int32_t __fastcall Host_Strstreambuf_Seekoff(Strstreambuf* self, void*, std::int32_t offset, std::int32_t direction, std::int32_t mode) {
    return self->Strstreambuf::Seekoff(offset, direction, mode);
}

S3RE_HOST_IOS(0x0061d6ec, strstreambuf_ctor, Host_Strstreambuf_Ctor);
S3RE_HOST_IOS(0x0061d78b, strstreambuf_dtor, Host_Strstreambuf_Dtor);
S3RE_HOST_IOS(0x0061d6d0, strstreambuf_deleting_dtor, Host_Strstreambuf_DeletingDtor);
S3RE_HOST_IOS(0x0061d7dd, strstreambuf_str, Host_Strstreambuf_Str);
S3RE_HOST_IOS(0x0061d7e5, strstreambuf_doallocate, Host_Strstreambuf_Doallocate);
S3RE_HOST_IOS(0x0061d8ee, strstreambuf_setbuf, Host_Strstreambuf_Setbuf);
S3RE_HOST_IOS(0x0061d8fe, strstreambuf_overflow, Host_Strstreambuf_Overflow);
S3RE_HOST_IOS(0x0061d975, strstreambuf_underflow, Host_Strstreambuf_Underflow);
S3RE_HOST_IOS(0x0061d9b2, strstreambuf_sync, Host_Strstreambuf_Sync);
S3RE_HOST_IOS(0x0061d9b5, strstreambuf_seekoff, Host_Strstreambuf_Seekoff);

}  // namespace s3re::msvc6::old_ios
