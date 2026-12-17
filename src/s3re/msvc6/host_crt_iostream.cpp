// Host versions (S3RE_HOST_CRT, installed only in host mode; the injected
// build runs the original) of the old iostream library's streams: ios,
// ostream (with its number output), istream, iostream, ofstream, fstream,
// ostrstream, ostream_withassign, and the start-up of cout / cerr (MSVCIRT,
// statically linked into S3.EXE; layouts in msvc6/host_crt_iostream.h; the
// stream buffers are in host_crt_streambuf.cpp).
//
// Our verified code uses these streams for the config writer (ofstream),
// CEventFile (-record / -play, fstream), the lobby chat log, the -help text
// (cout), the crash reports (cerr, ostrstream). Same calling conventions,
// return values and object bytes as the originals; calls of the family's
// other functions go through their S3.EXE addresses (the host jumps them to
// our versions), virtual ones through the vtables.
//
// Thread locks: the streams keep MSVCIRT's critical sections in place
// (ios::x_lock, streambuf's lock, the static ios::x_lockc 0x7e9288), now
// plain Win32 critical sections through the host's _mtlock family.
//
// ostream::osfx with ios::stdio set flushes the C runtime's stdout and
// stderr (fflush 0x622ac7 on &_iob[1] / &_iob[2]); the game never sets that
// flag, and the call goes through the address like the original's, so it
// lands on the stdio family's host version if there is one.

#include "msvc6/host_crt_iostream.h"

#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "host/host_mode.h"
#include "msvc6/game_heap.h"

#include <cstring>

