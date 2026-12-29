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

#include "registration.h"
#include "game/framework/running_session.h"
#include "game/call.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacement called here (msvc6/crt_strings.cpp).
void* Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

using msvc6::String;

using RunningSession = game::framework::CRunningSession;
constexpr std::uint32_t kElementBytes = sizeof(RunningSession);
static_assert(sizeof(void*) != 4 || sizeof(RunningSession) == 0x60);

// The element at index of a block.
RunningSession* Element(void* data, std::int32_t i) {
    return static_cast<RunningSession*>(data) + i;
}

}  // namespace

std::uint32_t RunningSessionVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t RunningSessionVector_CopyPart(VectorBase* self, const VectorBase* from);
S3RE_FUNCTION(0x00463510, RunningSessionVector_BareResize);
S3RE_FUNCTION(0x00463dd0, RunningSessionVector_CopyPart);

// Purpose: Resizes the multiplayer menu's list of found network sessions
// (emptied with 0 whenever the list is reset).
std::uint32_t RunningSessionVector_BareResize(VectorBase* self, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    RunningSession* block = nullptr;
    if (n != 0) {
        block = static_cast<RunningSession*>(msvc6::GameOperatorNew(n * kElementBytes));
        if (block == nullptr) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            RunningSession* const to = Element(block, i);
            ::new (to) RunningSession(*Element(self->data, i));
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        Element(self->data, i)->~RunningSession();
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: Copies the multiplayer menu's session list (the element part of
// the list's assignment).
std::uint32_t RunningSessionVector_CopyPart(VectorBase* self, const VectorBase* from) {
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
        ::new (to) RunningSession(*Element(from->data, i));
    }
    return static_cast<std::uint32_t>(self->filled);
}

}  // namespace s3re::watcom
