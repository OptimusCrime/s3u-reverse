// CLobbyDialog::OnPrivateChatInvite (0x004453d0, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a) ret 4: the action functor +0x3264 (provisional): answers the oldest
// private chat request.
//
// The requests: a WCValOrderedVector of 12-byte records at +0x5e80 (data
// +8, filled +0x10, length +0x14; the record's +8 is the requesting
// player's id). Empty: EAX = 0. Otherwise:
// - message (allocator byte: an uninitialized frame byte, ours 0) starts by
//   _Tidy(false) 0x402170; rec = {0, 0, 0} (0x5dc810), then the first
//   record (index check base_index_check 0x44df60 (0)), which is removed
//   inline (an empty vector: NoOp 0x59f200; else from the checked index 0
//   on every record moves down one place, length and filled - 1);
// - the requester's index in the player vector +0x5dfc: CPlayer(id)
//   0x5d9ec0 looked up by its virtual slot 0xc (&player, 1, &found) when
//   the vector isn't empty (-1 otherwise or when not found); ~CPlayer
//   0x5da200; that entry (base_index_check 0x44d200, entries of 0x54
//   bytes): name = GetName 0x5da3b0;
// - message = name + " will mit Dir reden. Ok?" (string_concat_cstr
//   0x401c70 into a temporary, assign_substr(t, 0, npos) 0x401d60); the
//   temporary erased (0x407b10) and released inline (as _Tidy(true)), the
//   name erased and _Tidy(true);
// - answer = ShowMessageBox 0x496d50 on +0xc0 (&message, 3);
// - under the shared data's (+0xc8) lock: CPrivateChat(id) 0x5dc5f0 on the
//   stack, the client's (shared +0x160) AnswerPrivateChat 0x5dd670 (&chat,
//   answer == 1), ~CPrivateChat 0x5dc6f0, ~CLock;
// - answer 1: LobbyDialog_OpenPrivateChat 0x44aba0 (id, 1);
// - message erased inline (_Split, memmove, _Grow, _Eos) and _Tidy(true):
//   EAX = _Tidy's.
// Unwinding (funcinfo 0x6711f0): message (~string; _Tidy_free while
// destroyed), the player, the name and the temporary (~string; _Tidy_free
// while destroyed), the lock and the chat.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_dialog_private_chat.cpp
std::uint32_t __fastcall LobbyDialog_OpenPrivateChat(std::uintptr_t self, void*, std::uint32_t player,
                                                     std::uint32_t waiting);
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall Folded_GetMember8(const void* self, void*);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
std::uint32_t __fastcall LobbyRecord12Vector_FixIndex(VectorBase* self, void*, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_AnswerPrivateChat(lobby::LobbyClient* self, void*, std::uint32_t a0,
                                                                    std::uint32_t a1);
// net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(void* self, void*, std::uint32_t id);
// net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, std::uint32_t result);
// net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(void* self, void*, std::uint32_t id);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kZeroRecord = 0x005dc810;       // Lobby::ZeroThreeDwords_5dc810
constexpr std::uintptr_t kRequestIndex = 0x0044df60;     // WCValOrderedVector<Record12>::base_index_check
constexpr std::uintptr_t kVectorError = 0x0059f200;      // NoOp (the library's error hook)
constexpr std::uintptr_t kGetMember8 = 0x00451100;       // Folded_GetMember8
constexpr std::uintptr_t kPlayerWithId = 0x005d9ec0;     // CPlayer(id)
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;    // ~CPlayer
constexpr std::uintptr_t kPlayerIndex = 0x0044d200;      // WCValOrderedVector<CPlayer>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kGetName = S3RE_CODE(0x005da3b0, LobbyClient_CPlayer_GetName);          // CPlayer::GetName
constexpr std::uintptr_t kConcatRight = 0x00401c70;      // string_concat_cstr (fastcall: self, string; text)
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);   // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kChatConstruct = S3RE_CODE(0x005dc5f0, LobbyClient_CPrivateChat_ConstructWithId);    // CPrivateChat(id)
constexpr std::uintptr_t kChatDestroy = 0x005dc6f0;      // ~CPrivateChat
S3RE_CODE_CONSTANT std::uintptr_t kAnswerChat = S3RE_CODE(0x005dd670, LobbyClient_CLobbyClient_AnswerPrivateChat);       // CLobbyClient::AnswerPrivateChat
constexpr std::uintptr_t kOpenChat = 0x0044aba0;         // LobbyDialog_OpenPrivateChat
constexpr std::uintptr_t kStringTidy = 0x00402170;       // string::_Tidy
constexpr std::uintptr_t kStringDestroy = 0x00401b60;    // ~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;   // string::_Tidy_free

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kSharedData = 0xc8;
constexpr std::size_t kSharedClient = 0x160;
constexpr std::size_t kPlayers = 0x5dfc;   // WCValOrderedVector<CPlayer>
constexpr std::size_t kRequests = 0x5e80;  // WCValOrderedVector of 12-byte requests
constexpr std::uint32_t kPlayerBytes = 0x54;       // sizeof(LobbyClient::CPlayer)
constexpr std::uint32_t kPrivateChatBytes = 0x17c;  // sizeof(LobbyClient::CPrivateChat)
constexpr int kFindSlot = 0xc;                     // a byte offset into the vtable
constexpr std::uint32_t kAskYesNo = 3;             // ShowMessageBox's kind: probably yes / no
constexpr std::uint32_t kAnswerYes = 1;

