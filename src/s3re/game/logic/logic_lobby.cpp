// CLogicThread's lobby members (Volker\LogicInit.cpp; b2-part2). Member
// functions are __thiscall (written as __fastcall with the dummy EDX).
//
// CheckLobbyConnections (0x005411b0): no arguments; called by
// ExecuteCommands after 0xf2 / 0xfe / 0xff cleared a player's lobby flag
// (+0x235[p]). When no player's flag is 1 any more and the game is a ladder
// game (GameSettings::Option2A 0x435aa0 on g_gameSettings), it shows the
// graphics text 0x90147 ("All players lost the connection to the lobby!
// Game not valid for ladder."): sprintf (0x61f27e) with the text as the
// format into a 1 KB buffer, `string s = buffer` through two temporaries
// (_Tidy(false), assign(buffer, strlen) 0x4021c0, assign(that, 0, -1)
// 0x401d60, s.assign(copy, 0, npos), both freed), widened (0x60b840) into
// a wide string passed by value to ShowMessage 0x51e440 with the local
// player's colour (g_playerColourIndex[world +0x2d2d4]), then s erased
// (0, npos) and freed inline. EAX is not read (ExecuteCommands jumps on).
// The strings' allocator bytes are uninitialized stack bytes in the
// original (never read; ours: 0).
// EH map 0x67e418: s is freed (_Tidy_free 0x401d20) while it is built
// (states 0..2, with the temporaries freed first, newest first), destroyed
// (~string 0x401b60) while it is widened and shown (state 3), freed while
// it is erased (state 4).
//
// SendGameStatusToLobby (0x00540500): thiscall (bool always) ret 4, EAX not
// read (OnStart, ExecuteCommands 0xfc / 0xfd). Reports the game's result
// to the lobby server: a local WCValSortedVector<CGamePlayerStatus>(10, 5)
// (inlined: +4 = 0, the bare base's vtable, capacity 10, filled 0, a block
// of 0xf0 bytes (none: capacity 0), length 0, grow 5, its vtable) and a
// status record (24 bytes, cleared by 0x5ec1e0). Only while there is a
// lobby object (+0x66c) that is logged in (0x5dd3a0):
// - each playing player (Player::active): the record = (player, lobby id
//   (world +0x1195d7c[p]), team, race, 0, flags); in a ladder game (Option2A
//   0x435aa0, asked for each such player) a lobby id 0 marks the game
//   invalid; flags: 4 when the player setup's (0x4351e0) +0x64 (0x49f510)
//   is 0xff, 1 / 2 when its +0x5c (0x49f350, the setup fetched again for
//   each) is 2 / 3; the record inserted at the index the vector's slot 3
//   (find(record, 3, &index)) gives (0 while it is empty) by insertAt
//   0x5419f0;
// - the winner: per team, the finished military buildings (small / large
//   tower, castle) of playing owners, buildings 1..high water; the only
//   team with any (else -1);
// - the game's flags: 1 in a ladder game, | 2 after a desync (+0x675) or
//   for an invalid game; an invalid game also logs "LOBBY: Invalid lobby
//   id in liga game %i" (the argument's low byte) and shows the wide text
//   0x730da4 (wstring_from_wcs 0x53ba60, its allocator a zero byte) in the
//   local player's colour;
// - sent unless the argument is false and there is no winner or it was
//   sent before (+0x674): "LOGIC: SendGameStatus %i" (the winner), the map
//   name (GameSettings::MapName 0x436a60, hidden result), CLobbyManager::
//   SendGameStatus(name, &vector, flags, winner, g_gameTick) 0x454d80, the
//   name erased and freed inline; with a false argument +0x674 = 1.
// The vector is destroyed inline (the bare base's vtable; with a block,
// the error hook and operator delete). EH map 0x67e2e8: the vector by
// ~WCSkipNonTempBase 0x423a10 around the block's new (state 0) and at the
// end (4), by ~WCValSortedVector 0x541690 in between (1); the name
// destroyed (2) while it is sent, freed (3) while it is erased.
//
// PollLobbyChat (0x00540f40): no arguments, called by UpdateLobby (EAX not
// read). A local WCValOrderedVector<CChatMessage> (WCVectorBase(10, 5)
// 0x44ce90, then its vtable) takes the lobby client's new chat messages:
// CLobbyManager::TakeChatMessages (0x454170, hidden result) into a
// temporary, resize(0) 0x44e4c0 and assign 0x44e480 into the local (unless
// the result is the local itself), the temporary destroyed inline (vtable
// WCVectorBase, then ~WCBareVectorBase 0x44dd10). Each message whose
// sender (Folded_GetMember8 0x451100 on the element base_index_check
// 0x44ddb0 gives) is 0, the server, is shown in the local player's colour
// as L"[Server]: " + its text: the text a narrow string (index 0x5415b0,
// CPlayer::GetName 0x5da3b0, which reads the message's text), widened
// (0x60b840), joined (concat_wcs_left 0x5418a0) into ShowMessage's by-value
// argument; then the wide string freed and the narrow one erased (0, npos)
// and freed inline. The length is re-read each round. At the end the local
// destroyed inline: vtable WCBareVectorBase; with a block, the error hook
// 0x59f200 (as the inlined clear does), each of the `filled` elements'
// destructor (vtable slot 0 with 0), operator delete on the block.
// EH map 0x67e3c8: the local (~WCValOrderedVector 0x44cbe0) from its
// vtable on (state 0); the temporary likewise while it is assigned (state
// 1); the narrow text (~string, state 2), with the wide one (~wstring
// 0x409a50, state 3) while it is joined and shown; the narrow text freed
// (_Tidy_free) while it is erased (state 4); the local by
// ~WCSkipNonTempBase 0x423a10 once it is the bare base (state 5).
//
// PollLobbyStatus (0x00540980): no arguments, called by UpdateLobby (EAX
// not read). A local status record (12 bytes, cleared by 0x5dc810). While
// there is a lobby object (+0x66c) that is logged in (0x5dd3a0, AL) -- read
// once -- each status message the lobby client gives (TakeStatusMessage
// 0x452510, AL) is logged ("LOBBY: Status %i %i": its kind
// GamePlayerSetup::NetPlayer 0x49fbb0 and its value Folded_GetMember4
// 0x618250, the value read first) and handled by kind (read again):
// - 7, game status answered: only in a ladder game (Option2A 0x435aa0):
//   value 0 shows text 0x90148 "Game status stored at the Lobby server.",
//   otherwise 0x90149 "Game status inconsistencies. Game not valid for
//   ladder.";
// - 6, lobby connection lost, with a non-zero value: in a ladder game the
//   text 0x90146 "Lobby connection lost!"; then (in any game) the command
//   0x21 0xf2 (ClearPlayerFlag, 12 bytes: 0x21, 0xf2, 12, a byte left
//   unset, the local player) is pushed to the network queue (+0x3c4,
//   MessageQueue::Push(message, 3, 1) 0x4309c0).
// Each text: sprintf of the graphics text into a 1 KB buffer, a string
// built from it through two temporaries, widened and shown in the local
// player's colour, erased and freed. The three places differ in how
// (states of EH map 0x67e330, all with _Tidy_free while building, ~string
// while showing, _Tidy_free while erasing):
// - 0x90148 (states 5..9): s _Tidy(false); t1 _Tidy(false) + assign(buffer,
//   strlen) 0x4021c0 before its state; t2 = string(t1, 0, -1, al) 0x4078a0;
//   s.assign(t2, 0, npos); erase(0, npos) out of line (0x407b10), then
//   _Tidy(true) 0x402170.
// - 0x90149 (states 10..14): the same, but s freed inline at the end.
// - 0x90146 (states 0..4): t2 _Tidy(false) + t2.assign(t1, 0, -1) 0x401d60
//   inside t1's state; erase inlined (_Split, memmove, _Grow, _Eos), then
//   _Tidy(true) 0x402170.
// The command's bytes 3 and 5..11 are never written by the original (its
// frame's leftovers: ExecuteCommands 0xf2 reads only the player, byte 4,
// so they can't change the simulation); ours sends 0 there. The strings' allocator bytes are
// uninitialized frame bytes in the original (never leave the function;
// ours: 0).

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "msvc6/allocator_byte.h"
#include "game/framework/exception_strings.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// The destructors pushed on the unwind stack here.
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall VectorDestructor_541690(s3re::watcom::VectorBase* self, void*);  // 0x541690
}  // namespace s3re::watcom

