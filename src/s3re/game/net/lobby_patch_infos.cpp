// LobbyClient::priv::CLobbySession::GetPatchInfos (0x005c50a0; was
// LobbyClient::priv::CLobbySession::Login; Dirk\lobbyclient.cpp; r21-part2):
// (a, b, c, files*, versions*, ids*, dword*) ret 0x1c; AL: whether the
// answer was there. The name is the original's: the error texts of its
// throws are "Lobby::priv::CLobbySession::GetPatchInfos" and
// "LobbyClient::priv::CLobbySession::GetPatchInfos". Called by
// CLobbyClient::GetPatchInfos (0x5dcc70) with the same seven arguments.
//
// A poll in two calls: the first sends the request, a later one collects
// the answer (the message handler fills +0x7e/+0x80/+0x84..+0xd8).
// - Connection lost (IsConnectionLost 0x5cb7d0, AL): throw new
//   CLobbyClientError("Lobby::priv::CLobbySession::GetPatchInfos", 7, 1)
//   (0x1c bytes, constructor 0x5d9a30; thrown as CLobbyClientError*).
// - The session's critical section entered (Enter 0x60d670 on +0x4c); from
//   here a catch (...) leaves it and rethrows.
// - No request pending (+0x7d clear): +0x114 = 1; the three result vectors
//   emptied (string vectors +0x84 / +0xa0: resize(0) 0x40a580; dword vector
//   +0xbc: resize(0) 0x429a00; length 0 each); +0xd8 = 0, +0x7d = 1, +0x7e
//   = 0. Then in a try block every address of the server list (+0x60,
//   CSocketAddress records of 0x24 bytes, CheckIndex 0x5dee90) is resolved
//   (CSocketAddress::GetText 0x5ecee0 (&text, 1), the text discarded); its
//   catch (Lobby::CSocketError* e): e deleted (virtual slot 0 (1)) and
//   throw new CLobbyClientError("LobbyClient::priv::CLobbySession::
//   GetPatchInfos", code, 1) with code 6 when e's code (GetMemberDword18
//   0x613900) is WSAHOST_NOT_FOUND (11001) or WSATRY_AGAIN (11002), else 7.
//   Then for every address: the text "Searching Index Server at " +
//   GetText(1) made and discarded (the log call is compiled out); the
//   address added as a sender (CUDPSession::AddSender 0x5ee8a0), opened on
//   the connection (+0x54, CLobbyProtocol::OpenPlayer 0x608a80), and a
//   Lobby::CLMCheckFileVersion (0x5e8380 (a, b, c)) sent to it (SendMessage
//   0x606ff0 (sender, message, 0)) and destroyed (0x602190).
// - Answer there (+0x7e set): AL = 1, +0x7e = +0x7d = 0; a result code
//   (+0x80) other than 102 and 9: throw new CLobbyClientError("Lobby::priv::
//   CLobbySession::GetPatchInfos", 10, 1). Else the three vectors copied
//   into the caller's (unless the same object: resize(0) (length 0 when it
//   returns non-zero and the length is set), base_copy 0x40a380 / 0x4732f0,
//   grow copied, length copied when there is a block, else 0) and *dword =
//   +0xd8.
// - The section left (0x60d680). EAX: Leave's with AL the flag.
// The texts of the throws take their allocator byte from the high byte of
// `c` (the original reads [ebp+13h]; its temporaries take [ebp+13h] and
// [ebp+0Fh], they never leave the function). The new error's block pointer
// is stored over the argument slots a / b in the original (the EH map frees
// it from there); the caller never reads them. Unwinding (EH map 0x683550):
// the error's block freed and its text destroyed (flag bits 1, 2, 4, 8 of
// the original's [ebp-18h]) while a constructor runs, the temporaries, the
// message (0x434680), and the catch (...)'s Leave.

