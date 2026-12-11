#pragma once

// The old (pre-standard) MSVC 6 iostream library (MSVCIRT, statically
// linked into S3.EXE at 0x61c4f0..0x61e4ee): object layouts, addresses and
// call helpers shared by the host versions (host_crt_iostream.cpp,
// host_crt_streambuf.cpp; installed only in host mode, S3RE_HOST_CRT) and
// their tests (host_crt_iostream_tests.cpp).
//
// The objects keep MSVCIRT's layouts, because our verified code (the
// config writer, CEventFile, the chat log, the crash reports) creates and
// uses them that way:
//
//   ios (0x50)          vtable, bp, state, ..., x_flags +0x24, x_width
//                       +0x30, LockFlg +0x34, x_lock (CRITICAL_SECTION) +0x38
//   streambuf (0x4c)    vtable, _fAlloc, _fUnbuf, x_lastc, the base/put/get
//                       pointers +0x10..+0x2c, LockFlg +0x30, lock +0x34
//   filebuf (0x54)      streambuf + x_fd +0x4c, x_fOpened +0x50
//   strstreambuf (0x64) streambuf + x_dynamic, x_bufmin, _fConst, x_static,
//                       x_alloc, x_free
//   ostream             vbptr, x_floatused; ios at the vbtable's offset (8)
//   istream             vbptr, _fGline, x_gcount; ios at +0xc
//   iostream / fstream  istream part +0, ostream part +0xc, ios at +0x14
//   ofstream, ostrstream, ostream_withassign: an ostream, ios at +8
//
// A class with the virtual base ios gets its destructors' `this` at
// "its part + the vbtable's ios offset" (MSVC's convention for virtual
// destructors introduced by a virtual base); IosOfDestructorThis undoes it.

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

inline constexpr std::size_t kCriticalSectionSize = 0x18;  // a 32-bit CRITICAL_SECTION