namespace s3re::msvc6 {
struct WString;
void __fastcall WString_Destroy(s3re::msvc6::WString* self, void* edx);  // 0x409a50
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(s3re::watcom::VectorBase* self, void*);  // 0x44cbe0
}  // namespace s3re::watcom

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const void* dwords, std::int32_t count,
                                         std::int32_t signal);  // tooling/replay/command_log.cpp (the hook on
                                                                // MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::game {
// Types of the declarations below.
struct DirkPlayer;
struct GameSettings;
}  // namespace s3re::game

namespace s3re::msvc6 {
// Types of the declarations below.
struct WString;
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::lobby::ChatMessage* __fastcall ChatMessageVector_Index(VectorBase* self, void*, std::int32_t index);  // watcom/vector_index.cpp
std::uint32_t __fastcall LobbyChatMessageVector_Resize(VectorBase* self, void*, std::uint32_t n);  // watcom/lobby_record_vectors.cpp
void* __fastcall LobbyChatMessageVector_Assign(VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(VectorBase* self, void*, std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall GamePlayerStatusInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);  // ui/game_settings_access.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, msvc6::WString text, std::int32_t kind);  // logic/message_lines.cpp
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void*);  // framework/framework_helpers.cpp
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);  // framework/framework_helpers.cpp

msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* edx, msvc6::String* result);  // net/lobby_player_records.cpp

namespace {

using msvc6::String;

using msvc6::WString;

constexpr std::uintptr_t kTextAddress = 0x005faaa0;   // CGraphicsData: text by id (thiscall (id, variant))
constexpr std::uintptr_t kWiden = 0x0060b840;         // NarrowToWideString, fastcall (wide out, narrow)
constexpr std::uintptr_t kShowMessage = 0x0051e440;   // CLogicThread::ShowMessage (wide by value, colour)

constexpr std::uint32_t kTextLadderConnectionsLost = 0x90147;  // raw-ok: text id, not an offset
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kPlayers = 20;
constexpr std::uint8_t kConnectedToLobby = 1;
constexpr std::uint32_t kMessageBytes = 0x400;

const char* GfxText(std::uint32_t id) {
    return g_gfxData.get()->TextAddress(id, kCurrentLanguage);
}

bool IsLadderGame() {
    return static_cast<std::uint8_t>(g_gameSettings->Option2A()) != 0;
}

// `s = text` as the original builds it (states 0..2 of its EH map: each
// string built so far freed by _Tidy_free when a callee throws).
void BuildMessageString(String* s, const char* text) {
    framework::MakeEmpty(s, 0);
    S3RE_TRY {
        String fromText;
        framework::MakeEmpty(&fromText, 0);
        S3RE_TRY {
            msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
            String copy;
            framework::MakeEmpty(&copy, 0);
            S3RE_TRY {
                msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu);
                msvc6::String_AssignSubstr(s, nullptr, &copy, 0, msvc6::detail::Npos());
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {
                    msvc6::String_TidyFree(&copy, nullptr);
                }
            } S3RE_END;
            msvc6::String_Tidy(&copy, nullptr, 1);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msvc6::String_TidyFree(&fromText, nullptr);
            }
        } S3RE_END;
        msvc6::String_Tidy(&fromText, nullptr, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_TidyFree(s, nullptr);
        }
    } S3RE_END;
}

// Widens `s` and shows it in `colour` (state 3: s destroyed on a throw).
void ShowMessageString(CLogicThread* thread, String* s, std::uint32_t colour) {
    S3RE_TRY {
        WString wide;
        S3RE_CALL(kWiden, NarrowToWideString)(&wide, s);
        S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(thread, nullptr, wide, colour);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(s, nullptr);
        }
    } S3RE_END;
}

// The inlined `erase(0, npos)` and `_Tidy(true)` (state 4: freed on a throw).
void EraseAndFreeMessage(String* s) {
    S3RE_TRY {
        msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_TidyFree(s, nullptr);
        }
    } S3RE_END;
    msvc6::String_Tidy(s, nullptr, 1);
}

