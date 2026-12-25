// LobbyClient::priv::CLobbySession::IgnorePlayer (0x005c8630; was
// Lobby_sub_5c8630; Dirk\lobbyclient.cpp; r21-part2): (const string& name,
// CGroup* group, bool ignore) ret 0xc. Called by RunChatCommand (0x5c67a0)
// for "/IGNORE " and "/UNIGNORE ".
//
// - A local copy of the name (string(alloc) 0x407880, then assign(name, 0,
//   npos)), logged before ("LOBBY: Ignoring Player %s" with the argument)
//   and after the trimming: leading spaces dropped one by one (operator[]
//   0x4142d0 (0) == ' ': the copy = string(copy, 1, -1)), then trailing ones
//   (operator[] (len - 1): string(copy, 0, len - 1)); "... %s %i" with the
//   copy and the flag.
// - Every player of every group of the session (+0x11c; groups by
//   base_index_check 0x44d600, players by GetVector9c 0x5db530 and
//   0x44d200; both lengths re-read per step) whose name (CPlayer::GetName
//   0x5da3b0) upper-cased (Lobby_ToUpperCopy 0x444580) equals the copy
//   upper-cased (compare 0x441690): "... %i %s %i" (the player's id, the
//   copy, the flag), then
//   - ignore: unless the ignore list (+0x170, WCValSortedVector<unsigned>)
//     holds the id (slot 3 (&id, 0, &index) when not empty), the id is
//     inserted where slot 3 (&id, 3, &index) says (insertAt 0x428d10) and
//     "Ignoring all chat messages from player " + copy goes to the chat;
//   - unignore: when the list holds the id (slot 3 (&id, 0, &index)), it is
//     removed where slot 3 (&id, 1, &index) finds it (removeAt inlined: the
//     later ids moved down, length and filled - 1) and "No longer ignoring
//     chat messages from player " + copy goes to the chat.
//   A chat line: a CChatMessage (0x5dc210 (id of `group`, id of the own
//   player +0x5c, &text, 0)) handed to AddChatMessage (0x5cbd00) and
//   destroyed (0x5dc350). Any matching player counts as found.
// - None found: "Ignore: Player " + copy + " not found!" to the chat.
// - The copy erased and freed. No result: EAX is what the frame's end leaves,
//   and both calls (0x5c6965, 0x5c6a6b) load EAX right afterwards.
// Unwinding (EH map 0x683e80) by stage. The locals sit at the original's
// frame offsets (S3RE_FRAME_THUNK): the copies' allocator bytes come from
// its uninitialized frame bytes (+0x13, +0x2b) and reach the chat lines'
// texts (operator+ and the CChatMessage copy keep them), so they are read
// from the mirrored frame.

#include "common/word_size.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_ConstructFull(
    s3re::game::lobby::ChatMessage* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void*);  // game/net/lobby_chat_message.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game::ui {
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*,
                                            msvc6::String* result);  // game/ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareString(const ::s3re::msvc6::String* self, void*,
                                             const ::s3re::msvc6::String* other);  // msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uintptr_t kToUpperCopy = 0x00444580;       // Lobby_ToUpperCopy (hidden result)
constexpr std::uintptr_t kCompareString = 0x00441690;     // std::string::compare(const string&)
constexpr std::uintptr_t kPlayersIndexCheck = 0x0044d200;  // WCValOrderedVector<CPlayer>::base_index_check
constexpr std::uintptr_t kChatConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // LobbyClient::CChatMessage::~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;    // CLobbySession::AddChatMessage

constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kFindExact = 0;      // the ignore list's slot 3 modes used here
constexpr std::uint32_t kFindToRemove = 1;
constexpr std::uint32_t kFindInsertAt = 3;
constexpr std::uint32_t kAllChars = 0xFFFFFFFFu;  // string(x, pos, -1): the rest
constexpr char kSpace = ' ';

