// LobbyClient::priv::CLobbySession::Logout (0x005c5e80) (Dirk\
// lobbyclient.cpp; layout lobby::LobbySession in lobby_client_layout.h plus
// the fields below; lobbyclient-r17). thiscall, no arguments.
//
// IsConnectionLost (0x5cb7d0, AL): EAX its own, nothing else. Otherwise the
// session's critical section entered (0x60d670 on +0x4c); in a try block
// (catch(...) leaves the section and rethrows):
// - with a server connection id (+0x58): a Lobby::CLMLogout (0x5e22d0) sent
//   (0x606ff0 (+0x58, message, 0)) and destroyed (0x602190; unwinding
//   through the thunk 0x434680), then the protocol's 0x608ea0 (+0x58);
// - +0x118 = 2, +0x115 = 0, +0x58 = 0, +0x1a4 = -1;
// - the string +0x1a8 assigned "" (0x7a7868) through a temporary (its
//   allocator byte an uninitialized frame byte, never copied): _Tidy(false)
//   0x402170, assign(text, strlen) 0x4021c0, the string's assign(temp, 0,
//   npos) 0x401d60 (a throw there destroys the temporary by 0x401d20),
//   _Tidy(true) 0x402170;
// - the String vector +0x1b8: resize(0) 0x40a580, length = 0;
// - +0x7c (connection lost) = 0; the own player (+0x5c) deleted through its
//   slot 0 (1) when there is one, +0x5c = 0;
// - the vectors +0xdc (0x5df470 (0)) and +0xf8 (0x5deca0 (0)): length = 0;
// - the groups (+0x11c, 0x11c-byte elements) and the chat messages (+0x154,
//   0x20 bytes) cleared inline: slot 0 (0) of each of the `filled` (signed,
//   re-read) elements, operator delete of the block (also a null one),
//   filled = (filled < 0 ? filled : 0), block = capacity = length = 0.
// The section left; EAX: Leave's.
//
// GetTextMessage (0x005cb4d0) (id, std::string* text, WCValVector<String>*
// arguments) ret 0xc (lobbyclient-r17): AL. IsConnectionLost: AL = 1 (the
// rest of EAX its own). Otherwise under the section, in a try block
// (catch(...) leaves it and rethrows): when +0x1a4 is not the id, the
// name +0x1a8 = "" (as in Logout, the temporary's allocator byte is the
// id's top byte), the String vector +0x1b8 resized to 0 (length 0), +0x1a4
// = id and a Lobby::CLMGetTextMessage (0x5ea2c0 (id)) sent (+0x58) and
// destroyed. Then, when the name differs from "" (compare(0, length, "",
// 0) 0x40a140 non-zero): *text = the name (0x401d60 (name, 0, npos)); the
// arguments assigned the vector +0x1b8 unless the same object (operator=
// inlined: resize(0) 0x40a580 and, when non-zero with a length, length 0;
// base_copy 0x40a380; grow and, with a block, length copied, else length
// 0); the name reset to "" again, the vector +0x1b8 resized to 0 (length
// 0), +0x1a4 = -1; AL = 1. Otherwise AL = 0. The section left (the rest of
// EAX Leave's). Unwinding (EH map 0x684600): the temporaries (0x401d20,
// the message through 0x434680), then the section.

#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::LobbySession;

using LogoutFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using TextMessageFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id, std::uint32_t text,
                                                 std::uint32_t arguments);

