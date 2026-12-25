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

using StrstreamAlloc = void*(__cdecl*)(std::int32_t size);
using StrstreamFree = void(__cdecl*)(void* block);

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
    explicit Ios(FromMostDerived);             // 0x61cb24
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
#if S3RE_64BIT()
    stream->Stream::~Stream();
#else
    destroyPart(IosPlace(stream), nullptr);
    destroyIos(IosOfWhole(stream), nullptr);
#endif
}

// The family's functions (S3.EXE addresses). Names follow MSVCIRT.
namespace addr {
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutChar = S3RE_CODE(0x0061c4f0, Host_Ostream_PutChar);        // ostream::operator<<(unsigned char)
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSputc = S3RE_CODE(0x0061c56c, Host_Streambuf_Sputc);        // streambuf::sputc
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamOpfx = S3RE_CODE(0x0061c58e, Host_Ostream_Opfx);           // ostream::opfx
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamOsfx = S3RE_CODE(0x0061c602, Host_Ostream_Osfx);           // ostream::osfx
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutText = S3RE_CODE(0x0061c6b2, Host_Ostream_PutText);        // ostream::operator<<(const char*)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamFlush = S3RE_CODE(0x0061c6db, Host_Ostream_Flush);          // ostream::flush
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamDeletingDtor = S3RE_CODE(0x0061c763, Host_Ostream_DeletingDtor);   // ostream, vtable slot 0
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamCtor = S3RE_CODE(0x0061c78e, Host_Ostream_Ctor);           // ostream::ostream(streambuf*)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamDtor = S3RE_CODE(0x0061c7f3, Host_Ostream_Dtor);           // ostream::~ostream
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamWithassignDeletingDtor = S3RE_CODE(0x0061c802, Host_OstreamWithassign_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamWithassignCtor = S3RE_CODE(0x0061c82d, Host_OstreamWithassign_Ctor);  // ostream_withassign(streambuf*)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamWithassignDtor = S3RE_CODE(0x0061c88b, Host_OstreamWithassign_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamWritepad = S3RE_CODE(0x0061c89e, Host_Ostream_Writepad);       // ostream::writepad
inline S3RE_CODE_CONSTANT std::uintptr_t kInitCout = S3RE_CODE(0x0061ca14, Host_InitCout);
inline S3RE_CODE_CONSTANT std::uintptr_t kInitCoutIostreamInit = S3RE_CODE(0x0061ca85, Host_InitCoutIostreamInit);
inline S3RE_CODE_CONSTANT std::uintptr_t kIostreamInitCtor = S3RE_CODE(0x0061cabe, Host_IostreamInit_Ctor);      // Iostream_init(ios&, int)
inline S3RE_CODE_CONSTANT std::uintptr_t kIosSetfOr = S3RE_CODE(0x0061caec, Host_Ios_SetfOr);             // ios::setf(long)
inline S3RE_CODE_CONSTANT std::uintptr_t kIostreamInitDtor = S3RE_CODE(0x0061cb23, Host_IostreamInit_Dtor);      // ~Iostream_init (ret)
inline S3RE_CODE_CONSTANT std::uintptr_t kIosCtor = S3RE_CODE(0x0061cb24, Host_Ios_Ctor);               // ios::ios()
inline S3RE_CODE_CONSTANT std::uintptr_t kIosDeletingDtor = S3RE_CODE(0x0061cb82, Host_Ios_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kIosDtor = S3RE_CODE(0x0061cb9e, Host_Ios_Dtor);               // ios::~ios
inline S3RE_CODE_CONSTANT std::uintptr_t kIosInit = S3RE_CODE(0x0061cbe8, Host_Ios_Init);               // ios::init(streambuf*)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutInt = S3RE_CODE(0x0061cc17, Host_Ostream_PutInt);         // ostream::operator<<(int) ("%d")
inline S3RE_CODE_CONSTANT std::uintptr_t kOfstreamCtor = S3RE_CODE(0x0061ccc8, Host_Ofstream_Ctor);          // ofstream::ofstream()
inline S3RE_CODE_CONSTANT std::uintptr_t kOfstreamDeletingDtor = S3RE_CODE(0x0061cd4e, Host_Ofstream_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kOfstreamDtor = S3RE_CODE(0x0061cd79, Host_Ofstream_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kIosClear = S3RE_CODE(0x0061cd8c, Host_Ios_Clear);              // ios::clear(int)
inline S3RE_CODE_CONSTANT std::uintptr_t kOfstreamOpen = S3RE_CODE(0x0061cdba, Host_Ofstream_Open);          // ofstream::open
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufCtor = S3RE_CODE(0x0061cdfc, Host_Filebuf_Ctor);           // filebuf::filebuf()
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufDeletingDtor = S3RE_CODE(0x0061ce16, Host_Filebuf_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufCtorFd = S3RE_CODE(0x0061ce32, Host_Filebuf_CtorFd);         // filebuf::filebuf(int fd)
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufDtor = S3RE_CODE(0x0061ce51, Host_Filebuf_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufClose = S3RE_CODE(0x0061cea8, Host_Filebuf_Close);          // filebuf::close
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufOverflow = S3RE_CODE(0x0061cf0b, Host_Filebuf_Overflow);
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufUnderflow = S3RE_CODE(0x0061cf7c, Host_Filebuf_Underflow);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufInAvail = S3RE_CODE(0x0061d00c, Host_Streambuf_InAvail);      // streambuf::in_avail
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufSeekoff = S3RE_CODE(0x0061d01c, Host_Filebuf_Seekoff);
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufSync = S3RE_CODE(0x0061d060, Host_Filebuf_Sync);
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufSetbuf = S3RE_CODE(0x0061d13b, Host_Filebuf_Setbuf);
inline S3RE_CODE_CONSTANT std::uintptr_t kMtLockInit = S3RE_CODE(0x0061d19f, Host_MtLockInit);            // _mtlockinit (InitializeCriticalSection)
inline S3RE_CODE_CONSTANT std::uintptr_t kMtLockTerm = S3RE_CODE(0x0061d1aa, Host_MtLockTerm);            // _mtlockterm (DeleteCriticalSection)
inline S3RE_CODE_CONSTANT std::uintptr_t kMtLock = S3RE_CODE(0x0061d1b5, Host_MtLock);                // _mtlock (EnterCriticalSection)
inline S3RE_CODE_CONSTANT std::uintptr_t kMtUnlock = S3RE_CODE(0x0061d1c0, Host_MtUnlock);              // _mtunlock (LeaveCriticalSection)
inline S3RE_CODE_CONSTANT std::uintptr_t kFstreamCtor = S3RE_CODE(0x0061d1cb, Host_Fstream_Ctor);           // fstream::fstream()
inline S3RE_CODE_CONSTANT std::uintptr_t kFstreamDeletingDtor = S3RE_CODE(0x0061d261, Host_Fstream_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kFstreamDtor = S3RE_CODE(0x0061d28c, Host_Fstream_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kFstreamOpen = S3RE_CODE(0x0061d29f, Host_Fstream_Open);           // fstream::open
inline S3RE_CODE_CONSTANT std::uintptr_t kFstreamClose = S3RE_CODE(0x0061d2f2, Host_Fstream_Close);          // fstream::close
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamWrite = S3RE_CODE(0x0061d34a, Host_Ostream_Write);          // ostream::write
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamIsfx = S3RE_CODE(0x0061d38d, Host_Istream_Isfx);           // istream::isfx
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamSeekgPos = S3RE_CODE(0x0061d3c2, Host_Istream_SeekgPos);       // istream::seekg(streampos)
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamSeekgOff = S3RE_CODE(0x0061d42a, Host_Istream_SeekgOff);       // istream::seekg(streamoff, seek_dir)
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamTellg = S3RE_CODE(0x0061d496, Host_Istream_Tellg);
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamRead = S3RE_CODE(0x0061d500, Host_Istream_Read);           // istream::read
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamSeekpPos = S3RE_CODE(0x0061d548, Host_Ostream_SeekpPos);       // ostream::seekp(streampos)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamSeekpOff = S3RE_CODE(0x0061d5b0, Host_Ostream_SeekpOff);       // ostream::seekp(streamoff, seek_dir)
inline S3RE_CODE_CONSTANT std::uintptr_t kInitCerr = S3RE_CODE(0x0061d626, Host_InitCerr);
inline S3RE_CODE_CONSTANT std::uintptr_t kInitCerrIostreamInit = S3RE_CODE(0x0061d697, Host_InitCerrIostreamInit);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufDeletingDtor = S3RE_CODE(0x0061d6d0, Host_Strstreambuf_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufCtor = S3RE_CODE(0x0061d6ec, Host_Strstreambuf_Ctor);      // strstreambuf(char*, int, char*)
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufDtor = S3RE_CODE(0x0061d78b, Host_Strstreambuf_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufStr = S3RE_CODE(0x0061d7dd, Host_Strstreambuf_Str);       // strstreambuf::str
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufDoallocate = S3RE_CODE(0x0061d7e5, Host_Strstreambuf_Doallocate);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufSetbuf = S3RE_CODE(0x0061d8ee, Host_Strstreambuf_Setbuf);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufOverflow = S3RE_CODE(0x0061d8fe, Host_Strstreambuf_Overflow);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufUnderflow = S3RE_CODE(0x0061d975, Host_Strstreambuf_Underflow);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufSync = S3RE_CODE(0x0061d9b2, Host_Strstreambuf_Sync);      // returns 0 (3 bytes)
inline S3RE_CODE_CONSTANT std::uintptr_t kStrstreambufSeekoff = S3RE_CODE(0x0061d9b5, Host_Strstreambuf_Seekoff);
inline S3RE_CODE_CONSTANT std::uintptr_t kOstrstreamDeletingDtor = S3RE_CODE(0x0061da83, Host_Ostrstream_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kOstrstreamCtor = S3RE_CODE(0x0061daae, Host_Ostrstream_Ctor);        // ostrstream(char*, int, int)
inline S3RE_CODE_CONSTANT std::uintptr_t kOstrstreamDtor = S3RE_CODE(0x0061db5c, Host_Ostrstream_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutUnsignedLong = S3RE_CODE(0x0061db6f, Host_Ostream_PutUnsignedLong);  // operator<<(unsigned long) ("%lu")
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutPointer = S3RE_CODE(0x0061dc13, Host_Ostream_PutPointer);     // operator<<(const void*) ("%p")
inline S3RE_CODE_CONSTANT std::uintptr_t kOstreamPutUnsigned = S3RE_CODE(0x0061dc8f, Host_Ostream_PutUnsigned);    // operator<<(unsigned int) ("%u")
inline S3RE_CODE_CONSTANT std::uintptr_t kFilebufOpen = S3RE_CODE(0x0061dd3a, Host_Filebuf_Open);           // filebuf::open
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufCtor = S3RE_CODE(0x0061deb0, Host_Streambuf_Ctor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufDeletingDtor = S3RE_CODE(0x0061deef, Host_Streambuf_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufDtor = S3RE_CODE(0x0061df0b, Host_Streambuf_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSetbuf = S3RE_CODE(0x0061df3b, Host_Streambuf_Setbuf);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufXsputn = S3RE_CODE(0x0061df6f, Host_Streambuf_Xsputn);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufXsgetn = S3RE_CODE(0x0061dfc5, Host_Streambuf_Xsgetn);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSync = S3RE_CODE(0x0061e05c, Host_Streambuf_Sync);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufAllocate = S3RE_CODE(0x0061e073, Host_Streambuf_Allocate);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufDoallocate = S3RE_CODE(0x0061e091, Host_Streambuf_Doallocate);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSetb = S3RE_CODE(0x0061e0be, Host_Streambuf_Setb);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSeekoff = S3RE_CODE(0x0061e0ee, Host_Streambuf_Seekoff);      // returns EOF (6 bytes)
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSeekpos = S3RE_CODE(0x0061e0f4, Host_Streambuf_Seekpos);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufPbackfail = S3RE_CODE(0x0061e106, Host_Streambuf_Pbackfail);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSputbackc = S3RE_CODE(0x0061e162, Host_Streambuf_Sputbackc);
inline S3RE_CODE_CONSTANT std::uintptr_t kIostreamDeletingDtor = S3RE_CODE(0x0061e187, Host_Iostream_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kIostreamCtor = S3RE_CODE(0x0061e1b2, Host_Iostream_Ctor);          // iostream::iostream(streambuf*)
inline S3RE_CODE_CONSTANT std::uintptr_t kIostreamDtor = S3RE_CODE(0x0061e227, Host_Iostream_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSnextc = S3RE_CODE(0x0061e274, Host_Streambuf_Snextc);
inline S3RE_CODE_CONSTANT std::uintptr_t kStreambufSgetc = S3RE_CODE(0x0061e2c0, Host_Streambuf_Sgetc);
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamDeletingDtor = S3RE_CODE(0x0061e2e5, Host_Istream_DeletingDtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamCtor = S3RE_CODE(0x0061e310, Host_Istream_Ctor);           // istream::istream(streambuf*)
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamDtor = S3RE_CODE(0x0061e386, Host_Istream_Dtor);
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamIpfx = S3RE_CODE(0x0061e395, Host_Istream_Ipfx);           // istream::ipfx(int)
inline S3RE_CODE_CONSTANT std::uintptr_t kIstreamEatwhite = S3RE_CODE(0x0061e476, Host_Istream_Eatwhite);       // istream::eatwhite

// Outside the family (verified replacements, or the C runtime).
inline S3RE_CODE_CONSTANT std::uintptr_t kSprintf = S3RE_CODE(0x0061f27e, Crt_sprintf);
inline S3RE_CODE_CONSTANT std::uintptr_t kStrlen = S3RE_CODE(0x00622c50, Crt_strlen);
inline S3RE_CODE_CONSTANT std::uintptr_t kMemmove = S3RE_CODE(0x0061e860, Crt_memmove);
inline S3RE_CODE_CONSTANT std::uintptr_t kIsspace = S3RE_CODE(0x0061f84c, Crt_isspace);
inline S3RE_CODE_CONSTANT std::uintptr_t kFflush = S3RE_CODE(0x00622ac7, HostCrt_Fflush);  // platform (stdio): only with ios::stdio set
}  // namespace addr

Istream* __fastcall Host_Istream_Read(Istream* self, void* edx, char* out, std::int32_t count);
Ostream* __fastcall Host_Ostream_Write(Ostream* self, void* edx, const char* data, std::int32_t count);

// Read and write a block of memory of any type (istream::read 0x61d500,
// ostream::write 0x61d34a, which count it in characters).
inline Istream* ReadBlock(Istream* stream, void* out, std::int32_t count) {
    return S3RE_CALL(addr::kIstreamRead, Host_Istream_Read)(stream, nullptr, static_cast<char*>(out), count);
}
inline Ostream* WriteBlock(Ostream* stream, const void* data, std::int32_t count) {
    return S3RE_CALL(addr::kOstreamWrite, Host_Ostream_Write)(stream, nullptr, static_cast<const char*>(data), count);
}

#if S3RE_WITH_TESTS
// The host versions of this family, for the tests (which patch the
// originals to them, the way the host's jumps do).
struct HostEntry {
    std::uintptr_t address;
    const void* function;
    const char* name;
};
std::vector<HostEntry>& HostEntries();

struct HostEntryRegistrar {
    HostEntryRegistrar(std::uintptr_t address, const void* function, const char* name) {
        HostEntries().push_back({address, function, name});
    }
};
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6::old_ios

// S3RE_HOST_CRT plus the family's own list (for the tests).
#if S3RE_WITH_TESTS
#define S3RE_HOST_IOS(address, name, function)                                                       \
    S3RE_HOST_CRT(address, name, function);                                                         \
    static ::s3re::msvc6::old_ios::HostEntryRegistrar s3re_host_ios_##name{                         \
        address, reinterpret_cast<const void*>(&function), #name}
#else
#define S3RE_HOST_IOS(address, name, function) S3RE_HOST_CRT(address, name, function)
#endif