// --- PollLobbyChat ---------------------------------------------------------

using lobby_frames::Cleanups;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kChatVectorDestroy = S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0);  // ~WCValOrderedVector<CChatMessage>
constexpr std::uintptr_t kChatVectorResize = 0x0044e4c0;   // WCValVector<CChatMessage>::resize
constexpr std::uintptr_t kChatVectorAssign = 0x0044e480;   // WCValVector<CChatMessage>::operator=
constexpr std::uintptr_t kChatIndexCheck = 0x0044ddb0;     // base_index_check
constexpr std::uintptr_t kChatIndex = 0x005415b0;          // WCValOrderedVector<CChatMessage>::index
constexpr std::uintptr_t kTakeChatMessages = 0x00454170;   // CLobbyManager::TakeChatMessages (hidden result)
constexpr std::uintptr_t kMessageText = 0x005da3b0;        // CPlayer::GetName (hidden result; the message's text)
constexpr std::uintptr_t kConcatLeft = 0x005418a0;         // std::wstring::concat_wcs_left (cdecl)
constexpr std::uintptr_t kErrorHook = 0x0059f200;          // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kIsLoggedIn = 0x005dd3a0;         // LobbyClient::CLobbyClient::IsLoggedIn (AL)
S3RE_CODE_CONSTANT std::uintptr_t kWideDestroy = S3RE_CODE(0x00409a50, WString_Destroy);        // ~wstring
constexpr std::uint32_t kChatCapacity = 10;
constexpr std::uint32_t kChatGrow = 5;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kServerSender = 0;

// The inlined _Tidy(true) of a wide string: a shared buffer's count
// decremented, an own or frozen one freed (at ptr - 2), then emptied.
void FreeWide(WString* wide) {
    if (wide->ptr != nullptr) {
        std::uint8_t& references = wide->ReferenceCount();
        if (references == 0 || references == 0xff) {
            msvc6::GameOperatorDelete(wide->Block());
        } else {
            --references;
        }
    }
    wide->ptr = nullptr;
    wide->len = 0;
    wide->res = 0;
}

// The linker folded this copy of a chat message's text with CPlayer::GetName
// (both strings are at +0x0c).
String* __fastcall ChatMessage_GetText(const lobby::ChatMessage* self, void* /*edx*/, String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    result->Tidy(0);
    result->AssignSubstr(&self->text, 0, msvc6::detail::Npos());
    return result;
}
S3RE_FOLDED(0x005da3b0, LobbyClient_CPlayer_GetName, ChatMessage_GetText);

// The server message at `index` of `messages`, shown in `colour`.
void ShowServerMessage(Cleanups& c, CLogicThread* self, VectorBase* messages, std::uint32_t index,
                       std::uint32_t colour) {
    String text{};
    S3RE_CALL(kMessageText, ChatMessage_GetText)(
        S3RE_CALL(kChatIndex, watcom::ChatMessageVector_Index)(messages, nullptr, index), nullptr, &text);
    c.Push(S3RE_CALL(lobby_frames::kStringDestroy, msvc6::String_Destroy), &text);
    WString wide;
    S3RE_CALL(kWiden, NarrowToWideString)(&wide, &text);
    c.Push(S3RE_CALL(kWideDestroy, msvc6::WString_Destroy), &wide);
    WString line;
    S3RE_CALL(kConcatLeft, msvc6::WString_ConcatWcsLeft)(&line,
                                            texts::kWideServerPrefix.c_str(),
                                            &wide);
    S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, line, colour);
    c.Pop();
    FreeWide(&wide);
    c.Retarget(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree));
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    c.Pop();
    msvc6::String_Tidy(&text, nullptr, 1);
}