std::uint32_t __fastcall LobbyClient_CLobbySession_Logout(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbySession_GetTextMessage(void* self, void* edx, std::uint32_t id,
                                                                 std::uint32_t text, std::uint32_t arguments);

namespace {

// The session's fields Logout resets that lobby::LobbySession does not name
// yet (the same object; +0x1a4 lies inside LobbySession::statusList's span).
#pragma pack(push, 1)
struct LogoutFields {
    std::uint8_t unk000[0xdc];
    watcom::VectorBase vectorDc;       // +0xdc (resize 0x5df470)
    watcom::VectorBase addressesF8;    // +0xf8 Lobby::CSocketAddress (bare resize 0x5deca0)
    std::uint8_t unk114;               // +0x114
    std::uint8_t flag115;              // +0x115
    std::uint8_t unk116[2];            // +0x116
    std::uint32_t state118;            // +0x118 2 after a logout
    watcom::VectorBase groups;         // +0x11c WCValSortedVector<CGroup> (0x11c-byte elements)
    watcom::VectorBase privateChats;   // +0x138
    watcom::VectorBase chatMessages;   // +0x154 WCValOrderedVector<CChatMessage> (0x20-byte elements)
    std::uint8_t unk170[0x34];         // +0x170
    std::uint32_t unk1a4;              // +0x1a4 -1 after a logout
    msvc6::String name1a8;             // +0x1a8
    watcom::VectorBase strings1b8;     // +0x1b8 WCValVector<String>
};
#pragma pack(pop)
static_assert(offsetof(LogoutFields, vectorDc) == 0xdc);
static_assert(offsetof(LogoutFields, flag115) == 0x115);
static_assert(offsetof(LogoutFields, state118) == 0x118);
static_assert(offsetof(LogoutFields, groups) == 0x11c);
static_assert(offsetof(LogoutFields, chatMessages) == 0x154);
static_assert(offsetof(LogoutFields, unk1a4) == 0x1a4);
static_assert(offsetof(LogoutFields, name1a8) == 0x1a8);
static_assert(offsetof(LogoutFields, strings1b8) == 0x1b8);

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kSectionEnter = 0x0060d670;      // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;      // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kLogoutConstruct = 0x005e22d0;   // Lobby::CLMLogout::CLMLogout
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (to, message, 0)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kGenericDestroyThunk = 0x00434680;  // jmp 0x602190 (the EH map's unwind action)
constexpr std::uintptr_t kProtocolClose = 0x00608ea0;     // Lobby::CLobbyProtocol::Update_608ea0 (id)
constexpr std::uintptr_t kStringTidy = 0x00402170;        // std::string::_Tidy(bool)
constexpr std::uintptr_t kStringAssignText = 0x004021c0;  // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;    // std::string::_Tidy(true), out of line
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;  // WCValVector<String>::resize
constexpr std::uintptr_t kVectorDcResize = 0x005df470;    // Lobby_sub_5df470 (the +0xdc vector's resize)
constexpr std::uintptr_t kAddressesResize = 0x005deca0;   // Lobby_sub_5deca0 (bare resize, CSocketAddress)

constexpr std::uintptr_t kStringCompareChars = 0x0040a140;  // std::string::compare(pos, n, text, count)
constexpr std::uintptr_t kStringVectorBaseCopy = 0x0040a380;  // WCBareVectorBase<String>::base_copy
constexpr std::uintptr_t kGetTextConstruct = 0x005ea2c0;   // Lobby::CLMGetTextMessage (id)
constexpr std::uint32_t kStateLoggedOut = 2;
constexpr std::uint32_t kNoValue = 0xFFFFFFFFu;  // -1
constexpr std::uint32_t kSendLast = 0;
constexpr std::uint32_t kGroupBytes = 0x11c;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kDeleteFlag = 1;  // the own player's slot 0 argument

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Fn3>(fn)(self, nullptr, a, b, c);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                   std::uint32_t d) {
    return reinterpret_cast<Fn4>(fn)(self, nullptr, a, b, c, d);
}

// Slot 0 of the object at `object` with one argument.
void CallSlot0(std::uint32_t object, std::uint32_t argument) {
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(*static_cast<std::uint32_t*>(
        AsPointer(object))));
    reinterpret_cast<Fn1>(vtable[0])(object, nullptr, argument);
}

void SendLogout(LobbySession* session) {
    std::uint8_t message[0x14];
    const std::uint32_t built = Call(kLogoutConstruct, Address(message));
    __try {
        Call(kConnectionSend, session->connection, session->connectionArg, built, kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            Call(kGenericDestroyThunk, Address(message));
        }
    }
    Call(kGenericDestroy, Address(message));
    Call(kProtocolClose, session->connection, session->connectionArg);
}

// name = "" through a temporary string (with the given allocator byte;
// Logout's is an uninitialized frame byte, never copied).
void ClearName(msvc6::String* name, std::uint8_t allocator) {
    msvc6::String temp{};
    temp.allocator = allocator;
    const char* const empty = reinterpret_cast<const char*>(texts::kEmpty.address());  // "" (0x7a7868)
    Call(kStringTidy, Address(&temp), 0);
    Call(kStringAssignText, Address(&temp), Address(empty), static_cast<std::uint32_t>(std::strlen(empty)));
    __try {
        Call(kStringAssignSubstr, Address(name), Address(&temp), 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            Call(kStringTidyFree, Address(&temp));
        }
    }
    Call(kStringTidy, Address(&temp), 1);
}

