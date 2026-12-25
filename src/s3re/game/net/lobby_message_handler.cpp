// Lobby::CLMMessageHandler (Dirk\Lobby.cpp; vtable 0x65d108, 41 slots): the
// lobby client's handler of the lobby server's messages. Its dispatcher
// calls one virtual per message id; the class itself handles none of them:
// every handler slot is an assertion that throws.
//
// Dispatch (slot 4, 0x005eec50): thiscall (block, message) ret 8. key =
//   block->+0x14, its sender's address (GetAddress 0x49f590); id = the message's first byte
//   (0x6021a0, Dirk\protocol.cpp); a switch (jump table 0x5eeed4): ids
//   4..38 except 19 call their handler slot (CLMMessageHandler,
//   this->OnMessageNN(key, message)); every other id goes to the
//   base class's dispatcher 0x603c20 (this, block, message). EAX: the
//   called function's.
// The handlers (slots 5, 7..40; ret 8, the two arguments unused): the
//   inlined ASSERT(false): a string with "E:\Siedler3\Dirk\Lobby.cpp" and
//   one with "false", each built through two temporaries (as a
//   string-from-C-string helper the compiler inlined does), then
//   Lobby::ThrowDataError (0x5ffcc0) with the handler's source line
//   (0xa8f..0xb4f). Never returns. The frame's strings are not destroyed:
//   only the original's unwinding would free them (known difference of the
//   throwers, see framework/win32_exceptions.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/message_handler.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/compiler.h"
#include "system/exceptions.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Lobby_CLMMessageHandler_OnInvalidMessage(
    void*, void*, const void*, framework::CLMGeneric* message);  // game/net/lobby_invalid_message.cpp
}  // namespace s3re::game

namespace s3re::game {

// framework/win32_exceptions.cpp
void __fastcall Lobby_ThrowDataError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);