#pragma pack(push, 1)
struct Streambuf {
    std::uint32_t vtable;                          // 0x00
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
static_assert(sizeof(Streambuf) == 0x4c);
static_assert(offsetof(Streambuf, base) == 0x10);
static_assert(offsetof(Streambuf, egptr) == 0x2c);
static_assert(offsetof(Streambuf, lock) == 0x34);

struct Filebuf : Streambuf {
    std::int32_t fd;      // 0x4c x_fd (-1: closed)
    std::int32_t opened;  // 0x50 x_fOpened: opened by open(), closed by the destructor
};
static_assert(sizeof(Filebuf) == 0x54);
static_assert(offsetof(Filebuf, fd) == 0x4c);

using StrstreamAlloc = void*(__cdecl*)(std::int32_t size);
using StrstreamFree = void(__cdecl*)(void* block);

struct Strstreambuf : Streambuf {
    std::int32_t dynamic;       // 0x4c x_dynamic: grows (and frees its buffer)
    std::int32_t bufferMin;     // 0x50 x_bufmin
    std::int32_t constant;      // 0x54 _fConst (not used here)
    std::int32_t isStatic;      // 0x58 x_static
    StrstreamAlloc alloc;       // 0x5c x_alloc (null: operator new)
    StrstreamFree free;         // 0x60 x_free (null: operator delete)
};
static_assert(sizeof(Strstreambuf) == 0x64);
static_assert(offsetof(Strstreambuf, alloc) == 0x5c);

struct Ostream;

struct Ios {
    std::uint32_t vtable;                      // 0x00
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
static_assert(sizeof(Ios) == 0x50);
static_assert(offsetof(Ios, flags) == 0x24);
static_assert(offsetof(Ios, width) == 0x30);
static_assert(offsetof(Ios, lock) == 0x38);

// The parts before the virtual base. vbtable[1]: the offset of ios.
struct Ostream {
    const std::int32_t* vbtable;  // 0x00
    std::int32_t floatUsed;       // 0x04 x_floatused
};
struct Istream {
    const std::int32_t* vbtable;  // 0x00
    std::int32_t getLine;         // 0x04 _fGline
    std::int32_t gcount;          // 0x08 x_gcount
};
#pragma pack(pop)

inline constexpr std::size_t kOstreamIos = 8;    // ostream and the classes built on it
inline constexpr std::size_t kIstreamIos = 0xc;  // istream
inline constexpr std::size_t kIostreamOstreamPart = 0xc;
inline constexpr std::size_t kIostreamIos = 0x14;  // iostream, fstream
inline constexpr std::size_t kOstreamSize = kOstreamIos + sizeof(Ios);     // 0x58
inline constexpr std::size_t kIstreamSize = kIstreamIos + sizeof(Ios);     // 0x5c
inline constexpr std::size_t kIostreamSize = kIostreamIos + sizeof(Ios);   // 0x64

// The ios of a stream (through its vbptr at +0).
inline Ios* IosOf(void* stream) {
    const std::int32_t* vbtable = *static_cast<const std::int32_t* const*>(stream);
    return reinterpret_cast<Ios*>(static_cast<char*>(stream) + vbtable[1]);
}

// A destructor's `this` (part + ios offset) back to its part.
inline void* PartOfDestructorThis(void* self, std::size_t iosOffset) {
    return static_cast<char*>(self) - iosOffset;
}

// streambuf's virtual functions (vtable slots).
enum class Slot : int {
    DeletingDestructor = 0,
    Sync = 1,
    Setbuf = 2,
    Seekoff = 3,
    Seekpos = 4,
    Xsputn = 5,
    Xsgetn = 6,
    Overflow = 7,
    Underflow = 8,
    Pbackfail = 9,
    Doallocate = 10,
};

// A thiscall through the object's vtable.
template <typename R, typename... A>
R Virtual(void* object, Slot slot, A... args) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>(vtable[static_cast<int>(slot)])(object, nullptr,
                                                                                             args...);
}

// A thiscall / cdecl of an S3.EXE function through its address (the
// family's own functions too, so that a test can see the calls and the
// host's jumps lead to our versions).
template <typename R, typename... A>
R CallThis(std::uintptr_t address, void* self, A... args) {
    return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>(address)(self, nullptr, args...);
}
template <typename R, typename... A>
R CallCdecl(std::uintptr_t address, A... args) {
    return reinterpret_cast<R(__cdecl*)(A...)>(address)(args...);
}

// The family's functions (S3.EXE addresses). Names follow MSVCIRT.
namespace addr {
inline constexpr std::uintptr_t kOstreamPutChar = 0x0061c4f0;        // ostream::operator<<(unsigned char)
inline constexpr std::uintptr_t kStreambufSputc = 0x0061c56c;        // streambuf::sputc
inline constexpr std::uintptr_t kOstreamOpfx = 0x0061c58e;           // ostream::opfx
inline constexpr std::uintptr_t kOstreamOsfx = 0x0061c602;           // ostream::osfx
inline constexpr std::uintptr_t kOstreamPutText = 0x0061c6b2;        // ostream::operator<<(const char*)
inline constexpr std::uintptr_t kOstreamFlush = 0x0061c6db;          // ostream::flush
inline constexpr std::uintptr_t kOstreamDeletingDtor = 0x0061c763;   // ostream, vtable slot 0
inline constexpr std::uintptr_t kOstreamCtor = 0x0061c78e;           // ostream::ostream(streambuf*)
inline constexpr std::uintptr_t kOstreamDtor = 0x0061c7f3;           // ostream::~ostream
inline constexpr std::uintptr_t kOstreamWithassignDeletingDtor = 0x0061c802;
inline constexpr std::uintptr_t kOstreamWithassignCtor = 0x0061c82d;  // ostream_withassign(streambuf*)
inline constexpr std::uintptr_t kOstreamWithassignDtor = 0x0061c88b;
inline constexpr std::uintptr_t kOstreamWritepad = 0x0061c89e;       // ostream::writepad
inline constexpr std::uintptr_t kInitCout = 0x0061ca14;
inline constexpr std::uintptr_t kInitCoutIostreamInit = 0x0061ca85;
inline constexpr std::uintptr_t kIostreamInitCtor = 0x0061cabe;      // Iostream_init(ios&, int)
inline constexpr std::uintptr_t kIosSetfOr = 0x0061caec;             // ios::setf(long)
inline constexpr std::uintptr_t kIostreamInitDtor = 0x0061cb23;      // ~Iostream_init (ret)
inline constexpr std::uintptr_t kIosCtor = 0x0061cb24;               // ios::ios()
inline constexpr std::uintptr_t kIosDeletingDtor = 0x0061cb82;
inline constexpr std::uintptr_t kIosDtor = 0x0061cb9e;               // ios::~ios
inline constexpr std::uintptr_t kIosInit = 0x0061cbe8;               // ios::init(streambuf*)
inline constexpr std::uintptr_t kOstreamPutInt = 0x0061cc17;         // ostream::operator<<(int) ("%d")
inline constexpr std::uintptr_t kOfstreamCtor = 0x0061ccc8;          // ofstream::ofstream()
inline constexpr std::uintptr_t kOfstreamDeletingDtor = 0x0061cd4e;
inline constexpr std::uintptr_t kOfstreamDtor = 0x0061cd79;
inline constexpr std::uintptr_t kIosClear = 0x0061cd8c;              // ios::clear(int)
inline constexpr std::uintptr_t kOfstreamOpen = 0x0061cdba;          // ofstream::open
inline constexpr std::uintptr_t kFilebufCtor = 0x0061cdfc;           // filebuf::filebuf()
inline constexpr std::uintptr_t kFilebufDeletingDtor = 0x0061ce16;
inline constexpr std::uintptr_t kFilebufCtorFd = 0x0061ce32;         // filebuf::filebuf(int fd)
inline constexpr std::uintptr_t kFilebufDtor = 0x0061ce51;
inline constexpr std::uintptr_t kFilebufClose = 0x0061cea8;          // filebuf::close
inline constexpr std::uintptr_t kFilebufOverflow = 0x0061cf0b;
inline constexpr std::uintptr_t kFilebufUnderflow = 0x0061cf7c;
inline constexpr std::uintptr_t kStreambufInAvail = 0x0061d00c;      // streambuf::in_avail
inline constexpr std::uintptr_t kFilebufSeekoff = 0x0061d01c;
inline constexpr std::uintptr_t kFilebufSync = 0x0061d060;
inline constexpr std::uintptr_t kFilebufSetbuf = 0x0061d13b;
inline constexpr std::uintptr_t kMtLockInit = 0x0061d19f;            // _mtlockinit (InitializeCriticalSection)
inline constexpr std::uintptr_t kMtLockTerm = 0x0061d1aa;            // _mtlockterm (DeleteCriticalSection)
inline constexpr std::uintptr_t kMtLock = 0x0061d1b5;                // _mtlock (EnterCriticalSection)
inline constexpr std::uintptr_t kMtUnlock = 0x0061d1c0;              // _mtunlock (LeaveCriticalSection)
inline constexpr std::uintptr_t kFstreamCtor = 0x0061d1cb;           // fstream::fstream()
inline constexpr std::uintptr_t kFstreamDeletingDtor = 0x0061d261;
inline constexpr std::uintptr_t kFstreamDtor = 0x0061d28c;
inline constexpr std::uintptr_t kFstreamOpen = 0x0061d29f;           // fstream::open
inline constexpr std::uintptr_t kFstreamClose = 0x0061d2f2;          // fstream::close
inline constexpr std::uintptr_t kOstreamWrite = 0x0061d34a;          // ostream::write
inline constexpr std::uintptr_t kIstreamIsfx = 0x0061d38d;           // istream::isfx
inline constexpr std::uintptr_t kIstreamSeekgPos = 0x0061d3c2;       // istream::seekg(streampos)
inline constexpr std::uintptr_t kIstreamSeekgOff = 0x0061d42a;       // istream::seekg(streamoff, seek_dir)
inline constexpr std::uintptr_t kIstreamTellg = 0x0061d496;
inline constexpr std::uintptr_t kIstreamRead = 0x0061d500;           // istream::read
inline constexpr std::uintptr_t kOstreamSeekpPos = 0x0061d548;       // ostream::seekp(streampos)
inline constexpr std::uintptr_t kOstreamSeekpOff = 0x0061d5b0;       // ostream::seekp(streamoff, seek_dir)
inline constexpr std::uintptr_t kInitCerr = 0x0061d626;
inline constexpr std::uintptr_t kInitCerrIostreamInit = 0x0061d697;
inline constexpr std::uintptr_t kStrstreambufDeletingDtor = 0x0061d6d0;
inline constexpr std::uintptr_t kStrstreambufCtor = 0x0061d6ec;      // strstreambuf(char*, int, char*)
inline constexpr std::uintptr_t kStrstreambufDtor = 0x0061d78b;
inline constexpr std::uintptr_t kStrstreambufStr = 0x0061d7dd;       // strstreambuf::str
inline constexpr std::uintptr_t kStrstreambufDoallocate = 0x0061d7e5;
inline constexpr std::uintptr_t kStrstreambufSetbuf = 0x0061d8ee;
inline constexpr std::uintptr_t kStrstreambufOverflow = 0x0061d8fe;
inline constexpr std::uintptr_t kStrstreambufUnderflow = 0x0061d975;
inline constexpr std::uintptr_t kStrstreambufSync = 0x0061d9b2;      // returns 0 (3 bytes)
inline constexpr std::uintptr_t kStrstreambufSeekoff = 0x0061d9b5;
inline constexpr std::uintptr_t kOstrstreamDeletingDtor = 0x0061da83;
inline constexpr std::uintptr_t kOstrstreamCtor = 0x0061daae;        // ostrstream(char*, int, int)
inline constexpr std::uintptr_t kOstrstreamDtor = 0x0061db5c;
inline constexpr std::uintptr_t kOstreamPutUnsignedLong = 0x0061db6f;  // operator<<(unsigned long) ("%lu")
inline constexpr std::uintptr_t kOstreamPutPointer = 0x0061dc13;     // operator<<(const void*) ("%p")
inline constexpr std::uintptr_t kOstreamPutUnsigned = 0x0061dc8f;    // operator<<(unsigned int) ("%u")
inline constexpr std::uintptr_t kFilebufOpen = 0x0061dd3a;           // filebuf::open
inline constexpr std::uintptr_t kStreambufCtor = 0x0061deb0;
inline constexpr std::uintptr_t kStreambufDeletingDtor = 0x0061deef;
inline constexpr std::uintptr_t kStreambufDtor = 0x0061df0b;
inline constexpr std::uintptr_t kStreambufSetbuf = 0x0061df3b;
inline constexpr std::uintptr_t kStreambufXsputn = 0x0061df6f;
inline constexpr std::uintptr_t kStreambufXsgetn = 0x0061dfc5;
inline constexpr std::uintptr_t kStreambufSync = 0x0061e05c;
inline constexpr std::uintptr_t kStreambufAllocate = 0x0061e073;
inline constexpr std::uintptr_t kStreambufDoallocate = 0x0061e091;
inline constexpr std::uintptr_t kStreambufSetb = 0x0061e0be;
inline constexpr std::uintptr_t kStreambufSeekoff = 0x0061e0ee;      // returns EOF (6 bytes)
inline constexpr std::uintptr_t kStreambufSeekpos = 0x0061e0f4;
inline constexpr std::uintptr_t kStreambufPbackfail = 0x0061e106;
inline constexpr std::uintptr_t kStreambufSputbackc = 0x0061e162;
inline constexpr std::uintptr_t kIostreamDeletingDtor = 0x0061e187;
inline constexpr std::uintptr_t kIostreamCtor = 0x0061e1b2;          // iostream::iostream(streambuf*)
inline constexpr std::uintptr_t kIostreamDtor = 0x0061e227;
inline constexpr std::uintptr_t kStreambufSnextc = 0x0061e274;
inline constexpr std::uintptr_t kStreambufSgetc = 0x0061e2c0;
inline constexpr std::uintptr_t kIstreamDeletingDtor = 0x0061e2e5;
inline constexpr std::uintptr_t kIstreamCtor = 0x0061e310;           // istream::istream(streambuf*)
inline constexpr std::uintptr_t kIstreamDtor = 0x0061e386;
inline constexpr std::uintptr_t kIstreamIpfx = 0x0061e395;           // istream::ipfx(int)
inline constexpr std::uintptr_t kIstreamEatwhite = 0x0061e476;       // istream::eatwhite

// Outside the family (verified replacements, or the C runtime).
inline constexpr std::uintptr_t kSprintf = 0x0061f27e;
inline constexpr std::uintptr_t kStrlen = 0x00622c50;
inline constexpr std::uintptr_t kMemmove = 0x0061e860;
inline constexpr std::uintptr_t kIsspace = 0x0061f84c;
inline constexpr std::uintptr_t kFflush = 0x00622ac7;  // platform (stdio): only with ios::stdio set
}  // namespace addr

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

}  // namespace s3re::msvc6::old_ios

// S3RE_HOST_CRT plus the family's own list.
#define S3RE_HOST_IOS(address, name, function)                                                       \
    S3RE_HOST_CRT(address, name, function);                                                         \
    static ::s3re::msvc6::old_ios::HostEntryRegistrar s3re_host_ios_##name{                         \
        address, reinterpret_cast<const void*>(&function), #name}
