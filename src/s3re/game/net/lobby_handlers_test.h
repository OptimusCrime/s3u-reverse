#pragma once

// Test helpers shared by the CLobbySession handler tests (r20-part5):
// stubs that throw a game C++ exception on the n-th stubbed call (one
// throw per run), random strings over scene buffers, a recording
// CPlayer_full (14 dwords, beyond CalleeStubs; installed through a jump).

#include "game/call.h"
#include "game/net/lobby_session_handlers.h"
#include "game/vtables.h"
#include "test/scene.h"

#include <cstdint>

// Our replacement called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game::lobby_handlers::testing {

inline constexpr std::uint32_t kMessageAt = 0x3000;
inline S3RE_CODE_CONSTANT std::uintptr_t kThrowDataErrorAddress = S3RE_CODE(0x005ffcc0, Lobby_ThrowDataError);
inline S3RE_CODE_CONSTANT std::uintptr_t kThrowSyncErrorAddress = S3RE_CODE(0x00600170, Lobby_ThrowSyncError);

inline std::uint32_t g_calls = 0;
inline std::uint32_t g_throwAt = 0;

inline void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

inline void ThrowGameException() {
    g_throwAt = 0;
    S3RE_CODE_CONSTANT std::uintptr_t kCxxThrowException = S3RE_CODE(0x0061f027, Crt_CxxThrowException);
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

inline void MaybeThrow() {
    if (++g_calls == g_throwAt) {
        ThrowGameException();
    }
}

inline void PutRandomString(msvc6::String* string, std::uint32_t bufferAt) {
    test::Rng& rng = test::scene::Current().rng;
    string->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 5)) {
        string->ptr = nullptr;
        string->len = 0;
    } else {
        std::uint8_t* const buffer = test::scene::ScenePtr(bufferAt);
        buffer[0] = rng.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(rng.Below(3));
        const std::uint32_t length = rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            buffer[1 + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
        }
        buffer[1 + length] = 0;
        string->ptr = reinterpret_cast<char*>(buffer + 1);
        string->len = length;
    }
    string->res = string->len + rng.Below(8);
}

inline std::uint32_t __fastcall FakePlayerFull(void* self, void*, std::uint32_t dword8, std::uint32_t count,
                                               std::uint32_t textA, std::uint32_t textB, AddressByValue address,
                                               std::uint32_t last) {
    test::scene::Log({0xf0110000u, test::scene::Norm(Address(self)), dword8, count, test::scene::Norm(textA),
                      test::scene::Norm(textB), last});
    for (std::uint32_t word : address.words) {
        test::scene::Log({test::scene::Norm(word)});
    }
    MaybeThrow();
    return Address(self);
}

}  // namespace s3re::game::lobby_handlers::testing