namespace {

using msvc6::String;

constexpr std::uintptr_t kMessageId = 0x006021a0;         // AL = the message's first byte (protocol.cpp)
constexpr std::uintptr_t kBaseDispatch = 0x00603c20;      // the base class's dispatcher (protocol.cpp)
constexpr std::uint32_t kStringAll = 0xFFFFFFFF;           // the -1 the first copy passes as length

// The inlined string-from-C-string: a temporary with the text, a second
// temporary copied from it, `target` copied from the second; both
// temporaries destroyed (each copy shares the buffer, so one buffer is left).
void AssignThroughTemporaries(String* target, const char* text) {
    String first{};
    msvc6::String_Tidy(&first, nullptr, 0);
    msvc6::String_AssignChars(&first, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    String second{};
    msvc6::String_Tidy(&second, nullptr, 0);
    msvc6::String_AssignSubstr(&second, nullptr, &first, 0, kStringAll);
    msvc6::String_AssignSubstr(target, nullptr, &second, 0, g_stringNpos.get());
    msvc6::String_Tidy(&second, nullptr, 1);
    msvc6::String_Tidy(&first, nullptr, 1);
}

}  // namespace

// A failed ASSERT(condition) at Dirk\Lobby.cpp `line` (`condition`: the
// expression's text): throws the lobby's data error.
[[noreturn]] void LobbyAssertFailed(const GameText& condition, std::int32_t line) {
    String file{};
    msvc6::String_Tidy(&file, nullptr, 0);
    AssignThroughTemporaries(&file, texts::kLobbyFile.c_str());
    String text{};
    msvc6::String_Tidy(&text, nullptr, 0);
    AssignThroughTemporaries(&text, condition.c_str());
    Lobby_ThrowDataError(&text, &file, line);
    S3RE_UNREACHABLE();  // ThrowDataError never returns
}

// ASSERT(false) at Dirk\Lobby.cpp `line`: throws the lobby's data error.
[[noreturn]] void LobbyAssertFalse(std::int32_t line) {
    LobbyAssertFailed(texts::kFalse, line);
}

using HandlerFn = void(__fastcall*)(lobby::CLMMessageHandler* self, void* edx, lobby::SocketAddress* sender,
                                    framework::CLMGeneric* message);

// Purpose (each): A lobby message the client doesn't expect: the base
// handler class's slot for it is an assertion that throws a data error
// (the lobby session then reports the error and closes).
#define S3RE_LOBBY_UNHANDLED(name, slot, line)                                                                  \
    void lobby::CLMMessageHandler::slot(lobby::SocketAddress* /*sender*/, framework::CLMGeneric* /*message*/) { \
        LobbyAssertFalse(line);                                                                                 \
    }                                                                                                           \
    void __fastcall name(lobby::CLMMessageHandler* self, void* /*edx*/, lobby::SocketAddress* sender, framework::CLMGeneric* message) { \
        self->CLMMessageHandler::slot(sender, message);                                                         \
    }

// Purpose: The base handler's answer to a closed connection: an assertion
// that throws, as for the messages. (The slot's third argument is unused and
// the function never returns.)
void lobby::CLMMessageHandler::OnConnectionClosed(lobby::SocketAddress* /*player*/, std::uint32_t /*lost*/,
                                                  std::uint32_t /*kind*/) {
    LobbyAssertFalse(0xa8f);
}
void __fastcall Lobby_CLMMessageHandler_OnConnectionClosed(lobby::CLMMessageHandler* self, void* /*edx*/,
                                                           lobby::SocketAddress* player, std::uint32_t lost,
                                                           std::uint32_t kind) {
    self->CLMMessageHandler::OnConnectionClosed(player, lost, kind);
}

// The filters accept everything (the hooked 0x5eec30 / 0x5eec40 are in
// lobby_handler_constant_slots.cpp), and a timeout request is ignored
// (0x45c380).
std::uint32_t lobby::CLMMessageHandler::FilterMessageBegin(framework::CLMMessageBlock* /*block*/) { return 1; }
std::uint32_t lobby::CLMMessageHandler::FilterMessage(framework::CLMMessageBlock* /*block*/,
                                                      framework::CLMGeneric* /*message*/) {
    return 1;
}
std::uint32_t lobby::CLMMessageHandler::FilterMessageEnd(framework::CLMMessageBlock* /*block*/) { return 1; }
void lobby::CLMMessageHandler::AdjustTimeout(lobby::SocketAddress* /*player*/, std::uint32_t /*value*/) {}

// clang-format off
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage04, OnMessage04, 0xa96)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage05, OnMessage05, 0xa9d)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage06, OnMessage06, 0xaa4)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage07, OnMessage07, 0xaab)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage08, OnMessage08, 0xab2)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage09, OnMessage09, 0xab9)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage10, OnMessage10, 0xabe)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage11, OnMessage11, 0xac5)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage30, OnMessage30, 0xaca)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage34, OnMessage34, 0xacf)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage35, OnMessage35, 0xad4)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage12, OnMessage12, 0xad9)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage37, OnMessage37, 0xade)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage38, OnMessage38, 0xae3)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage13, OnMessage13, 0xaea)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage14, OnMessage14, 0xaef)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage36, OnMessage36, 0xaf4)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage15, OnMessage15, 0xaf9)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage32, OnMessage32, 0xafe)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage16, OnMessage16, 0xb05)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage17, OnMessage17, 0xb0c)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage18, OnMessage18, 0xb13)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage20, OnMessage20, 0xb18)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage21, OnMessage21, 0xb1d)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage22, OnMessage22, 0xb22)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage23, OnMessage23, 0xb27)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage24, OnMessage24, 0xb2c)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage25, OnMessage25, 0xb31)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage33, OnMessage33, 0xb36)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage26, OnMessage26, 0xb3b)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage27, OnMessage27, 0xb40)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage29, OnMessage29, 0xb45)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage28, OnMessage28, 0xb4a)
S3RE_LOBBY_UNHANDLED(Lobby_CLMMessageHandler_OnMessage31, OnMessage31, 0xb4f)

