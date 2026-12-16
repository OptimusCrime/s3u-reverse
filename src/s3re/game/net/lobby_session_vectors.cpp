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

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::uint32_t index,
                                                    std::uint32_t value);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

using SessionResultFn = std::uint32_t(__fastcall*)(lobby::LobbySession* self, void* edx, std::uint32_t result);

std::uint32_t __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* edx, std::uint32_t result);

namespace {

constexpr std::uintptr_t kSectionEnter = 0x0060d670;  // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;  // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kErrorHook = 0x0059f200;     // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kSkipBaseDestroy = 0x00423a10;  // WCSkipNonTempBase::~WCSkipNonTempBase

S3RE_CODE_CONSTANT std::uintptr_t kChatConstruct = S3RE_CODE(0x00458a60, BareVectorConstructor_458a60);      // WCBareVectorBase<CChatMessage>(capacity)
constexpr std::uintptr_t kChatResize = 0x0044e980;         // WCValVector<CChatMessage>::bare_resize
constexpr std::uintptr_t kChatAssign = 0x0044e480;         // WCValVector<CChatMessage>::assign
S3RE_CODE_CONSTANT std::uintptr_t kChatBaseConstruct = S3RE_CODE(0x0044e750, LobbyChatMessageVector_CopyPart);  // WCValVector<CChatMessage>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0);        // ~WCValOrderedVector<CChatMessage>
S3RE_CODE_CONSTANT std::uintptr_t kChatBareDestroy = S3RE_CODE(0x00458d80, ElementVectorDestructor_458d80);    // ~WCBareVectorBase<CChatMessage>

S3RE_CODE_CONSTANT std::uintptr_t kPrivateConstruct = S3RE_CODE(0x005df8d0, BareVectorConstructor_5df8d0);      // WCBareVectorBase<CPrivateChat>(capacity)
constexpr std::uintptr_t kPrivateIndexCheck = 0x0044db00;     // base_index_check
constexpr std::uintptr_t kPrivateInsertAt = 0x005df950;       // WCValOrderedVector<CPrivateChat>::InsertAt
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBaseConstruct = S3RE_CODE(0x0044e680, LobbyPrivateChatVector_CopyPart);  // WCValVector<CPrivateChat>::base_construct
S3RE_CODE_CONSTANT std::uintptr_t kPrivateDestroy = S3RE_CODE(0x0044cb20, ElementVectorDestructor_44cb20);        // ~WCValOrderedVector<CPrivateChat>
S3RE_CODE_CONSTANT std::uintptr_t kPrivateBareDestroy = S3RE_CODE(0x005dfd90, ElementVectorDestructor_5dfd90);    // ~WCBareVectorBase<CPrivateChat>

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kElementDestroyArg = 0;  // slot 0's argument (no delete)

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}

// One element type's functions.
struct VectorKind {
    std::uintptr_t construct;      // WCBareVectorBase<T>(capacity)
    std::uintptr_t baseConstruct;  // WCValVector<T>::base_construct(const WCValVector<T>*)
    std::uintptr_t destroy;        // ~WCValOrderedVector<T>
    std::uintptr_t bareDestroy;    // ~WCBareVectorBase<T>
    std::uint32_t vtable;          // WCValOrderedVector<T>
    std::uint32_t bareVtable;      // WCBareVectorBase<T>
    std::uint32_t elementBytes;
};

const VectorKind kChats{kChatConstruct, kChatBaseConstruct, kChatDestroy, kChatBareDestroy,
                            vtables::kWCValOrderedVector_CChatMessage, vtables::kWCBareVectorBase_CChatMessage,
                            kChatMessageBytes};
const VectorKind kPrivateChats{kPrivateConstruct, kPrivateBaseConstruct, kPrivateDestroy, kPrivateBareDestroy,
                                   vtables::kWCValOrderedVector_CPrivateChat,
                                   vtables::kWCBareVectorBase_CPrivateChat, kPrivateChatBytes};