#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::lobby::CLobbyClientError* __fastcall LobbyClient_CLobbyClientError_Construct(
    s3re::game::lobby::CLobbyClientError* self, void*, msvc6::String* text, std::uint32_t code,
    std::uint32_t mostDerived);  // game/net/lobby_player_records.cpp
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    lobby::SocketAddress* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCheckFileVersion_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c);  // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void*);  // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall SocketAddressVector_CheckIndex(::s3re::watcom::VectorBase* self, void*,
                                                        std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void*, const VectorBase* from);   // watcom/string_vector.cpp
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*, const VectorBase* from);  // watcom/skiplist_nodes2.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbySession;
using watcom::VectorBase;

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;
constexpr std::uintptr_t kEnter = 0x0060d670;             // Win32::CCriticalSection::Enter
S3RE_CODE_CONSTANT std::uintptr_t kLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);             // Win32::CCriticalSection::Leave
S3RE_CODE_CONSTANT std::uintptr_t kStringsResize = S3RE_CODE(0x0040a580, StringVector_Resize);     // WCValVector<string>::resize
S3RE_CODE_CONSTANT std::uintptr_t kStringsBaseCopy = S3RE_CODE(0x0040a380, StringVector_BaseCopy);   // WCBareVectorBase<string>::base_copy
S3RE_CODE_CONSTANT std::uintptr_t kDwordsResize = S3RE_CODE(0x00429a00, PtrVector_Resize);      // watcom::PtrVector::resize
S3RE_CODE_CONSTANT std::uintptr_t kDwordsBaseCopy = S3RE_CODE(0x004732f0, VectorBaseCopy_4732f0);    // WCBareVectorBase<void*>::base_copy
constexpr std::uintptr_t kAddressCheckIndex = 0x005dee90;  // WCValOrderedVector<CSocketAddress>::CheckIndex
constexpr std::uintptr_t kAddressGetText = 0x005ecee0;    // Lobby::CSocketAddress::GetText (hidden result, withPort)
constexpr std::uintptr_t kAddSender = 0x005ee8a0;         // Lobby::CUDPSession::AddSender
constexpr std::uintptr_t kOpenPlayer = 0x00608a80;        // Lobby::CLobbyProtocol::OpenPlayer
constexpr std::uintptr_t kRequestConstruct = 0x005e8380;  // Lobby::CLMCheckFileVersion
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kErrorConstruct = 0x005d9a30;    // LobbyClient::CLobbyClientError::CLobbyClientError

constexpr std::uint32_t kErrorBytes = sizeof(lobby::CLobbyClientError);  // 0x1c
constexpr std::uint32_t kErrorFlag = 1;           // the CLobbyClientError's third argument
constexpr std::uint32_t kWithPort = 1;            // GetText's argument
constexpr std::uint32_t kHostNotFound = 11001;    // WSAHOST_NOT_FOUND
constexpr std::uint32_t kTryAgain = 11002;        // WSATRY_AGAIN
constexpr std::uint32_t kCodeLost = 7;            // the CLobbyClientError codes thrown here
constexpr std::uint32_t kCodeUnresolved = 6;
constexpr std::uint32_t kCodeAnswer = 10;
constexpr std::uint32_t kAnswerOk = 102;          // the answer codes that count as success
constexpr std::uint32_t kAnswerOkToo = 9;

// The original's flag word [ebp-18h]: which error text was built.
constexpr std::uint32_t kLostTextBuilt = 1;
constexpr std::uint32_t kUnresolvedTextBuilt = 2;
constexpr std::uint32_t kSocketTextBuilt = 4;
constexpr std::uint32_t kAnswerTextBuilt = 8;

std::uint32_t __fastcall FreeBlock(void* block, void*) {
    return msvc6::GameOperatorDelete(block);
}

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

