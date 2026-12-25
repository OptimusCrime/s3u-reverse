// LobbyClient::priv::CLobbySession's members that hand out a copy of one of
// its Watcom vectors (Dirk\lobbyclient.cpp; layout lobby::LobbySession in
// lobby_client_layout.h; lobbyclient-r17). thiscall with a hidden result
// pointer (ret 4, EAX = the result); names are ours.
//
// TakeChatMessages (0x005c6160): EBP frame. A local
// WCValOrderedVector<CChatMessage> (WCBareVectorBase ctor 0x458a60 with
// capacity 10, length 0, grow 5, vtable 0x657144); the session's critical
// section entered (0x60d670 on +0x4c); in a try block: the local assigned
// the chat messages (+0x154; the inlined operator=: unless the same object,
// bare_resize(0) 0x44e980 and, when that returned non-zero and the length
// is above 0, length = 0; then assign 0x44e480), then the messages'
// bare_resize(0) and their length = 0; catch(...) leaves the section and
// rethrows. The section left (0x60d680). The result built as a copy of the
// local (ctor 0x458a60 with capacity 0, length = grow = 0, vtable 0x657144,
// base_construct 0x44e750, grow = the local's, length = the local's when the
// result got a block, else 0); the local destroyed inline (vtable 0x657164;
// with a block: the error hook 0x59f200, slot 0 (0) of each of the `filled`
// (signed) 0x20-byte elements, operator delete).
// Unwinding (EH map 0x6838d8): the local by ~WCValOrderedVector 0x44cbe0;
// during base_construct the result's ~WCBareVectorBase 0x458d80 first;
// during the local's inline destruction the local's ~WCSkipNonTempBase
// 0x423a10 and then the finished result's 0x44cbe0.
//
// GetPrivateChats (0x005c9e20): the same shape for the private chats
// (+0x138): the local WCValOrderedVector<CPrivateChat> (ctor 0x5df8d0,
// vtable 0x657038) gets each chat i < the chats' length (re-read each
// round) by insert-at 0x5df950 (at the local's length; the element at the
// chats' block + base_index_check(i) 0x44db00 * 0x17c, the block read after
// the check); no lock. The result: ctor 0x5df8d0 (0), base_construct
// 0x44e680; the local destroyed inline (vtable 0x65704c, 0x17c-byte
// elements). Unwinding (EH map 0x684150): the local by 0x44cb20; during
// base_construct the result's 0x5dfd90 first; during the inline
// destruction 0x423a10 on the local, then 0x44cb20 on the result.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "watcom/except.h"
#include "watcom/vector_lifetime.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void*, const VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_CopyPart(VectorBase* self, void*, const VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_44cb20(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_458d80(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dfd90(VectorBase* self, void*);  // watcom/vectors_lobby.cpp
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
void* __fastcall LobbyChatMessageVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                                       const s3re::watcom::VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    const s3re::game::lobby::PrivateChat* value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

using SessionResultFn = watcom::VectorBase*(__fastcall*)(lobby::LobbySession* self, void* edx, watcom::VectorBase* result);

s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* edx, s3re::game::lobby::ChatMessageVector* result);
s3re::game::lobby::PrivateChatVector* __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* edx, lobby::PrivateChatVector* result);