// Where an exception would leave the function (the EH map's states).
enum class Stage { None, LocalBuilt, ResultBuilding, LocalDestroying };

void ConstructLocal(const VectorKind& kind, watcom::VectorBase* local) {
    Call(kind.construct, Address(local), kLocalCapacity);
    local->length = 0;
    local->grow = kLocalGrow;
    local->vtable = kind.vtable;
}

// The temporary's inlined destructor: each element's virtual destructor,
// then the block.
void DestroyLocalInline(const VectorKind& kind, watcom::VectorBase* local) {
    if (local->data == 0) {
        return;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(local), nullptr);
    for (std::int32_t i = 0; i < local->filled; ++i) {
        const std::uint32_t element = local->data + static_cast<std::uint32_t>(i) * kind.elementBytes;
        const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(*static_cast<std::uint32_t*>(
            AsPointer(element))));
        reinterpret_cast<Fn1>(vtable[0])(element, nullptr, kElementDestroyArg);
    }
    msvc6::GameOperatorDelete(AsPointer(local->data));
}

// The returned copy of the local, then the local destroyed.
void BuildResult(const VectorKind& kind, watcom::VectorBase* local, std::uint32_t resultAddress,
                 volatile Stage* stage) {
    auto* const result = static_cast<watcom::VectorBase*>(AsPointer(resultAddress));
    Call(kind.construct, resultAddress, 0);
    result->length = 0;
    result->grow = 0;
    *stage = Stage::ResultBuilding;
    result->vtable = kind.vtable;
    Call(kind.baseConstruct, resultAddress, Address(local));
    result->grow = local->grow;
    result->length = result->data != 0 ? local->length : 0;
    local->vtable = kind.bareVtable;
    *stage = Stage::LocalDestroying;
    DestroyLocalInline(kind, local);
}

// The unwinding of the EH maps 0x6838d8 / 0x684150.
void Unwind(const VectorKind& kind, Stage stage, watcom::VectorBase* local, std::uint32_t result) {
    switch (stage) {
    case Stage::None:
        break;
    case Stage::LocalBuilt:
        Call(kind.destroy, Address(local));
        break;
    case Stage::ResultBuilding:
        Call(kind.bareDestroy, result);
        Call(kind.destroy, Address(local));
        break;
    case Stage::LocalDestroying:
        S3RE_CALL(kSkipBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(reinterpret_cast<std::uint32_t*>(local),
                                                                       nullptr);
        Call(kind.destroy, result);
        break;
    }
}

// The try block of TakeChatMessages (the section left on the way out by
// its catch(...)).
void TakeUnderSection(LobbySession* session, watcom::VectorBase* local) {
    auto* const messages = reinterpret_cast<watcom::VectorBase*>(session->chatMessages);
    __try {
        if (local != messages) {  // the inlined operator=
            if (S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
                    reinterpret_cast<watcom::VectorBase*>(local), nullptr, 0) != 0 &&
                local->length > 0) {
                local->length = 0;
            }
            S3RE_CALL(kChatAssign, watcom::LobbyChatMessageVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(local), nullptr, Address(messages));
        }
        S3RE_CALL(kChatResize, watcom::LobbyChatMessageVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(messages), nullptr, 0);
        messages->length = 0;
    } __finally {
        if (AbnormalTermination()) {
            (reinterpret_cast<framework::CCriticalSection*>(AsPointer(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)))))->Leave();
        }
    }
    (reinterpret_cast<framework::CCriticalSection*>(AsPointer(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)))))->Leave();
}

void TakeChatMessages(LobbySession* session, watcom::VectorBase* local, std::uint32_t result,
                      volatile Stage* stage) {
    ConstructLocal(kChats, local);
    *stage = Stage::LocalBuilt;
    (reinterpret_cast<framework::CCriticalSection*>(AsPointer(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)))))->Enter();
    TakeUnderSection(session, local);
    BuildResult(kChats, local, result, stage);
}