// throw new CLobbyClientError(text, code, 1); `text` lives in the caller
// (destroyed by the unwinding once built).
void ThrowError(Cleanups& c, String* text, const char* message, FirstTemp how, std::uint32_t code,
                std::uint8_t allocator, volatile std::uint32_t& flags, std::uint32_t built) {
    const int base = c.Depth();
    void* const block = msvc6::GameOperatorNew(kErrorBytes);
    c.Push(&FreeBlock, block);
    lobby::CLobbyClientError* error = nullptr;
    if (block != nullptr) {
        text->allocator = allocator;
        text->Tidy(0);
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), text);
        AssignThroughTemporaries(c, text, message, how);
        c.Pop();
        flags = flags | built;
        c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text, &flags, built);
        error = S3RE_CALL(kErrorConstruct, LobbyClient_CLobbyClientError_Construct)(static_cast<lobby::CLobbyClientError*>(block), nullptr, text, code, kErrorFlag);
    }
    c.PopTo(base);
    c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text, &flags, built);
    lobby::CLobbyClientError* thrown = error;
    msvc6::ThrowObject(&thrown, throw_info::kCLobbyClientErrorPointer);
}

lobby::SocketAddress* AddressAt(LobbySession* session, std::uint32_t i) {
    auto* const addresses = session->indexServerAddresses.get();
    const std::uint32_t at =
        S3RE_CALL(kAddressCheckIndex, watcom::SocketAddressVector_CheckIndex)(addresses->Plain(), nullptr, i);
    return &(*addresses)[at];
}

// 0x5c5205..0x5c524f: every server address resolved, the texts discarded.
void ResolveAddresses(Cleanups& c, LobbySession* session) {
    auto* const addresses = session->indexServerAddresses.get();
    for (std::uint32_t i = 0; i < addresses->length; ++i) {
        String text{};
        AddressAt(session, i)->GetText(&text, kWithPort);
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &text);
        text.Erase(0, Npos());
        c.Pop();
        text.Tidy(1);
    }
}

int SocketErrorFilter(const EXCEPTION_RECORD* record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// The try block; true with *caught when its catch (CSocketError*) runs.
bool TryResolveAddresses(Cleanups& c, LobbySession* session, framework::CException** caught) {
    const int depth = c.Depth();
    __try {
        ResolveAddresses(c, session);
        return false;
    } __except (SocketErrorFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
        c.UnwindTo(depth);
        return true;
    }
}

// 0x5c540f..0x5c54f2: the request sent to every server address.
void SendRequests(Cleanups& c, LobbySession* session, const std::uint32_t (&version)[3]) {
    auto* const addresses = session->indexServerAddresses.get();
    for (std::uint32_t i = 0; i < addresses->length; ++i) {
        String host{};
        const msvc6::String* const hostMade =
            AddressAt(session, i)->GetText(&host, kWithPort);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &host);
        String line{};
        msvc6::Join(&line, texts::kSearchingIndexServer.c_str(), hostMade);
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &line);
        line.Erase(0, Npos());
        c.Pop();
        line.Tidy(1);
        EraseAndFree(c, &host);
        lobby::SocketAddress* const server = session->AddSender(AddressAt(session, i));
        session->connection->OpenPlayer(server);
        msvc6::ObjectBytes<framework::CLMGeneric> request{};
        framework::CLMGeneric* const made = S3RE_CALL(kRequestConstruct, Lobby_CLMCheckFileVersion_Construct)(
            request.get(), nullptr, version[0], version[1], version[2]);
        c.Push(MessageUnwind(), request.get());
        session->connection->SendMessage(server, made, 0);
        c.Pop();
        request->Destroy();
    }
}

// The caller's vector `target` = `from` (0x5c5608..0x5c56e3), unless the same.
using ResizeFn = std::uint32_t(__fastcall*)(watcom::PtrVector* self, void* edx, std::uint32_t n);
using CopyPartFn = void(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);
void CopyVector(VectorBase* target, VectorBase* from, ResizeFn resize, CopyPartFn copyPart) {
    if (target == from) {
        return;
    }
    if (resize(target, nullptr, 0) != 0 && target->length != 0) {
        target->length = 0;
    }
    copyPart(target, nullptr, from);
    target->grow = from->grow;
    target->length = target->data != 0 ? from->length : 0;
}

}  // namespace