namespace {

constexpr std::uintptr_t kSectionEnter = 0x0060d670;  // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;  // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kErrorHook = 0x0059f200;     // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kSkipBaseDestroy = 0x00423a10;  // WCSkipNonTempBase::~WCSkipNonTempBase

constexpr std::uintptr_t kChatResize = 0x0044e980;         // WCValVector<CChatMessage>::bare_resize
constexpr std::uintptr_t kChatAssign = 0x0044e480;         // WCValVector<CChatMessage>::assign
S3RE_CODE_CONSTANT std::uintptr_t kChatBaseConstruct = S3RE_CODE(0x0044e750, LobbyChatMessageVector_CopyPart);  // WCValVector<CChatMessage>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0);        // ~WCValOrderedVector<CChatMessage>
S3RE_CODE_CONSTANT std::uintptr_t kChatBareDestroy = S3RE_CODE(0x00458d80, ElementVectorDestructor_458d80);    // ~WCBareVectorBase<CChatMessage>

constexpr std::uintptr_t kPrivateIndexCheck = 0x0044db00;     // base_index_check
constexpr std::uintptr_t kPrivateInsertAt = 0x005df950;       // WCValOrderedVector<CPrivateChat>::InsertAt
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBaseConstruct = S3RE_CODE(0x0044e680, LobbyPrivateChatVector_CopyPart);  // WCValVector<CPrivateChat>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kPrivateDestroy = S3RE_CODE(0x0044cb20, ElementVectorDestructor_44cb20);        // ~WCValOrderedVector<CPrivateChat>
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBareDestroy = S3RE_CODE(0x005dfd90, ElementVectorDestructor_5dfd90);    // ~WCBareVectorBase<CPrivateChat>

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kPrivateChatBytes = 0x17c;

#if S3RE_WITH_TESTS
std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
#endif  // S3RE_WITH_TESTS
#if S3RE_WITH_TESTS
watcom::VectorBase* AsPointer(std::uint32_t value) { return reinterpret_cast<watcom::VectorBase*>(value); }
#endif  // S3RE_WITH_TESTS

// One element type's functions.
struct VectorKind {
    watcom::VectorBase* (*construct)(watcom::VectorBase* self, std::uint32_t capacity, std::uint32_t grow);  // WCValOrderedVector<T>
    std::uint32_t (*destroyInline)(watcom::VectorBase* self);  // its destructor, inlined in the original
    std::uint32_t(__fastcall* baseConstruct)(watcom::VectorBase* self, void*, const watcom::VectorBase* from);  // WCValVector<T>::base_construct
    std::uint32_t(__fastcall* destroy)(watcom::VectorBase* self, void*);      // ~WCValOrderedVector<T>
    std::uint32_t(__fastcall* bareDestroy)(watcom::VectorBase* self, void*);  // ~WCBareVectorBase<T>
};

VectorKind Chats() {
    return {&watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>, std::uint32_t, std::uint32_t>,
            &watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>,
            S3RE_CALL(kChatBaseConstruct, watcom::LobbyChatMessageVector_CopyPart),
            S3RE_CALL(kChatDestroy, watcom::ElementVectorDestructor_44cbe0),
            S3RE_CALL(kChatBareDestroy, watcom::ElementVectorDestructor_458d80)};
}
VectorKind PrivateChats() {
    return {&watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>, std::uint32_t, std::uint32_t>,
            &watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>>,
            S3RE_CALL(kPrivateBaseConstruct, watcom::LobbyPrivateChatVector_CopyPart),
            S3RE_CALL(kPrivateDestroy, watcom::ElementVectorDestructor_44cb20),
            S3RE_CALL(kPrivateBareDestroy, watcom::ElementVectorDestructor_5dfd90)};
}

// Where an exception would leave the function (the EH map's states).
enum class Stage { None, LocalBuilt, ResultBuilding, LocalDestroying };

// The returned copy of the local, then the local destroyed.
void BuildResult(const VectorKind& kind, watcom::VectorBase* local, watcom::VectorBase* result,
                 volatile Stage* stage) {
    kind.construct(result, 0, 0);
    *stage = Stage::ResultBuilding;
    kind.baseConstruct(result, nullptr, local);
    result->grow = local->grow;
    result->length = result->data != 0 ? local->length : 0;
    *stage = Stage::LocalDestroying;
    kind.destroyInline(local);
}

// The unwinding of the EH maps 0x6838d8 / 0x684150.
void Unwind(const VectorKind& kind, Stage stage, watcom::VectorBase* local, watcom::VectorBase* result) {
    switch (stage) {
    case Stage::None:
        break;
    case Stage::LocalBuilt:
        kind.destroy(local, nullptr);
        break;
    case Stage::ResultBuilding:
        kind.bareDestroy(result, nullptr);
        kind.destroy(local, nullptr);
        break;
    case Stage::LocalDestroying:
        S3RE_CALL(kSkipBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(watcom::VectorOf<watcom::WCExcept>(local), nullptr);
        kind.destroy(result, nullptr);
        break;
    }
}

// The try block of TakeChatMessages (the section left on the way out by
// its catch(...)).
void TakeUnderSection(LobbySession* session, watcom::VectorBase* local) {
    auto* const messages = &session->chatMessages;
    S3RE_TRY {
        if (local != messages) {  // the inlined operator=
            if (S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
                    local, nullptr, 0) != 0 &&
                local->length > 0) {
                local->length = 0;
            }
            S3RE_CALL(kChatAssign, watcom::LobbyChatMessageVector_Assign)(
                local, nullptr, messages);
        }
        S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
            messages, nullptr, 0);
        messages->length = 0;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            session->lock->Leave();
        }
    } S3RE_END;
    session->lock->Leave();
}

