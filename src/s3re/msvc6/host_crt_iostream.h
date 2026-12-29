#pragma once

// The old (pre-standard) MSVC 6 iostream library (MSVCIRT, statically
// linked into S3.EXE at 0x61c4f0..0x61e4ee): object layouts, addresses and
// call helpers shared by the host versions (host_crt_iostream.cpp,
// host_crt_streambuf.cpp; installed only in host mode, S3RE_HOST_CRT) and
// their tests (host_crt_iostream_tests.cpp).
//
// The objects keep MSVCIRT's layouts, because our verified code (the
// config writer, CEventFile, the chat log, the crash reports) creates and
// uses them that way. ios and the seven stream classes on it are real C++
// classes with a virtual base (msvc6/virtual_base.h,
// docs/virtual_bases_plan.md):
//
//   Ios (0x50)          vtable, bp, state, ..., flags +0x24, width
//   Ostream             vbptr, floatUsed; the Ios at 8
//   Istream             vbptr, getLine, gcount; the Ios at 0xc
//   Iostream, Fstream   Istream part +0, Ostream part +0xc, the Ios at 0x14
//   Ofstream, Ostrstream, OstreamWithassign: an Ostream, the Ios at 8
//
// The hooked constructors and destructors (Host_*_Ctor, Host_*_Dtor) are
// thin functions around them. A stream's destructors get `this` where the Ios
// lies in a whole object of their class (IosPlaceOf), and destroy only the
// class's own part.

#include "common/word_size.h"
#include "game/call.h"
#include "msvc6/virtual_base.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::msvc6::old_ios {

inline constexpr std::int32_t kEof = -1;

// ios::state bits.
inline constexpr std::int32_t kEofBit = 1;
inline constexpr std::int32_t kFailBit = 2;
inline constexpr std::int32_t kBadBit = 4;

// ios::x_flags bits (MSVCIRT's enum).
inline constexpr std::uint32_t kSkipws = 0x0001;
inline constexpr std::uint32_t kLeft = 0x0002;
inline constexpr std::uint32_t kInternal = 0x0008;
inline constexpr std::uint32_t kOct = 0x0020;
inline constexpr std::uint32_t kHex = 0x0040;
inline constexpr std::uint32_t kShowbase = 0x0080;
inline constexpr std::uint32_t kUppercase = 0x0200;
inline constexpr std::uint32_t kShowpos = 0x0400;
inline constexpr std::uint32_t kUnitbuf = 0x2000;
inline constexpr std::uint32_t kStdio = 0x4000;

// ios::open_mode bits.
inline constexpr std::int32_t kModeIn = 0x01;
inline constexpr std::int32_t kModeOut = 0x02;
inline constexpr std::int32_t kModeAte = 0x04;
inline constexpr std::int32_t kModeApp = 0x08;
inline constexpr std::int32_t kModeTrunc = 0x10;
inline constexpr std::int32_t kModeNocreate = 0x20;
inline constexpr std::int32_t kModeNoreplace = 0x40;
inline constexpr std::int32_t kModeBinary = 0x80;

// ios::seek_dir.
inline constexpr std::int32_t kSeekBeg = 0;
inline constexpr std::int32_t kSeekCur = 1;
inline constexpr std::int32_t kSeekEnd = 2;

inline constexpr std::size_t kCriticalSectionSize = sizeof(void*) == 4 ? 0x18 : 40;  // a CRITICAL_SECTION

// streambuf (abstract). Real C++ virtual classes: the hooked functions
// (Host_Streambuf_Sync, ...) call the members. Calls between the members are
// the original's direct calls (Filebuf::Overflow calls Filebuf::Sync), or
// virtual where the original's are.
struct Streambuf {
    S3RE_GAME_HEAP_OPERATORS
    Streambuf();                                   // 0x61deb0
    virtual ~Streambuf() noexcept(false);          // 0x61df0b; slot 0: 0x61deef
    Streambuf(const Streambuf&) = delete;
    Streambuf& operator=(const Streambuf&) = delete;
    virtual std::int32_t Sync();                   // slot 1: 0x61e05c
    virtual Streambuf* Setbuf(char* buffer, std::int32_t length);                              // slot 2: 0x61df3b
    virtual std::int32_t Seekoff(std::int32_t offset, std::int32_t direction, std::int32_t mode);  // slot 3: 0x61e0ee
    virtual std::int32_t Seekpos(std::int32_t position, std::int32_t mode);                    // slot 4: 0x61e0f4
    virtual std::int32_t Xsputn(const char* text, std::int32_t count);                         // slot 5: 0x61df6f
    virtual std::int32_t Xsgetn(char* out, std::int32_t count);                                // slot 6: 0x61dfc5
    virtual std::int32_t Overflow(std::int32_t c) = 0;                                         // slot 7
    virtual std::int32_t Underflow() = 0;                                                      // slot 8
    virtual std::int32_t Pbackfail(std::int32_t c);                                            // slot 9: 0x61e106
    virtual std::int32_t Doallocate();                                                         // slot 10: 0x61e091