std::uint32_t __fastcall LobbyClient_CLobbySession_GetPatchInfos(LobbySession* self, void* edx, std::uint32_t a,
                                                                 std::uint32_t b, std::uint32_t c,
                                                                 watcom::VectorBase* files, watcom::VectorBase* versions,
                                                                 watcom::VectorBase* ids, std::uint32_t* dword);

using GetPatchInfosFn = decltype(&LobbyClient_CLobbySession_GetPatchInfos);
S3RE_HOOK(0x005c50a0, LobbyClient_CLobbySession_GetPatchInfos, GetPatchInfosFn,
          Original_LobbyClient_CLobbySession_GetPatchInfos, LobbyClient_CLobbySession_GetPatchInfos);

// Purpose: asks the lobby's index servers which patches exist for this
// version of the game (a CheckFileVersion request to every server address)
// and, on a later call, hands back their answer: probably the patch files,
// their versions and ids.
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPatchInfos(LobbySession* self, void*, std::uint32_t a,
                                                                 std::uint32_t b, std::uint32_t c,
                                                                 watcom::VectorBase* files, watcom::VectorBase* versions,
                                                                 watcom::VectorBase* ids, std::uint32_t* dword) {
    LobbySession* const session = self;
    const std::uint32_t version[3] = {a, b, c};
    const auto allocator = static_cast<std::uint8_t>(c >> 24);  // [ebp+13h]
    Cleanups cleanups;
    volatile std::uint32_t flags = 0;
    String errorText{};  // [ebp-28h] / [ebp-38h]
    std::uint32_t eax = 0;
    Guarded(cleanups, [&] {
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) != 0) {
            ThrowError(cleanups, &errorText, texts::kLobbyGetPatchInfos.c_str(), FirstTemp::FromText, kCodeLost,
                       allocator, flags, kLostTextBuilt);
        }
        session->lock->Enter();
        cleanups.Push(S3RE_CALL(kLeave, Win32_CCriticalSection_Leave), session->lock);  // catch (...) { Leave; throw; }
        std::uint8_t answered = 0;
        if (session->protocolPending == 0) {
            session->indexServer = 1;
            VectorBase* const fileList = session->patchFiles->Plain();
            S3RE_CALL(kStringsResize, watcom::StringVector_Resize)(fileList, nullptr, 0);
            fileList->length = 0;
            VectorBase* const versionList = session->patchVersions->Plain();
            S3RE_CALL(kStringsResize, watcom::StringVector_Resize)(versionList, nullptr, 0);
            versionList->length = 0;
            VectorBase* const idList = session->patchIds->Plain();
            idList->Resize(0);
            idList->length = 0;
            session->patchDword = 0;
            session->protocolPending = 1;
            session->answerReceived = 0;
            framework::CException* caught = nullptr;
            if (TryResolveAddresses(cleanups, session, &caught)) {
                // The catch (CSocketError* e) block.
                const std::uint32_t code = caught->GetCode();
                const bool unresolved =
                    code == kHostNotFound || caught->GetCode() == kTryAgain;
                if (caught != nullptr) {
                    msvc6::DeleteCaughtException(caught);
                }
                if (unresolved) {
                    ThrowError(cleanups, &errorText, texts::kLobbyClientGetPatchInfos.c_str(), FirstTemp::FromText,
                               kCodeUnresolved, allocator, flags, kUnresolvedTextBuilt);
                }
                ThrowError(cleanups, &errorText, texts::kLobbyClientGetPatchInfos.c_str(), FirstTemp::FromText,
                           kCodeLost, allocator, flags, kSocketTextBuilt);
            }
            SendRequests(cleanups, session, version);
        }
        if (session->answerReceived != 0) {
            answered = 1;
            session->answerReceived = 0;
            session->protocolPending = 0;
            const std::uint32_t code = session->answerCode;
            if (code != kAnswerOk && code != kAnswerOkToo) {
                ThrowError(cleanups, &errorText, texts::kLobbyGetPatchInfos.c_str(), FirstTemp::TidyAssign,
                           kCodeAnswer, allocator, flags, kAnswerTextBuilt);
            }
            CopyVector(files, session->patchFiles->Plain(), S3RE_CALL(kStringsResize, watcom::StringVector_Resize),
                       S3RE_CALL(kStringsBaseCopy, watcom::StringVector_BaseCopy));
            CopyVector(versions, session->patchVersions->Plain(),
                       S3RE_CALL(kStringsResize, watcom::StringVector_Resize),
                       S3RE_CALL(kStringsBaseCopy, watcom::StringVector_BaseCopy));
            CopyVector(ids, session->patchIds->Plain(), S3RE_CALL(kDwordsResize, watcom::PtrVector_Resize),
                       S3RE_CALL(kDwordsBaseCopy, watcom::VectorBaseCopy_4732f0));
            *dword = session->patchDword;
        }
        cleanups.Pop();
        eax = (session->lock->Leave() & ~0xFFu) | answered;
    });
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene: connection lost one
// time in eight; a request pending or not, the answer there or not (code
// 102, 9 or another); up to 3 server addresses; the caller's three vectors
// in the scene (or the session's own). Stubs: IsConnectionLost, Enter /
// Leave, the vectors' resize / base_copy, GetText (a random string; throws
// a fake Lobby::CSocketError* one time in five with code 11001, 11002 or
// another), AddSender, OpenPlayer, the request's constructor / destructor,
// SendMessage, the error's constructor (records the text by contents).
// Real: the strings, CheckIndex, the error code getter. Any stub may throw
// (one throw per run). Compared: EAX (AL and the rest), the exception, the
// stub calls, the logs (the fake error's deletion), heap and scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kAddressesAt = 0x400;
constexpr std::uint32_t kVectorsAt = 0x600;   // the caller's three vectors
constexpr std::uint32_t kDwordAt = 0x700;
constexpr std::uint32_t kErrorAt = 0x2f00;    // the fake CSocketError
constexpr std::uint32_t kErrorVtableAt = 0x2f40;