#pragma pack(push, 1)
struct WatcomVector {
    std::uint32_t vtable;
    std::uint32_t unknown04;
    std::uint32_t data;
    std::uint32_t capacity;
    std::uint32_t filled;
    std::uint32_t length;
};
struct ChatRequest {
    std::uint32_t unknown0;
    std::uint32_t unknown4;
    std::uint32_t playerId;  // +8 (Folded_GetMember8)
};
#pragma pack(pop)
static_assert(sizeof(ChatRequest) == 12);

WatcomVector& Vector(std::uintptr_t self, std::size_t at) { return *reinterpret_cast<WatcomVector*>(self + at); }
ChatRequest* Requests(const WatcomVector& v) { return reinterpret_cast<ChatRequest*>(v.data); }

void TidyFree(String* s) { CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }
void Destroy(String* s) { CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }

// Takes the first request out of the vector (0x445422..0x4454a7).
void TakeFirst(std::uintptr_t self, ChatRequest* request) {
    WatcomVector& v = Vector(self, kRequests);
    *request = Requests(v)[CallThis(S3RE_CALL(kRequestIndex, watcom::LobbyRecord12Vector_FixIndex), &v, 0u)];
    if (v.length == 0) {
        CallThis(S3RE_CALL(kVectorError, NoOp), &v);
        return;
    }
    for (std::int32_t k = static_cast<std::int32_t>(
             CallThis(S3RE_CALL(kRequestIndex, watcom::LobbyRecord12Vector_FixIndex), &v, 0u));
         k < static_cast<std::int32_t>(v.length - 1); ++k) {
        Requests(v)[k] = Requests(v)[k + 1];
    }
    v.length -= 1;
    v.filled -= 1;
}

// The requester's index in the player vector (-1: not there).
std::uint32_t FindPlayer(std::uintptr_t self, std::uint32_t id) {
    alignas(4) std::uint8_t player[kPlayerBytes];
    CallThis(S3RE_CALL(kPlayerWithId, LobbyClient_CPlayer_ConstructWithId), player, id);
    std::uint32_t index = 0xffffffffu;
    __try {
        WatcomVector& players = Vector(self, kPlayers);
        std::uint32_t found = 0;
        if (players.length != 0 &&
            CallVirtual(reinterpret_cast<std::uintptr_t>(&players), kFindSlot / 4, player, 1u, &found) != 0) {
            index = found;
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player);
        }
    }
    CallThis(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player);
    return index;
}

// message = name + " will mit Dir reden. Ok?" (0x445509..0x4455ce).
void BuildQuestion(std::uintptr_t self, String* message, std::uint32_t index) {
    WatcomVector& players = Vector(self, kPlayers);
    const std::uint32_t at = CallThis(S3RE_CALL(kPlayerIndex, watcom::LobbyPlayerVector_FixIndex), &players, index);
    String name;
    CallThis(S3RE_CALL(kGetName, LobbyClient_CPlayer_GetName), players.data + at * kPlayerBytes, &name);
    __try {
        String question;
        S3RE_CALL(kConcatRight, msvc6::String_ConcatChars)(&question, &name, texts::kLobbyWantsToChat.c_str());
        __try {
            msvc6::String_AssignSubstr(message, nullptr, &question, 0, g_stringNpos.get());
        } __finally {
            if (AbnormalTermination()) {
                Destroy(&question);
            }
        }
        __try {
            msvc6::String_Erase(&question, nullptr, 0, g_stringNpos.get());
            msvc6::String_Tidy(&question, nullptr, 1);  // released inline in the original, the same steps
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&question);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&name);
        }
    }
    __try {
        msvc6::String_Erase(&name, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&name);
        }
    }
    msvc6::String_Tidy(&name, nullptr, 1);
}