S3RE_HOOK(0x005eef60, Lobby_CLMMessageHandler_OnConnectionClosed, decltype(&Lobby_CLMMessageHandler_OnConnectionClosed), Original_Lobby_CLMMessageHandler_OnConnectionClosed, Lobby_CLMMessageHandler_OnConnectionClosed);
S3RE_HOOK(0x005ef190, Lobby_CLMMessageHandler_OnMessage04, decltype(&Lobby_CLMMessageHandler_OnMessage04), Original_Lobby_CLMMessageHandler_OnMessage04, Lobby_CLMMessageHandler_OnMessage04);
S3RE_HOOK(0x005ef3c0, Lobby_CLMMessageHandler_OnMessage05, decltype(&Lobby_CLMMessageHandler_OnMessage05), Original_Lobby_CLMMessageHandler_OnMessage05, Lobby_CLMMessageHandler_OnMessage05);
S3RE_HOOK(0x005ef5f0, Lobby_CLMMessageHandler_OnMessage06, decltype(&Lobby_CLMMessageHandler_OnMessage06), Original_Lobby_CLMMessageHandler_OnMessage06, Lobby_CLMMessageHandler_OnMessage06);
S3RE_HOOK(0x005ef820, Lobby_CLMMessageHandler_OnMessage07, decltype(&Lobby_CLMMessageHandler_OnMessage07), Original_Lobby_CLMMessageHandler_OnMessage07, Lobby_CLMMessageHandler_OnMessage07);
S3RE_HOOK(0x005efa50, Lobby_CLMMessageHandler_OnMessage08, decltype(&Lobby_CLMMessageHandler_OnMessage08), Original_Lobby_CLMMessageHandler_OnMessage08, Lobby_CLMMessageHandler_OnMessage08);
S3RE_HOOK(0x005efc80, Lobby_CLMMessageHandler_OnMessage09, decltype(&Lobby_CLMMessageHandler_OnMessage09), Original_Lobby_CLMMessageHandler_OnMessage09, Lobby_CLMMessageHandler_OnMessage09);
S3RE_HOOK(0x005efeb0, Lobby_CLMMessageHandler_OnMessage10, decltype(&Lobby_CLMMessageHandler_OnMessage10), Original_Lobby_CLMMessageHandler_OnMessage10, Lobby_CLMMessageHandler_OnMessage10);
S3RE_HOOK(0x005f00e0, Lobby_CLMMessageHandler_OnMessage11, decltype(&Lobby_CLMMessageHandler_OnMessage11), Original_Lobby_CLMMessageHandler_OnMessage11, Lobby_CLMMessageHandler_OnMessage11);
S3RE_HOOK(0x005f0310, Lobby_CLMMessageHandler_OnMessage30, decltype(&Lobby_CLMMessageHandler_OnMessage30), Original_Lobby_CLMMessageHandler_OnMessage30, Lobby_CLMMessageHandler_OnMessage30);
S3RE_HOOK(0x005f0540, Lobby_CLMMessageHandler_OnMessage34, decltype(&Lobby_CLMMessageHandler_OnMessage34), Original_Lobby_CLMMessageHandler_OnMessage34, Lobby_CLMMessageHandler_OnMessage34);
S3RE_HOOK(0x005f0770, Lobby_CLMMessageHandler_OnMessage35, decltype(&Lobby_CLMMessageHandler_OnMessage35), Original_Lobby_CLMMessageHandler_OnMessage35, Lobby_CLMMessageHandler_OnMessage35);
S3RE_HOOK(0x005f09a0, Lobby_CLMMessageHandler_OnMessage12, decltype(&Lobby_CLMMessageHandler_OnMessage12), Original_Lobby_CLMMessageHandler_OnMessage12, Lobby_CLMMessageHandler_OnMessage12);
S3RE_HOOK(0x005f0bd0, Lobby_CLMMessageHandler_OnMessage37, decltype(&Lobby_CLMMessageHandler_OnMessage37), Original_Lobby_CLMMessageHandler_OnMessage37, Lobby_CLMMessageHandler_OnMessage37);
S3RE_HOOK(0x005f0e00, Lobby_CLMMessageHandler_OnMessage38, decltype(&Lobby_CLMMessageHandler_OnMessage38), Original_Lobby_CLMMessageHandler_OnMessage38, Lobby_CLMMessageHandler_OnMessage38);
S3RE_HOOK(0x005f1030, Lobby_CLMMessageHandler_OnMessage13, decltype(&Lobby_CLMMessageHandler_OnMessage13), Original_Lobby_CLMMessageHandler_OnMessage13, Lobby_CLMMessageHandler_OnMessage13);
S3RE_HOOK(0x005f1260, Lobby_CLMMessageHandler_OnMessage14, decltype(&Lobby_CLMMessageHandler_OnMessage14), Original_Lobby_CLMMessageHandler_OnMessage14, Lobby_CLMMessageHandler_OnMessage14);
S3RE_HOOK(0x005f1490, Lobby_CLMMessageHandler_OnMessage36, decltype(&Lobby_CLMMessageHandler_OnMessage36), Original_Lobby_CLMMessageHandler_OnMessage36, Lobby_CLMMessageHandler_OnMessage36);
S3RE_HOOK(0x005f16c0, Lobby_CLMMessageHandler_OnMessage15, decltype(&Lobby_CLMMessageHandler_OnMessage15), Original_Lobby_CLMMessageHandler_OnMessage15, Lobby_CLMMessageHandler_OnMessage15);
S3RE_HOOK(0x005f18f0, Lobby_CLMMessageHandler_OnMessage32, decltype(&Lobby_CLMMessageHandler_OnMessage32), Original_Lobby_CLMMessageHandler_OnMessage32, Lobby_CLMMessageHandler_OnMessage32);
S3RE_HOOK(0x005f1b20, Lobby_CLMMessageHandler_OnMessage16, decltype(&Lobby_CLMMessageHandler_OnMessage16), Original_Lobby_CLMMessageHandler_OnMessage16, Lobby_CLMMessageHandler_OnMessage16);
S3RE_HOOK(0x005f1d50, Lobby_CLMMessageHandler_OnMessage17, decltype(&Lobby_CLMMessageHandler_OnMessage17), Original_Lobby_CLMMessageHandler_OnMessage17, Lobby_CLMMessageHandler_OnMessage17);
S3RE_HOOK(0x005f1f80, Lobby_CLMMessageHandler_OnMessage18, decltype(&Lobby_CLMMessageHandler_OnMessage18), Original_Lobby_CLMMessageHandler_OnMessage18, Lobby_CLMMessageHandler_OnMessage18);
S3RE_HOOK(0x005f21b0, Lobby_CLMMessageHandler_OnMessage20, decltype(&Lobby_CLMMessageHandler_OnMessage20), Original_Lobby_CLMMessageHandler_OnMessage20, Lobby_CLMMessageHandler_OnMessage20);
S3RE_HOOK(0x005f23e0, Lobby_CLMMessageHandler_OnMessage21, decltype(&Lobby_CLMMessageHandler_OnMessage21), Original_Lobby_CLMMessageHandler_OnMessage21, Lobby_CLMMessageHandler_OnMessage21);
S3RE_HOOK(0x005f2610, Lobby_CLMMessageHandler_OnMessage22, decltype(&Lobby_CLMMessageHandler_OnMessage22), Original_Lobby_CLMMessageHandler_OnMessage22, Lobby_CLMMessageHandler_OnMessage22);
S3RE_HOOK(0x005f2840, Lobby_CLMMessageHandler_OnMessage23, decltype(&Lobby_CLMMessageHandler_OnMessage23), Original_Lobby_CLMMessageHandler_OnMessage23, Lobby_CLMMessageHandler_OnMessage23);
S3RE_HOOK(0x005f2a70, Lobby_CLMMessageHandler_OnMessage24, decltype(&Lobby_CLMMessageHandler_OnMessage24), Original_Lobby_CLMMessageHandler_OnMessage24, Lobby_CLMMessageHandler_OnMessage24);
S3RE_HOOK(0x005f2ca0, Lobby_CLMMessageHandler_OnMessage25, decltype(&Lobby_CLMMessageHandler_OnMessage25), Original_Lobby_CLMMessageHandler_OnMessage25, Lobby_CLMMessageHandler_OnMessage25);
S3RE_HOOK(0x005f2ed0, Lobby_CLMMessageHandler_OnMessage33, decltype(&Lobby_CLMMessageHandler_OnMessage33), Original_Lobby_CLMMessageHandler_OnMessage33, Lobby_CLMMessageHandler_OnMessage33);
S3RE_HOOK(0x005f3100, Lobby_CLMMessageHandler_OnMessage26, decltype(&Lobby_CLMMessageHandler_OnMessage26), Original_Lobby_CLMMessageHandler_OnMessage26, Lobby_CLMMessageHandler_OnMessage26);
S3RE_HOOK(0x005f3330, Lobby_CLMMessageHandler_OnMessage27, decltype(&Lobby_CLMMessageHandler_OnMessage27), Original_Lobby_CLMMessageHandler_OnMessage27, Lobby_CLMMessageHandler_OnMessage27);
S3RE_HOOK(0x005f3560, Lobby_CLMMessageHandler_OnMessage29, decltype(&Lobby_CLMMessageHandler_OnMessage29), Original_Lobby_CLMMessageHandler_OnMessage29, Lobby_CLMMessageHandler_OnMessage29);
S3RE_HOOK(0x005f3790, Lobby_CLMMessageHandler_OnMessage28, decltype(&Lobby_CLMMessageHandler_OnMessage28), Original_Lobby_CLMMessageHandler_OnMessage28, Lobby_CLMMessageHandler_OnMessage28);
S3RE_HOOK(0x005f39c0, Lobby_CLMMessageHandler_OnMessage31, decltype(&Lobby_CLMMessageHandler_OnMessage31), Original_Lobby_CLMMessageHandler_OnMessage31, Lobby_CLMMessageHandler_OnMessage31);
// clang-format on

