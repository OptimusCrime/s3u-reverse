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

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/typed_fields.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/world_buffer.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const std::uint32_t* dwords, std::int32_t count,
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
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall ChatMessageVector_Index(VectorBase* self, void*, std::int32_t index);  // watcom/vector_index.cpp
VectorBase* __fastcall VectorConstructor_44ce90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_Resize(VectorBase* self, void*, std::uint32_t n);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_Assign(VectorBase* self, void*, std::uint32_t from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_44dd10(VectorBase* self, void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(VectorBase* self, void*, std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall GamePlayerStatusInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CLobbyManager_TakeChatMessages(std::uint32_t self, void*, std::uint32_t result);  // ui/lobby_manager_members.cpp
std::uint32_t __fastcall Folded_GetMember8(const void* self, void*);  // ui/lobby_manager_members.cpp
std::uint32_t __fastcall CLobbyManager_SendGameStatus(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d, std::uint32_t e);  // ui/lobby_manager_members.cpp
std::uint32_t __fastcall CLobbyManager_TakeStatusMessage(std::uint32_t self, void*, std::uint32_t message);  // ui/lobby_manager_status.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);  // graphics/graphics_helpers.cpp
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);  // ui/game_settings_access.cpp
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, msvc6::WString text, std::int32_t kind);  // logic/message_lines.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, std::uint32_t result);  // net/lobby_player_records.cpp
void __cdecl NoOp();  // ai/ai_constant_slots.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);  // ui/game_settings_players.cpp
std::uint32_t __fastcall GetMemberDword64(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);  // framework/folded_getters.cpp
msvc6::String* __fastcall GameSettings_MapName(const GameSettings* self, void*, msvc6::String* result);  // ui/game_settings.cpp
std::uint32_t __fastcall Lobby_ZeroSixDwords_5ec1e0(void* self, void*);  // framework/framework_helpers.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void*);  // net/lobby_client.cpp
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);  // framework/framework_helpers.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall DirkPlayer_NetPlayer(DirkPlayer* self, void*);  // net/net_player_setup.cpp

namespace {

using msvc6::String;

// std::wstring of MSVC 6 (allocator byte, pointer, length, capacity), passed by value.
struct WideString {
    std::uint32_t words[4];
};
static_assert(sizeof(WideString) == 16);

constexpr std::uintptr_t kTextAddress = 0x005faaa0;   // CGraphicsData: text by id (thiscall (id, variant))
constexpr std::uintptr_t kSprintf = 0x0061f27e;
constexpr std::uintptr_t kWiden = 0x0060b840;         // NarrowToWideString, fastcall (wide out, narrow)
constexpr std::uintptr_t kShowMessage = 0x0051e440;   // CLogicThread::ShowMessage (wide by value, colour)
constexpr std::uintptr_t kLadderGame = 0x00435aa0;    // GameSettings::Option2A (AL)

constexpr std::uint32_t kTextLadderConnectionsLost = 0x90147;  // raw-ok: text id, not an offset
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kPlayers = 20;
constexpr std::uint8_t kConnectedToLobby = 1;
constexpr std::uint32_t kMessageBytes = 0x400;

const char* GfxText(std::uint32_t id) {
    using Fn = const char*(__fastcall*)(void* gfx, void* edx, std::uint32_t id, std::uint32_t variant);
    return S3RE_CALL_AS(kTextAddress, CGraphicsData_TextAddress, Fn)(g_gfxData.get(), nullptr, id, kCurrentLanguage);
}

bool IsLadderGame() {
    return static_cast<std::uint8_t>(S3RE_CALL_AS(kLadderGame, GameSettings_Option2A, std::uint32_t(__fastcall*)(void* settings, void* edx))(&g_gameSettings, nullptr)) != 0;
}

// `s = text` as the original builds it (states 0..2 of its EH map: each
// string built so far freed by _Tidy_free when a callee throws).
void BuildMessageString(String* s, const char* text) {
    framework::MakeEmpty(s, 0);
    __try {
        String fromText;
        framework::MakeEmpty(&fromText, 0);
        __try {
            msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
            String copy;
            framework::MakeEmpty(&copy, 0);
            __try {
                msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu);
                msvc6::String_AssignSubstr(s, nullptr, &copy, 0, msvc6::detail::Npos());
            } __finally {
                if (AbnormalTermination()) {
                    msvc6::String_TidyFree(&copy, nullptr);
                }
            }
            msvc6::String_Tidy(&copy, nullptr, 1);
        } __finally {
            if (AbnormalTermination()) {
                msvc6::String_TidyFree(&fromText, nullptr);
            }
        }
        msvc6::String_Tidy(&fromText, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(s, nullptr);
        }
    }
}

// Widens `s` and shows it in `colour` (state 3: s destroyed on a throw).
void ShowMessageString(CLogicThread* thread, String* s, std::uint32_t colour) {
    __try {
        WideString wide;
        using WidenFn = WideString*(__fastcall*)(WideString*, const String*);
        S3RE_CALL_AS(kWiden, NarrowToWideString, WidenFn)(&wide, s);
        using ShowFn = void(__fastcall*)(CLogicThread*, void*, WideString, std::uint32_t);
        S3RE_CALL_AS(kShowMessage, CLogicThread_ShowMessage, ShowFn)(thread, nullptr, wide, colour);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(s, nullptr);
        }
    }
}

// The inlined `erase(0, npos)` and `_Tidy(true)` (state 4: freed on a throw).
void EraseAndFreeMessage(String* s) {
    __try {
        msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(s, nullptr);
        }
    }
    msvc6::String_Tidy(s, nullptr, 1);
}

// --- PollLobbyChat ---------------------------------------------------------

using lobby_frames::Address;
using lobby_frames::Call;
using lobby_frames::Cleanups;
using watcom::VectorBase;