namespace s3re::msvc6::old_ios {

namespace {

constexpr std::int32_t kStdoutDescriptor = 1;
constexpr std::int32_t kStderrDescriptor = 2;
constexpr std::int32_t kDefaultPrecision = 6;
constexpr char kDefaultFill = ' ';
constexpr std::int32_t kStreamError = kFailBit | kBadBit;    // badbit | failbit (6)
constexpr std::int32_t kShortRead = kEofBit | kFailBit;      // eofbit | failbit (3)
constexpr std::int32_t kTieOnly = 0;   // Iostream_init's sflg: tie to cout
constexpr std::int32_t kUnitbufToo = 1;  // ... and unit-buffered (cerr)
constexpr std::int32_t kCoutAlone = -1;  // ... neither (cout)
constexpr std::size_t kNumberBufferSize = 12;  // the originals' text buffer for one number
constexpr std::size_t kFormatLength = 3;       // "%d", "%u", "%p" and the leaders: 3 bytes + NUL

void MtLock(std::uint8_t* lock) {
    CallCdecl<void>(addr::kMtLock, static_cast<void*>(lock));
}
void MtUnlock(std::uint8_t* lock) {
    CallCdecl<void>(addr::kMtUnlock, static_cast<void*>(lock));
}
void LockIos(Ios* ios) {
    if (ios->lockFlag < 0) {
        MtLock(ios->lock);
    }
}
void UnlockIos(Ios* ios) {
    if (ios->lockFlag < 0) {
        MtUnlock(ios->lock);
    }
}
void LockBuffer(Streambuf* buffer) {
    if (buffer->lockFlag < 0) {
        MtLock(buffer->lock);
    }
}
void UnlockBuffer(Streambuf* buffer) {
    if (buffer->lockFlag < 0) {
        MtUnlock(buffer->lock);
    }
}

void Clear(Ios* ios, std::int32_t state) {
    CallThis<void>(addr::kIosClear, ios, state);
}

// ios::setstate's inline form in the originals: state |= bits, no lock.
void AddState(Ios* ios, std::int32_t bits) {
    ios->state |= bits;
}

std::int32_t Opfx(Ostream* stream) {
    return CallThis<std::int32_t>(addr::kOstreamOpfx, stream);
}
void Osfx(Ostream* stream) {
    CallThis<void>(addr::kOstreamOsfx, stream);
}
void Writepad(Ostream* stream, const char* leader, const char* text) {
    CallThis<void*>(addr::kOstreamWritepad, stream, leader, text);
}
std::int32_t Sputc(Streambuf* buffer, std::int32_t c) {
    return CallThis<std::int32_t>(addr::kStreambufSputc, buffer, c);
}

// A copy of a 3-byte format or leader text, NUL-terminated (the originals
// copy them to the stack and change single characters).
struct ShortText {
    char text[kFormatLength + 1];
};
ShortText CopyShortText(const char* source) {
    ShortText copy{};
    std::memcpy(copy.text, source, kFormatLength);
    copy.text[kFormatLength] = '\0';
    return copy;
}

// The hex digit case the number output uses: 'X' with ios::uppercase, else 'x'.
char HexLetter(std::uint32_t flags) {
    return static_cast<char>((~(flags >> 4) & 0x20) | 'X');  // 0x61cc62
}

}  // namespace

// ---------------------------------------------------------------------------
// ios
// ---------------------------------------------------------------------------

// Purpose: Old iostream: constructs a stream's ios base (no buffer: badbit;
// precision 6, fill ' ', locking on; the first ios also creates the static
// lock).
Ios* __fastcall Host_Ios_Ctor(Ios* self, void*) {
    self->lockFlag = -1;
    self->bp = nullptr;
    self->ispecial = 0;
    self->ospecial = 0;
    self->tie = nullptr;
    self->flags = 0;
    self->width = 0;
    self->deleteBuffer = 0;
    self->vtable = game::vtables::kOldIos;
    self->state = kBadBit;
    self->precision = kDefaultPrecision;
    self->fill = kDefaultFill;
    CallCdecl<void>(addr::kMtLockInit, static_cast<void*>(self->lock));
    if (game::g_iosStaticLockUsers.get()++ == 0) {
        CallCdecl<void>(addr::kMtLockInit, static_cast<void*>(&game::g_iosStaticLock.get()));
    }
    return self;
}

// Purpose: Old iostream: destroys a stream's ios base (its locks; its buffer
// when it owns it).
void __fastcall Host_Ios_Dtor(Ios* self, void*) {
    self->lockFlag = -1;
    self->vtable = game::vtables::kOldIos;
    if (--game::g_iosStaticLockUsers.get() == 0) {
        CallCdecl<void>(addr::kMtLockTerm, static_cast<void*>(&game::g_iosStaticLock.get()));
    }
    CallCdecl<void>(addr::kMtLockTerm, static_cast<void*>(self->lock));
    if (self->deleteBuffer != 0 && self->bp != nullptr) {
        Virtual<void*>(self->bp, Slot::DeletingDestructor, 1u);
    }
    self->bp = nullptr;
    self->state = kBadBit;
}

// Purpose: Old iostream: ios's deleting destructor (vtable slot 0).
Ios* __fastcall Host_Ios_DeletingDtor(Ios* self, void*, std::uint32_t flags) {
    S3RE_CALL(addr::kIosDtor, Host_Ios_Dtor)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Old iostream: attaches a stream buffer (deleting an owned old
// one); badbit when there is none.
void __fastcall Host_Ios_Init(Ios* self, void*, Streambuf* buffer) {
    if (self->deleteBuffer != 0 && self->bp != nullptr) {
        Virtual<void*>(self->bp, Slot::DeletingDestructor, 1u);
    }
    self->bp = buffer;
    if (buffer != nullptr) {
        self->state &= ~kBadBit;
    } else {
        self->state |= kBadBit;
    }
}

// Purpose: Old iostream: sets format flags (ios::setf(long)); the old ones.
std::uint32_t __fastcall Host_Ios_SetfOr(Ios* self, void*, std::uint32_t flags) {
    LockIos(self);
    const std::uint32_t old = self->flags;
    self->flags = old | flags;
    UnlockIos(self);
    return old;
}

// Purpose: Old iostream: sets a stream's state (ios::clear).
void __fastcall Host_Ios_Clear(Ios* self, void*, std::int32_t state) {
    LockIos(self);
    self->state = state;
    UnlockIos(self);
}

S3RE_HOST_IOS(0x0061cb24, ios_ctor, Host_Ios_Ctor);
S3RE_HOST_IOS(0x0061cb9e, ios_dtor, Host_Ios_Dtor);
S3RE_HOST_IOS(0x0061cb82, ios_deleting_dtor, Host_Ios_DeletingDtor);
S3RE_HOST_IOS(0x0061cbe8, ios_init, Host_Ios_Init);
S3RE_HOST_IOS(0x0061caec, ios_setf_or, Host_Ios_SetfOr);
S3RE_HOST_IOS(0x0061cd8c, ios_clear, Host_Ios_Clear);

// ---------------------------------------------------------------------------
// ostream
// ---------------------------------------------------------------------------

// Purpose: Old iostream: before output: locks the stream, flushes the tied
// stream, locks the buffer; 0 (and failbit) when the stream is in error.
std::int32_t __fastcall Host_Ostream_Opfx(Ostream* self, void*) {
    Ios* ios = IosOf(self);
    LockIos(ios);
    if (ios->state != 0) {
        AddState(ios, kFailBit);
        UnlockIos(ios);
        return 0;
    }
    if (ios->tie != nullptr) {
        CallThis<Ostream*>(addr::kOstreamFlush, ios->tie);
    }
    LockBuffer(IosOf(self)->bp);
    return 1;
}

// Purpose: Old iostream: after output: resets the width, flushes unit
// buffered (and stdio) streams, unlocks.
void __fastcall Host_Ostream_Osfx(Ostream* self, void*) {
    Ios* ios = IosOf(self);
    ios->width = 0;
    if ((ios->flags & kUnitbuf) != 0 && Virtual<std::int32_t>(ios->bp, Slot::Sync) == kEof) {
        ios->state = kStreamError;  // assigned, as the original
    }
    if ((ios->flags & kStdio) != 0) {
        if (CallCdecl<std::int32_t>(addr::kFflush, static_cast<void*>(&game::g_crtStdout.get())) == kEof) {
            AddState(ios, kFailBit);
        }
        if (CallCdecl<std::int32_t>(addr::kFflush, static_cast<void*>(&game::g_crtStderr.get())) == kEof) {
            AddState(ios, kFailBit);
        }
    }
    UnlockBuffer(ios->bp);
    UnlockIos(ios);
}

// Purpose: Old iostream: writes out a stream's buffer (ostream::flush).
Ostream* __fastcall Host_Ostream_Flush(Ostream* self, void*) {
    Ios* ios = IosOf(self);
    LockIos(ios);
    LockBuffer(ios->bp);
    if (Virtual<std::int32_t>(ios->bp, Slot::Sync) == kEof) {
        AddState(ios, kFailBit);
    }
    UnlockBuffer(ios->bp);
    UnlockIos(ios);
    return self;
}

// Purpose: Old iostream: writes a leader ("0x", "+") and a text padded to
// the stream's width (fill before, between or after, by the adjust flags).
Ostream* __fastcall Host_Ostream_Writepad(Ostream* self, void*, const char* leader, const char* text) {
    const auto leaderLength = static_cast<std::int32_t>(CallCdecl<std::uint32_t>(addr::kStrlen, leader));
    const auto textLength = static_cast<std::int32_t>(CallCdecl<std::uint32_t>(addr::kStrlen, text));
    Ios* ios = IosOf(self);
    // Unsigned compare, as the original (a negative width pads nothing).
    std::int32_t pad = static_cast<std::uint32_t>(ios->width) > static_cast<std::uint32_t>(textLength + leaderLength)
                           ? ios->width - textLength - leaderLength
                           : 0;
    auto putFill = [&] {
        Ios* streamIos = IosOf(self);
        if (Sputc(streamIos->bp, static_cast<std::uint8_t>(streamIos->fill)) == kEof) {
            AddState(IosOf(self), kStreamError);
        }
    };
    if ((ios->flags & (kLeft | kInternal)) == 0) {
        // 0x61c8e7: right-adjusted: the fill first (pad ends at -1).
        const std::int32_t count = pad--;
        if (count > 0) {
            for (std::uint32_t n = static_cast<std::uint32_t>(count); n != 0; --n) {
                putFill();
                --pad;
            }
        }
    }
    if (leaderLength != 0 &&
        Virtual<std::int32_t>(IosOf(self)->bp, Slot::Xsputn, leader, leaderLength) != leaderLength) {
        AddState(IosOf(self), kStreamError);
    }
    if ((IosOf(self)->flags & kInternal) != 0) {
        const std::int32_t count = pad--;
        if (count > 0) {
            for (std::uint32_t n = static_cast<std::uint32_t>(count); n != 0; --n) {
                putFill();
                --pad;
            }
        }
    }
    if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Xsputn, text, textLength) != textLength) {
        AddState(IosOf(self), kStreamError);
    }
    if ((IosOf(self)->flags & kLeft) != 0 && pad > 0) {
        for (std::uint32_t n = static_cast<std::uint32_t>(pad); n != 0; --n) {
            putFill();
        }
    }
    return self;
}

// Purpose: Old iostream: writes one character (padded to the width), e.g.
// the line ends of the -help text and the crash report.
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c) {
    if (Opfx(self) == 0) {
        return self;
    }
    Ios* ios = IosOf(self);
    const auto character = static_cast<std::uint8_t>(c);
    if (ios->width != 0) {
        const char text[2] = {static_cast<char>(character), '\0'};
        Writepad(self, game::texts::kEmpty, text);
    } else if (Sputc(ios->bp, character) == kEof) {
        Streambuf* buffer = IosOf(self)->bp;
        if (Virtual<std::int32_t>(buffer, Slot::Overflow, static_cast<std::int32_t>(character)) == kEof) {
            AddState(IosOf(self), kStreamError);
        }
    }
    Osfx(self);
    return self;
}