// Purpose: Hands a message from the lobby server to the handler for its
// id (the lobby client's handler class overrides them); ids the class
// doesn't know go to the base class's dispatcher.
void lobby::CLMMessageHandler::Dispatch(framework::CLMMessageBlock* block, framework::CLMGeneric* message) {
    lobby::SocketAddress* const sender = block->GetAddress();
    const std::uint32_t id = static_cast<std::uint8_t>(message->GetId());
    // clang-format off
    switch (id) {  // ids 4..38 except 19
    case 4: OnMessage04(sender, message); return;
    case 5: OnMessage05(sender, message); return;
    case 6: OnMessage06(sender, message); return;
    case 7: OnMessage07(sender, message); return;
    case 8: OnMessage08(sender, message); return;
    case 9: OnMessage09(sender, message); return;
    case 10: OnMessage10(sender, message); return;
    case 11: OnMessage11(sender, message); return;
    case 12: OnMessage12(sender, message); return;
    case 13: OnMessage13(sender, message); return;
    case 14: OnMessage14(sender, message); return;
    case 15: OnMessage15(sender, message); return;
    case 16: OnMessage16(sender, message); return;
    case 17: OnMessage17(sender, message); return;
    case 18: OnMessage18(sender, message); return;
    case 20: OnMessage20(sender, message); return;
    case 21: OnMessage21(sender, message); return;
    case 22: OnMessage22(sender, message); return;
    case 23: OnMessage23(sender, message); return;
    case 24: OnMessage24(sender, message); return;
    case 25: OnMessage25(sender, message); return;
    case 26: OnMessage26(sender, message); return;
    case 27: OnMessage27(sender, message); return;
    case 28: OnMessage28(sender, message); return;
    case 29: OnMessage29(sender, message); return;
    case 30: OnMessage30(sender, message); return;
    case 31: OnMessage31(sender, message); return;
    case 32: OnMessage32(sender, message); return;
    case 33: OnMessage33(sender, message); return;
    case 34: OnMessage34(sender, message); return;
    case 35: OnMessage35(sender, message); return;
    case 36: OnMessage36(sender, message); return;
    case 37: OnMessage37(sender, message); return;
    case 38: OnMessage38(sender, message); return;
    default: break;
    }
    // clang-format on
    S3RE_CALL(kBaseDispatch, Lobby_CLMMessageHandler_OnInvalidMessage)(this, nullptr, block, message);
}