    std::int32_t Allocate();                                              // 0x61e073
    void Setb(char* begin, char* end, std::int32_t ownsBuffer);           // 0x61e0be
    std::int32_t Sputbackc(std::int32_t c);                               // 0x61e162
    std::int32_t Snextc();                                                // 0x61e274
    std::int32_t Sgetc();                                                 // 0x61e2c0
    std::int32_t Sputc(std::int32_t c);                                   // 0x61c56c
    std::int32_t InAvail() const;                                         // 0x61d00c
    std::int32_t BufferLength() const;                                    // blen(), inlined in the original
    void Lock();                                                          // inlined: _mtlock if the buffer locks
    void Unlock();                                                        // inlined

    std::int32_t allocated;                        // 0x04 _fAlloc: base was allocated by us
    std::int32_t unbuffered;                       // 0x08 _fUnbuf
    std::int32_t lastChar;                         // 0x0c x_lastc
    char* base;                                    // 0x10
    char* ebuf;                                    // 0x14
    char* pbase;                                   // 0x18
    char* pptr;                                    // 0x1c
    char* epptr;                                   // 0x20
    char* eback;                                   // 0x24
    char* gptr;                                    // 0x28
    char* egptr;                                   // 0x2c
    std::int32_t lockFlag;                         // 0x30 LockFlg: < 0 when the buffer locks
    std::uint8_t lock[kCriticalSectionSize];       // 0x34
};
static_assert(sizeof(void*) != 4 || sizeof(Streambuf) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(Streambuf, allocated) == 4);
static_assert(sizeof(void*) != 4 || offsetof(Streambuf, base) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(Streambuf, egptr) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(Streambuf, lock) == 0x34);

struct Filebuf : Streambuf {
    Filebuf();                                     // 0x61cdfc
    explicit Filebuf(std::int32_t descriptor);     // 0x61ce32
    virtual ~Filebuf() noexcept(false);            // 0x61ce51; slot 0: 0x61ce16
    std::int32_t Sync() override;                  // slot 1: 0x61d060
    Streambuf* Setbuf(char* buffer, std::int32_t length) override;                               // slot 2: 0x61d13b
    std::int32_t Seekoff(std::int32_t offset, std::int32_t direction, std::int32_t mode) override;  // slot 3: 0x61d01c
    std::int32_t Overflow(std::int32_t c) override;                                            // slot 7: 0x61cf0b
    std::int32_t Underflow() override;                                                         // slot 8: 0x61cf7c

    Filebuf* Open(const char* name, std::int32_t mode, std::int32_t prot);                     // 0x61dd3a
    Filebuf* Close();                                                                          // 0x61cea8

    std::int32_t fd;      // 0x4c x_fd (-1: closed)
    std::int32_t opened;  // 0x50 x_fOpened: opened by open(), closed by the destructor
};
static_assert(sizeof(void*) != 4 || sizeof(Filebuf) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(Filebuf, fd) == 0x4c);

using StrstreamAlloc = void* (*)(std::int32_t size);
using StrstreamFree = void (*)(void* block);