// The answer to the lobby client, under the lock (0x4455e5..0x445661).
void Answer(std::uintptr_t self, std::uint32_t id, bool yes) {
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
    __try {
        alignas(4) std::uint8_t chat[kPrivateChatBytes];
        CallThis(S3RE_CALL(kChatConstruct, LobbyClient_CPrivateChat_ConstructWithId), chat, id);
        __try {
            CallThis(S3RE_CALL(kAnswerChat, LobbyClient_CLobbyClient_AnswerPrivateChat),
                     Field(Field(self, kSharedData), kSharedClient), chat, yes ? 1u : 0u);
        } __finally {
            if (AbnormalTermination()) {
                CallThis(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat);
            }
        }
        CallThis(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        }
    }
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnPrivateChatInvite(std::uintptr_t self, void* edx, std::uint32_t a);
using OnPrivateChatInviteFn = decltype(&CLobbyDialog_OnPrivateChatInvite);

S3RE_HOOK(0x004453d0, CLobbyDialog_OnPrivateChatInvite, OnPrivateChatInviteFn,
          Original_CLobbyDialog_OnPrivateChatInvite, CLobbyDialog_OnPrivateChatInvite);

// Purpose: Another player asked for a private chat: asks the player
// ("<name> will mit Dir reden. Ok?"), sends the answer to the lobby server
// and opens the chat when accepted.
std::uint32_t __fastcall CLobbyDialog_OnPrivateChatInvite(std::uintptr_t self, void*, std::uint32_t) {
    ChatRequest request;
    CallThis(S3RE_CALL(kZeroRecord, Lobby_ZeroThreeDwords_5dc810), &request);
    if (Vector(self, kRequests).length == 0) {
        return 0;
    }
    String message;
    message.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&message, nullptr, 0);
    __try {
        TakeFirst(self, &request);
        const std::uint32_t index =
            FindPlayer(self, CallThis(S3RE_CALL(kGetMember8, game::ui::Folded_GetMember8), &request));
        BuildQuestion(self, &message, index);
        const std::uint32_t answer = CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox),
                                              Field(self, kDrawThread), &message, kAskYesNo);
        Answer(self, CallThis(S3RE_CALL(kGetMember8, game::ui::Folded_GetMember8), &request), answer == kAnswerYes);
        if (answer == kAnswerYes) {
            CallThis(S3RE_CALL(kOpenChat, game::ui::LobbyDialog_OpenPrivateChat), self,
                     CallThis(S3RE_CALL(kGetMember8, game::ui::Folded_GetMember8), &request), kAnswerYes);
        }
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&message);
        }
    }
    __try {
        msvc6::String_Erase(&message, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&message);
        }
    }
    return CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &message, 1u);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in a buffer
// of its own (compared too); the request vector's records in the scene
// (0..4; the real index check runs, which grows an empty vector on the
// fake heap), the player vector's entries in the scene (1..4), both
// vectors' vtables the scene's fake one (slot 4 recorded, slot 0xc
// answering found / not found and an index). Recording stubs: CPlayer(id),
// ~CPlayer, GetName (a random name on the fake heap), ShowMessageBox (the
// message by contents; answers 1 or another value), the lock,
// CPrivateChat(id), ~CPrivateChat, AnswerPrivateChat, OpenPrivateChat; any
// stub may throw a game exception. Compared: EAX, the dialog, the scene,
// the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kDialogBytes = 0x5ea0;
constexpr std::size_t kRequestBlock = 0x200;
constexpr std::size_t kPlayerBlock = 0x400;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

std::uint32_t FindResult(int slot, std::uint32_t, std::uint32_t* args) {
    test::Rng& rng = scene::Current().rng;
    if (slot != kFindSlot) {
        return 0;
    }
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[2])) = rng.Below(6) - 1;
    return rng.Chance(1, 3) ? 0 : 1;
}

