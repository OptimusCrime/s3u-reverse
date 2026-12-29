// The Watcom vector of DirectX::CRunningSession (0x60-byte elements: 0x50
// bytes of session description, then an MSVC 6 string at +0x50), as
// Dirk\MenuNetThread.cpp instantiates it (wip/neta-r17; the session list of
// CMenuSharedData +0x34). thiscall.
//
// WCBareVectorBase<CRunningSession>::resize (0x00463510; was Menu_sub_463510)
//   (n) ret 4: keep = filled when filled < n (signed), else n; for n > 0
//   (unsigned) a block of n * 0x60 bytes from operator new (none: the
//   library's empty error hook 0x59f200, left out, and EAX 0, nothing
//   changed); the first `keep` elements copy-constructed into it (each
//   destination null-checked: its 0x50 bytes copied, its string's allocator
//   byte the low byte of n (the empty allocator shares n's stack slot), the
//   string emptied, then assign(x, 0, 0xffffffff) 0x401d60). Then every
//   `filled` old element (filled re-read) loses its string inline (the
//   destructor: a shared buffer is first split, inlined as _Tidy(true)
//   0x402170 and assign(old text, strlen) 0x4021c0; erase(0, npos): memmove
//   0x61e860 and _Grow(len - n, 0) 0x401f80, on success the length and the
//   terminator written; the buffer released (an unshared or frozen one
//   freed, else its count decremented); the fields zeroed), the old block
//   freed (also when null), filled = keep, data = the new block (null for
//   n = 0), capacity = n. EAX = 1.
// WCBareVectorBase<CRunningSession>::CopyPart (0x00463dd0; was
//   Menu_sub_463dd0) (const vector* from) ret 4: the base part of the
//   assignment (RunningSessionVector_Assign 0x463b80 does the rest): +4,
//   filled and capacity copied; capacity <= 0 (signed): data = 0, EAX =
//   the capacity; else a block of capacity * 0x60 bytes (none: filled =
//   capacity = 0, the empty error hook left out, EAX 0); the `filled`
//   elements (filled re-read; each destination null-checked) copy-
//   constructed: 0x50 bytes copied, the string built by the inlined
//   string(const string&) (allocator byte: the low byte of `from`, which
//   shares the empty allocator's stack slot; emptied; then for a non-empty
//   source whose count is below 0xfe the buffer shared (count + 1, the
//   fields copied), else _Grow(len, 1) 0x401f80 and on success the text
//   copied and _Eos(len) 0x401f60; a source without a buffer reads the
//   static empty string 0x6553a0). EAX: filled as last read (the loop's
//   bound).

#include "hooks.h"
#include "game/framework/running_session.h"
#include "game/call.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

using msvc6::String;

constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // assign(x, pos, n)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // _Tidy(built)
constexpr std::uintptr_t kStringAssignChars = 0x004021c0;   // assign(s, n)
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // _Grow(n, trim) (AL)
constexpr std::uintptr_t kMemmove = 0x0061e860;             // memmove (cdecl)
constexpr std::uintptr_t kStringEos = 0x00401f60;           // _Eos(n)
constexpr std::uint8_t kShareLimit = 0xfe;                  // counts from here on are not shared
constexpr std::uint32_t kDescriptionBytes = 0x50;
constexpr std::uint32_t kCopyAll = 0xffffffff;  // the length the element copy passes
constexpr std::uint8_t kFrozen = 0xff;

using RunningSession = game::framework::CRunningSession;
constexpr std::uint32_t kElementBytes = sizeof(RunningSession);
static_assert(sizeof(void*) != 4 || sizeof(RunningSession) == 0x60);

// The element at index of a block.
RunningSession* Element(void* data, std::int32_t i) {
    return static_cast<RunningSession*>(data) + i;
}

// The inlined ~CRunningSession: its string destroyed (0x463603..0x4636cb).
void DestroyName(String* s) {
    const std::uint32_t npos = msvc6::detail::Npos();
    char* const old = s->ptr;
    if (old != nullptr) {
        const std::uint8_t count = static_cast<std::uint8_t>(old[-1]);
        if (count != 0 && count != kFrozen) {  // shared: split (inlined _Split)
            s->Tidy(1);
            s->AssignChars(old, msvc6::detail::Length(old));
        }
    }
    const std::uint32_t n = s->len < npos ? s->len : npos;  // erase(0, npos)
    if (n > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + n, s->len - n);
        const std::uint32_t rest = s->len - n;
        if (s->Grow(rest, 0)) {
            s->len = rest;
            s->ptr[rest] = 0;
        }
    }
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

std::uint32_t __fastcall RunningSessionVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void* edx, const VectorBase* from);
using ResizeFn = decltype(&RunningSessionVector_BareResize);
S3RE_HOOK(0x00463510, RunningSessionVector_BareResize, ResizeFn, Original_RunningSessionVector_BareResize,
          RunningSessionVector_BareResize);
using CopyPartFn = decltype(&RunningSessionVector_CopyPart);
S3RE_HOOK(0x00463dd0, RunningSessionVector_CopyPart, CopyPartFn, Original_RunningSessionVector_CopyPart,
          RunningSessionVector_CopyPart);

namespace {

// The inlined string(const string& x) (0x463e72..0x463f74), the destination
// a fresh element (never x itself).
void CopyName(String* to, const String* x, std::uint8_t allocator) {
    to->allocator = allocator;
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    const std::uint32_t n = x->len;
    const char* const text = msvc6::detail::CStr(x);
    if (n != 0 && static_cast<std::uint8_t>(text[-1]) < kShareLimit) {
        to->ptr = const_cast<char*>(text);
        to->len = x->len;
        to->res = x->res;
        ++to->ReferenceCount();
        return;
    }
    if (to->Grow(n, 1)) {
        std::memcpy(to->ptr, text, n);
        to->Eos(n);
    }
}

}  // namespace

// Purpose: Resizes the multiplayer menu's list of found network sessions
// (emptied with 0 whenever the list is reset).
std::uint32_t __fastcall RunningSessionVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    RunningSession* block = nullptr;
    if (n != 0) {
        block = static_cast<RunningSession*>(msvc6::GameOperatorNew(n * kElementBytes));
        if (block == nullptr) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            RunningSession* const to = Element(block, i);
            if (to == nullptr) {
                continue;
            }
            const RunningSession* const from = Element(self->data, i);
            to->desc = from->desc;
            to->name.allocator = static_cast<std::uint8_t>(n);
            to->name.ptr = nullptr;
            to->name.len = 0;
            to->name.res = 0;
            to->name.AssignSubstr(&from->name, 0, kCopyAll);
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyName(&Element(self->data, i)->name);
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: Copies the multiplayer menu's session list (the element part of
// the list's assignment).
std::uint32_t __fastcall RunningSessionVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * kElementBytes);
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    std::int32_t i = 0;
    for (; i < self->filled; ++i) {
        RunningSession* const to = Element(self->data, i);
        if (to == nullptr) {
            continue;
        }
        const RunningSession* const element = Element(from->data, i);
        to->desc = element->desc;
        // (The allocator byte: the low byte of `from`'s address, in the same stack slot.)
        CopyName(&to->name, &element->name, msvc6::AllocatorByteFrom(from));
    }
    return static_cast<std::uint32_t>(self->filled);
}

}  // namespace s3re::watcom