// A Watcom value vector's clear, inlined: the elements' virtual
// destructors, the block freed.
void ClearInline(watcom::VectorBase* vector, std::uint32_t elementBytes) {
    const std::int32_t kept = vector->filled >= 0 ? 0 : vector->filled;
    for (std::int32_t i = 0; i < vector->filled; ++i) {
        CallSlot0(vector->data + static_cast<std::uint32_t>(i) * elementBytes, 0);
    }
    msvc6::GameOperatorDelete(AsPointer(vector->data));
    vector->filled = kept;
    vector->data = 0;
    vector->capacity = 0;
    vector->length = 0;
}

void LogoutUnderSection(LobbySession* session) {
    auto* const fields = reinterpret_cast<LogoutFields*>(session);
    if (session->connectionArg != 0) {
        SendLogout(session);
    }
    fields->state118 = kStateLoggedOut;
    fields->flag115 = 0;
    session->connectionArg = 0;
    fields->unk1a4 = kNoValue;
    ClearName(&fields->name1a8, 0);
    Call(kStringVectorResize, Address(&fields->strings1b8), 0);
    fields->strings1b8.length = 0;
    session->connectionLost = 0;
    if (session->ownPlayer != 0) {
        CallSlot0(session->ownPlayer, kDeleteFlag);
    }
    session->ownPlayer = 0;
    Call(kVectorDcResize, Address(&fields->vectorDc), 0);
    fields->vectorDc.length = 0;
    Call(kAddressesResize, Address(&fields->addressesF8), 0);
    fields->addressesF8.length = 0;
    ClearInline(&fields->groups, kGroupBytes);
    ClearInline(&fields->chatMessages, kChatMessageBytes);
}

}  // namespace

S3RE_HOOK(0x005c5e80, LobbyClient_CLobbySession_Logout, LogoutFn, Original_LobbyClient_CLobbySession_Logout,
          LobbyClient_CLobbySession_Logout);

// Purpose: logs out of the lobby server (when connected) and forgets the
// session's own player, groups, chat messages and the other per-login
// state.
std::uint32_t __fastcall LobbyClient_CLobbySession_Logout(void* self, void* /*edx*/) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost = Call(kIsConnectionLost, Address(session));
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    Call(kSectionEnter, session->lock);
    __try {
        LogoutUnderSection(session);
    } __finally {
        if (AbnormalTermination()) {
            Call(kSectionLeave, session->lock);
        }
    }
    return Call(kSectionLeave, session->lock);
}

namespace {

const char* EmptyText() { return reinterpret_cast<const char*>(texts::kEmpty.address()); }  // "" (0x7a7868)

void ResetStrings(watcom::VectorBase* strings) {
    Call(kStringVectorResize, Address(strings), 0);
    strings->length = 0;
}

void RequestText(LobbySession* session, std::uint32_t id) {
    std::uint8_t message[0x14];
    const std::uint32_t built = Call(kGetTextConstruct, Address(message), id);
    __try {
        Call(kConnectionSend, session->connection, session->connectionArg, built, kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            Call(kGenericDestroyThunk, Address(message));
        }
    }
    Call(kGenericDestroy, Address(message));
}

// WCValVector<String>::operator= inlined.
void AssignStrings(watcom::VectorBase* target, const watcom::VectorBase* source) {
    if (target == source) {
        return;
    }
    if (Call(kStringVectorResize, Address(target), 0) != 0 && target->length > 0) {
        target->length = 0;
    }
    Call(kStringVectorBaseCopy, Address(target), Address(source));
    target->grow = source->grow;
    target->length = target->data != 0 ? source->length : 0;
}

std::uint8_t GetTextUnderSection(LobbySession* session, std::uint32_t id, std::uint32_t text,
                                 std::uint32_t arguments) {
    auto* const fields = reinterpret_cast<LogoutFields*>(session);
    const std::uint8_t allocator = static_cast<std::uint8_t>(id >> 24);
    if (fields->unk1a4 != id) {
        ClearName(&fields->name1a8, allocator);
        ResetStrings(&fields->strings1b8);
        fields->unk1a4 = id;
        RequestText(session, id);
    }
    const char* const empty = EmptyText();
    if (Call(kStringCompareChars, Address(&fields->name1a8), 0, fields->name1a8.len, Address(empty),
             static_cast<std::uint32_t>(std::strlen(empty))) == 0) {
        return 0;
    }
    Call(kStringAssignSubstr, text, Address(&fields->name1a8), 0, msvc6::detail::Npos());
    AssignStrings(static_cast<watcom::VectorBase*>(AsPointer(arguments)), &fields->strings1b8);
    ClearName(&fields->name1a8, allocator);
    ResetStrings(&fields->strings1b8);
    fields->unk1a4 = kNoValue;
    return 1;
}

}  // namespace