struct Strstreambuf : Streambuf {
    Strstreambuf(char* text, std::int32_t size, char* putStart);  // 0x61d6ec
    virtual ~Strstreambuf() noexcept(false);                      // 0x61d78b; slot 0: 0x61d6d0
    std::int32_t Sync() override;                                 // slot 1: 0x61d9b2
    Streambuf* Setbuf(char* buffer, std::int32_t length) override;                          // slot 2: 0x61d8ee
    std::int32_t Seekoff(std::int32_t offset, std::int32_t direction, std::int32_t mode) override;  // slot 3: 0x61d9b5
    std::int32_t Overflow(std::int32_t c) override;                                            // slot 7: 0x61d8fe
    std::int32_t Underflow() override;                                                         // slot 8: 0x61d975
    std::int32_t Doallocate() override;                                                        // slot 10: 0x61d7e5

    char* Str();                          // 0x61d7dd
    void FreeBuffer(char* block);         // inlined: by x_free, else operator delete

    std::int32_t dynamic;       // 0x4c x_dynamic: grows (and frees its buffer)
    std::int32_t bufferMin;     // 0x50 x_bufmin
    std::int32_t constant;      // 0x54 _fConst (not used here)
    std::int32_t isStatic;      // 0x58 x_static
    StrstreamAlloc alloc;       // 0x5c x_alloc (null: operator new)
    StrstreamFree free;         // 0x60 x_free (null: operator delete)
};
static_assert(sizeof(void*) != 4 || sizeof(Strstreambuf) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(Strstreambuf, dynamic) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(Strstreambuf, alloc) == 0x5c);

struct Ostream;

// ios: the virtual base of every stream.
struct Ios {
    S3RE_GAME_HEAP_OPERATORS
    Ios();             // 0x61cb24
    virtual ~Ios() noexcept(false);            // 0x61cb9e; slot 0: 0x61cb82

    Streambuf* bp;                             // 0x04
    std::int32_t state;                        // 0x08
    std::int32_t ispecial;                     // 0x0c
    std::int32_t ospecial;                     // 0x10
    std::int32_t isfxSpecial;                  // 0x14
    std::int32_t osfxSpecial;                  // 0x18
    std::int32_t deleteBuffer;                 // 0x1c x_delbuf: the destructor deletes bp
    Ostream* tie;                              // 0x20 x_tie: flushed before input/output
    std::uint32_t flags;                       // 0x24 x_flags
    std::int32_t precision;                    // 0x28
    char fill;                                 // 0x2c x_fill
    std::uint8_t pad2d[3];                     // 0x2d
    std::int32_t width;                        // 0x30 x_width
    std::int32_t lockFlag;                     // 0x34 LockFlg
    std::uint8_t lock[kCriticalSectionSize];   // 0x38 x_lock
};
static_assert(sizeof(void*) != 4 || sizeof(Ios) == 0x50);
static_assert(sizeof(void*) != 4 || offsetof(Ios, flags) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(Ios, width) == 0x30);
static_assert(sizeof(void*) != 4 || offsetof(Ios, lock) == 0x38);

// ostream (a virtual destructor in each: slot 0 of the Ios's vtable)
struct Ostream : virtual Ios {
    explicit Ostream(Streambuf* buffer);       // 0x61c78e
    virtual ~Ostream() noexcept(false);        // 0x61c7f3; slot 0: 0x61c763

    std::int32_t floatUsed;                    // 0x04 x_floatused
};
// ostream_withassign: cout and cerr
struct OstreamWithassign : Ostream {
    explicit OstreamWithassign(Streambuf* buffer);   // 0x61c82d
    virtual ~OstreamWithassign() noexcept(false);    // 0x61c88b; slot 0: 0x61c802
};
struct Ofstream : Ostream {
    Ofstream();                                // 0x61ccc8
    virtual ~Ofstream() noexcept(false);       // 0x61cd79; slot 0: 0x61cd4e
};
struct Ostrstream : Ostream {
    Ostrstream(char* text, std::int32_t size, std::int32_t mode);  // 0x61daae
    virtual ~Ostrstream() noexcept(false);     // 0x61db5c; slot 0: 0x61da83
};
struct Istream : virtual Ios {
    explicit Istream(Streambuf* buffer);       // 0x61e310
    virtual ~Istream() noexcept(false);        // 0x61e386; slot 0: 0x61e2e5