// The original's frame (F = ESP after its prologue, entry - 0xdc).
constexpr std::size_t kFrameBelow = 0xdc;
struct IgnorePlayerFrame {
    std::uint8_t unk00[0x0c];
    std::uint32_t index;                                // +0x0c the ignore list's index (slot 3's out parameter)
    std::uint8_t unk10[3];
    std::uint8_t partAllocator;                         // +0x13 the trimming substrings' allocator byte
    std::uint8_t unk14[4];
    String copy;                                        // +0x18 the copy of the name
    std::uint8_t unk28[3];
    std::uint8_t copyAllocator;                         // +0x2b
    std::uint32_t insertId;                             // +0x2c
    String part;                                        // +0x30 a trimmed substring / the player's name upper-cased
    std::uint32_t findId;                               // +0x40
    std::uint32_t flag;                                 // +0x44 the flag as a dword (the DebugLog argument)
    std::uint32_t removeId;                             // +0x48
    std::uint32_t ignoreFindId;                         // +0x4c
    String noLongerText;                                // +0x50 also "... not found!"
    String ignoringText;                                // +0x60 also "Ignore: Player " + copy
    String upperCopy;                                   // +0x70
    String playerName;                                  // +0x80
    msvc6::ObjectBytes<lobby::ChatMessage> noLongerChat;  // +0x90 also the "not found" chat line
    msvc6::ObjectBytes<lobby::ChatMessage> ignoringChat;  // +0xb0
};
static_assert(sizeof(void*) != 4 || (offsetof(IgnorePlayerFrame, partAllocator) == 0x13 && offsetof(IgnorePlayerFrame, copyAllocator) == 0x2b));
static_assert(sizeof(void*) != 4 || (offsetof(IgnorePlayerFrame, playerName) == 0x80 && offsetof(IgnorePlayerFrame, ignoringChat) == 0xb0));

const char* CStr(const String& s) { return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get(); }

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

char CharAt(String* s, std::uint32_t pos) {
    return *s->At(pos);
}

// 0x5c86ad..0x5c87ab: leading, then trailing spaces dropped one at a time.
void TrimSpaces(Cleanups& c, IgnorePlayerFrame* frame, String* copy) {
    String* const part = &frame->part;
    const std::uint8_t* const allocator = &frame->partAllocator;
    while (CharAt(copy, 0) == kSpace) {
        part->FromSubstr(copy, 1, kAllChars, allocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), part);
        copy->AssignSubstr(part, 0, Npos());
        EraseAndFree(c, part);
    }
    while (CharAt(copy, copy->len - 1) == kSpace) {
        part->FromSubstr(copy, 0, copy->len - 1, allocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), part);
        copy->AssignSubstr(part, 0, Npos());
        EraseAndFree(c, part);
    }
}

VectorBase* IgnoredOf(LobbySession* session) { return &session->ignoredPlayers; }

// Player `j` of group `i` (both index checks, data re-read after them).
lobby::Player* PlayerAt(LobbySession* session, std::uint32_t i, std::uint32_t j) {
    auto* const players = GroupAt(session, i)->GetPlayers();
    const std::uint32_t at = S3RE_CALL(kPlayersIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, j);
    return &(*players)[at];
}

VectorBase* PlayersOf(LobbySession* session, std::uint32_t i) {
    return GroupAt(session, i)->GetPlayers();
}

std::uint32_t FindIn(VectorBase* list, const std::uint32_t* id, std::uint32_t mode, std::uint32_t* index) {
    return list->Find(id, mode, index);
}

// 0x5c8816..0x5c892f: the player's name upper-cased equals the copy
// upper-cased.
bool NameMatches(Cleanups& c, IgnorePlayerFrame* frame, LobbySession* session, String* copy, std::uint32_t i,
                 std::uint32_t j) {
    String* const upperCopy = &frame->upperCopy;
    msvc6::String* const upperCopyMade =
        S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(copy, nullptr, upperCopy);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upperCopy);
    String* const name = &frame->playerName;
    const msvc6::String* const nameMade =
        PlayerAt(session, i, j)->GetName(name);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), name);
    String* const upperName = &frame->part;
    const msvc6::String* const upperNameMade =
        S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(nameMade, nullptr, upperName);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), upperName);
    const bool same =
        static_cast<std::uint32_t>(S3RE_CALL(kCompareString, msvc6::String_CompareString)(upperNameMade, nullptr, upperCopyMade)) == 0;
    EraseAndFree(c, upperName);
    EraseAndFree(c, name);
    EraseAndFree(c, upperCopy);
    return same;
}

// A chat line: the text (operator+ (prefix, copy), plus `suffix` when given)
// as a CChatMessage of `group` from the own player, handed to
// AddChatMessage.
void AddLine(Cleanups& c, LobbySession* session, const lobby::Group* group, const char* prefix,
             String* copy, String* text, const char* suffix, String* suffixText, lobby::ChatMessage* chat) {
    const msvc6::String* made = msvc6::Join(text, prefix, copy);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text);
    String* whole = text;
    if (suffix != nullptr) {
        whole = suffixText;
        made = msvc6::Join(whole, made, suffix);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), whole);
    }
    const std::uint32_t own = session->ownPlayer->GetId();
    lobby::ChatMessage* const chatMade =
        chat->ConstructFull(group->GetId(), static_cast<std::uint32_t>(own), made, 0);
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CChatMessage_Destroy), chat);
    session->AddChatMessage(chatMade);
    c.Pop();
    chat->Destroy();
    if (suffix != nullptr) {
        EraseAndFree(c, whole);
    }
    EraseAndFree(c, text);
}