// Purpose: Old iostream: writes a C string (padded to the width).
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text) {
    if (Opfx(self) != 0) {
        Writepad(self, game::texts::kEmpty, text);
        Osfx(self);
    }
    return self;
}

// Purpose: Old iostream: writes a block of characters (ostream::write).
Ostream* __fastcall Host_Ostream_Write(Ostream* self, void*, const char* data, std::int32_t count) {
    if (Opfx(self) != 0) {
        if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Xsputn, data, count) != count) {
            AddState(IosOf(self), kStreamError);
        }
        Osfx(self);
    }
    return self;
}

namespace {

// The number output of operator<<(int / unsigned / unsigned long): the
// format's conversion letter at `letter` becomes 'o', 'x' or 'X' by the
// base flags (hex also sets the leader's second character); showbase puts
// '0' first in the leader; showpos '+' (signed: only above 0).
Ostream* PutNumber(Ostream* self, ShortText format, std::size_t letter, std::uint32_t value, bool positive,
                   bool needPositive) {
    ShortText leader = CopyShortText(game::texts::kIosNoLeader);
    if (Opfx(self) == 0) {
        return self;
    }
    if (value != 0) {
        const std::uint32_t flags = IosOf(self)->flags;
        if ((flags & (kHex | kOct)) != 0) {
            if ((flags & kHex) != 0) {
                const char x = HexLetter(flags);
                format.text[letter] = x;
                leader.text[1] = x;
            } else {
                format.text[letter] = 'o';
            }
            if ((IosOf(self)->flags & kShowbase) != 0) {
                leader.text[0] = '0';
            }
        } else if ((!needPositive || positive) && (flags & kShowpos) != 0) {
            leader.text[0] = '+';
        }
    }
    char buffer[kNumberBufferSize];
    CallCdecl<std::int32_t>(addr::kSprintf, buffer, static_cast<const char*>(format.text), value);
    Writepad(self, leader.text, buffer);
    Osfx(self);
    return self;
}

}  // namespace

// Purpose: Old iostream: writes an int ("%d"; hex / oct / showbase /
// showpos), e.g. the config writer's values.
Ostream* __fastcall Host_Ostream_PutInt(Ostream* self, void*, std::int32_t value) {
    return PutNumber(self, CopyShortText(game::texts::kDecimalFormat), 1, static_cast<std::uint32_t>(value),
                     value > 0, true);
}

// Purpose: Old iostream: writes an unsigned int ("%u").
Ostream* __fastcall Host_Ostream_PutUnsigned(Ostream* self, void*, std::uint32_t value) {
    return PutNumber(self, CopyShortText(game::texts::kFormatUnsigned), 1, value, true, false);
}

// Purpose: Old iostream: writes an unsigned long ("%lu").
Ostream* __fastcall Host_Ostream_PutUnsignedLong(Ostream* self, void*, std::uint32_t value) {
    ShortText format{};
    std::memcpy(format.text, game::texts::kFormatUnsignedLong.c_str(), sizeof(format.text));  // the dword "%lu\0"
    return PutNumber(self, format, 2, value, true, false);
}