constexpr std::uintptr_t kChatVectorBase = 0x0044ce90;     // WCVectorBase<CChatMessage>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kChatVectorDestroy = S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0);  // ~WCValOrderedVector<CChatMessage>
constexpr std::uintptr_t kChatVectorResize = 0x0044e4c0;   // WCValVector<CChatMessage>::resize
constexpr std::uintptr_t kChatVectorAssign = 0x0044e480;   // WCValVector<CChatMessage>::operator=
constexpr std::uintptr_t kChatBareDestroy = 0x0044dd10;    // ~WCBareVectorBase<CChatMessage>
S3RE_CODE_CONSTANT std::uintptr_t kChatSkipDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);    // ~WCSkipNonTempBase (the bare base's unwind funclet)
constexpr std::uintptr_t kChatIndexCheck = 0x0044ddb0;     // base_index_check
constexpr std::uintptr_t kChatIndex = 0x005415b0;          // WCValOrderedVector<CChatMessage>::index
constexpr std::uintptr_t kTakeChatMessages = 0x00454170;   // CLobbyManager::TakeChatMessages (hidden result)
constexpr std::uintptr_t kGetSender = 0x00451100;          // Folded_GetMember8 (the message's sender)
constexpr std::uintptr_t kMessageText = 0x005da3b0;        // CPlayer::GetName (hidden result; the message's text)
constexpr std::uintptr_t kConcatLeft = 0x005418a0;         // std::wstring::concat_wcs_left (cdecl)
constexpr std::uintptr_t kErrorHook = 0x0059f200;          // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kIsLoggedIn = 0x005dd3a0;         // LobbyClient::CLobbyClient::IsLoggedIn (AL)
S3RE_CODE_CONSTANT std::uintptr_t kWideDestroy = S3RE_CODE(0x00409a50, WString_Destroy);        // ~wstring
constexpr std::uint32_t kChatCapacity = 10;
constexpr std::uint32_t kChatGrow = 5;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kServerSender = 0;
constexpr std::uint32_t kDestroyOnly = 0;  // the element destructor's flag: don't free

// The inlined _Tidy(true) of a wide string: a shared buffer's count
// decremented, an own or frozen one freed (at ptr - 2), then emptied.
void FreeWide(WideString* wide) {
    auto* const chars = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(wide->words[1]));
    if (chars != nullptr) {
        const std::uint8_t count = chars[-1];
        if (count == 0 || count == 0xff) {
            msvc6::GameOperatorDelete(chars - 2);
        } else {
            chars[-1] = static_cast<std::uint8_t>(count - 1);
        }
    }
    wide->words[1] = 0;
    wide->words[2] = 0;
    wide->words[3] = 0;
}

// The server message at `index` of `messages`, shown in `colour`.
void ShowServerMessage(Cleanups& c, CLogicThread* self, VectorBase* messages, std::uint32_t index,
                       std::uint32_t colour) {
    String text{};
    Call(CallAddress(S3RE_CALL(kMessageText, LobbyClient_CPlayer_GetName)), Call(CallAddress(S3RE_CALL(kChatIndex, watcom::ChatMessageVector_Index)), messages, index), Address(&text));
    c.Push(lobby_frames::kStringDestroy, &text);
    WideString wide;
    using WidenFn = WideString*(__fastcall*)(WideString*, const String*);
    S3RE_CALL_AS(kWiden, NarrowToWideString, WidenFn)(&wide, &text);
    c.Push(kWideDestroy, &wide);
    WideString line;
    using ConcatFn = WideString*(__cdecl*)(WideString*, const wchar_t*, const WideString*);
    S3RE_CALL_AS(kConcatLeft, msvc6::WString_ConcatWcsLeft, ConcatFn)(&line,
                                            reinterpret_cast<const wchar_t*>(texts::kWideServerPrefix.address()),
                                            &wide);
    using ShowFn = void(__fastcall*)(CLogicThread*, void*, WideString, std::uint32_t);
    S3RE_CALL_AS(kShowMessage, CLogicThread_ShowMessage, ShowFn)(self, nullptr, line, colour);
    c.Pop();
    FreeWide(&wide);
    c.Retarget(lobby_frames::kStringTidyFree);
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    c.Pop();
    msvc6::String_Tidy(&text, nullptr, 1);
}

// The local vector's inlined destructor once it is the bare base.
void DestroyMessages(VectorBase* messages) {
    if (messages->data == 0) {
        return;
    }
    Call(CallAddress(S3RE_CALL(kErrorHook, NoOp)), messages);
    for (std::int32_t i = 0; i < messages->filled; ++i) {
        const std::uint32_t element = messages->data + static_cast<std::uint32_t>(i) * kChatMessageBytes;
        const auto* const vtable = *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(element));
        Call(vtable[0], element, kDestroyOnly);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(messages->data)));
}

void PollChat(Cleanups& c, CLogicThread* self) {
    VectorBase messages{};
    Call(CallAddress(S3RE_CALL(kChatVectorBase, watcom::VectorConstructor_44ce90)), &messages, kChatCapacity, kChatGrow);
    messages.vtable = vtables::kWCValOrderedVector_CChatMessage;
    c.Push(kChatVectorDestroy, &messages);
    {
        VectorBase taken{};
        const std::uint32_t result = Call(CallAddress(S3RE_CALL(kTakeChatMessages, game::ui::CLobbyManager_TakeChatMessages)), self->lobby_client, Address(&taken));
        c.Push(kChatVectorDestroy, &taken);
        if (result != Address(&messages)) {
            Call(CallAddress(S3RE_CALL(kChatVectorResize, watcom::LobbyChatMessageVector_Resize)), &messages, 0);
            Call(CallAddress(S3RE_CALL(kChatVectorAssign, watcom::LobbyChatMessageVector_Assign)), &messages, result);
        }
        c.Pop();
        taken.vtable = vtables::kWCVectorBase_CChatMessage;
        Call(CallAddress(S3RE_CALL(kChatBareDestroy, watcom::ElementVectorDestructor_44dd10)), &taken);
    }
    for (std::uint32_t i = 0; i < messages.length; ++i) {
        const std::uint32_t at = Call(CallAddress(S3RE_CALL(kChatIndexCheck, watcom::LobbyChatMessageVector_FixIndex)), &messages, i);
        const std::uint32_t element = messages.data + at * kChatMessageBytes;
        if (Call(CallAddress(S3RE_CALL(kGetSender, game::ui::Folded_GetMember8)), element) != kServerSender) {
            continue;
        }
        const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
        ShowServerMessage(c, self, &messages, i, colour);
    }
    messages.vtable = vtables::kWCBareVectorBase_CChatMessage;
    c.Retarget(kChatSkipDestroy);
    DestroyMessages(&messages);
    c.Pop();
}