// 0x5c89af..0x5c8b2b: put the player's id on the ignore list.
void Ignore(Cleanups& c, IgnorePlayerFrame* frame, LobbySession* session, const lobby::Group* group, String* copy,
            std::uint32_t i, std::uint32_t j) {
    VectorBase* const ignored = IgnoredOf(session);
    auto* const index = &frame->index;
    auto* const findId = &frame->ignoreFindId;
    *findId = PlayerAt(session, i, j)->GetId();
    *index = 0;
    if (ignored->length != 0 && FindIn(ignored, findId, kFindExact, index) != 0) {
        return;  // already ignored
    }
    auto* const insertId = &frame->insertId;
    *insertId = PlayerAt(session, i, j)->GetId();
    *index = 0;
    if (ignored->length != 0) {
        FindIn(ignored, insertId, kFindInsertAt, index);
    }
    watcom::IntVectorOf(ignored)->InsertAt(*index, insertId);
    AddLine(c, session, group, texts::kIgnoringAllFrom.c_str(), copy, &frame->ignoringText, nullptr, nullptr,
            frame->ignoringChat.get());
}

// 0x5c8b30..0x5c8cd0: take the player's id off the ignore list.
void Unignore(Cleanups& c, IgnorePlayerFrame* frame, LobbySession* session, const lobby::Group* group, String* copy,
              std::uint32_t i, std::uint32_t j) {
    VectorBase* const ignored = IgnoredOf(session);
    auto* const index = &frame->index;
    auto* const findId = &frame->findId;
    *findId = PlayerAt(session, i, j)->GetId();
    *index = 0;
    if (ignored->length == 0 || FindIn(ignored, findId, kFindExact, index) == 0) {
        return;  // not ignored
    }
    auto* const removeId = &frame->removeId;
    *removeId = PlayerAt(session, i, j)->GetId();
    *index = 0;
    if (ignored->length != 0 && FindIn(ignored, removeId, kFindToRemove, index) != 0) {
        // removeAt inlined (signed index compares).
        auto* const ids = static_cast<std::uint32_t*>(ignored->data);
        for (std::int32_t at = static_cast<std::int32_t>(*index);
             at < static_cast<std::int32_t>(ignored->length - 1); ++at) {
            ids[at] = ids[at + 1];
        }
        ignored->length = ignored->length - 1;
        ignored->filled = ignored->filled - 1;
    }
    AddLine(c, session, group, texts::kNoLongerIgnoring.c_str(), copy, &frame->noLongerText, nullptr, nullptr,
            frame->noLongerChat.get());
}

}  // namespace

// The stack arguments.
struct IgnorePlayerArgs {
    const String* name;
    const lobby::Group* group;
    std::uint32_t ignore;  // a bool: only its low byte counts
};
static_assert(sizeof(void*) != 4 || sizeof(IgnorePlayerArgs) == 0xc);

void __fastcall IgnorePlayerBody(LobbySession* self, IgnorePlayerFrame* frame, const IgnorePlayerArgs* args);

#if S3RE_64BIT()
void __fastcall LobbyClient_CLobbySession_IgnorePlayer(LobbySession* self, void*, const String* name,
                                                       const lobby::Group* group, std::uint32_t ignore) {
    RunInFrame(&IgnorePlayerBody, self, IgnorePlayerArgs{name, group, ignore});
}
#else
__declspec(naked) void __fastcall LobbyClient_CLobbySession_IgnorePlayer(LobbySession* /*self*/, void* /*edx*/,
                                                                         const String* /*name*/,
                                                                         const lobby::Group* /*group*/,
                                                                         std::uint32_t /*ignore*/)
    S3RE_FRAME_THUNK(IgnorePlayerBody, 0xdc, 0xc)
#endif  // S3RE_64BIT()

using IgnorePlayerFn = decltype(&LobbyClient_CLobbySession_IgnorePlayer);
S3RE_HOOK_NAKED(0x005c8630, LobbyClient_CLobbySession_IgnorePlayer, IgnorePlayerFn,
                Original_LobbyClient_CLobbySession_IgnorePlayer, LobbyClient_CLobbySession_IgnorePlayer);