void* __fastcall LoggingDelete(void* self, void*, std::uint32_t flags) {
    test::scene::Log({0xde1e7e00u, test::scene::Norm(Address(self)), flags});
    return self;
}

void ThrowSocketError() {
    test::Rng& rng = test::scene::Current().rng;
    auto* const error = reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kErrorAt));
    auto* const vtable = reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kErrorVtableAt));
    error[0] = test::scene::SceneAt(kErrorVtableAt);
    vtable[0] = Address(reinterpret_cast<void*>(&LoggingDelete));
    static const std::uint32_t kCodes[] = {kHostNotFound, kTryAgain, 10060};
    error[0x18 / 4] = kCodes[rng.Below(3)];
    void* thrown = error;
    msvc6::ThrowObject(&thrown, throw_info::kCSocketErrorPointer);
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto sometimesZero = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Chance(1, 3) ? 0u : test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 8) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kEnter>(plain);
    stubs.Install<0, kLeave>(plain);
    stubs.Install<1, kStringsResize>(sometimesZero);
    stubs.Install<1, kDwordsResize>(sometimesZero);
    auto copy = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kStringsBaseCopy>(copy);
    stubs.Install<1, kDwordsBaseCopy>(copy);
    stubs.Install<2, kAddressGetText>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        if (test::scene::Current().rng.Chance(1, 5)) {
            ThrowSocketError();
        }
        PutRandomString(static_cast<String*>(Pointer(a[0])), 0x3f00);
        return a[0];
    });
    stubs.Install<1, kAddSender>(plain);
    stubs.Install<1, kOpenPlayer>(plain);
    stubs.Install<3, kRequestConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    });
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<3, kErrorConstruct>([](CGameData* w, std::uint32_t s, A a) {
        const auto* const text = static_cast<const String*>(Pointer(a[0]));
        test::scene::Log({0xe7700000u, text->allocator, text->len});
        for (std::uint32_t k = 0; text->ptr != nullptr && k < text->len; ++k) {
            test::scene::Log({static_cast<std::uint8_t>(text->ptr[k])});
        }
        MaybeThrow();
        g_throwAt = 0;
        return Address(w) + s;
    });
}