// --- SendGameStatusToLobby -------------------------------------------------

S3RE_CODE_CONSTANT std::uintptr_t kStatusVectorDestroy = S3RE_CODE(0x00541690, VectorDestructor_541690);  // ~WCValSortedVector<CGamePlayerStatus>
constexpr std::uintptr_t kStatusInsertAt = 0x005419f0;       // WCValSortedVector<CGamePlayerStatus>::insertAt
constexpr std::uintptr_t kClearPlayerStatus = 0x005ec1e0;    // Lobby::ZeroSixDwords (the record)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;          // GameSettings::PlayerSetup (player)
constexpr std::uintptr_t kSetupMember64 = 0x0049f510;        // GetMemberDword64
constexpr std::uintptr_t kSetupMember5c = 0x0049f350;        // GetMemberDword5C
constexpr std::uintptr_t kMapName = 0x00436a60;              // GameSettings::MapName (hidden result)
constexpr std::uintptr_t kLobbySendGameStatus = 0x00454d80;  // CLobbyManager::SendGameStatus
constexpr std::uintptr_t kWideFromText = 0x0053ba60;         // std::wstring::wstring_from_wcs (text, allocator*)
constexpr std::uint32_t kStatusCapacity = 10;
constexpr std::uint32_t kStatusGrow = 5;
constexpr std::uint32_t kPlayerStatusBytes = 0x18;
constexpr std::uint32_t kFindSlot = 3;       // the vector's slot 3 (find) with mode 3
constexpr std::uint32_t kFindMode = 3;
constexpr std::uint32_t kSetupNone = 0xff;   // +0x64 of an unused setup, probably
constexpr std::uint32_t kStatusFlagNoSetup = 4;
constexpr std::uint32_t kStatusFlagKind2 = 1;
constexpr std::uint32_t kStatusFlagKind3 = 2;
constexpr std::uint32_t kGameFlagLadder = 1;
constexpr std::uint32_t kGameFlagNotValid = 2;
constexpr std::int32_t kNoWinner = -1;
constexpr std::uint8_t kNoBuildingOwner = 0xff;  // Building::owner of a free record

// Lobby::CGamePlayerStatus (24 bytes).
struct PlayerStatus {
    std::int32_t player;
    std::uint32_t lobbyId;
    std::int32_t team;
    std::int32_t race;
    std::uint32_t unk10;  // always 0 here
    std::uint32_t flags;  // 4: no setup (+0x64 0xff), 1 / 2: the setup's +0x5c is 2 / 3
};
static_assert(sizeof(PlayerStatus) == kPlayerStatusBytes);

bool IsMilitary(const layout::Building& building) {
    const BuildingType type = TypeOf(building);
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

// The inlined WCValSortedVector<CGamePlayerStatus>(10, 5); afterwards the
// vector is the top entry of `c`.
void ConstructStatusVector(Cleanups& c, VectorBase* v) {
    v->unk04 = 0;
    c.Push(kChatSkipDestroy, v);
    v->vtable = vtables::kWCBareVectorBase_CGamePlayerStatus;
    v->capacity = kStatusCapacity;
    v->filled = 0;
    v->data = Address(msvc6::GameOperatorNew(kStatusCapacity * kPlayerStatusBytes));
    if (v->data == 0) {
        v->capacity = 0;
    }
    v->length = 0;
    v->grow = kStatusGrow;
    v->vtable = vtables::kWCValSortedVector_CGamePlayerStatus;
    c.Retarget(kStatusVectorDestroy);
}

std::uint32_t SetupMember(std::uintptr_t getter, std::uint32_t player) {
    return Call(getter, Call(CallAddress(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup)), &g_gameSettings, player));
}

// Adds every playing player's record; true when a ladder game has a player
// without a lobby id.
bool CollectPlayers(CLogicThread* self, VectorBase* v, PlayerStatus* record) {
    bool invalid = false;
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (self->world->players[p].active == 0) {
            continue;
        }
        record->player = static_cast<std::int32_t>(p);
        record->lobbyId = self->world->per_player_1195d7c[p];
        if (IsLadderGame() && record->lobbyId == 0) {
            invalid = true;
        }
        record->team = self->world->players[p].team;
        record->race = self->world->players[p].race;
        record->unk10 = 0;
        record->flags = 0;
        if (SetupMember(CallAddress(S3RE_CALL(kSetupMember64, GetMemberDword64)), p) == kSetupNone) {
            record->flags |= kStatusFlagNoSetup;
        }
        if (SetupMember(CallAddress(S3RE_CALL(kSetupMember5c, GetMemberDword5C)), p) == 2) {
            record->flags |= kStatusFlagKind2;
        }
        if (SetupMember(CallAddress(S3RE_CALL(kSetupMember5c, GetMemberDword5C)), p) == 3) {
            record->flags |= kStatusFlagKind3;
        }
        std::uint32_t index = 0;
        if (v->length > 0) {
            const auto* const vtable = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v->vtable));
            Call(vtable[kFindSlot], v, Address(record), kFindMode, Address(&index));
        }
        Call(CallAddress(S3RE_CALL(kStatusInsertAt, watcom::GamePlayerStatusInsertAt)), v, index, Address(record));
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
    WideString text;
    using WideFn = WideString*(__fastcall*)(WideString*, void*, const wchar_t*, const std::uint8_t*);
    S3RE_CALL_AS(kWideFromText, msvc6::WString_FromWcs, WideFn)(
        &text, nullptr, reinterpret_cast<const wchar_t*>(texts::kWideInvalidLadderId.address()), &allocator);
    using ShowFn = void(__fastcall*)(CLogicThread*, void*, WideString, std::uint32_t);
    S3RE_CALL_AS(kShowMessage, CLogicThread_ShowMessage, ShowFn)(self, nullptr, text, colour);
}

