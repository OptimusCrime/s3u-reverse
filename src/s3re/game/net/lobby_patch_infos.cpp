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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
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

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Construct(
    void* self, void*, std::uint32_t text, std::uint32_t code,
    std::uint32_t mostDerived);  // game/net/lobby_player_records.cpp
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    void* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(void* self, void*,
                                                     std::uint32_t address);  // game/net/lobby_udp_senders.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OpenPlayer(void* self, void*,
                                                         std::uint32_t key);  // game/net/protocol_index.cpp
void* __fastcall Lobby_CLMCheckFileVersion_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c);  // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Enter(framework::CCriticalSection* self, void*);    // game/framework/win32_locks.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void*);  // game/framework/win32_exception_copies.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void*);  // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall SocketAddressVector_CheckIndex(::s3re::watcom::VectorBase* self, void*,
                                                        std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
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
constexpr std::uintptr_t kConcatTextString = 0x00408e50;  // operator+(const char*, const string&) (fastcall)
constexpr std::uintptr_t kAddSender = 0x005ee8a0;         // Lobby::CUDPSession::AddSender
constexpr std::uintptr_t kOpenPlayer = 0x00608a80;        // Lobby::CLobbyProtocol::OpenPlayer
constexpr std::uintptr_t kRequestConstruct = 0x005e8380;  // Lobby::CLMCheckFileVersion
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kErrorCode = 0x00613900;         // GetMemberDword18 (CSocketError's code)
constexpr std::uintptr_t kErrorConstruct = 0x005d9a30;    // LobbyClient::CLobbyClientError::CLobbyClientError
constexpr std::uintptr_t kCxxThrow = 0x0061f027;

constexpr std::uint32_t kAddressBytes = 0x24;
constexpr std::uint32_t kErrorBytes = 0x1c;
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

std::uint32_t __fastcall FreeBlock(std::uint32_t block, void*) {
    return msvc6::GameOperatorDelete(Pointer(block));
}

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1);
}

// throw new CLobbyClientError(text, code, 1); `text` lives in the caller
// (destroyed by the unwinding once built).
void ThrowError(Cleanups& c, String* text, const char* message, FirstTemp how, std::uint32_t code,
                std::uint8_t allocator, volatile std::uint32_t& flags, std::uint32_t built) {
    const int base = c.Depth();
    void* const block = msvc6::GameOperatorNew(kErrorBytes);
    c.Push(Address(&FreeBlock), block);
    std::uint32_t error = 0;
    if (block != nullptr) {
        text->allocator = allocator;
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), text, 0);
        c.Push(kStringTidyFree, text);
        AssignThroughTemporaries(c, text, message, how);
        c.Pop();
        flags = flags | built;
        c.PushIf(kStringDestroy, Address(text), &flags, built);
        error = Call(S3RE_CALL(kErrorConstruct, LobbyClient_CLobbyClientError_Construct), block, Address(text),
                     code, kErrorFlag);
    }
    c.PopTo(base);
    c.PushIf(kStringDestroy, Address(text), &flags, built);
    std::uint32_t thrown = error;
    using CxxThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    S3RE_CALL(kCxxThrow, msvc6::Crt_CxxThrowException)(
        &thrown, reinterpret_cast<const void*>(throw_info::kCLobbyClientErrorPointer));
}

std::uint32_t AddressAt(LobbySession* session, std::uint32_t i) {
    auto* const addresses = reinterpret_cast<VectorBase*>(session->vector60);
    const std::uint32_t at =
        Call(S3RE_CALL(kAddressCheckIndex, watcom::SocketAddressVector_CheckIndex), addresses, i);
    return addresses->data + at * kAddressBytes;
}