// Purpose: Old iostream: writes a pointer ("0x" and "%p"; "0X" with
// ios::uppercase), e.g. addresses in the crash report.
Ostream* __fastcall Host_Ostream_PutPointer(Ostream* self, void*, const void* value) {
    const ShortText format = CopyShortText(game::texts::kFormatPointer);
    ShortText leader = CopyShortText(game::texts::kPointerLeader);
    if (Opfx(self) == 0) {
        return self;
    }
    if (value != nullptr && (IosOf(self)->flags & kUppercase) != 0) {
        leader.text[1] = 'X';
    }
    char buffer[kNumberBufferSize];
    CallCdecl<std::int32_t>(addr::kSprintf, buffer, static_cast<const char*>(format.text), value);
    Writepad(self, leader.text, buffer);
    Osfx(self);
    return self;
}

// Purpose: Old iostream: moves the put position (ostream::seekp(streampos)).
Ostream* __fastcall Host_Ostream_SeekpPos(Ostream* self, void*, std::int32_t position) {
    Streambuf* buffer = IosOf(self)->bp;
    LockBuffer(buffer);
    if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Seekpos, position, kModeOut) == kEof) {
        Ios* ios = IosOf(self);
        Clear(ios, ios->state | kFailBit);
    }
    UnlockBuffer(IosOf(self)->bp);
    return self;
}

// Purpose: Old iostream: moves the put position relative to the start,
// the current position or the end.
Ostream* __fastcall Host_Ostream_SeekpOff(Ostream* self, void*, std::int32_t offset, std::int32_t direction) {
    LockBuffer(IosOf(self)->bp);
    if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Seekoff, offset, direction, kModeOut) == kEof) {
        Ios* ios = IosOf(self);
        Clear(ios, ios->state | kFailBit);
    }
    UnlockBuffer(IosOf(self)->bp);
    return self;
}

// Purpose: Old iostream: constructs an ostream on a stream buffer (the most
// derived class also builds the ios base).
Ostream* __fastcall Host_Ostream_Ctor(Ostream* self, void*, Streambuf* buffer, std::int32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldOstream);
        CallThis<Ios*>(addr::kIosCtor, reinterpret_cast<char*>(self) + kOstreamIos);
    }
    IosOf(self)->vtable = game::vtables::kOldOstream;
    S3RE_CALL(addr::kIosInit, Host_Ios_Init)(IosOf(self), nullptr, buffer);
    self->floatUsed = 0;
    return self;
}

// Purpose: Old iostream: ostream's destructor (this: the part + 8).
void __fastcall Host_Ostream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kOstreamIos))->vtable = game::vtables::kOldOstream;
}