void PollChat(Cleanups& c, CLogicThread* self) {
    VectorBase messages{};
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&messages, kChatCapacity, kChatGrow);
    c.Push(S3RE_CALL(kChatVectorDestroy, watcom::ElementVectorDestructor_44cbe0), &messages);
    {
        VectorBase taken{};
        lobby::ChatMessageVector* const result =
            self->lobby_client->TakeChatMessages(static_cast<lobby::ChatMessageVector*>(&taken));
        c.Push(S3RE_CALL(kChatVectorDestroy, watcom::ElementVectorDestructor_44cbe0), &taken);
        if (result != &messages) {
            S3RE_CALL(kChatVectorResize, watcom::LobbyChatMessageVector_Resize)(&messages, nullptr, 0);
            S3RE_CALL(kChatVectorAssign, watcom::LobbyChatMessageVector_Assign)(&messages, nullptr, result);
        }
        c.Pop();
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&taken);
    }
    for (std::uint32_t i = 0; i < messages.length; ++i) {
        const std::uint32_t at = S3RE_CALL(kChatIndexCheck, watcom::LobbyChatMessageVector_FixIndex)(&messages, nullptr, i);
        const lobby::ChatMessage* const element = static_cast<const lobby::ChatMessage*>(messages.data) + at;
        if (element->GetMember8() != kServerSender) {
            continue;
        }
        const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
        ShowServerMessage(c, self, &messages, i, colour);
    }
    c.Pop();
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&messages);
}

// --- SendGameStatusToLobby -------------------------------------------------

S3RE_CODE_CONSTANT std::uintptr_t kStatusVectorDestroy = S3RE_CODE(0x00541690, VectorDestructor_541690);  // ~WCValSortedVector<CGamePlayerStatus>
constexpr std::uintptr_t kStatusInsertAt = 0x005419f0;       // WCValSortedVector<CGamePlayerStatus>::insertAt
constexpr std::uintptr_t kClearPlayerStatus = 0x005ec1e0;    // Lobby::ZeroSixDwords (the record)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;          // GameSettings::PlayerSetup (player)
constexpr std::uintptr_t kMapName = 0x00436a60;              // GameSettings::MapName (hidden result)
constexpr std::uintptr_t kLobbySendGameStatus = 0x00454d80;  // CLobbyManager::SendGameStatus
constexpr std::uint32_t kStatusCapacity = 10;
constexpr std::uint32_t kStatusGrow = 5;
constexpr std::uint32_t kPlayerStatusBytes = 0x18;
constexpr std::uint32_t kFindMode = 3;
constexpr std::uint32_t kSetupNone = 0xff;   // +0x64 of an unused setup, probably
constexpr std::uint32_t kStatusFlagNoSetup = 4;
constexpr std::uint32_t kStatusFlagKind2 = 1;
constexpr std::uint32_t kStatusFlagKind3 = 2;
constexpr std::uint32_t kGameFlagLadder = 1;
constexpr std::uint32_t kGameFlagNotValid = 2;
constexpr std::int32_t kNoWinner = -1;
constexpr std::uint8_t kNoBuildingOwner = 0xff;  // Building::owner of a free record

bool IsMilitary(const layout::Building& building) {
    const BuildingType type = building.art;
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

// The inlined WCValSortedVector<CGamePlayerStatus>(10, 5); afterwards the
// vector is the top entry of `c`.
void ConstructStatusVector(Cleanups& c, VectorBase* v) {
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::GamePlayerStatus>>(v, kStatusCapacity, kStatusGrow);
    c.Push(S3RE_CALL(kStatusVectorDestroy, watcom::VectorDestructor_541690), v);
}

// A player's record of the game setup (looked up again for every question,
// as the original does).
const DirkPlayer* SetupOf(std::uint32_t player) {
    return g_gameSettings->PlayerSetup(static_cast<std::int32_t>(player));
}

// Adds every playing player's record; true when a ladder game has a player
// without a lobby id.
bool CollectPlayers(CLogicThread* self, VectorBase* v, lobby::GamePlayerStatus* record) {
    bool invalid = false;
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (self->world->players[p].active == 0) {
            continue;
        }
        record->player = p;
        record->lobbyId = self->world->per_player_1195d7c[p];
        if (IsLadderGame() && record->lobbyId == 0) {
            invalid = true;
        }
        record->team = self->world->players[p].team;
        record->race = Value(self->world->players[p].race);
        record->unk10 = 0;
        record->flags = 0;
        if (SetupOf(p)->Race() == kSetupNone) {
            record->flags |= kStatusFlagNoSetup;
        }
        if (SetupOf(p)->Type() == 2) {
            record->flags |= kStatusFlagKind2;
        }
        if (SetupOf(p)->Type() == 3) {
            record->flags |= kStatusFlagKind3;
        }
        std::uint32_t index = 0;
        if (v->length > 0) {
            v->Find(record, kFindMode, &index);
        }
        S3RE_CALL(kStatusInsertAt, watcom::GamePlayerStatusInsertAt)(v, nullptr, index, record);
    }
    return invalid;
}

