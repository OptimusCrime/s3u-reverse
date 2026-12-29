// LobbyClient::priv::CLobbyServer, a lobby record of two strings (layout:
// framework_layout.h; the code sits in the DirectX\Dsound.cpp range). All
// thiscall; names are ours.
//
// CLobbyServer() (0x005c46b0): both strings empty; their allocator bytes
//   are the top byte of ECX (an uninitialized local sharing the pushed
//   ECX's slot). EAX = this.
// CLobbyServer(const string& first, const string& second) (0x005c46e0,
//   was Sound_sub_5c46e0) ret 8: first made empty (allocator byte: the low
//   byte of the `first` pointer, whose stack slot the compiler reuses) and
//   assigned through assign(first, 0, npos) (0x401d60); second the same
//   (same allocator byte) with assign(second, 0, npos) inlined (the same
//   steps: share a whole unfrozen buffer, else _Grow and copy). EAX = this.
// GetSecond (0x005c4820, was Sound_sub_5c4820): EAX = this + 0x10 (4
//   bytes; the nop padding after it takes the Detours jump).
// operator< (0x005c4830) (const CLobbyServer& o) ret 4: second < o.second,
//   or equal seconds and first < o.first (std::string::compare inlined:
//   memcmp of the shorter length, then the lengths; a missing text of `o`
//   reads as ""). AL is the result; the upper bytes of EAX are leftovers
//   of the comparisons (callers test AL).
// ~CLobbyServer (0x005c5a70; b2-part2, a start Ghidra missed; only the
//   unwind funclet 0x647692 of GetLobbyServer's local reaches it): second,
//   then first: each erase(0, npos) (split a shared buffer, memmove,
//   _Grow(0, 0) and _Eos) and _Tidy(true) inlined. EAX = 0. EH map
//   0x6837b8: while second is erased (state 1) an exception frees second's
//   buffer (_Tidy_free 0x401d20) and destroys first (~string 0x401b60);
//   while first is erased (state 2) it frees first's buffer.

#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLobbyServer;
using msvc6::String;

using LobbyServerGetFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLobbyServer* self, void* edx);
using LobbyServerLessFn = std::uint32_t(__fastcall*)(framework::CLobbyServer* self, void* edx, const void* other);

void* __fastcall LobbyClient_CLobbyServer_Construct(s3re::game::framework::CLobbyServer* self, void* edx);
framework::CLobbyServer* __fastcall LobbyClient_CLobbyServer_ConstructFrom(s3re::game::framework::CLobbyServer* self, void* edx, const String* first,
                                                        const String* second);
msvc6::String* __fastcall LobbyClient_CLobbyServer_GetSecond(framework::CLobbyServer* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyServer_Less(framework::CLobbyServer* self, void* edx, const s3re::game::framework::CLobbyServer* other);
void __fastcall LobbyClient_CLobbyServer_Destroy(s3re::game::framework::CLobbyServer* self, void* edx);

namespace {

constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // npos, as the original pushes it

CLobbyServer* AsServer(framework::CLobbyServer* self) { return self; }

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// The inlined std::string::compare(const string&): <0, 0 or >0 as the
// original computes it (the bytes compared unsigned, then the lengths).
int CompareStrings(const String& mine, const String& theirs) {
    const char* const other = msvc6::detail::CStr(&theirs);
    const std::uint32_t count = mine.len < theirs.len ? mine.len : theirs.len;
    const int bytes = count == 0 ? 0 : std::memcmp(mine.ptr, other, count);
    if (bytes != 0) {
        return bytes;
    }
    if (mine.len < theirs.len) {
        return -1;
    }
    return mine.len != theirs.len ? 1 : 0;
}

}  // namespace

using LobbyServerCtorFn = decltype(&LobbyClient_CLobbyServer_Construct);
S3RE_HOOK(0x005c46b0, LobbyClient_CLobbyServer_Construct, LobbyServerCtorFn,
          Original_LobbyClient_CLobbyServer_Construct, LobbyClient_CLobbyServer_Construct);

// Purpose: constructor of an empty lobby server record.
void* __fastcall LobbyClient_CLobbyServer_Construct(s3re::game::framework::CLobbyServer* self, void* /*edx*/) {
    const auto allocator = msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High);
    MakeEmpty(&self->name, allocator);
    MakeEmpty(&self->address, allocator);
    return self;
}