// Purpose: Old iostream: ostream's deleting destructor (vtable slot 0, in
// the ios part).
char* __fastcall Host_Ostream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kOstreamIos);
    S3RE_CALL(addr::kOstreamDtor, Host_Ostream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

S3RE_HOST_IOS(0x0061c58e, ostream_opfx, Host_Ostream_Opfx);
S3RE_HOST_IOS(0x0061c602, ostream_osfx, Host_Ostream_Osfx);
S3RE_HOST_IOS(0x0061c6db, ostream_flush, Host_Ostream_Flush);
S3RE_HOST_IOS(0x0061c89e, ostream_writepad, Host_Ostream_Writepad);
S3RE_HOST_IOS(0x0061c4f0, ostream_put_char, Host_Ostream_PutChar);
S3RE_HOST_IOS(0x0061c6b2, ostream_put_text, Host_Ostream_PutText);
S3RE_HOST_IOS(0x0061d34a, ostream_write, Host_Ostream_Write);
S3RE_HOST_IOS(0x0061cc17, ostream_put_int, Host_Ostream_PutInt);
S3RE_HOST_IOS(0x0061dc8f, ostream_put_unsigned, Host_Ostream_PutUnsigned);
S3RE_HOST_IOS(0x0061db6f, ostream_put_unsigned_long, Host_Ostream_PutUnsignedLong);
S3RE_HOST_IOS(0x0061dc13, ostream_put_pointer, Host_Ostream_PutPointer);
S3RE_HOST_IOS(0x0061d548, ostream_seekp_pos, Host_Ostream_SeekpPos);
S3RE_HOST_IOS(0x0061d5b0, ostream_seekp_off, Host_Ostream_SeekpOff);
S3RE_HOST_IOS(0x0061c78e, ostream_ctor, Host_Ostream_Ctor);
S3RE_HOST_IOS(0x0061c7f3, ostream_dtor, Host_Ostream_Dtor);
S3RE_HOST_IOS(0x0061c763, ostream_deleting_dtor, Host_Ostream_DeletingDtor);

// ---------------------------------------------------------------------------
// istream
// ---------------------------------------------------------------------------

// Purpose: Old iostream: before input: locks the stream, flushes the tied
// stream (when the buffer holds fewer than `need` characters), locks the
// buffer, skips white space (need 0, ios::skipws); 0 when in error.
std::int32_t __fastcall Host_Istream_Ipfx(Istream* self, void*, std::int32_t need) {
    Ios* ios = IosOf(self);
    LockIos(ios);
    if (need != 0) {
        self->gcount = 0;
    }
    if (IosOf(self)->state != 0) {
        AddState(IosOf(self), kFailBit);
        UnlockIos(IosOf(self));
        return 0;
    }
    if (IosOf(self)->tie != nullptr &&
        (need == 0 || need > CallThis<std::int32_t>(addr::kStreambufInAvail, IosOf(self)->bp))) {
        S3RE_CALL(addr::kOstreamFlush, Host_Ostream_Flush)(IosOf(self)->tie, nullptr);
    }
    LockBuffer(IosOf(self)->bp);
    if (need == 0 && (IosOf(self)->flags & kSkipws) != 0) {
        CallThis<void>(addr::kIstreamEatwhite, self);
        if (IosOf(self)->state != 0) {
            AddState(IosOf(self), kFailBit);
            UnlockBuffer(IosOf(self)->bp);
            UnlockIos(IosOf(self));
            return 0;
        }
    }
    return 1;
}

// Purpose: Old iostream: after input: unlocks the buffer and the stream.
void __fastcall Host_Istream_Isfx(Istream* self, void*) {
    UnlockBuffer(IosOf(self)->bp);
    UnlockIos(IosOf(self));
}

// Purpose: Old iostream: skips white space in the input (eofbit at the
// end).
void __fastcall Host_Istream_Eatwhite(Istream* self, void*) {
    LockBuffer(IosOf(self)->bp);
    std::int32_t c = CallThis<std::int32_t>(addr::kStreambufSgetc, IosOf(self)->bp);
    for (;;) {
        if (c == kEof) {
            Ios* ios = IosOf(self);
            Clear(ios, ios->state | kEofBit);
            break;
        }
        if (CallCdecl<std::int32_t>(addr::kIsspace, c) == 0) {
            break;
        }
        c = CallThis<std::int32_t>(addr::kStreambufSnextc, IosOf(self)->bp);
    }
    UnlockBuffer(IosOf(self)->bp);
}

// Purpose: Old iostream: reads a block of characters (istream::read;
// eofbit and failbit when fewer came), e.g. CEventFile's records.
Istream* __fastcall Host_Istream_Read(Istream* self, void*, char* out, std::int32_t count) {
    if (CallThis<std::int32_t>(addr::kIstreamIpfx, self, 1) != 0) {
        const std::int32_t got = Virtual<std::int32_t>(IosOf(self)->bp, Slot::Xsgetn, out, count);
        self->gcount = got;
        if (static_cast<std::uint32_t>(got) < static_cast<std::uint32_t>(count)) {
            AddState(IosOf(self), kShortRead);
        }
        S3RE_CALL(addr::kIstreamIsfx, Host_Istream_Isfx)(self, nullptr);
    }
    return self;
}

// Purpose: Old iostream: moves the get position (istream::seekg(streampos)).
Istream* __fastcall Host_Istream_SeekgPos(Istream* self, void*, std::int32_t position) {
    LockBuffer(IosOf(self)->bp);
    if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Seekpos, position, kModeIn) == kEof) {
        Ios* ios = IosOf(self);
        Clear(ios, ios->state | kFailBit);
    }
    UnlockBuffer(IosOf(self)->bp);
    return self;
}

// Purpose: Old iostream: moves the get position relative to the start, the
// current position or the end.
Istream* __fastcall Host_Istream_SeekgOff(Istream* self, void*, std::int32_t offset, std::int32_t direction) {
    LockBuffer(IosOf(self)->bp);
    if (Virtual<std::int32_t>(IosOf(self)->bp, Slot::Seekoff, offset, direction, kModeIn) == kEof) {
        Ios* ios = IosOf(self);
        Clear(ios, ios->state | kFailBit);
    }
    UnlockBuffer(IosOf(self)->bp);
    return self;
}

// Purpose: Old iostream: the get position (istream::tellg), e.g. a file's
// size after seeking to its end.
std::int32_t __fastcall Host_Istream_Tellg(Istream* self, void*) {
    LockBuffer(IosOf(self)->bp);
    const std::int32_t position = Virtual<std::int32_t>(IosOf(self)->bp, Slot::Seekoff, 0, kSeekCur, kModeIn);
    if (position == kEof) {
        Ios* ios = IosOf(self);
        Clear(ios, ios->state | kFailBit);
    }
    UnlockBuffer(IosOf(self)->bp);
    return position;
}

// Purpose: Old iostream: constructs an istream on a stream buffer (skipws
// on).
Istream* __fastcall Host_Istream_Ctor(Istream* self, void*, Streambuf* buffer, std::int32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldIstream);
        CallThis<Ios*>(addr::kIosCtor, reinterpret_cast<char*>(self) + kIstreamIos);
    }
    IosOf(self)->vtable = game::vtables::kOldIstream;
    S3RE_CALL(addr::kIosInit, Host_Ios_Init)(IosOf(self), nullptr, buffer);
    IosOf(self)->flags |= kSkipws;
    self->gcount = 0;
    self->getLine = 0;
    return self;
}

// Purpose: Old iostream: istream's destructor (this: the part + 0xc).
void __fastcall Host_Istream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kIstreamIos))->vtable = game::vtables::kOldIstream;
}