void SendResult(Cleanups& c, CLogicThread* self, VectorBase* v, std::uint32_t flags, std::int32_t winner) {
    GameDebugLog(texts::kLogicSendGameStatus, winner);
    String name{};
    const std::uint32_t result = Call(CallAddress(S3RE_CALL(kMapName, GameSettings_MapName)), &g_gameSettings, Address(&name));
    c.Push(lobby_frames::kStringDestroy, &name);
    Call(CallAddress(S3RE_CALL(kLobbySendGameStatus, game::ui::CLobbyManager_SendGameStatus)), self->lobby_client, result, Address(v), flags, static_cast<std::uint32_t>(winner),
         static_cast<std::uint32_t>(g_gameTick));
    c.Retarget(lobby_frames::kStringTidyFree);
    msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
    c.Pop();
    msvc6::String_Tidy(&name, nullptr, 1);  // inlined in the original (the same steps)
}

void SendStatus(Cleanups& c, CLogicThread* self, std::uint8_t force) {
    VectorBase v{};
    ConstructStatusVector(c, &v);
    PlayerStatus record;
    Call(CallAddress(S3RE_CALL(kClearPlayerStatus, Lobby_ZeroSixDwords_5ec1e0)), &record);
    if (self->lobby != nullptr && static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kIsLoggedIn, LobbyClient_CLobbyClient_IsLoggedIn)), self->lobby)) != 0) {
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
    v.vtable = vtables::kWCBareVectorBase_CGamePlayerStatus;
    c.Retarget(kChatSkipDestroy);
    if (v.data != 0) {
        Call(CallAddress(S3RE_CALL(kErrorHook, NoOp)), &v);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)));
    }
    c.Pop();
}

// --- PollLobbyStatus -------------------------------------------------------

constexpr std::uintptr_t kClearStatus = 0x005dc810;        // Lobby::ZeroThreeDwords (the status record)
constexpr std::uintptr_t kTakeStatusMessage = 0x00452510;  // CLobbyManager::TakeStatusMessage (AL)
constexpr std::uintptr_t kStatusKind = 0x0049fbb0;         // GamePlayerSetup::NetPlayer (the record's +0)
constexpr std::uintptr_t kStatusValue = 0x00618250;        // Folded_GetMember4 (the record's +4)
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
    Call(lobby_frames::kStringTidy, s, 0);
    c.Push(lobby_frames::kStringTidyFree, s);
    String first{};
    first.allocator = allocator;
    Call(lobby_frames::kStringTidy, &first, 0);
    Call(lobby_frames::kStringAssignChars, &first, Address(text), static_cast<std::uint32_t>(std::strlen(text)));
    c.Push(lobby_frames::kStringTidyFree, &first);
    String second{};
    if (how == StatusText::ConnectionLost) {
        second.allocator = allocator;
        Call(lobby_frames::kStringTidy, &second, 0);
        Call(lobby_frames::kStringAssignSubstr, &second, Address(&first), 0, kAllWhole);
    } else {
        Call(lobby_frames::kStringSubstr, &second, Address(&first), 0, kAllWhole, Address(&allocator));
    }
    c.Push(lobby_frames::kStringTidyFree, &second);
    Call(lobby_frames::kStringAssignSubstr, s, Address(&second), 0, lobby_frames::Npos());
    c.Pop();
    Call(lobby_frames::kStringTidy, &second, 1);
    c.Pop();
    Call(lobby_frames::kStringTidy, &first, 1);
}

void ShowStatusText(Cleanups& c, CLogicThread* self, std::uint32_t id, StatusText how) {
    char buffer[kMessageBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, GfxText(id));
    String s{};
    BuildStatusString(c, &s, buffer, how);
    c.Retarget(lobby_frames::kStringDestroy);
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    WideString wide;
    using WidenFn = WideString*(__fastcall*)(WideString*, const String*);
    S3RE_CALL_AS(kWiden, NarrowToWideString, WidenFn)(&wide, &s);
    using ShowFn = void(__fastcall*)(CLogicThread*, void*, WideString, std::uint32_t);
    S3RE_CALL_AS(kShowMessage, CLogicThread_ShowMessage, ShowFn)(self, nullptr, wide, colour);
    c.Retarget(lobby_frames::kStringTidyFree);
    if (how == StatusText::ConnectionLost) {
        msvc6::detail::Erase(&s, 0, msvc6::detail::Npos());
    } else {
        Call(lobby_frames::kStringErase, &s, 0, lobby_frames::Npos());
    }
    c.Pop();
    if (how == StatusText::Invalid) {
        msvc6::String_Tidy(&s, nullptr, 1);  // inlined in the original (the same steps)
    } else {
        Call(lobby_frames::kStringTidy, &s, 1);
    }
}

void PushClearPlayerFlag(CLogicThread* self) {
    std::uint8_t message[kCommandBytes] = {};  // bytes 3 and 5..11: frame leftovers in the original
    message[0] = kCommandMessage;
    message[1] = kClearPlayerFlag;
    message[2] = static_cast<std::uint8_t>(kCommandBytes);
    message[4] = static_cast<std::uint8_t>(self->world->local_player);  // the payload's first byte
    Call(CallAddress(S3RE_CALL(kPushMessage, replay::Hooked_MessageQueue_Push)), self->toNet, Address(message), kCommandBytes / 4, 1);
}