void TakeChatMessages(LobbySession* session, watcom::VectorBase* local, lobby::ChatMessageVector* result,
                      volatile Stage* stage) {
    Chats().construct(local, kLocalCapacity, kLocalGrow);
    *stage = Stage::LocalBuilt;
    session->lock->Enter();
    TakeUnderSection(session, local);
    BuildResult(Chats(), local, result, stage);
}

void GetPrivateChats(LobbySession* session, watcom::VectorBase* local, lobby::PrivateChatVector* result,
                     volatile Stage* stage) {
    PrivateChats().construct(local, kLocalCapacity, kLocalGrow);
    *stage = Stage::LocalBuilt;
    auto* const chats = &session->privateChats;
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kPrivateIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(
            chats, nullptr, i);
        S3RE_CALL(kPrivateInsertAt, watcom::PrivateChatVector_InsertAt)(
            local, nullptr, local->length,
            chats->Elements() + index);
    }
    BuildResult(PrivateChats(), local, result, stage);
}

}  // namespace

S3RE_HOOK(0x005c6160, LobbyClient_CLobbySession_TakeChatMessages, decltype(&LobbyClient_CLobbySession_TakeChatMessages),
          Original_LobbyClient_CLobbySession_TakeChatMessages, LobbyClient_CLobbySession_TakeChatMessages);
S3RE_HOOK(0x005c9e20, LobbyClient_CLobbySession_GetPrivateChats, decltype(&LobbyClient_CLobbySession_GetPrivateChats),
          Original_LobbyClient_CLobbySession_GetPrivateChats, LobbyClient_CLobbySession_GetPrivateChats);

// Purpose: hands the lobby screen the chat messages received since the last
// call (a copy) and empties the session's list.
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* /*edx*/, s3re::game::lobby::ChatMessageVector* result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    S3RE_TRY {
        TakeChatMessages(self, &local, result, &stage);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(Chats(), stage, &local, result);
        }
    } S3RE_END;
    return result;
}

// Purpose: a copy of the session's open private chats (for the lobby
// screen).
s3re::game::lobby::PrivateChatVector* __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* /*edx*/, lobby::PrivateChatVector* result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    S3RE_TRY {
        GetPrivateChats(self, &local, result, &stage);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(PrivateChats(), stage, &local, result);
        }
    } S3RE_END;
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionVectors: both members on a random session in the scene kit's
// scene (the result vector at kResultAt; element blocks with the kit's
// logging thiscall vtable at kElementsAt). Every callee is a recording stub
// (CalleeStubs; ECX and arguments normalized): the vectors'
// constructors and destructors run (operator new from the kit's heap),
// assign / insert-at / base_construct change the length, filled or block
// at random (a block of its own gets elements with the logging vtable), the index check returns a random index below 4; any stub
// call may throw (a game C++ exception). Compared (scene::Same): EAX, the
// exception, the stub calls, the heap log (operator delete), the scene.

namespace {

constexpr std::uint32_t kResultAt = 0x3000;
constexpr std::uint32_t kElementsAt = 0x1000;
constexpr std::uint32_t kElements = 4;

struct TestState {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
    std::uint32_t elementBytes = 0;
};
TestState g_test;

watcom::VectorBase* VectorAt(CGameData* world, std::uint32_t self) {
    return AsPointer(Address(world) + self);
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

// The n-th stub call throws.
void MaybeThrow() {
    if (++g_test.calls != g_test.throwAt) {
        return;
    }
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    msvc6::ThrowObject(&thrown, throw_info::kCHResultPointer);
}

std::uint32_t RandomBlock(test::Rng& rng) {
    return rng.Chance(1, 4) ? 0 : test::scene::SceneAt(kElementsAt);
}

void InstallStubs(test::CalleeStubs& stubs, std::uint32_t elementBytes) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto change = [](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        watcom::VectorBase* v = VectorAt(w, self);
        switch (rng.Below(4)) {
        case 0: v->length = rng.Below(6); break;
        case 1: v->filled = static_cast<std::int32_t>(rng.Below(6)) - 1; break;
        case 2: v->data = reinterpret_cast<void*>(RandomBlock(rng)); break;
        default: break;
        }
        const bool inScene = self < test::scene::kSceneBytes;  // the session's vectors (random bytes) and the result
        if (!inScene && v->data != nullptr && v->data != test::scene::ScenePtr(kElementsAt)) {  // the local's own block
            for (std::uint32_t k = 0; k < kElements; ++k) {
                *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(v->data) + k * g_test.elementBytes) =
                    test::scene::ThisVtableAddress();
            }
        }
        return rng.Next32();
    };
    auto index = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(kElements);
    };
    stubs.Install<0, kSectionEnter>(plain);
    stubs.Install<0, kSectionLeave>(plain);
    stubs.Install<0, kErrorHook>(plain);
    if (elementBytes == kChatMessageBytes) {
        stubs.Install<1, kChatResize>(change);
        stubs.Install<1, kChatAssign>(change);
        stubs.Install<1, kChatBaseConstruct>(change);
    } else {
        stubs.Install<1, kPrivateIndexCheck>(index);
        stubs.Install<2, kPrivateInsertAt>(change);
        stubs.Install<1, kPrivateBaseConstruct>(change);
    }
}