// 0x5c5205..0x5c524f: every server address resolved, the texts discarded.
void ResolveAddresses(Cleanups& c, LobbySession* session) {
    auto* const addresses = reinterpret_cast<VectorBase*>(session->vector60);
    for (std::uint32_t i = 0; i < addresses->length; ++i) {
        String text{};
        Call(S3RE_CALL(kAddressGetText, Lobby_CSocketAddress_GetText), AddressAt(session, i), Address(&text),
             kWithPort);
        c.Push(kStringTidyFree, &text);
        Call(S3RE_CALL(kStringErase, msvc6::String_Erase), &text, 0, Npos());
        c.Pop();
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &text, 1);
    }
}

int SocketErrorFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// The try block; true with *caught when its catch (CSocketError*) runs.
bool TryResolveAddresses(Cleanups& c, LobbySession* session, void** caught) {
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
void SendRequests(Cleanups& c, LobbySession* session, const std::uint32_t* args) {
    auto* const addresses = reinterpret_cast<VectorBase*>(session->vector60);
    for (std::uint32_t i = 0; i < addresses->length; ++i) {
        String host{};
        const std::uint32_t hostMade = Call(S3RE_CALL(kAddressGetText, Lobby_CSocketAddress_GetText),
                                            AddressAt(session, i), Address(&host), kWithPort);
        c.Push(kStringDestroy, &host);
        String line{};
        S3RE_CALL(kConcatTextString, msvc6::String_ConcatCharsLeft)(
            &line, texts::kSearchingIndexServer.c_str(),
            reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(hostMade)));
        c.Push(kStringTidyFree, &line);
        Call(S3RE_CALL(kStringErase, msvc6::String_Erase), &line, 0, Npos());
        c.Pop();
        Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &line, 1);
        EraseAndFree(c, &host);
        const std::uint32_t sender =
            Call(S3RE_CALL(kAddSender, Lobby_CUDPSession_AddSender), session, AddressAt(session, i));
        Call(S3RE_CALL(kOpenPlayer, Lobby_CLobbyProtocol_OpenPlayer), session->connection, sender);
        std::uint8_t request[0x20] = {};
        const std::uint32_t made = Call(S3RE_CALL(kRequestConstruct, Lobby_CLMCheckFileVersion_Construct), request,
                                        args[0], args[1], args[2]);
        c.Push(kMessageUnwind, request);
        Call(S3RE_CALL(kSendMessage, Lobby_CLobbyProtocol_SendMessage), session->connection, sender, made, 0);
        c.Pop();
        Call(S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy), request);
    }
}

// The caller's vector `to` = `from` (0x5c5608..0x5c56e3), unless the same.
void CopyVector(std::uint32_t to, VectorBase* from, std::uintptr_t resize, std::uintptr_t baseCopy) {
    auto* const target = static_cast<VectorBase*>(Pointer(to));
    if (target == from) {
        return;
    }
    if (Call(resize, target, 0) != 0 && target->length != 0) {
        target->length = 0;
    }
    Call(baseCopy, target, Address(from));
    target->grow = from->grow;
    target->length = target->data != 0 ? from->length : 0;
}

}  // namespace

using GetPatchInfosFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t c, std::uint32_t files, std::uint32_t versions,
                                                   std::uint32_t ids, std::uint32_t dword);
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPatchInfos(LobbySession* self, void* edx, std::uint32_t a,
                                                                 std::uint32_t b, std::uint32_t c,
                                                                 std::uint32_t files, std::uint32_t versions,
                                                                 std::uint32_t ids, std::uint32_t dword);

S3RE_HOOK(0x005c50a0, LobbyClient_CLobbySession_GetPatchInfos, GetPatchInfosFn,
          Original_LobbyClient_CLobbySession_GetPatchInfos, LobbyClient_CLobbySession_GetPatchInfos);