void BuildScene(std::uint8_t* image, test::Rng& rng) {
    auto* const session = reinterpret_cast<LobbySession*>(image);
    session->protocolPending = rng.Chance(1, 2) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
    session->answerReceived = rng.Chance(1, 2) ? static_cast<std::uint8_t>(1 + rng.Below(255)) : 0;
    static const std::uint32_t kCodes[] = {102, 9, 0, 101};
    session->answerCode = rng.Chance(3, 4) ? kCodes[rng.Below(2)] : kCodes[2 + rng.Below(2)];
    auto* const addresses = session->indexServerAddresses.get();
    addresses->data = reinterpret_cast<lobby::SocketAddress*>(test::scene::ScenePtr(kAddressesAt));
    addresses->length = rng.Below(4);
    for (VectorBase* vector :
         std::initializer_list<VectorBase*>{session->patchFiles->Plain(), session->patchVersions->Plain(),
                                             session->patchIds->Plain()}) {
        vector->data = rng.Chance(1, 4) ? 0 : vector->data;
    }
    for (std::uint32_t k = 0; k < 3; ++k) {
        auto* const vector = reinterpret_cast<VectorBase*>(image + kVectorsAt + k * 0x20);
        vector->data = rng.Chance(1, 4) ? 0 : vector->data;
        vector->length = rng.Chance(1, 3) ? 0 : vector->length;
    }
}

void Compare(test::Context& ctx, GetPatchInfosFn original, GetPatchInfosFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        BuildScene(initial.data(), rng);
        const std::uint32_t a = rng.Next32();
        const std::uint32_t b = rng.Next32();
        const std::uint32_t c = rng.Next32();
        std::uint32_t vectors[3];
        for (std::uint32_t k = 0; k < 3; ++k) {
            vectors[k] = rng.Chance(1, 6) ? 0x84 + k * 0x1c : kVectorsAt + k * 0x20;
        }
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        if (rng.Chance(1, 10)) {
            options.failSize = kErrorBytes;
        }
        auto run = [&](GetPatchInfosFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr, a, b, c,
                         reinterpret_cast<VectorBase*>(test::scene::SceneAt(vectors[0])),
                         reinterpret_cast<VectorBase*>(test::scene::SceneAt(vectors[1])),
                         reinterpret_cast<VectorBase*>(test::scene::SceneAt(vectors[2])),
                         reinterpret_cast<std::uint32_t*>(test::scene::SceneAt(kDwordAt)));
            }, &stubs);
        };
        const test::scene::Result ra = run(original);
        const test::scene::Result rb = run(ours);
        if (!test::scene::Same(ctx, ra, rb, 0xFFFFFFFFu, "get patch infos", i)) {
            return;
        }
    }
}

// Wrong: the answer code 9 not accepted.
std::uint32_t __fastcall WrongGetPatchInfos(LobbySession* self, void* edx, std::uint32_t a, std::uint32_t b,
                                            std::uint32_t c, watcom::VectorBase* files, watcom::VectorBase* versions,
                                                                 watcom::VectorBase* ids, std::uint32_t* dword) {
    if (self->answerCode == kAnswerOkToo) {
        self->answerCode = 1;
    }
    return LobbyClient_CLobbySession_GetPatchInfos(self, edx, a, b, c, files, versions, ids, dword);
}

}  // namespace

S3RE_TEST(LobbyGetPatchInfos_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_GetPatchInfos, &LobbyClient_CLobbySession_GetPatchInfos, 3000);
}

S3RE_TEST(LobbyGetPatchInfos_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_GetPatchInfos, &WrongGetPatchInfos, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