// Purpose: Old iostream: istream's deleting destructor (vtable slot 0).
char* __fastcall Host_Istream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kIstreamIos);
    S3RE_CALL(addr::kIstreamDtor, Host_Istream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

S3RE_HOST_IOS(0x0061e395, istream_ipfx, Host_Istream_Ipfx);
S3RE_HOST_IOS(0x0061d38d, istream_isfx, Host_Istream_Isfx);
S3RE_HOST_IOS(0x0061e476, istream_eatwhite, Host_Istream_Eatwhite);
S3RE_HOST_IOS(0x0061d500, istream_read, Host_Istream_Read);
S3RE_HOST_IOS(0x0061d3c2, istream_seekg_pos, Host_Istream_SeekgPos);
S3RE_HOST_IOS(0x0061d42a, istream_seekg_off, Host_Istream_SeekgOff);
S3RE_HOST_IOS(0x0061d496, istream_tellg, Host_Istream_Tellg);
S3RE_HOST_IOS(0x0061e310, istream_ctor, Host_Istream_Ctor);
S3RE_HOST_IOS(0x0061e386, istream_dtor, Host_Istream_Dtor);
S3RE_HOST_IOS(0x0061e2e5, istream_deleting_dtor, Host_Istream_DeletingDtor);

// ---------------------------------------------------------------------------
// iostream, fstream
// ---------------------------------------------------------------------------

// Purpose: Old iostream: constructs an iostream (istream and ostream parts
// over one buffer).
void* __fastcall Host_Iostream_Ctor(void* self, void*, Streambuf* buffer, std::int32_t mostDerived) {
    auto* bytes = static_cast<char*>(self);
    if (mostDerived != 0) {
        static_cast<Istream*>(self)->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldIostream);
        reinterpret_cast<Ostream*>(bytes + kIostreamOstreamPart)->vbtable =
            reinterpret_cast<const std::int32_t*>(game::vbtables::kOldIostream_ostream);
        CallThis<Ios*>(addr::kIosCtor, bytes + kIostreamIos);
    }
    CallThis<Istream*>(addr::kIstreamCtor, self, buffer, 0);
    CallThis<Ostream*>(addr::kOstreamCtor, bytes + kIostreamOstreamPart, buffer, 0);
    IosOf(self)->vtable = game::vtables::kOldIostream;
    return self;
}

// Purpose: Old iostream: iostream's destructor (this: the stream + 0x14).
void __fastcall Host_Iostream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kIostreamIos))->vtable = game::vtables::kOldIostream;
    S3RE_CALL(addr::kOstreamDtor, Host_Ostream_Dtor)(self, nullptr);  // the ostream part's this: (stream + 0xc) + 8
    S3RE_CALL(addr::kIstreamDtor, Host_Istream_Dtor)(PartOfElementPlace(self, kIostreamIos - kIstreamIos), nullptr);
}

// Purpose: Old iostream: iostream's deleting destructor (vtable slot 0).
char* __fastcall Host_Iostream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kIostreamIos);
    S3RE_CALL(addr::kIostreamDtor, Host_Iostream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

// Purpose: Old iostream: constructs a closed fstream (CEventFile's
// -record / -play file) with its own filebuf.
void* __fastcall Host_Fstream_Ctor(void* self, void*, std::int32_t mostDerived) {
    auto* bytes = static_cast<char*>(self);
    if (mostDerived != 0) {
        static_cast<Istream*>(self)->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldFstream);
        reinterpret_cast<Ostream*>(bytes + kIostreamOstreamPart)->vbtable =
            reinterpret_cast<const std::int32_t*>(game::vbtables::kOldFstream_ostream);
        CallThis<Ios*>(addr::kIosCtor, bytes + kIostreamIos);
    }
    void* memory = GameOperatorNew(sizeof(Filebuf));
    Streambuf* buffer = memory != nullptr ? CallThis<Streambuf*>(addr::kFilebufCtor, memory) : nullptr;
    S3RE_CALL(addr::kIostreamCtor, Host_Iostream_Ctor)(self, nullptr, buffer, 0);
    IosOf(self)->vtable = game::vtables::kOldFstream;
    IosOf(self)->deleteBuffer = 1;
    IosOf(self)->deleteBuffer = 1;  // stored twice by the original
    return self;
}

// Purpose: Old iostream: fstream's destructor (this: the stream + 0x14).
void __fastcall Host_Fstream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kIostreamIos))->vtable = game::vtables::kOldFstream;
    S3RE_CALL(addr::kIostreamDtor, Host_Iostream_Dtor)(self, nullptr);
}

// Purpose: Old iostream: fstream's deleting destructor (vtable slot 0).
char* __fastcall Host_Fstream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kIostreamIos);
    S3RE_CALL(addr::kFstreamDtor, Host_Fstream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

namespace {

Filebuf* FilebufOf(void* stream) {
    return static_cast<Filebuf*>(IosOf(stream)->bp);
}

void FailTwice(void* stream) {
    Ios* ios = IosOf(stream);
    Clear(ios, ios->state | kFailBit);
    ios = IosOf(stream);
    Clear(ios, ios->state | kFailBit);
}

}  // namespace

// Purpose: Old iostream: opens an fstream's file (failbit if it is open
// already or the open fails), e.g. CEventFile's.
void __fastcall Host_Fstream_Open(void* self, void*, const char* name, std::int32_t mode, std::int32_t prot) {
    Filebuf* buffer = FilebufOf(self);
    if (buffer->fd == -1 && CallThis<Filebuf*>(addr::kFilebufOpen, buffer, name, mode, prot) != nullptr) {
        return;
    }
    FailTwice(self);
}

// Purpose: Old iostream: closes an fstream's (or ofstream's) file; clears
// the state, or failbit when the close fails.
void __fastcall Host_Fstream_Close(void* self, void*) {
    if (CallThis<Filebuf*>(addr::kFilebufClose, FilebufOf(self)) != nullptr) {
        Clear(IosOf(self), 0);
        Clear(IosOf(self), 0);
        return;
    }
    FailTwice(self);
}

S3RE_HOST_IOS(0x0061e1b2, iostream_ctor, Host_Iostream_Ctor);
S3RE_HOST_IOS(0x0061e227, iostream_dtor, Host_Iostream_Dtor);
S3RE_HOST_IOS(0x0061e187, iostream_deleting_dtor, Host_Iostream_DeletingDtor);
S3RE_HOST_IOS(0x0061d1cb, fstream_ctor, Host_Fstream_Ctor);
S3RE_HOST_IOS(0x0061d28c, fstream_dtor, Host_Fstream_Dtor);
S3RE_HOST_IOS(0x0061d261, fstream_deleting_dtor, Host_Fstream_DeletingDtor);
S3RE_HOST_IOS(0x0061d29f, fstream_open, Host_Fstream_Open);
S3RE_HOST_IOS(0x0061d2f2, fstream_close, Host_Fstream_Close);

// ---------------------------------------------------------------------------
// ofstream, ostrstream, ostream_withassign
// ---------------------------------------------------------------------------

// Purpose: Old iostream: constructs a closed ofstream (the config writer's)
// with its own filebuf.
Ostream* __fastcall Host_Ofstream_Ctor(Ostream* self, void*, std::int32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldOfstream);
        CallThis<Ios*>(addr::kIosCtor, reinterpret_cast<char*>(self) + kOstreamIos);
    }
    void* memory = GameOperatorNew(sizeof(Filebuf));
    Streambuf* buffer = memory != nullptr ? CallThis<Streambuf*>(addr::kFilebufCtor, memory) : nullptr;
    S3RE_CALL(addr::kOstreamCtor, Host_Ostream_Ctor)(self, nullptr, buffer, 0);
    IosOf(self)->vtable = game::vtables::kOldOfstream;
    IosOf(self)->deleteBuffer = 1;
    return self;
}