// The only team that has finished military buildings (-1: none or several).
std::int32_t FindWinner(CGameData* world) {
    std::uint16_t towers[kPlayers] = {};
    const std::uint32_t count = world->building_high_water;
    for (std::uint32_t n = 0; n < count; ++n) {
        const layout::Building& building = world->buildings[n + 1];  // records 1..high water
        if (building.owner == kNoBuildingOwner || building.buildup != 0 || !IsMilitary(building)) {
            continue;
        }
        const layout::Player& owner = world->players[building.owner];
        if (owner.active != 0) {
            ++towers[owner.team];
        }
    }
    std::uint16_t teams = 0;
    std::int32_t winner = kNoWinner;
    for (std::uint32_t t = 0; t < kPlayers; ++t) {
        if (towers[t] != 0) {
            ++teams;
            winner = static_cast<std::int32_t>(t);
        }
    }
    return teams > 1 ? kNoWinner : winner;
}

void ShowInvalidLadderGame(CLogicThread* self) {
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    const std::uint8_t allocator = 0;
    WString text;
    text.FromWcs(texts::kWideInvalidLadderId.c_str(), &allocator);
    S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, text, colour);
}

void SendResult(Cleanups& c, CLogicThread* self, VectorBase* v, std::uint32_t flags, std::int32_t winner) {
    GameDebugLog(texts::kLogicSendGameStatus, winner);
    String name{};
    const msvc6::String* const result = g_gameSettings->MapName(&name);
    c.Push(S3RE_CALL(lobby_frames::kStringDestroy, msvc6::String_Destroy), &name);
    self->lobby_client->SendGameStatus(result, v, flags, static_cast<std::uint32_t>(winner),
                                       static_cast<std::uint32_t>(g_gameTick));
    c.Retarget(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree));
    msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
    c.Pop();
    msvc6::String_Tidy(&name, nullptr, 1);  // inlined in the original (the same steps)
}

void SendStatus(Cleanups& c, CLogicThread* self, std::uint8_t force) {
    VectorBase v{};
    ConstructStatusVector(c, &v);
    lobby::GamePlayerStatus record;
    S3RE_CALL(kClearPlayerStatus, Lobby_CGamePlayerStatus_Construct)(&record.player, nullptr);
    if (self->lobby != nullptr &&
        static_cast<std::uint8_t>(self->lobby->IsLoggedIn()) != 0) {
        const bool invalid = CollectPlayers(self, &v, &record);
        const std::int32_t winner = FindWinner(self->world);
        std::uint32_t flags = 0;
        if (IsLadderGame()) {
            flags = kGameFlagLadder;
        }
        if (self->desync_detected != 0) {
            flags |= kGameFlagNotValid;
        }
        if (invalid) {
            flags |= kGameFlagNotValid;
            GameDebugLog(texts::kLobbyInvalidLadderId, static_cast<std::uint32_t>(force));
            ShowInvalidLadderGame(self);
        }
        if (force != 0 || (winner != kNoWinner && self->game_status_sent == 0)) {
            SendResult(c, self, &v, flags, winner);
            if (force == 0) {
                self->game_status_sent = 1;
            }
        }
    }
    c.Pop();
    watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::GamePlayerStatus>>(&v);
}

// --- PollLobbyStatus -------------------------------------------------------