void __fastcall Lobby_CLMMessageHandler_Dispatch(lobby::CLMMessageHandler* self, void* /*edx*/,
                                                 framework::CLMMessageBlock* block, framework::CLMGeneric* message) {
    self->CLMMessageHandler::Dispatch(block, message);
}

using DispatchFn = decltype(&Lobby_CLMMessageHandler_Dispatch);

S3RE_HOOK(0x005eec50, Lobby_CLMMessageHandler_Dispatch, decltype(&Lobby_CLMMessageHandler_Dispatch), Original_Lobby_CLMMessageHandler_Dispatch,
          Lobby_CLMMessageHandler_Dispatch);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests.
//
// Handlers: called under SEH with random arguments; compared: that both
// throw, the throw info and the thrown CDataError (vtable, virtual-base
// pointer, allocator; the message's length, capacity and text).
//
// Dispatch: the message-id function 0x6021a0 and the base dispatcher
// 0x603c20 replaced by recording stubs (the id from the case: mostly 0..40,
// sometimes any byte); the object's vtable is a table of 41 recording
// slots; the sender a buffer with a random dword at +0x14. Compared: EAX,
// the stub calls and the slot calls.
// ---------------------------------------------------------------------------

namespace {

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    void* object = nullptr;
};

int ThrowFilter(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->object = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

Thrown GuardedCall(HandlerFn fn, std::uint32_t self, std::uint32_t key, std::uint32_t message) {
    Thrown out;
    __try {
        fn(test::AnyPointer(self), nullptr, test::AnyPointer(key), test::AnyPointer(message));
    } __except (ThrowFilter(GetExceptionInformation(), &out)) {
    }
    return out;
}

// The thrown exception's message string (Win32::CException: +8).
const String& ThrownMessage(const void* object) {
    return *reinterpret_cast<const String*>(static_cast<const std::uint8_t*>(object) + 8);
}

struct HandlerPair {
    HandlerFn original;
    HandlerFn ours;
};

#define S3RE_LOBBY_PAIR(name) HandlerPair{Original_##name, &name}

std::vector<HandlerPair> AllHandlers() {
    return {
        // (its third argument is unused and it never returns)
        HandlerPair{reinterpret_cast<HandlerFn>(Original_Lobby_CLMMessageHandler_OnConnectionClosed),
                    reinterpret_cast<HandlerFn>(&Lobby_CLMMessageHandler_OnConnectionClosed)},
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage04),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage05), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage06),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage07), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage08),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage09), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage10),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage11), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage30),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage34), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage35),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage12), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage37),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage38), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage13),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage14), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage36),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage15), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage32),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage16), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage17),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage18), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage20),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage21), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage22),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage23), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage24),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage25), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage33),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage26), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage27),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage29), S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage28),
        S3RE_LOBBY_PAIR(Lobby_CLMMessageHandler_OnMessage31),
    };
}