void PollStatus(Cleanups& c, CLogicThread* self) {
    std::uint32_t status[3];
    Call(CallAddress(S3RE_CALL(kClearStatus, Lobby_ZeroThreeDwords_5dc810)), status);
    if (self->lobby == nullptr || static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kIsLoggedIn, LobbyClient_CLobbyClient_IsLoggedIn)), self->lobby)) == 0) {
        return;
    }
    while (static_cast<std::uint8_t>(Call(CallAddress(S3RE_CALL(kTakeStatusMessage, game::ui::CLobbyManager_TakeStatusMessage)), self->lobby_client, Address(status))) != 0) {
        const std::uint32_t value = Call(CallAddress(S3RE_CALL(kStatusValue, Folded_GetMember4)), status);
        const std::uint32_t kind = Call(CallAddress(S3RE_CALL(kStatusKind, DirkPlayer_NetPlayer)), status);
        GameDebugLog(texts::kLobbyStatus, kind, value);
        switch (Call(CallAddress(S3RE_CALL(kStatusKind, DirkPlayer_NetPlayer)), status)) {
        case kStatusConnectionLost:
            if (Call(CallAddress(S3RE_CALL(kStatusValue, Folded_GetMember4)), status) == 0) {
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
            if (Call(CallAddress(S3RE_CALL(kStatusValue, Folded_GetMember4)), status) == 0) {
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

S3RE_HOOK(0x005411b0, CLogicThread_CheckLobbyConnections, LogicVoidFn, Original_CLogicThread_CheckLobbyConnections,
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
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, GfxText(kTextLadderConnectionsLost));
    String message;
    BuildMessageString(&message, buffer);
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    ShowMessageString(self, &message, colour);
    EraseAndFreeMessage(&message);
}

void __fastcall CLogicThread_PollLobbyChat(CLogicThread* self, void* edx);

S3RE_HOOK(0x00540f40, CLogicThread_PollLobbyChat, LogicVoidFn, Original_CLogicThread_PollLobbyChat,
          CLogicThread_PollLobbyChat);

// Purpose: Every step of a lobby game: shows the lobby server's new chat
// messages ("[Server]: ...") in the message list; other players' chat
// messages are dropped here.
void __fastcall CLogicThread_PollLobbyChat(CLogicThread* self, void*) {
    Cleanups c;
    lobby_frames::Guarded(c, [&] { PollChat(c, self); });
}

void __fastcall CLogicThread_PollLobbyStatus(CLogicThread* self, void* edx);

S3RE_HOOK(0x00540980, CLogicThread_PollLobbyStatus, LogicVoidFn, Original_CLogicThread_PollLobbyStatus,
          CLogicThread_PollLobbyStatus);

// Purpose: Every step of a lobby game: handles the lobby server's status
// answers: in a ladder game it says whether the game result was stored;
// when the lobby connection is lost it says so and tells the other players
// (through the command ClearPlayerFlag) that this player left the lobby.
void __fastcall CLogicThread_PollLobbyStatus(CLogicThread* self, void*) {
    Cleanups c;
    lobby_frames::Guarded(c, [&] { PollStatus(c, self); });
}

using SendStatusFn = void(__fastcall*)(CLogicThread* self, void* edx, std::uint32_t force);

void __fastcall CLogicThread_SendGameStatusToLobby(CLogicThread* self, void* edx, std::uint32_t force);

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// A fake logic thread (random bytes; the world pointer at a buffer whose
// local player is 0..19; the lobby flags 0, 1 or random, all but one often
// clear) with the ladder byte of g_gameSettings (+0x2a) set or not. The
// graphics text and ShowMessage are replaced by recorders (the text a
// fixed format with a "%%"); ShowMessage records the wide text, its length
// and the colour and frees the wide buffer. Compared: the call logs and
// the thread's bytes; the heap's own checks catch a string freed twice or
// not at all (S3RE_TEST_HEAPCHECK).

namespace {

std::vector<std::string>* g_log = nullptr;

const char* __fastcall FakeGfxText(void*, void*, std::uint32_t id, std::uint32_t variant) {
    char line[64];
    std::snprintf(line, sizeof(line), "text %x/%x", id, variant);
    g_log->push_back(line);
    return "Ladder lost 100%% (%%s)";
}

void __fastcall FakeShowMessage(CLogicThread*, void*, WideString text, std::uint32_t colour) {
    std::string line = "show ";
    const auto* chars = reinterpret_cast<const wchar_t*>(static_cast<std::uintptr_t>(text.words[1]));
    for (std::uint32_t i = 0; chars != nullptr && i < text.words[2] && i < 200; ++i) {
        line += static_cast<char>(chars[i]);
    }
    line += " len " + std::to_string(text.words[2]) + " colour " + std::to_string(colour);
    g_log->push_back(line);
    if (chars != nullptr) {
        msvc6::GameOperatorDelete(reinterpret_cast<std::uint8_t*>(text.words[1]) - 2);
    }
}

// A world pointer whose local player (+0x2d2d4, the only field read) is
// at `localPlayer`.
CGameData* WorldWithLocalPlayerAt(void* localPlayer) {
    return reinterpret_cast<CGameData*>(static_cast<std::uint8_t*>(localPlayer) -
                                        offsetof(CGameData, local_player));
}

bool CompareCheck(test::Context& ctx, LogicVoidFn ours, int cases) {
    static std::int32_t localPlayer = 0;
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t savedLadder = ladder;
    test::ScopedJump gfx(kTextAddress, reinterpret_cast<const void*>(&FakeGfxText));
    test::ScopedJump show(kShowMessage, reinterpret_cast<const void*>(&FakeShowMessage));
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        alignas(8) static std::uint8_t initial[sizeof(CLogicThread)];
        rng.Fill(initial, sizeof(initial));
        auto* thread = reinterpret_cast<CLogicThread*>(initial);
        thread->world = WorldWithLocalPlayerAt(&localPlayer);
        localPlayer = static_cast<std::int32_t>(rng.Below(20));
        for (std::uint8_t& flag : thread->player_flags) {
            flag = rng.Chance(9, 10) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 1 : rng.Next32());
        }
        ladder = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 1 : 0);
        alignas(8) static std::uint8_t a[sizeof(CLogicThread)];
        alignas(8) static std::uint8_t b[sizeof(CLogicThread)];
        std::vector<std::string> logA;
        std::vector<std::string> logB;
        std::memcpy(a, initial, sizeof(a));
        g_log = &logA;
        Original_CLogicThread_CheckLobbyConnections(reinterpret_cast<CLogicThread*>(a), nullptr);
        std::memcpy(b, initial, sizeof(b));
        g_log = &logB;
        ours(reinterpret_cast<CLogicThread*>(b), nullptr);
        g_log = nullptr;
        same = S3RE_EXPECT(logA == logB) && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
        }
    }
    ladder = savedLadder;
    return same;
}