using LobbyServerCtor2Fn = decltype(&LobbyClient_CLobbyServer_ConstructFrom);
S3RE_HOOK(0x005c46e0, LobbyClient_CLobbyServer_ConstructFrom, LobbyServerCtor2Fn,
          Original_LobbyClient_CLobbyServer_ConstructFrom, LobbyClient_CLobbyServer_ConstructFrom);

// Purpose: constructor of a lobby server record from its two strings.
framework::CLobbyServer* __fastcall LobbyClient_CLobbyServer_ConstructFrom(s3re::game::framework::CLobbyServer* self, void* /*edx*/, const String* first,
                                                        const String* second) {
    CLobbyServer* const server = self;
    const auto allocator = msvc6::AllocatorByteFrom(first);
    MakeEmpty(&server->name, allocator);
    msvc6::String_AssignSubstr(&server->name, nullptr, first, 0, kWhole);
    MakeEmpty(&server->address, allocator);
    msvc6::String_AssignSubstr(&server->address, nullptr, second, 0, kWhole);
    return self;
}

S3RE_HOOK(0x005c4820, LobbyClient_CLobbyServer_GetSecond, decltype(&LobbyClient_CLobbyServer_GetSecond),
          Original_LobbyClient_CLobbyServer_GetSecond, LobbyClient_CLobbyServer_GetSecond);

// Purpose: the record's sort key (the string at +0x10).
msvc6::String* __fastcall LobbyClient_CLobbyServer_GetSecond(framework::CLobbyServer* self, void* /*edx*/) {
    return &self->address;
}

S3RE_HOOK(0x005c4830, LobbyClient_CLobbyServer_Less, decltype(&LobbyClient_CLobbyServer_Less), Original_LobbyClient_CLobbyServer_Less,
          LobbyClient_CLobbyServer_Less);

// Purpose: the order of the Watcom container of lobby servers: by the
// second string, then by the first.
std::uint32_t __fastcall LobbyClient_CLobbyServer_Less(framework::CLobbyServer* self, void* /*edx*/, const s3re::game::framework::CLobbyServer* other) {
    const CLobbyServer* const mine = self;
    const CLobbyServer* const theirs = other;
    if (CompareStrings(mine->address, theirs->address) < 0) {
        return 1;
    }
    if (CompareStrings(mine->address, theirs->address) != 0) {
        return 0;
    }
    return CompareStrings(mine->name, theirs->name) < 0 ? 1 : 0;
}

namespace {

// The inlined `erase(0, npos)` and `_Tidy(true)` of a member going away.
void EraseAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

}  // namespace

S3RE_HOOK(0x005c5a70, LobbyClient_CLobbyServer_Destroy, decltype(&LobbyClient_CLobbyServer_Destroy), Original_LobbyClient_CLobbyServer_Destroy,
          LobbyClient_CLobbyServer_Destroy);

// Purpose: destructor of a lobby server record (GetLobbyServer's local, when
// an exception unwinds it).
void __fastcall LobbyClient_CLobbyServer_Destroy(s3re::game::framework::CLobbyServer* self, void* /*edx*/) {
    CLobbyServer* const server = self;
    S3RE_TRY {
        EraseAndFree(&server->address);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_TidyFree(&server->address, nullptr);
            msvc6::String_Destroy(&server->name, nullptr);
        }
    } S3RE_END;
    S3RE_TRY {
        EraseAndFree(&server->name);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_TidyFree(&server->name, nullptr);
        }
    } S3RE_END;
}

}  // namespace s3re::game