// Purpose: the lobby chat commands "/IGNORE name" and "/UNIGNORE name": puts
// the players of that name on the session's ignore list (or takes them off)
// and tells the user in the chat.
void __fastcall IgnorePlayerBody(LobbySession* self, IgnorePlayerFrame* frame, const IgnorePlayerArgs* args) {
    static_assert(kFrameBelow == 0xdc);
    LobbySession* const session = self;
    const String* const name = args->name;
    const lobby::Group* const group = args->group;
    String* const copy = &frame->copy;
    Cleanups c;
    Guarded(c, [&] {
        copy->Default(&frame->copyAllocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), copy);
        GameDebugLog(texts::kLogIgnoringPlayer, CStr(*name));
        copy->AssignSubstr(name, 0, Npos());
        TrimSpaces(c, frame, copy);
        const std::uint32_t flag = args->ignore & 0xFF;
        GameDebugLog(texts::kLogIgnoringPlayerFlag, CStr(*copy), flag);
        frame->flag = flag;
        bool found = false;
        for (std::uint32_t i = 0; i < GroupsOf(session)->length; ++i) {
            if (PlayersOf(session, i)->length == 0) {
                continue;
            }
            std::uint32_t j = 0;
            do {
                if (NameMatches(c, frame, session, copy, i, j)) {
                    const char* const text = CStr(*copy);
                    lobby::Player* const player = PlayerAt(session, i, j);
                    GameDebugLog(texts::kLogIgnoringPlayerId, player->GetId(),
                                 text, frame->flag);
                    if ((args->ignore & 0xFF) != 0) {
                        Ignore(c, frame, session, group, copy, i, j);
                    } else {
                        Unignore(c, frame, session, group, copy, i, j);
                    }
                    found = true;
                }
                ++j;
            } while (j < PlayersOf(session, i)->length);
        }
        if (!found) {
            AddLine(c, session, group, texts::kIgnorePlayerPrefix.c_str(), copy, &frame->ignoringText,
                    texts::kNotFound.c_str(), &frame->noLongerText, frame->noLongerChat.get());
        }
        c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
        copy->Erase(0, Npos());
        c.Pop();
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(copy, nullptr, 1);
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene with up to 3 groups of up
// to 3 players, named from a small set of names (so that some match the
// argument in upper case); the argument a name from the same set with
// spaces around it; the ignore list (scene data, capacity 8) with the kit's
// logging vtable (slot 3 finds one time in two, a random index up to the
// length). Stubs: compare (by the texts; may throw), the CChatMessage
// constructor (records the text's characters), its destructor,
// AddChatMessage. Real: the string members, ToUpperCopy, GetName,
// GetVector9c, the index checks, the ids, insertAt. Any stub may throw (one
// throw per run). Compared (EAX is no result): the exception, the stub calls, DebugLog,
// the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::uint32_t kNameAt = 0x2f00;
constexpr std::uint32_t kNameBufferAt = 0x3000;
constexpr std::uint32_t kGroupArgAt = 0x2800;
constexpr std::uint32_t kOwnPlayerAt = 0x2a00;
constexpr std::uint32_t kGroupsAt = 0x400;
constexpr std::uint32_t kPlayersAt = 0x800;
constexpr std::uint32_t kIdsAt = 0xc00;
constexpr std::uint32_t kPlayerNamesAt = 0x3100;

const char* const kNames[] = {"ab", "AB", "Ab", "b", "ba", "x y", "", "aB"};

// A string at `at` in the image holding `text` (buffer at `bufferAt`, count
// byte 0); null when empty and `nullWhenEmpty`.
void PutText(std::uint8_t* image, std::uint32_t at, std::uint32_t bufferAt, const char* text, bool nullWhenEmpty,
             test::Rng& rng) {
    auto* const s = reinterpret_cast<String*>(image + at);
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    s->allocator = static_cast<std::uint8_t>(rng.Next32());
    if (length == 0 && nullWhenEmpty) {
        s->ptr = nullptr;
        s->len = 0;
        s->res = 0;
        return;
    }
    image[bufferAt] = 0;
    std::memcpy(image + bufferAt + 1, text, length + 1);
    s->ptr = reinterpret_cast<char*>(test::scene::ScenePtr(bufferAt + 1));
    s->len = length;
    s->res = length + rng.Below(4);
}

void BuildScene(std::uint8_t* image, test::Rng& rng) {
    auto* const session = reinterpret_cast<LobbySession*>(image);
    session->ownPlayer = reinterpret_cast<lobby::Player*>(test::scene::SceneAt(kOwnPlayerAt));
    auto* const groups = &session->groups;
    groups->data = test::scene::ScenePtr(kGroupsAt);
    groups->length = rng.Chance(1, 8) ? 0 : 1 + rng.Below(3);
    for (std::uint32_t g = 0; g < 3; ++g) {
        auto* const group = reinterpret_cast<lobby::Group*>(image + kGroupsAt + g * kGroupBytes);
        auto* const players = &group->players;
        players->data = test::scene::ScenePtr(kPlayersAt + g * 0x100);
        players->length = rng.Below(4);
        for (std::uint32_t p = 0; p < 3; ++p) {
            const std::uint32_t player = kPlayersAt + g * 0x100 + p * kPlayerBytes;
            const std::uint32_t buffer = kPlayerNamesAt + (g * 3 + p) * 0x20;
            PutText(image, player + 0x0c, buffer, kNames[rng.Below(8)], true, rng);
        }
    }
    auto* const ignored = &session->ignoredPlayers;
    ignored->vtable = test::scene::ThisVtableAddress();
    ignored->data = test::scene::ScenePtr(kIdsAt);
    ignored->capacity = 8;
    ignored->length = rng.Below(9);
    ignored->filled = static_cast<std::int32_t>(ignored->length);
    ignored->grow = rng.Below(3);
    // The argument: a name with up to two spaces on either side.
    char text[16] = {};
    const std::uint32_t before = rng.Below(3);
    const std::uint32_t after = rng.Below(3);
    std::uint32_t n = 0;
    for (std::uint32_t k = 0; k < before; ++k) {
        text[n++] = ' ';
    }
    for (const char* name = kNames[rng.Below(8)]; *name != 0; ++name) {
        text[n++] = *name;
    }
    for (std::uint32_t k = 0; k < after; ++k) {
        text[n++] = ' ';
    }
    PutText(image, kNameAt, kNameBufferAt, text, rng.Chance(1, 2), rng);
}

const String* StringAt(std::uint32_t address) { return static_cast<const String*>(Pointer(address)); }

void LogText(const String* s) {
    test::scene::Log({0x7e470000u, s->len});
    for (std::uint32_t k = 0; s->ptr != nullptr && k < s->len; ++k) {
        test::scene::Log({static_cast<std::uint8_t>(s->ptr[k])});
    }
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kCompareString>([](CGameData* w, std::uint32_t s, A a) {
        MaybeThrow();
        const String* const left = StringAt(Address(w) + s);
        const String* const right = StringAt(a[0]);
        const bool same = left->len == right->len &&
                          (left->len == 0 || std::memcmp(left->ptr, right->ptr, left->len) == 0);
        return same ? 0u : 1u + test::scene::Current().rng.Below(5);
    });
    stubs.Install<4, kChatConstruct>([](CGameData* w, std::uint32_t s, A a) {
        LogText(StringAt(a[2]));
        MaybeThrow();
        return Address(w) + s;
    });
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kAddChatMessage>(plain);
}

void Compare(test::Context& ctx, IgnorePlayerFn original, IgnorePlayerFn ours, int cases) {
    test::scene::ThisSlot(0x0c, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t self, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        const auto* const list = static_cast<const VectorBase*>(Pointer(self));
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Below(list->length + 1);
        return rng.Chance(1, 2) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        BuildScene(initial.data(), rng);
        const std::uint32_t ignore = rng.Chance(1, 2) ? 1 + rng.Below(255) : 0;
        const std::uint32_t flagWord = (rng.Next32() & ~0xFFu) | ignore;
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(20) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](IgnorePlayerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::CallOnZeroedStack(f, reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                                        reinterpret_cast<const String*>(test::scene::ScenePtr(kNameAt)),
                                        reinterpret_cast<const lobby::Group*>(test::scene::ScenePtr(kGroupArgAt)), flagWord);
                return 0u;
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "ignore player", i)) {
            return;
        }
    }
}

// Wrong: the flag's upper bytes count (an ignore with AL == 0 but a set
// upper byte).
void __fastcall WrongIgnorePlayer(LobbySession* self, void* edx, const String* name, const lobby::Group* group,
                                  std::uint32_t ignore) {
    const std::uint32_t flag = ignore != 0 ? 1u : 0u;
    LobbyClient_CLobbySession_IgnorePlayer(self, edx, name, group, flag);
}

}  // namespace

S3RE_TEST(LobbyIgnorePlayer_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_IgnorePlayer,
            &LobbyClient_CLobbySession_IgnorePlayer, 3000);
}

S3RE_TEST(LobbyIgnorePlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_IgnorePlayer, &WrongIgnorePlayer, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