// Purpose: Old iostream: ofstream's destructor (this: the stream + 8).
void __fastcall Host_Ofstream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kOstreamIos))->vtable = game::vtables::kOldOfstream;
    S3RE_CALL(addr::kOstreamDtor, Host_Ostream_Dtor)(self, nullptr);
}

// Purpose: Old iostream: ofstream's deleting destructor (vtable slot 0).
char* __fastcall Host_Ofstream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kOstreamIos);
    S3RE_CALL(addr::kOfstreamDtor, Host_Ofstream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

// Purpose: Old iostream: opens an ofstream's file for output (failbit if
// open already or the open fails), e.g. the config file.
void __fastcall Host_Ofstream_Open(Ostream* self, void*, const char* name, std::int32_t mode, std::int32_t prot) {
    Filebuf* buffer = FilebufOf(self);
    if (buffer->fd == -1 &&
        CallThis<Filebuf*>(addr::kFilebufOpen, buffer, name, mode | kModeOut, prot) != nullptr) {
        return;
    }
    Ios* ios = IosOf(self);
    Clear(ios, ios->state | kFailBit);
}

// Purpose: Old iostream: constructs an ostrstream over a caller's array
// (ate / app: writing starts at its NUL), e.g. the crash report's text.
Ostream* __fastcall Host_Ostrstream_Ctor(Ostream* self, void*, char* text, std::int32_t size, std::int32_t mode,
                                         std::int32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldOstrstream);
        CallThis<Ios*>(addr::kIosCtor, reinterpret_cast<char*>(self) + kOstreamIos);
    }
    void* memory = GameOperatorNew(sizeof(Strstreambuf));
    Streambuf* buffer =
        memory != nullptr ? CallThis<Streambuf*>(addr::kStrstreambufCtor, memory, text, size, text) : nullptr;
    S3RE_CALL(addr::kOstreamCtor, Host_Ostream_Ctor)(self, nullptr, buffer, 0);
    IosOf(self)->vtable = game::vtables::kOldOstrstream;
    IosOf(self)->deleteBuffer = 1;
    if ((mode & (kModeAte | kModeApp)) != 0) {
        const auto length = static_cast<std::int32_t>(CallCdecl<std::uint32_t>(addr::kStrlen,
                                                                                static_cast<const char*>(text)));
        S3RE_CALL(addr::kOstreamSeekpOff, Host_Ostream_SeekpOff)(self, nullptr, length, kSeekBeg);
    }
    return self;
}

// Purpose: Old iostream: ostrstream's destructor (this: the stream + 8).
void __fastcall Host_Ostrstream_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kOstreamIos))->vtable = game::vtables::kOldOstrstream;
    S3RE_CALL(addr::kOstreamDtor, Host_Ostream_Dtor)(self, nullptr);
}

// Purpose: Old iostream: ostrstream's deleting destructor (vtable slot 0).
char* __fastcall Host_Ostrstream_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kOstreamIos);
    S3RE_CALL(addr::kOstrstreamDtor, Host_Ostrstream_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

// Purpose: Old iostream: constructs an ostream_withassign (cout, cerr) on a
// stream buffer.
Ostream* __fastcall Host_OstreamWithassign_Ctor(Ostream* self, void*, Streambuf* buffer,
                                                std::int32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = reinterpret_cast<const std::int32_t*>(game::vbtables::kOldOstreamWithassign);
        CallThis<Ios*>(addr::kIosCtor, reinterpret_cast<char*>(self) + kOstreamIos);
    }
    S3RE_CALL(addr::kOstreamCtor, Host_Ostream_Ctor)(self, nullptr, buffer, 0);
    IosOf(self)->vtable = game::vtables::kOldOstreamWithassign;
    return self;
}

// Purpose: Old iostream: ostream_withassign's destructor (cout's and
// cerr's at exit; this: the stream + 8).
void __fastcall Host_OstreamWithassign_Dtor(void* self, void*) {
    IosOf(PartOfElementPlace(self, kOstreamIos))->vtable = game::vtables::kOldOstreamWithassign;
    S3RE_CALL(addr::kOstreamDtor, Host_Ostream_Dtor)(self, nullptr);
}