// Wrong: ignores the ladder setting.
void __fastcall WrongCheck(CLogicThread* self, void* edx) {
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t saved = ladder;
    ladder = 1;
    CLogicThread_CheckLobbyConnections(self, edx);
    ladder = saved;
}


// PollLobbyChat: the thread at the scene's start (its lobby client random),
// the local player at kLocalPlayerAt. The containers' members are
// recording stubs: the vector constructor makes the local's block
// kElementsAt (or none) with a length of 0..5 and a `filled` of -1..5;
// TakeChatMessages returns its result; base_index_check and index clamp to
// the five elements; GetName builds a real string "text<element>" (string
// from chars 0x401a10). The elements' vtable is the scene's recording one;
// their sender (+8, read by the real Folded_GetMember8) is the server half
// the time. NarrowToWideString, concat_wcs_left and the string members run
// for real on the scene's heap; ShowMessage records the line's characters
// and colour and frees it. Any stub call (and ShowMessage) may throw a game
// C++ exception (the n-th call). Compared (scene::Same): the exception, the
// stub calls, the heap log (every block freed once, in order), the scene.

constexpr std::size_t kElementsAt = 0x1000;
constexpr std::size_t kLocalPlayerAt = 0x3f00;
constexpr std::uint32_t kElements = 5;
constexpr std::uintptr_t kStringFromChars = 0x00401a10;
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

struct ChatTest {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
};
ChatTest g_chat;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void MaybeThrow() {
    if (++g_chat.calls != g_chat.throwAt) {
        return;
    }
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown, reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t ElementAt(std::uint32_t index) {
    return test::scene::SceneAt(kElementsAt + (index < kElements ? index : kElements - 1) * kChatMessageBytes);
}

void __fastcall SceneShowMessage(CLogicThread* thread, void*, WideString text, std::uint32_t colour) {
    test::scene::Log({0x5e0e0000u, test::scene::Norm(Address(thread)), text.words[2], colour});
    const auto* chars = reinterpret_cast<const std::uint16_t*>(static_cast<std::uintptr_t>(text.words[1]));
    for (std::uint32_t i = 0; chars != nullptr && i < text.words[2] && i < 64; ++i) {
        test::scene::Log({chars[i]});
    }
    Call(CallAddress(S3RE_CALL(kWideDestroy, msvc6::WString_Destroy)), &text);
    MaybeThrow();
}

void InstallChatStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<2, kChatVectorBase>([](CGameData*, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = reinterpret_cast<VectorBase*>(test::scene::ScenePtr(0) + self);
        v->vtable = rng.Next32();
        v->data = rng.Chance(1, 6) ? 0 : test::scene::SceneAt(kElementsAt);
        v->length = v->data == 0 ? 0 : rng.Below(kElements + 1);  // no block: no messages
        v->filled = static_cast<std::int32_t>(rng.Below(kElements + 2)) - 1;
        return test::scene::Address(v);
    });
    stubs.Install<1, kTakeChatMessages>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    });
    stubs.Install<1, kChatVectorResize>(plain);
    stubs.Install<1, kChatVectorAssign>(plain);
    stubs.Install<0, kChatBareDestroy>(plain);
    stubs.Install<0, kChatVectorDestroy>(plain);
    stubs.Install<0, kChatSkipDestroy>(plain);
    stubs.Install<0, kErrorHook>(plain);
    stubs.Install<1, kChatIndexCheck>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0] < kElements ? a[0] : kElements - 1;
    });
    stubs.Install<1, kChatIndex>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return ElementAt(a[0]);
    });
    stubs.Install<1, kMessageText>([](CGameData*, std::uint32_t self, A a) {
        MaybeThrow();
        char text[16];
        std::snprintf(text, sizeof(text), "text%x", self);
        Call(CallAddress(S3RE_CALL(kStringFromChars, msvc6::String_FromChars)), a[0], Address(text), 0xFFFFFFFFu);
        return a[0];
    });
}