constexpr std::uintptr_t kClearStatus = 0x005dc810;        // Lobby::ZeroThreeDwords (the status record)
constexpr std::uintptr_t kTakeStatusMessage = 0x00452510;  // CLobbyManager::TakeStatusMessage (AL)
constexpr std::uintptr_t kPushMessage = 0x004309c0;        // MessageQueue::Push (message, dwords, 1)
constexpr std::uint32_t kStatusConnectionLost = 6;
constexpr std::uint32_t kStatusGameStored = 7;
constexpr std::uint32_t kTextLobbyConnectionLost = 0x90146;  // raw-ok: text id, not an offset
constexpr std::uint32_t kTextGameStatusStored = 0x90148;     // raw-ok: text id, not an offset
constexpr std::uint32_t kTextGameStatusInvalid = 0x90149;    // raw-ok: text id, not an offset
constexpr std::uint8_t kCommandMessage = 0x21;
constexpr std::uint8_t kClearPlayerFlag = 0xf2;
constexpr std::uint32_t kCommandBytes = 12;
constexpr std::uint32_t kAllWhole = 0xffffffff;  // the temporaries' copy length (-1)

// The three ways the texts are built and freed (see the header).
enum class StatusText { Stored, Invalid, ConnectionLost };

// `s` = `text` through two temporaries, as each place builds it.
void BuildStatusString(Cleanups& c, String* s, const char* text, StatusText how) {
    std::uint8_t allocator = 0;
    s->allocator = allocator;
    s->Tidy(0);
    c.Push(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree), s);
    String first{};
    first.allocator = allocator;
    first.Tidy(0);
    first.AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
    c.Push(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree), &first);
    String second{};
    if (how == StatusText::ConnectionLost) {
        second.allocator = allocator;
        second.Tidy(0);
        second.AssignSubstr(&first, 0, kAllWhole);
    } else {
        second.FromSubstr(&first, 0, kAllWhole, &allocator);
    }
    c.Push(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree), &second);
    s->AssignSubstr(&second, 0, lobby_frames::Npos());
    c.Pop();
    second.Tidy(1);
    c.Pop();
    first.Tidy(1);
}

void ShowStatusText(Cleanups& c, CLogicThread* self, std::uint32_t id, StatusText how) {
    char buffer[kMessageBytes];
    msvc6::Sprintf(buffer, GfxText(id));
    String s{};
    BuildStatusString(c, &s, buffer, how);
    c.Retarget(S3RE_CALL(lobby_frames::kStringDestroy, msvc6::String_Destroy));
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    WString wide;
    S3RE_CALL(kWiden, NarrowToWideString)(&wide, &s);
    S3RE_CALL(kShowMessage, CLogicThread_ShowMessage)(self, nullptr, wide, colour);
    c.Retarget(S3RE_CALL(lobby_frames::kStringTidyFree, msvc6::String_TidyFree));
    if (how == StatusText::ConnectionLost) {
        msvc6::detail::Erase(&s, 0, msvc6::detail::Npos());
    } else {
        s.Erase(0, lobby_frames::Npos());
    }
    c.Pop();
    if (how == StatusText::Invalid) {
        msvc6::String_Tidy(&s, nullptr, 1);  // inlined in the original (the same steps)
    } else {
        s.Tidy(1);
    }
}

void PushClearPlayerFlag(CLogicThread* self) {
    std::uint8_t message[kCommandBytes] = {};  // bytes 3 and 5..11: frame leftovers in the original
    message[0] = kCommandMessage;
    message[1] = kClearPlayerFlag;
    message[2] = static_cast<std::uint8_t>(kCommandBytes);
    message[4] = static_cast<std::uint8_t>(self->world->local_player);  // the payload's first byte
    S3RE_CALL(kPushMessage, replay::Hooked_MessageQueue_Push)(self->toNet, nullptr,
                                                              message,
                                                              static_cast<std::int32_t>(kCommandBytes / 4), 1);
}