void GetPrivateChats(LobbySession* session, watcom::VectorBase* local, std::uint32_t result,
                     volatile Stage* stage) {
    ConstructLocal(kPrivateChats, local);
    *stage = Stage::LocalBuilt;
    auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        const std::uint32_t index = S3RE_CALL(kPrivateIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(chats), nullptr, i);
        S3RE_CALL(kPrivateInsertAt, watcom::PrivateChatVector_InsertAt)(
            reinterpret_cast<watcom::VectorBase*>(local), nullptr, local->length,
            chats->data + index * kPrivateChatBytes);
    }
    BuildResult(kPrivateChats, local, result, stage);
}

}  // namespace

S3RE_HOOK(0x005c6160, LobbyClient_CLobbySession_TakeChatMessages, decltype(&LobbyClient_CLobbySession_TakeChatMessages),
          Original_LobbyClient_CLobbySession_TakeChatMessages, LobbyClient_CLobbySession_TakeChatMessages);
S3RE_HOOK(0x005c9e20, LobbyClient_CLobbySession_GetPrivateChats, decltype(&LobbyClient_CLobbySession_GetPrivateChats),
          Original_LobbyClient_CLobbySession_GetPrivateChats, LobbyClient_CLobbySession_GetPrivateChats);

// Purpose: hands the lobby screen the chat messages received since the last
// call (a copy) and empties the session's list.
std::uint32_t __fastcall LobbyClient_CLobbySession_TakeChatMessages(lobby::LobbySession* self, void* /*edx*/, std::uint32_t result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    __try {
        TakeChatMessages(reinterpret_cast<LobbySession*>(self), &local, result, &stage);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(kChats, stage, &local, result);
        }
    }
    return result;
}

// Purpose: a copy of the session's open private chats (for the lobby
// screen).
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPrivateChats(lobby::LobbySession* self, void* /*edx*/, std::uint32_t result) {
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    __try {
        GetPrivateChats(reinterpret_cast<LobbySession*>(self), &local, result, &stage);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(kPrivateChats, stage, &local, result);
        }
    }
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
// (CalleeStubs; ECX and arguments normalized): the constructors give the
// vector a random block (none or the elements), capacity and `filled`
// (-1..4), assign / insert-at / base_construct change the length, filled or
// block at random, the index check returns a random index below 4; any stub
// call may throw (a game C++ exception). Compared (scene::Same): EAX, the
// exception, the stub calls, the heap log (operator delete), the scene.