// AnswerPrivateChat: the answer is `sete dl` in the original (the rest of
// EDX is left over): recorded by its low byte.
std::uint32_t __fastcall AnswerChatStub(std::uint32_t self, void*, std::uint32_t chat, std::uint32_t yes) {
    const std::uint32_t args[3] = {chat, yes & 0xff, 0};
    return dt::LogCall(static_cast<std::uint32_t>(kAnswerChat), self, args, 2);
}

int Compare(test::Context& ctx, OnPrivateChatInviteFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kPlayerWithId, 1>().This<kPlayerDestroy, 0>().This<kGetName, 1>().This<kShowMessageBox, 2>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>();
    dt::Ctl().outputArgs[kAnswerChat] = 1;  // the chat: a stub-constructed frame object (its bytes are the frame's)
    stubs.Custom(kAnswerChat, reinterpret_cast<const void*>(&AnswerChatStub));
    stubs.This<kChatConstruct, 1>().This<kChatDestroy, 0>().This<kOpenChat, 2>();
    dt::Ctl().stringArgs[kShowMessageBox] = 1;
    dt::Ctl().outputArgs[kGetName] = 1;
    dt::Ctl().outputArgs[kChatConstruct] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kGetName) {
            static char text[24];
            const std::uint32_t length = rng.Below(20);
            for (std::uint32_t k = 0; k < length; ++k) {
                text[k] = static_cast<char>('a' + rng.Below(26));
            }
            text[length] = 0;
            const std::uint8_t allocator = 0;
            msvc6::String_FromText(reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0])), nullptr, text,
                                   &allocator);
            *eax = args[0];
        } else if (id == kShowMessageBox) {
            *eax = rng.Chance(1, 2) ? kAnswerYes : rng.Below(4);
        }
        return true;
    };
    scene::ThisSlot(4, 1);
    scene::ThisSlot(kFindSlot, 3);
    scene::Current().thisResult = FindResult;
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, std::uint32_t value) {
            std::memcpy(g_dialogInitial + offset, &value, 4);
        };
        const std::uint32_t requests = fill.Chance(1, 6) ? 0 : 1 + fill.Below(4);
        put(kRequests, scene::ThisVtableAddress());
        put(kRequests + 8, scene::SceneAt(kRequestBlock));
        put(kRequests + 0xc, requests + fill.Below(2));
        put(kRequests + 0x10, requests);
        put(kRequests + 0x14, requests);
        put(kSharedData, scene::SceneAt(0x2000));  // its client +0x160 random
        const std::uint32_t players = 1 + fill.Below(4);
        put(kPlayers, scene::ThisVtableAddress());
        put(kPlayers + 8, scene::SceneAt(kPlayerBlock));
        put(kPlayers + 0xc, players);
        put(kPlayers + 0x10, players);
        put(kPlayers + 0x14, fill.Chance(1, 6) ? 0 : players);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 5) ? static_cast<int>(fill.Below(10)) : -1;
        const auto run = [&](OnPrivateChatInviteFn f, std::vector<std::uint8_t>* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result r = dt::RunCase(initial, options, throwAt,
                                          [&] { return f(reinterpret_cast<std::uintptr_t>(g_dialog), nullptr, 7); });
            out->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result a = run(Original_CLobbyDialog_OnPrivateChatInvite, &da);
        const scene::Result b = run(ours, &db);
        // _Tidy(true) of an empty message leaves its address in EAX: a
        // stack address, the frames differ.
        const std::uint32_t mask = scene::OnStack(a.eax) ? 0u : 0xffffffffu;
        bool same = scene::Same(ctx, a, b, mask, "OnPrivateChatInvite", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            dt::ReportLogDifference(ctx, a, b);
            ++failures;
        }
    }
    scene::Current().thisResult = nullptr;
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
    return failures;
}

// Wrong: the request stays in the vector (the filled count isn't lowered).
std::uint32_t __fastcall WrongOnPrivateChatInvite(std::uintptr_t self, void* edx, std::uint32_t a) {
    const bool any = Vector(self, kRequests).length != 0;
    const std::uint32_t result = CLobbyDialog_OnPrivateChatInvite(self, edx, a);
    if (any) {
        Vector(self, kRequests).filled += 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyPrivateChatInvite_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnPrivateChatInvite, 3000), 0);
}

S3RE_TEST(LobbyPrivateChatInvite_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOnPrivateChatInvite, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