void PollStatus(Cleanups& c, CLogicThread* self) {
    lobby::StatusMessage status;
    S3RE_CALL(kClearStatus, LobbyClient_CStatusMessage_ConstructEmpty)(&status, nullptr);
    if (self->lobby == nullptr ||
        static_cast<std::uint8_t>(self->lobby->IsLoggedIn()) == 0) {
        return;
    }
    while (static_cast<std::uint8_t>(self->lobby_client->TakeStatusMessage(&status)) != 0) {
        const std::uint32_t value = status.GetValue();
        const std::uint32_t kind = status.GetKind();
        GameDebugLog(texts::kLobbyStatus, kind, value);
        switch (status.GetKind()) {
        case kStatusConnectionLost:
            if (status.GetValue() == 0) {
                break;
            }
            if (IsLadderGame()) {
                ShowStatusText(c, self, kTextLobbyConnectionLost, StatusText::ConnectionLost);
            }
            PushClearPlayerFlag(self);
            break;
        case kStatusGameStored:
            if (!IsLadderGame()) {
                break;
            }
            if (status.GetValue() == 0) {
                ShowStatusText(c, self, kTextGameStatusStored, StatusText::Stored);
            } else {
                ShowStatusText(c, self, kTextGameStatusInvalid, StatusText::Invalid);
            }
            break;
        default:
            break;
        }
    }
}

}  // namespace

using LogicVoidFn = void(__fastcall*)(CLogicThread* self, void* edx);

void __fastcall CLogicThread_CheckLobbyConnections(CLogicThread* self, void* edx);

S3RE_HOOK(0x005411b0, CLogicThread_CheckLobbyConnections, decltype(&CLogicThread_CheckLobbyConnections), Original_CLogicThread_CheckLobbyConnections,
          CLogicThread_CheckLobbyConnections);

// Purpose: After a player left a ladder game: when no player is connected
// to the lobby any more, tells the player that the game no longer counts
// for the ladder.
void __fastcall CLogicThread_CheckLobbyConnections(CLogicThread* self, void*) {
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        if (self->player_flags[player] == kConnectedToLobby) {
            return;
        }
    }
    if (!IsLadderGame()) {
        return;
    }
    char buffer[kMessageBytes];
    msvc6::Sprintf(buffer, GfxText(kTextLadderConnectionsLost));
    String message;
    BuildMessageString(&message, buffer);
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    ShowMessageString(self, &message, colour);
    EraseAndFreeMessage(&message);
}

void __fastcall CLogicThread_PollLobbyChat(CLogicThread* self, void* edx);

S3RE_HOOK(0x00540f40, CLogicThread_PollLobbyChat, decltype(&CLogicThread_PollLobbyChat), Original_CLogicThread_PollLobbyChat,
          CLogicThread_PollLobbyChat);

// Purpose: Every step of a lobby game: shows the lobby server's new chat
// messages ("[Server]: ...") in the message list; other players' chat
// messages are dropped here.
void __fastcall CLogicThread_PollLobbyChat(CLogicThread* self, void*) {
    Cleanups c;
    lobby_frames::Guarded(c, [&] { PollChat(c, self); });
}

void __fastcall CLogicThread_PollLobbyStatus(CLogicThread* self, void* edx);

S3RE_HOOK(0x00540980, CLogicThread_PollLobbyStatus, decltype(&CLogicThread_PollLobbyStatus), Original_CLogicThread_PollLobbyStatus,
          CLogicThread_PollLobbyStatus);

// Purpose: Every step of a lobby game: handles the lobby server's status
// answers: in a ladder game it says whether the game result was stored;
// when the lobby connection is lost it says so and tells the other players
// (through the command ClearPlayerFlag) that this player left the lobby.
void __fastcall CLogicThread_PollLobbyStatus(CLogicThread* self, void*) {
    Cleanups c;
    lobby_frames::Guarded(c, [&] { PollStatus(c, self); });
}

void __fastcall CLogicThread_SendGameStatusToLobby(CLogicThread* self, void* edx, std::uint32_t force);

using SendStatusFn = decltype(&CLogicThread_SendGameStatusToLobby);
S3RE_HOOK(0x00540500, CLogicThread_SendGameStatusToLobby, SendStatusFn, Original_CLogicThread_SendGameStatusToLobby,
          CLogicThread_SendGameStatusToLobby);

// Purpose: Reports a lobby game's state to the lobby server: the players
// (lobby ids, teams, races), the winning team (the only one with military
// buildings) and whether the game counts for the ladder; at the start of
// the game and when a player has won or lost.
void __fastcall CLogicThread_SendGameStatusToLobby(CLogicThread* self, void*, std::uint32_t force) {
    Cleanups c;
    lobby_frames::Guarded(c, [&] { SendStatus(c, self, static_cast<std::uint8_t>(force)); });
}

}  // namespace s3re::game