    std::int32_t getLine;                      // 0x04 _fGline
    std::int32_t gcount;                       // 0x08 x_gcount
};
// iostream: the two parts share one Ios.
struct Iostream : Istream, Ostream {
    explicit Iostream(Streambuf* buffer);      // 0x61e1b2
    virtual ~Iostream() noexcept(false);       // 0x61e227; slot 0: 0x61e187
};
struct Fstream : Iostream {
    Fstream();                                 // 0x61d1cb
    virtual ~Fstream() noexcept(false);        // 0x61d28c; slot 0: 0x61d261
};

inline constexpr std::size_t kOstreamIos = 8;    // Ostream and the classes built on it
inline constexpr std::size_t kIstreamIos = 0xc;  // Istream
inline constexpr std::size_t kIostreamOstreamPart = 0xc;
inline constexpr std::size_t kIostreamIos = 0x14;  // Iostream, Fstream
inline constexpr std::size_t kOstreamSize = kOstreamIos + sizeof(Ios);     // 0x58
inline constexpr std::size_t kIstreamSize = kIstreamIos + sizeof(Ios);     // 0x5c
inline constexpr std::size_t kIostreamSize = kIostreamIos + sizeof(Ios);   // 0x64
static_assert(sizeof(void*) != 4 || sizeof(Ostream) == kOstreamSize);
static_assert(sizeof(void*) != 4 || sizeof(OstreamWithassign) == kOstreamSize);
static_assert(sizeof(void*) != 4 || sizeof(Ofstream) == kOstreamSize);
static_assert(sizeof(void*) != 4 || sizeof(Ostrstream) == kOstreamSize);
static_assert(sizeof(void*) != 4 || sizeof(Istream) == kIstreamSize);
static_assert(sizeof(void*) != 4 || sizeof(Iostream) == kIostreamSize);
static_assert(sizeof(void*) != 4 || sizeof(Fstream) == kIostreamSize);

// The `this` of a stream's destructors: where the Ios lies in a whole Stream.
// As a part of a larger object the Stream's Ios is somewhere else, but `this`
// keeps this distance from the Stream (docs/virtual_bases_plan.md, section 4).
template <typename Stream>
struct IosPlaceOf;
template <typename Stream>
Stream* StreamAt(IosPlaceOf<Stream>* place) {
    return reinterpret_cast<Stream*>(reinterpret_cast<char*>(place) - (sizeof(Stream) - sizeof(Ios)));
}
template <typename Stream>
IosPlaceOf<Stream>* IosPlace(Stream* stream) {
    return reinterpret_cast<IosPlaceOf<Stream>*>(reinterpret_cast<char*>(stream) + (sizeof(Stream) - sizeof(Ios)));
}
// The Ios of a stream that is known to be a whole object (a local, a member):
// at its fixed place, as the original finds it, without reading the vbtable.
template <typename Stream>
Ios* IosOfWhole(Stream* stream) {
    return reinterpret_cast<Ios*>(IosPlace(stream));
}

// Destroys a whole stream: its class's part with `destroyPart`, then the ios
// base with `destroyIos` (the original's two calls); in the 64-bit build the
// class's destructor, which does both.
template <typename Stream, typename DestroyPart, typename DestroyIos>
__forceinline void DestroyWholeStream(Stream* stream, [[maybe_unused]] DestroyPart destroyPart,
                                      [[maybe_unused]] DestroyIos destroyIos) {
    stream->Stream::~Stream();
}

// The family's functions (S3.EXE addresses). Names follow MSVCIRT.
namespace addr {

// Outside the family (verified replacements, or the C runtime).
}  // namespace addr

Istream* Host_Istream_Read(Istream* self, char* out, std::int32_t count);
Ostream* Host_Ostream_Write(Ostream* self, const char* data, std::int32_t count);

// Read and write a block of memory of any type (istream::read 0x61d500,
// ostream::write 0x61d34a, which count it in characters).
inline Istream* ReadBlock(Istream* stream, void* out, std::int32_t count) {
    return Host_Istream_Read(stream, static_cast<char*>(out), count);
}
inline Ostream* WriteBlock(Ostream* stream, const void* data, std::int32_t count) {
    return Host_Ostream_Write(stream, static_cast<const char*>(data), count);
}

}  // namespace s3re::msvc6::old_ios

// S3RE_HOST_CRT plus the family's own list (for the tests).
#define S3RE_HOST_IOS(address, name, function) S3RE_HOST_CRT(address, name, function)