void Compare(test::Context& ctx, SessionResultFn original, SessionResultFn ours, std::uint32_t elementBytes,
             const char* name, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);  // the elements' virtual destructor (flags)
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        for (std::uint32_t e = 0; e < kElements; ++e) {
            const std::uint32_t vtable = test::scene::ThisVtableAddress();
            std::memcpy(initial.data() + kElementsAt + e * elementBytes, &vtable, 4);
        }
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const chats = &session->privateChats;
        chats->length = rng.Below(5);
        chats->data = test::scene::ScenePtr(kElementsAt);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(14) : 0;
        auto run = [&](SessionResultFn fn) {
            g_test = TestState{0, throwAt, elementBytes};
            test::CalleeStubs stubs;
            InstallStubs(stubs, elementBytes);
            return test::scene::Run(
                initial.data(), options,
                [&] { return Address(fn(test::AnyPointer(test::scene::ScenePtr(0)), nullptr, reinterpret_cast<watcom::VectorBase*>(test::scene::ScenePtr(kResultAt)))); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, name, i)) {
            return;
        }
    }
}

// Wrong: the section left after the result is built.
watcom::VectorBase* __fastcall WrongTake(lobby::LobbySession* self, void* /*edx*/, watcom::VectorBase* result) {
    auto* const session = static_cast<LobbySession*>(self);
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    Chats().construct(&local, kLocalCapacity, kLocalGrow);
    session->lock->Enter();
    auto* const messages = &session->chatMessages;
    if (S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(&local, nullptr, 0) != 0 &&
        local.length > 0) {
        local.length = 0;
    }
    S3RE_CALL(kChatAssign, watcom::LobbyChatMessageVector_Assign)(&local, nullptr, messages);
    S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(messages, nullptr, 0);
    messages->length = 0;
    BuildResult(Chats(), &local, result, &stage);
    session->lock->Leave();
    return result;
}

// Wrong: the chats inserted at the front.
watcom::VectorBase* __fastcall WrongPrivate(lobby::LobbySession* self, void* /*edx*/, watcom::VectorBase* result) {
    auto* const session = static_cast<LobbySession*>(self);
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    PrivateChats().construct(&local, kLocalCapacity, kLocalGrow);
    auto* const chats = &session->privateChats;
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kPrivateIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(chats, nullptr, i);
        S3RE_CALL(kPrivateInsertAt, watcom::PrivateChatVector_InsertAt)(&local, nullptr, 0, &(*chats)[index]);
    }
    BuildResult(PrivateChats(), &local, result, &stage);
    return result;
}

}  // namespace

S3RE_TEST(LobbySessionVectors_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_TakeChatMessages),
            test::AnyFunction(&LobbyClient_CLobbySession_TakeChatMessages),
            kChatMessageBytes, "TakeChatMessages", 3000);
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_GetPrivateChats),
            test::AnyFunction(&LobbyClient_CLobbySession_GetPrivateChats),
            kPrivateChatBytes, "GetPrivateChats", 3000);
}

S3RE_TEST(LobbySessionVectors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_TakeChatMessages), &WrongTake, kChatMessageBytes, "TakeChatMessages", 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, test::AnyFunction(Original_LobbyClient_CLobbySession_GetPrivateChats), test::AnyFunction(&WrongPrivate), kPrivateChatBytes,
            "GetPrivateChats", 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