void ComparePoll(test::Context& ctx, LogicVoidFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const thread = reinterpret_cast<CLogicThread*>(initial.data());
        const std::int32_t player = static_cast<std::int32_t>(rng.Below(20));
        std::memcpy(initial.data() + kLocalPlayerAt, &player, 4);
        for (std::uint32_t e = 0; e < kElements; ++e) {
            std::uint8_t* const element = initial.data() + kElementsAt + e * kChatMessageBytes;
            const std::uint32_t vtable = test::scene::ThisVtableAddress();
            std::memcpy(element, &vtable, 4);
            if (rng.Chance(1, 2)) {
                std::memset(element + 8, 0, 4);
            }
        }
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(24) : 0;
        auto run = [&](LogicVoidFn fn) {
            g_chat = ChatTest{0, throwAt};
            test::scene::ThisSlot(0, 1);
            test::CalleeStubs stubs;
            InstallChatStubs(stubs);
            test::ScopedJump show(kShowMessage, reinterpret_cast<const void*>(&SceneShowMessage));
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* const t = reinterpret_cast<CLogicThread*>(test::scene::ScenePtr(0));
                    t->world = WorldWithLocalPlayerAt(test::scene::ScenePtr(kLocalPlayerAt));
                    fn(t, nullptr);
                    return 0u;
                },
                &stubs);
        };
        (void)thread;
        const test::scene::Result a = run(Original_CLogicThread_PollLobbyChat);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "poll lobby chat", i)) {
            return;
        }
    }
}

// Wrong: every message is shown, not only the server's.
void __fastcall WrongPoll(CLogicThread* self, void* edx) {
    for (std::uint32_t e = 0; e < kElements; ++e) {
        std::memset(test::scene::ScenePtr(kElementsAt + e * kChatMessageBytes + 8), 0, 4);
    }
    CLogicThread_PollLobbyChat(self, edx);
}

// PollLobbyStatus: the same scene (the lobby object non-null 7 times in 8,
// logged in (stub) 7 times in 8); TakeStatusMessage (stub) gives 0..4
// records of kind 6, 7 or another and a value 0 or not; the ladder byte
// set or not; the graphics texts a stub ("%%" formats); MessageQueue::Push
// a stub that records the message's bytes 0..2 and 4 (the others are
// frame leftovers in the original, see the header). Everything else as above,
// the DebugLog calls compared too.

struct StatusTest {
    std::uint32_t records = 0;
};
StatusTest g_status;

const char* __fastcall SceneGfxText(void*, void*, std::uint32_t id, std::uint32_t variant) {
    test::scene::Log({0x7e470000u, id, variant});
    MaybeThrow();
    switch (id) {
    case kTextLobbyConnectionLost: return "lost 100%%";
    case kTextGameStatusStored: return "stored";
    default: return id % 2 == 0 ? "" : "invalid %% game";
    }
}

void InstallStatusStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    stubs.Install<0, kIsLoggedIn>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & 0xffffff00u) | (rng.Chance(7, 8) ? 1u : 0u);
    });
    stubs.Install<1, kTakeStatusMessage>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        if (g_status.records == 0) {
            return rng.Next32() & 0xffffff00u;
        }
        --g_status.records;
        auto* const record = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[0]));
        const std::uint32_t kinds[] = {kStatusConnectionLost, kStatusGameStored, kStatusGameStored,
                                       kStatusConnectionLost, rng.Below(10)};
        record[0] = kinds[rng.Below(5)];
        record[1] = rng.Chance(1, 2) ? 0 : rng.Next32();
        return (rng.Next32() & 0xffffff00u) | 1u;
    });
    stubs.Install<3, kPushMessage>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        const auto* const bytes = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(a[0]));
        test::scene::Log({0x9b5b0000u, bytes[0], bytes[1], bytes[2], bytes[4]});  // 3, 5..11: frame leftovers
        return test::scene::Current().rng.Next32();
    });
}

void CompareStatus(test::Context& ctx, LogicVoidFn ours, int cases) {
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t savedLadder = ladder;
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const thread = reinterpret_cast<CLogicThread*>(initial.data());
        if (rng.Chance(1, 8)) {
            thread->lobby = nullptr;
        }
        const std::int32_t player = static_cast<std::int32_t>(rng.Below(20));
        std::memcpy(initial.data() + kLocalPlayerAt, &player, 4);
        ladder = static_cast<std::uint8_t>(rng.Chance(2, 3) ? 1 : 0);
        const std::uint32_t records = rng.Below(5);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        auto run = [&](LogicVoidFn fn) {
            g_chat = ChatTest{0, throwAt};
            g_status = StatusTest{records};
            test::CalleeStubs stubs;
            InstallStatusStubs(stubs);
            test::ScopedJump gfx(kTextAddress, reinterpret_cast<const void*>(&SceneGfxText));
            test::ScopedJump show(kShowMessage, reinterpret_cast<const void*>(&SceneShowMessage));
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* const t = reinterpret_cast<CLogicThread*>(test::scene::ScenePtr(0));
                    t->world = WorldWithLocalPlayerAt(test::scene::ScenePtr(kLocalPlayerAt));
                    fn(t, nullptr);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_CLogicThread_PollLobbyStatus);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "poll lobby status", i)) {
            break;
        }
    }
    ladder = savedLadder;
}

// Wrong: the connection-lost command only in a ladder game.
void __fastcall WrongStatus(CLogicThread* self, void* edx) {
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    if (ladder != 0) {
        CLogicThread_PollLobbyStatus(self, edx);
    }
}

// SendGameStatusToLobby: the thread in the scene (game_status_sent and
// desync random, the lobby object null 1 time in 8), a world buffer (only
// read: the players' active / race / team (0..19), the lobby ids (0 now
// and then), up to 12 buildings biased to finished military ones of random
// owners); the player setups at kSetupsAt in the scene (+0x5c 2 / 3 / other,
// +0x64 0xff or not) through a PlayerSetup stub. IsLoggedIn, MapName (a
// real string "map<n>"), CLobbyManager::SendGameStatus (records the name,
// the vector's records, flags, winner) and the destructors are stubs;
// insertAt, the vector's find, wstring_from_wcs and the string code run
// for real on the scene heap (the block's allocation fails now and then);
// ShowMessage recorded. Any stub call may throw.

constexpr std::size_t kSetupsAt = 0x2000;
constexpr std::size_t kSetupBytes = 0x80;

struct SendTest {
    test::WorldBuffer* world = nullptr;
};
SendTest g_send;

void InstallSendStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kIsLoggedIn>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & 0xffffff00u) | (rng.Chance(7, 8) ? 1u : 0u);
    });
    stubs.Install<1, kPlayerSetup>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return test::scene::SceneAt(kSetupsAt + (a[0] % kPlayers) * kSetupBytes);
    });
    stubs.Install<1, kMapName>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        char text[16];
        std::snprintf(text, sizeof(text), "map%u", test::scene::Current().rng.Below(100));
        Call(CallAddress(S3RE_CALL(kStringFromChars, msvc6::String_FromChars)), a[0], Address(text), 0xFFFFFFFFu);
        return a[0];
    });
    stubs.Install<5, kLobbySendGameStatus>([](CGameData*, std::uint32_t, A a) {
        const auto* const name = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(a[0]));
        test::scene::Log({0x5e4d0000u, name->len, a[2], a[3], a[4]});
        for (std::uint32_t i = 0; name->ptr != nullptr && i < name->len; ++i) {
            test::scene::Log({static_cast<std::uint8_t>(name->ptr[i])});
        }
        const auto* const v = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(a[1]));
        test::scene::Log({v->vtable, v->capacity, static_cast<std::uint32_t>(v->filled), v->length, v->grow});
        const auto* const words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v->data));
        for (std::uint32_t i = 0; words != nullptr && i < v->length * kPlayerStatusBytes / 4 && i < 60; ++i) {
            test::scene::Log({words[i]});
        }
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    });
    stubs.Install<0, kStatusVectorDestroy>(plain);
    stubs.Install<0, kChatSkipDestroy>(plain);
    stubs.Install<0, kErrorHook>(plain);
}

void FillSendWorld(test::Rng& rng, CGameData* world) {
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        layout::Player& player = world->players[p];
        player.active = rng.Chance(1, 2) ? 0 : static_cast<std::int32_t>(1 + rng.Below(3));
        player.race = static_cast<std::int32_t>(rng.Below(5));
        player.team = static_cast<std::int32_t>(rng.Chance(1, 2) ? rng.Below(3) : rng.Below(kPlayers));
        world->per_player_1195d7c[p] = rng.Chance(1, 6) ? 0 : rng.Next32();
    }
    world->building_high_water = rng.Below(13);
    for (std::uint32_t i = 0; i <= 13; ++i) {
        layout::Building& building = world->buildings[i];
        building.owner = static_cast<std::uint8_t>(rng.Chance(1, 8) ? 0xff : rng.Below(kPlayers));
        building.buildup = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 0 : 1 + rng.Below(200));
        const std::uint8_t kinds[] = {15, 16, 18, 15, 1, 17, static_cast<std::uint8_t>(rng.Below(256))};
        building.art = kinds[rng.Below(7)];
    }
}

void CompareSend(test::Context& ctx, SendStatusFn ours, int cases) {
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t savedLadder = ladder;
    test::WorldBuffer world(sizeof(CGameData));
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        FillSendWorld(rng, world.world());
        world.world()->local_player = static_cast<std::int32_t>(rng.Below(kPlayers));
        auto* const thread = reinterpret_cast<CLogicThread*>(initial.data());
        if (rng.Chance(1, 8)) {
            thread->lobby = nullptr;
        }
        thread->game_status_sent = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
        thread->desync_detected = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 0 : 1);
        for (std::uint32_t p = 0; p < kPlayers; ++p) {
            std::uint8_t* const setup = initial.data() + kSetupsAt + p * kSetupBytes;
            const std::uint32_t kind = rng.Chance(1, 3) ? 2 : rng.Chance(1, 2) ? 3 : rng.Below(6);
            const std::uint32_t none = rng.Chance(1, 4) ? 0xff : rng.Below(8);
            std::memcpy(setup + 0x5c, &kind, 4);
            std::memcpy(setup + 0x64, &none, 4);
        }
        ladder = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 1 : 0);
        const std::uint32_t force = rng.Chance(1, 2) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        options.failAllocation = rng.Chance(1, 10) ? 0 : -1;
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(60) : 0;
        auto run = [&](SendStatusFn fn) {
            g_chat = ChatTest{0, throwAt};
            test::CalleeStubs stubs;
            InstallSendStubs(stubs);
            test::ScopedJump show(kShowMessage, reinterpret_cast<const void*>(&SceneShowMessage));
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* const t = reinterpret_cast<CLogicThread*>(test::scene::ScenePtr(0));
                    t->world = world.world();
                    fn(t, nullptr, force);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_CLogicThread_SendGameStatusToLobby);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "send game status", i)) {
            break;
        }
    }
    ladder = savedLadder;
}

// Wrong: the winner ignores the buildings' construction state.
void __fastcall WrongSend(CLogicThread* self, void* edx, std::uint32_t force) {
    for (std::uint32_t i = 0; i <= 13; ++i) {
        self->world->buildings[i].buildup = 0;
    }
    CLogicThread_SendGameStatusToLobby(self, edx, force);
}

}  // namespace

S3RE_TEST(LogicLobbyCheck_MatchOriginal) {
    CompareCheck(ctx, &CLogicThread_CheckLobbyConnections, 400);
}

S3RE_TEST(LogicLobbyCheck_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareCheck(probe, &WrongCheck, 400);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LogicLobbyChat_MatchOriginal) {
    ComparePoll(ctx, &CLogicThread_PollLobbyChat, 3000);
}

S3RE_TEST(LogicLobbyChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePoll(probe, &WrongPoll, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LogicLobbySend_MatchOriginal) {
    CompareSend(ctx, &CLogicThread_SendGameStatusToLobby, 2000);
}

S3RE_TEST(LogicLobbySend_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSend(probe, &WrongSend, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LogicLobbyStatus_MatchOriginal) {
    CompareStatus(ctx, &CLogicThread_PollLobbyStatus, 3000);
}

S3RE_TEST(LogicLobbyStatus_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStatus(probe, &WrongStatus, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