namespace {

constexpr std::uint32_t kResultAt = 0x3000;
constexpr std::uint32_t kElementsAt = 0x1000;
constexpr std::uint32_t kElements = 4;

struct TestState {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
};
TestState g_test;

watcom::VectorBase* VectorAt(CGameData* world, std::uint32_t self) {
    return static_cast<watcom::VectorBase*>(AsPointer(Address(world) + self));
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

// The n-th stub call throws.
void MaybeThrow() {
    if (++g_test.calls != g_test.throwAt) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t RandomBlock(test::Rng& rng) {
    return rng.Chance(1, 4) ? 0 : test::scene::SceneAt(kElementsAt);
}

void InstallStubs(test::CalleeStubs& stubs, const VectorKind& kind) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto construct = [](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        watcom::VectorBase* v = VectorAt(w, self);
        v->unk04 = rng.Next32();
        v->data = RandomBlock(rng);
        v->capacity = rng.Below(8);
        v->filled = static_cast<std::int32_t>(rng.Below(6)) - 1;
        return rng.Next32();
    };
    auto change = [](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        watcom::VectorBase* v = VectorAt(w, self);
        switch (rng.Below(4)) {
        case 0: v->length = rng.Below(6); break;
        case 1: v->filled = static_cast<std::int32_t>(rng.Below(6)) - 1; break;
        case 2: v->data = RandomBlock(rng); break;
        default: break;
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
    stubs.Install<0, kSkipBaseDestroy>(plain);
    if (kind.construct == kChatConstruct) {
        stubs.Install<1, kChatConstruct>(construct);
        stubs.Install<1, kChatResize>(change);
        stubs.Install<1, kChatAssign>(change);
        stubs.Install<1, kChatBaseConstruct>(change);
        stubs.Install<0, kChatDestroy>(plain);
        stubs.Install<0, kChatBareDestroy>(plain);
    } else {
        stubs.Install<1, kPrivateConstruct>(construct);
        stubs.Install<1, kPrivateIndexCheck>(index);
        stubs.Install<2, kPrivateInsertAt>(change);
        stubs.Install<1, kPrivateBaseConstruct>(change);
        stubs.Install<0, kPrivateDestroy>(plain);
        stubs.Install<0, kPrivateBareDestroy>(plain);
    }
}

void Compare(test::Context& ctx, SessionResultFn original, SessionResultFn ours, const VectorKind& kind,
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
            std::memcpy(initial.data() + kElementsAt + e * kind.elementBytes, &vtable, 4);
        }
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
        chats->length = rng.Below(5);
        chats->data = test::scene::SceneAt(kElementsAt);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(14) : 0;
        auto run = [&](SessionResultFn fn) {
            g_test = TestState{0, throwAt};
            test::CalleeStubs stubs;
            InstallStubs(stubs, kind);
            return test::scene::Run(
                initial.data(), options,
                [&] { return fn(test::AnyPointer(test::scene::ScenePtr(0)), nullptr, test::scene::SceneAt(kResultAt)); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, name, i)) {
            return;
        }
    }
}

// Wrong: the section left after the result is built.
std::uint32_t __fastcall WrongTake(lobby::LobbySession* self, void* /*edx*/, std::uint32_t result) {
    auto* const session = static_cast<LobbySession*>(self);
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    ConstructLocal(kChats, &local);
    Call(kSectionEnter, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)));
    auto* const messages = reinterpret_cast<watcom::VectorBase*>(session->chatMessages);
    if (Call(kChatResize, Address(&local), 0) != 0 && local.length > 0) {
        local.length = 0;
    }
    Call(kChatAssign, Address(&local), Address(messages));
    Call(kChatResize, Address(messages), 0);
    messages->length = 0;
    BuildResult(kChats, &local, result, &stage);
    Call(kSectionLeave, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)));
    return result;
}

// Wrong: the chats inserted at the front.
std::uint32_t __fastcall WrongPrivate(lobby::LobbySession* self, void* /*edx*/, std::uint32_t result) {
    auto* const session = static_cast<LobbySession*>(self);
    watcom::VectorBase local;
    volatile Stage stage = Stage::None;
    ConstructLocal(kPrivateChats, &local);
    auto* const chats = reinterpret_cast<watcom::VectorBase*>(session->privateChats);
    for (std::uint32_t i = 0; i < chats->length; ++i) {
        const std::uint32_t index = Call(kPrivateIndexCheck, Address(chats), i);
        Call(kPrivateInsertAt, Address(&local), 0, chats->data + index * kPrivateChatBytes);
    }
    BuildResult(kPrivateChats, &local, result, &stage);
    return result;
}

}  // namespace

S3RE_TEST(LobbySessionVectors_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_TakeChatMessages, &LobbyClient_CLobbySession_TakeChatMessages,
            kChats, "TakeChatMessages", 3000);
    Compare(ctx, Original_LobbyClient_CLobbySession_GetPrivateChats, &LobbyClient_CLobbySession_GetPrivateChats,
            kPrivateChats, "GetPrivateChats", 3000);
}

S3RE_TEST(LobbySessionVectors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_TakeChatMessages, &WrongTake, kChats, "TakeChatMessages", 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Original_LobbyClient_CLobbySession_GetPrivateChats, &WrongPrivate, kPrivateChats,
            "GetPrivateChats", 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