// Purpose: asks the lobby's index servers which patches exist for this
// version of the game (a CheckFileVersion request to every server address)
// and, on a later call, hands back their answer: probably the patch files,
// their versions and ids.
std::uint32_t __fastcall LobbyClient_CLobbySession_GetPatchInfos(LobbySession* self, void*, std::uint32_t a,
                                                                 std::uint32_t b, std::uint32_t c,
                                                                 std::uint32_t files, std::uint32_t versions,
                                                                 std::uint32_t ids, std::uint32_t dword) {
    LobbySession* const session = self;
    const std::uint32_t args[7] = {a, b, c, files, versions, ids, dword};
    const auto allocator = static_cast<std::uint8_t>(c >> 24);  // [ebp+13h]
    Cleanups cleanups;
    volatile std::uint32_t flags = 0;
    String errorText{};  // [ebp-28h] / [ebp-38h]
    std::uint32_t eax = 0;
    Guarded(cleanups, [&] {
        if (static_cast<std::uint8_t>(
                Call(S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost), session)) != 0) {
            ThrowError(cleanups, &errorText, texts::kLobbyGetPatchInfos.c_str(), FirstTemp::FromText, kCodeLost,
                       allocator, flags, kLostTextBuilt);
        }
        Call(S3RE_CALL(kEnter, Win32_CCriticalSection_Enter), session->lock);
        cleanups.Push(kLeave, session->lock);  // catch (...) { Leave; throw; }
        std::uint8_t answered = 0;
        if (session->protocolPending == 0) {
            session->indexServer = 1;
            VectorBase* const fileList = reinterpret_cast<VectorBase*>(session->patchFiles);
            Call(S3RE_CALL(kStringsResize, watcom::StringVector_Resize), fileList, 0);
            fileList->length = 0;
            VectorBase* const versionList = reinterpret_cast<VectorBase*>(session->patchVersions);
            Call(S3RE_CALL(kStringsResize, watcom::StringVector_Resize), versionList, 0);
            versionList->length = 0;
            VectorBase* const idList = reinterpret_cast<VectorBase*>(session->patchIds);
            Call(S3RE_CALL(kDwordsResize, watcom::PtrVector_Resize), idList, 0);
            idList->length = 0;
            session->patchDword = 0;
            session->protocolPending = 1;
            session->answerReceived = 0;
            void* caught = nullptr;
            if (TryResolveAddresses(cleanups, session, &caught)) {
                // The catch (CSocketError* e) block.
                const std::uint32_t code = Call(S3RE_CALL(kErrorCode, GetMemberDword18), caught);
                const bool unresolved =
                    code == kHostNotFound || Call(S3RE_CALL(kErrorCode, GetMemberDword18), caught) == kTryAgain;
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
            SendRequests(cleanups, session, args);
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
            CopyVector(files, reinterpret_cast<VectorBase*>(session->patchFiles), kStringsResize, kStringsBaseCopy);
            CopyVector(versions, reinterpret_cast<VectorBase*>(session->patchVersions), kStringsResize, kStringsBaseCopy);
            CopyVector(ids, reinterpret_cast<VectorBase*>(session->patchIds), kDwordsResize, kDwordsBaseCopy);
            *static_cast<std::uint32_t*>(Pointer(dword)) = session->patchDword;
        }
        cleanups.Pop();
        eax = (Call(S3RE_CALL(kLeave, Win32_CCriticalSection_Leave), session->lock) & ~0xFFu) | answered;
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
    S3RE_CALL(kCxxThrow, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCSocketErrorPointer));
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
    auto* const addresses = reinterpret_cast<VectorBase*>(session->vector60);
    addresses->data = test::scene::SceneAt(kAddressesAt);
    addresses->length = rng.Below(4);
    for (std::uint8_t* field : {session->patchFiles, session->patchVersions, session->patchIds}) {
        auto* const vector = reinterpret_cast<VectorBase*>(field);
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
                         test::scene::SceneAt(vectors[0]), test::scene::SceneAt(vectors[1]),
                         test::scene::SceneAt(vectors[2]), test::scene::SceneAt(kDwordAt));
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
                                            std::uint32_t c, std::uint32_t files, std::uint32_t versions,
                                            std::uint32_t ids, std::uint32_t dword) {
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