int CompareHandlers(test::Context& ctx, const std::vector<HandlerPair>& handlers, int rounds) {
    int failures = 0;
    for (int round = 0; round < rounds && failures < 3; ++round) {
        for (std::size_t h = 0; h < handlers.size() && failures < 3; ++h) {
            const std::uint32_t self = ctx.rng().Next32();
            const std::uint32_t key = ctx.rng().Next32();
            const std::uint32_t message = ctx.rng().Next32();
            const Thrown ta = GuardedCall(handlers[h].original, self, key, message);
            const Thrown tb = GuardedCall(handlers[h].ours, self, key, message);
            bool same = S3RE_EXPECT(ta.threw && tb.threw);
            same &= S3RE_EXPECT_EQ(ta.info, tb.info);
            same &= S3RE_EXPECT(ta.object != nullptr && tb.object != nullptr);
            if (same) {
                same &= S3RE_EXPECT_MEM_EQ(ta.object, tb.object, 9);  // vtable, vbase pointer, allocator
                const String& ma = ThrownMessage(ta.object);
                const String& mb = ThrownMessage(tb.object);
                same &= S3RE_EXPECT_EQ(ma.len, mb.len);
                same &= S3RE_EXPECT_EQ(ma.res, mb.res);
                same &= S3RE_EXPECT(ma.ptr != nullptr && mb.ptr != nullptr);
                if (same) {
                    same &= S3RE_EXPECT_MEM_EQ(ma.ptr, mb.ptr, ma.len + 1);
                }
            }
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  round %d, handler %u", round, static_cast<unsigned>(h));
                ++failures;
            }
        }
    }
    return failures;
}