// Purpose: Old iostream: ostream_withassign's deleting destructor (vtable
// slot 0).
char* __fastcall Host_OstreamWithassign_DeletingDtor(void* self, void*, std::uint32_t flags) {
    char* stream = PartOfElementPlace(self, kOstreamIos);
    S3RE_CALL(addr::kOstreamWithassignDtor, Host_OstreamWithassign_Dtor)(self, nullptr);
    CallThis<void>(addr::kIosDtor, self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(stream);
    }
    return stream;
}

S3RE_HOST_IOS(0x0061ccc8, ofstream_ctor, Host_Ofstream_Ctor);
S3RE_HOST_IOS(0x0061cd79, ofstream_dtor, Host_Ofstream_Dtor);
S3RE_HOST_IOS(0x0061cd4e, ofstream_deleting_dtor, Host_Ofstream_DeletingDtor);
S3RE_HOST_IOS(0x0061cdba, ofstream_open, Host_Ofstream_Open);
S3RE_HOST_IOS(0x0061daae, ostrstream_ctor, Host_Ostrstream_Ctor);
S3RE_HOST_IOS(0x0061db5c, ostrstream_dtor, Host_Ostrstream_Dtor);
S3RE_HOST_IOS(0x0061da83, ostrstream_deleting_dtor, Host_Ostrstream_DeletingDtor);
S3RE_HOST_IOS(0x0061c82d, ostream_withassign_ctor, Host_OstreamWithassign_Ctor);
S3RE_HOST_IOS(0x0061c88b, ostream_withassign_dtor, Host_OstreamWithassign_Dtor);
S3RE_HOST_IOS(0x0061c802, ostream_withassign_deleting_dtor, Host_OstreamWithassign_DeletingDtor);

// ---------------------------------------------------------------------------
// cout and cerr (C++ initializers 0x61ca0a / 0x61ca7b / 0x61d61c / 0x61d68d)
// ---------------------------------------------------------------------------

// Purpose: Old iostream: Iostream_init's constructor: makes the stream own
// its buffer, ties it to cout (sflg >= 0) and makes it unit buffered
// (sflg > 0: cerr).
void* __fastcall Host_IostreamInit_Ctor(void* self, void*, Ios* ios, std::int32_t mode) {
    ios->deleteBuffer = 1;
    if (mode >= kTieOnly) {
        ios->tie = reinterpret_cast<Ostream*>(&game::g_cout.get());
        if (mode >= kUnitbufToo) {
            S3RE_CALL(addr::kIosSetfOr, Host_Ios_SetfOr)(ios, nullptr, kUnitbuf);
        }
    }
    return self;
}

// Purpose: Old iostream: Iostream_init's destructor (does nothing; cout's
// and cerr's registrations at exit jump here).
void __fastcall Host_IostreamInit_Dtor(void*, void*) {}

namespace {

// The stream's ios, or null for a null stream (the originals' cast to the
// virtual base).
Ios* IosOfOrNull(void* stream) {
    return stream != nullptr ? IosOf(stream) : nullptr;
}

void ConstructStandardStream(void* stream, std::int32_t fd) {
    void* memory = GameOperatorNew(sizeof(Filebuf));
    Streambuf* buffer = memory != nullptr ? CallThis<Streambuf*>(addr::kFilebufCtorFd, memory, fd) : nullptr;
    CallThis<Ostream*>(addr::kOstreamWithassignCtor, stream, buffer, 1);
}

}  // namespace

// Purpose: Old iostream: constructs cout on a filebuf over descriptor 1
// (C++ initializer).
void __cdecl Host_InitCout() {
    ConstructStandardStream(&game::g_cout.get(), kStdoutDescriptor);
}

// Purpose: Old iostream: cout's Iostream_init (owns its buffer, not tied).
void __cdecl Host_InitCoutIostreamInit() {
    S3RE_CALL(addr::kIostreamInitCtor, Host_IostreamInit_Ctor)(&game::g_coutIostreamInit.get(), nullptr, IosOfOrNull(&game::g_cout.get()), kCoutAlone);
}

// Purpose: Old iostream: constructs cerr on a filebuf over descriptor 2
// (C++ initializer).
void __cdecl Host_InitCerr() {
    ConstructStandardStream(&game::g_cerr.get(), kStderrDescriptor);
}

// Purpose: Old iostream: cerr's Iostream_init (owns its buffer, tied to
// cout, unit buffered).
void __cdecl Host_InitCerrIostreamInit() {
    S3RE_CALL(addr::kIostreamInitCtor, Host_IostreamInit_Ctor)(&game::g_cerrIostreamInit.get(), nullptr, IosOfOrNull(&game::g_cerr.get()), kUnitbufToo);
}

S3RE_HOST_IOS(0x0061cabe, iostream_init_ctor, Host_IostreamInit_Ctor);
S3RE_HOST_IOS(0x0061cb23, iostream_init_dtor, Host_IostreamInit_Dtor);
S3RE_HOST_IOS(0x0061ca14, init_cout, Host_InitCout);
S3RE_HOST_IOS(0x0061ca85, init_cout_iostream_init, Host_InitCoutIostreamInit);
S3RE_HOST_IOS(0x0061d626, init_cerr, Host_InitCerr);
S3RE_HOST_IOS(0x0061d697, init_cerr_iostream_init, Host_InitCerrIostreamInit);

}  // namespace s3re::msvc6::old_ios