S3RE_HOOK(0x005cb4d0, LobbyClient_CLobbySession_GetTextMessage, TextMessageFn,
          Original_LobbyClient_CLobbySession_GetTextMessage, LobbyClient_CLobbySession_GetTextMessage);

// Purpose: asks the lobby server for a text message (by id) and hands it
// out with its arguments once it has arrived; whether it was there.
std::uint32_t __fastcall LobbyClient_CLobbySession_GetTextMessage(void* self, void* /*edx*/, std::uint32_t id,
                                                                 std::uint32_t text, std::uint32_t arguments) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost = Call(kIsConnectionLost, Address(session));
    if ((lost & 0xFF) != 0) {
        return (lost & 0xFFFFFF00u) | 1;
    }
    Call(kSectionEnter, session->lock);
    std::uint8_t got = 0;
    __try {
        got = GetTextUnderSection(session, id, text, arguments);
    } __finally {
        if (AbnormalTermination()) {
            Call(kSectionLeave, session->lock);
        }
    }
    return (Call(kSectionLeave, session->lock) & 0xFFFFFF00u) | got;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionLogout: Logout on a random session in the scene kit's scene;
// every callee a recording stub (CalleeStubs: IsConnectionLost returns a
// random AL, the others random values); the own player (or none), the
// groups' and chat messages' elements are objects with the kit's logging
// thiscall vtable; `filled` -2..4, blocks sometimes null; any stub call may
// throw (a game C++ exception). Compared (scene::Same): EAX, the exception,
// the stub and slot calls, operator delete, the scene.

namespace {

constexpr std::uint32_t kGroupsAt = 0x1000;
constexpr std::uint32_t kMessagesAt = 0x2000;
constexpr std::uint32_t kPlayerAt = 0x3000;
constexpr std::uint32_t kElements = 4;

std::uint32_t g_calls = 0;
std::uint32_t g_throwAt = 0;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void MaybeThrow() {
    if (++g_calls != g_throwAt) {
        return;
    }
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(&thrown, reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

void InstallStubs(test::CalleeStubs& stubs, std::uint32_t lost) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kIsConnectionLost>([lost](CGameData*, std::uint32_t, A) { return lost; });
    stubs.Install<0, kSectionEnter>(plain);
    stubs.Install<0, kSectionLeave>(plain);
    stubs.Install<0, kLogoutConstruct>(plain);
    stubs.Install<3, kConnectionSend>(plain);
    stubs.Install<0, kGenericDestroy>(plain);
    stubs.Install<1, kProtocolClose>(plain);
    stubs.Install<1, kStringTidy>(plain);
    stubs.Install<2, kStringAssignText>(plain);
    stubs.Install<3, kStringAssignSubstr>(plain);
    stubs.Install<0, kStringTidyFree>(plain);
    stubs.Install<1, kStringVectorResize>(plain);
    stubs.Install<1, kVectorDcResize>(plain);
    stubs.Install<1, kAddressesResize>(plain);
    stubs.Install<4, kStringCompareChars>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Chance(1, 3) ? 0u : test::scene::Current().rng.Next32();
    });
    stubs.Install<1, kStringVectorBaseCopy>([](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = reinterpret_cast<watcom::VectorBase*>(reinterpret_cast<std::uint8_t*>(w) + self);
        if (Address(v) - Address(w) < test::scene::kSceneBytes) {
            v->data = rng.Chance(1, 3) ? 0 : rng.Next32();
        }
        return rng.Next32();
    });
    stubs.Install<1, kGetTextConstruct>(plain);
}