void __fastcall WrongHandler(lobby::CLMMessageHandler*, void*, lobby::SocketAddress*, framework::CLMGeneric*) {
    LobbyAssertFalse(0xb4e);  // wrong: the line before the last handler's
}

// Dispatch: the recording vtable.
struct SlotCall {
    int slot;
    std::uint32_t self;
    std::uint32_t key;
    std::uint32_t message;
    bool operator==(const SlotCall& o) const {
        return slot == o.slot && self == o.self && key == o.key && message == o.message;
    }
};
std::vector<SlotCall>* g_slotLog = nullptr;
std::uint32_t g_slotCase = 0;

template <int Slot>
void __fastcall RecordSlot(lobby::CLMMessageHandler* self, void*, lobby::SocketAddress* sender,
                           framework::CLMGeneric* message) {
    g_slotLog->push_back({Slot, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)),
                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(sender)),
                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(message))});
}

constexpr int kSlots = 41;

template <std::size_t... I>
void FillSlots(HandlerFn* table, std::index_sequence<I...>) {
    ((table[I] = &RecordSlot<static_cast<int>(I)>), ...);
}

struct DispatchRun {
    std::vector<SlotCall> slots;
    std::vector<test::StubCall> stubs;
};

int CompareDispatch(test::Context& ctx, DispatchFn candidate, int cases) {
    HandlerFn vtable[kSlots];
    FillSlots(vtable, std::make_index_sequence<kSlots>{});
    struct Object {
        HandlerFn* vtable;
        std::uint8_t rest[0x50];
    } object{vtable, {}};
    std::uint8_t sender[0x20];
    std::uint8_t messageBytes[0x10];
    std::uint32_t id = 0;
    test::CalleeStubs stubs;
    stubs.Install<0, kMessageId>([&id](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return id | 0xabcd1200u;  // only AL is the id
    });
    stubs.Install<2, kBaseDispatch>(
        [](game::CGameData*, std::uint32_t, const std::uint32_t*) { return g_slotCase ^ 0x5a5a5a5au; });
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        id = ctx.rng().Chance(1, 8) ? ctx.rng().Below(256) : ctx.rng().Below(41);
        ctx.rng().Fill(sender, sizeof(sender));
        g_slotCase = ctx.rng().Next32();
        DispatchRun runs[2];
        const DispatchFn fns[2] = {Original_Lobby_CLMMessageHandler_Dispatch, candidate};
        for (int k = 0; k < 2; ++k) {
            g_slotLog = &runs[k].slots;
            fns[k](reinterpret_cast<lobby::CLMMessageHandler*>(&object), nullptr, reinterpret_cast<framework::CLMMessageBlock*>(sender),
                   test::AnyPointer(messageBytes));
            runs[k].stubs = stubs.Take();
            g_slotLog = nullptr;
        }
        if (!S3RE_EXPECT(runs[0].slots == runs[1].slots) ||
            !S3RE_EXPECT(runs[0].stubs == runs[1].stubs)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, id %u", i, id);
            ++failures;
        }
    }
    return failures;
}

// Wrong: id 19 goes to id 20's handler (slot 35) instead of the base
// dispatcher.
void __fastcall WrongDispatch(lobby::CLMMessageHandler* self, void* edx, framework::CLMMessageBlock* block,
                              framework::CLMGeneric* message) {
    if (static_cast<std::uint8_t>(message->GetId()) == 19) {
        self->OnMessage20(block->GetAddress(), message);
        return;
    }
    Lobby_CLMMessageHandler_Dispatch(self, edx, block, message);
}

}  // namespace

S3RE_TEST(LobbyMessageHandler_MatchOriginal) {
    CompareHandlers(ctx, AllHandlers(), 6);
    CompareDispatch(ctx, &Lobby_CLMMessageHandler_Dispatch, 5000);
}

S3RE_TEST(LobbyMessageHandler_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        std::vector<HandlerPair> handlers = AllHandlers();
        handlers.back().ours = &WrongHandler;
        S3RE_EXPECT(CompareHandlers(probe, handlers, 2) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareDispatch(probe, &WrongDispatch, 3000) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