void PutVector(test::Rng& rng, watcom::VectorBase* vector, std::uint32_t blockAt) {
    vector->data = rng.Chance(1, 5) ? 0 : test::scene::SceneAt(blockAt);
    vector->filled = static_cast<std::int32_t>(rng.Below(7)) - 2;
    if (vector->data == 0 && vector->filled > 0) {
        vector->filled = 0;
    }
}

enum class Op { Logout, GetText };

constexpr std::uint32_t kTextAt = 0x3800;       // the caller's std::string
constexpr std::uint32_t kArgumentsAt = 0x3900;  // the caller's WCValVector<String>

std::uint32_t CallOp(Op op, void* fn, std::uint32_t id, std::uint32_t arguments) {
    if (op == Op::Logout) {
        return reinterpret_cast<LogoutFn>(fn)(test::scene::ScenePtr(0), nullptr);
    }
    return reinterpret_cast<TextMessageFn>(fn)(test::scene::ScenePtr(0), nullptr, id, test::scene::SceneAt(kTextAt),
                                               arguments);
}

void Compare(test::Context& ctx, Op op, void* ours, int cases) {
    void* const original = op == Op::Logout ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_Logout)
                                            : reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_GetTextMessage);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);  // virtual destructors (flags)
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t vtable = test::scene::ThisVtableAddress();
        for (std::uint32_t e = 0; e < kElements; ++e) {
            std::memcpy(initial.data() + kGroupsAt + e * kGroupBytes, &vtable, 4);
            std::memcpy(initial.data() + kMessagesAt + e * kChatMessageBytes, &vtable, 4);
        }
        std::memcpy(initial.data() + kPlayerAt, &vtable, 4);
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        auto* const fields = reinterpret_cast<LogoutFields*>(initial.data());
        session->ownPlayer = rng.Chance(1, 4) ? 0 : test::scene::SceneAt(kPlayerAt);
        session->connectionArg = rng.Chance(1, 4) ? 0 : rng.Next32();
        PutVector(rng, &fields->groups, kGroupsAt);
        PutVector(rng, &fields->chatMessages, kMessagesAt);
        const std::uint32_t lost = rng.Chance(1, 5) ? (rng.Next32() | 1) : (rng.Next32() & 0xFFFFFF00u);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(24) : 0;
        const std::uint32_t id = rng.Chance(1, 3) ? fields->unk1a4 : rng.Next32();
        const std::uint32_t arguments = rng.Chance(1, 6) ? test::scene::SceneAt(offsetof(LogoutFields, strings1b8))
                                                         : test::scene::SceneAt(kArgumentsAt);
        auto run = [&](void* fn) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs, lost);
            return test::scene::Run(initial.data(), options, [&] { return CallOp(op, fn, id, arguments); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, op == Op::Logout ? "Logout" : "GetTextMessage", i)) {
            return;
        }
    }
}

// Wrong: the own player kept.
std::uint32_t __fastcall WrongLogout(void* self, void* edx) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t player = session->ownPlayer;
    session->ownPlayer = 0;
    const std::uint32_t eax = LobbyClient_CLobbySession_Logout(self, edx);
    session->ownPlayer = player;
    return eax;
}

// Wrong: the arguments' length always copied.
std::uint32_t __fastcall WrongGetText(void* self, void* edx, std::uint32_t id, std::uint32_t text,
                                      std::uint32_t arguments) {
    auto* const fields = static_cast<LogoutFields*>(self);
    const std::uint32_t length = fields->strings1b8.length;
    const std::uint32_t eax = LobbyClient_CLobbySession_GetTextMessage(self, edx, id, text, arguments);
    if ((eax & 0xFF) != 0 && arguments != Address(&fields->strings1b8)) {
        static_cast<watcom::VectorBase*>(AsPointer(arguments))->length = length;
    }
    return eax;
}

}  // namespace

S3RE_TEST(LobbySessionLogout_MatchOriginal) {
    Compare(ctx, Op::Logout, reinterpret_cast<void*>(&LobbyClient_CLobbySession_Logout), 3000);
    Compare(ctx, Op::GetText, reinterpret_cast<void*>(&LobbyClient_CLobbySession_GetTextMessage), 3000);
}

S3RE_TEST(LobbySessionLogout_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Op::Logout, reinterpret_cast<void*>(&WrongLogout), 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Op::GetText, reinterpret_cast<void*>(&WrongGetText), 300);
    S3RE_EXPECT(probe2.failures() > 0);
}

}  // namespace s3re::game
