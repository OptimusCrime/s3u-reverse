// Menus::priv::CGameLaunchDialog::OnChatCell (0x0048d620; Dirk\netdialogs.cpp,
// r20-part4): the CListViewFunctor of the player list's chat column
// (+0xc50). thiscall (column, row, cell) ret 0xc; EAX unused
// (CListViewFunctor::Invoke 0x499120 drops it; ours 0).
//
//   two wide strings `typed` and `line` (allocator byte: the third
//     argument's low byte; _Tidy 0x4286d0; EH states 0, 1);
//   unless GameSettings::FirstSetupHasParty 0x431900: both freed (_Tidy
//     (true)), nothing more;
//   the net state (+8 of the shared data +0xc4) read under its lock
//     (CMenuSharedData::GetLock 0x4672d0, CLock 0x60da00 / ~ 0x60da20);
//   only in net states 4 and 5:
//     the cell's edit control (CListView::GetCellEdit 0x424eb0 on +0xd0,
//       (row, cell)); typed = its text (CEditControl::GetTextW 0x418bc0, a
//       temporary, state 2; assign 0x428400; _Tidy(true));
//     line = the local player's chat line (GameSettings::PlayerSetupById
//       0x435390 (LocalPlayerId 0x434cb0), Dirk::CPlayer::ChatLine
//       0x49f620; state 3);
//     when they differ (compare 0x429980 (0, line.len, typed, typed.len)):
//       typed equal to g_setupWideText (wcslen 0x61fe1b; compare): TypeChatKey
//       0x49f750 (0); else typed longer than line: TypeChatKey of each
//       character of typed from line.len on (typed made unshared first: the
//       inlined begin(), _Grow 0x4288a0 (len, false) for a shared buffer,
//       then frozen, count byte 0xff); else TypeChatKey(8) (a backspace);
//       each TypeChatKey on the local player's setup (looked up each time);
//       then the edit control gets the chat line again (SetTextW 0x418d40;
//       a temporary, state 4, released inline);
//   line and typed released inline (line's fields cleared).
// The characters are pushed as the low word of EDX (its high word is left
// over in the original; TypeChatKey reads the word); ours zero-extended.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "hooks.h"
#include "msvc6/wstring.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/crt_misc.cpp
std::size_t __cdecl Crt_wcslen(const wchar_t* text);
// msvc6/wstring.cpp
WString* __fastcall WString_AssignSubstr(WString* self, void*, const WString* x, std::uint32_t pos, std::uint32_t n);
bool __fastcall WString_Grow(WString* self, void*, std::uint32_t n, std::uint32_t trim);
std::int32_t __fastcall WString_CompareChars(const WString* self, void*, std::uint32_t pos, std::uint32_t n0,
                                             const std::uint16_t* s, std::uint32_t count);
void __fastcall WString_Destroy(WString* self, void* edx);
void __fastcall WString_Tidy(WString* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup_chat.cpp
msvc6::WString* __fastcall DirkPlayer_ChatLine(std::uintptr_t self, void*, msvc6::WString* result);
std::uint32_t __fastcall DirkPlayer_TypeChatKey(std::uintptr_t self, void*, std::uint32_t ch);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetupById(GameSettings* self, void*, std::uint32_t id);
// ui/ui_edit_setters.cpp
std::uint32_t __fastcall CEditControl_SetTextW(std::uintptr_t self, void*, const msvc6::WString* text);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListView_GetCellEdit(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
// ui/ui_text_getters.cpp
msvc6::WString* __fastcall CEditControl_GetTextW(std::uintptr_t self, void*, msvc6::WString* result);

namespace {

using msvc6::WString;
using namespace ui::dialog;

constexpr std::uintptr_t kWTidy = 0x004286d0;            // std::wstring::_Tidy
constexpr std::uintptr_t kWAssign = 0x00428400;          // std::wstring::assign_substr
constexpr std::uintptr_t kWCompare = 0x00429980;         // std::wstring::compare_pos_chars
constexpr std::uintptr_t kWGrow = 0x004288a0;            // std::wstring::_Grow
constexpr std::uintptr_t kWDestroy = 0x00409a50;         // std::wstring::~wstring
constexpr std::uintptr_t kWcslen = 0x0061fe1b;           // wcslen (cdecl)
constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kGetLock = 0x004672d0;          // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;    // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;      // Win32::CLock::~CLock
constexpr std::uintptr_t kGetCellEdit = 0x00424eb0;      // CListView::GetCellEdit
constexpr std::uintptr_t kGetTextW = 0x00418bc0;         // CEditControl::GetTextW
constexpr std::uintptr_t kSetTextW = 0x00418d40;         // CEditControl::SetTextW
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;    // GameSettings::LocalPlayerId
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;  // GameSettings::PlayerSetupById
constexpr std::uintptr_t kChatLine = 0x0049f620;         // Dirk::CPlayer::ChatLine
constexpr std::uintptr_t kTypeChatKey = 0x0049f750;      // Dirk::CPlayer::TypeChatKey

constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kPlayerList = 0xd0;
constexpr std::size_t kSharedNetState = 0x08;
constexpr std::uint32_t kNetStateLaunch = 4;
constexpr std::uint32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kKeyClear = 0;
constexpr std::uint32_t kKeyBackspace = 8;
constexpr std::uint8_t kFrozen = 0xff;

struct Frame {
    WString typed;  // +0x04
    WString line;   // +0x14
    WString temp;   // +0x24
    alignas(4) std::uint8_t lock[8];
};

void UnwindFrame(Frame& frame, int state) {
    // Map (funcinfo of 0x48d620): 0 typed, 1 line, 2..4 the temporary, each
    // ~wstring 0x409a50; 2..4 -> 1 -> 0 -> -1.
    if (state >= 2) {
        CallThis(S3RE_CALL(kWDestroy, msvc6::WString_Destroy), &frame.temp);
        state = 1;
    }
    if (state >= 1) {
        CallThis(S3RE_CALL(kWDestroy, msvc6::WString_Destroy), &frame.line);
    }
    if (state >= 0) {
        CallThis(S3RE_CALL(kWDestroy, msvc6::WString_Destroy), &frame.typed);
    }
}

// The inlined release of a wide string's buffer (fields left as they are).
void ReleaseInline(const WString& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s.ptr)[-1];
    if (count != 0 && count != kFrozen) {
        --count;
    } else {
        CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), reinterpret_cast<std::uint8_t*>(s.ptr) - 2);
    }
}

std::uint32_t LocalSetup() {
    const std::uint32_t id = CallThis(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId), g_gameSettings.address());
    return CallThis(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById), g_gameSettings.address(), id);
}

void TypeKey(std::uint32_t key) {
    const std::uint32_t setup = LocalSetup();
    CallThis(S3RE_CALL(kTypeChatKey, DirkPlayer_TypeChatKey), setup, key);
}

const std::uint16_t* TextOrEmpty(const WString& s) {
    return s.ptr != nullptr ? s.ptr : &g_wstringNullBuffer.get()[0];
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_OnChatCell(std::uintptr_t self, void* edx, std::uint32_t column,
                                                      std::uint32_t row, std::uint32_t cell);
using ChatCellFn = decltype(&CGameLaunchDialog_OnChatCell);

S3RE_HOOK(0x0048d620, CGameLaunchDialog_OnChatCell, ChatCellFn, Original_CGameLaunchDialog_OnChatCell,
          CGameLaunchDialog_OnChatCell);

// Purpose: The player typed into the chat cell of the game launch list:
// sends the new characters (or a backspace, or a clear) as chat keys of
// the local player and puts the resulting chat line back into the cell.
std::uint32_t __fastcall CGameLaunchDialog_OnChatCell(std::uintptr_t self, void*, std::uint32_t,
                                                      std::uint32_t row, std::uint32_t cell) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    __try {
        const auto allocator = static_cast<std::uint8_t>(cell);
        frame.typed.allocator = allocator;
        CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.typed, 0);
        frame.line.allocator = allocator;
        state = 0;
        CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.line, 0);
        state = 1;
        if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty),
                                               g_gameSettings.address())) == 0) {
            state = 0;
            CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.line, 1);
            state = -1;
            CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.typed, 1);
            return 0;
        }
        CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), frame.lock,
                 CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
        const std::uint32_t netState = Field(Field(self, kSharedData), kSharedNetState);
        CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), frame.lock);
        if (netState == kNetStateLaunch || netState == kNetStateLaunchReady) {
            // 0x48d6e4: what the cell holds and the chat line.
            const std::uint32_t edit =
                CallThis(S3RE_CALL(kGetCellEdit, CListView_GetCellEdit), self + kPlayerList, row, cell);
            const auto* text = reinterpret_cast<const WString*>(
                CallThis(S3RE_CALL(kGetTextW, CEditControl_GetTextW), edit, &frame.temp));
            state = 2;
            CallThis(S3RE_CALL(kWAssign, msvc6::WString_AssignSubstr), &frame.typed, text, 0, g_wstringNpos.get());
            state = 1;
            CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.temp, 1);
            const auto* line = reinterpret_cast<const WString*>(
                CallThis(S3RE_CALL(kChatLine, DirkPlayer_ChatLine), LocalSetup(), &frame.temp));
            state = 3;
            CallThis(S3RE_CALL(kWAssign, msvc6::WString_AssignSubstr), &frame.line, line, 0, g_wstringNpos.get());
            state = 1;
            CallThis(S3RE_CALL(kWTidy, msvc6::WString_Tidy), &frame.temp, 1);

            if (CallThis(S3RE_CALL(kWCompare, msvc6::WString_CompareChars), &frame.line, 0, frame.line.len,
                         TextOrEmpty(frame.typed), frame.typed.len) != 0) {
                // 0x48d7a0: the difference as keys.
                const std::uint16_t* clearText = &g_setupWideText.get()[0];
                const std::uint32_t clearLength = CallCdecl(S3RE_CALL(kWcslen, msvc6::Crt_wcslen), clearText);
                if (CallThis(S3RE_CALL(kWCompare, msvc6::WString_CompareChars), &frame.typed, 0, frame.typed.len,
                             clearText, clearLength) == 0) {
                    TypeKey(kKeyClear);
                } else if (frame.typed.len > frame.line.len) {
                    for (std::uint32_t i = frame.line.len; i < frame.typed.len; ++i) {
                        const std::uint16_t* at = &g_wstringNullBuffer.get()[0];
                        if (frame.typed.ptr != nullptr) {
                            const std::uint8_t count = reinterpret_cast<std::uint8_t*>(frame.typed.ptr)[-1];
                            if (count != 0 && count != kFrozen) {
                                CallThis(S3RE_CALL(kWGrow, msvc6::WString_Grow), &frame.typed, frame.typed.len, 0);
                            }
                            if (frame.typed.ptr != nullptr) {
                                reinterpret_cast<std::uint8_t*>(frame.typed.ptr)[-1] = kFrozen;
                            }
                            at = frame.typed.ptr + i;
                        }
                        TypeKey(*at);
                    }
                } else {
                    TypeKey(kKeyBackspace);
                }
                const auto* shown = reinterpret_cast<const WString*>(
                    CallThis(S3RE_CALL(kChatLine, DirkPlayer_ChatLine), LocalSetup(), &frame.temp));
                state = 4;
                CallThis(S3RE_CALL(kSetTextW, CEditControl_SetTextW), edit, shown);
                ReleaseInline(frame.temp);
            }
        }
        // 0x48d8ab
        ReleaseInline(frame.line);
        frame.line.ptr = nullptr;
        frame.line.len = 0;
        frame.line.res = 0;
        ReleaseInline(frame.typed);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog and the
// shared data in the scene; the callees outside the wide strings are
// recording stubs; GetTextW and ChatLine build random short wide texts
// (over two letters, so that one is often a prefix of the other) on the
// fake heap; TypeChatKey logs the low word of its key. One case in four
// makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x1000;

void MakeWide(std::uint32_t at) {
    test::Rng& rng = scene::Current().rng;
    std::uint16_t text[8] = {};
    const std::uint32_t length = rng.Below(6);
    for (std::uint32_t i = 0; i < length; ++i) {
        text[i] = static_cast<std::uint16_t>('a' + rng.Below(2));
    }
    const std::uint8_t allocator = 0;
    msvc6::WString_FromWcs(reinterpret_cast<WString*>(static_cast<std::uintptr_t>(at)), nullptr, text, &allocator);
}

std::uint32_t __fastcall TypeChatKeyStub(std::uint32_t self, void*, std::uint32_t key) {
    const std::uint32_t values[1] = {key & 0xffff};
    return dt::LogCall(static_cast<std::uint32_t>(kTypeChatKey), self, values, 1);
}

void Compare(test::Context& ctx, ChatCellFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kFirstSetupHasParty, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kGetCellEdit, 2>()
        .This<kGetTextW, 1>()
        .This<kSetTextW, 1>()
        .This<kLocalPlayerId, 0>()
        .This<kPlayerSetupById, 1>()
        .This<kChatLine, 1>()
        .Custom(kTypeChatKey, reinterpret_cast<const void*>(&TypeChatKeyStub));
    // SetTextW's text is ChatLine's result (its padding bytes are unwritten
    // in the original): by address only.
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kGetTextW), 1u},
                            {static_cast<std::uint32_t>(kChatLine), 1u},
                            {static_cast<std::uint32_t>(kSetTextW), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kFirstSetupHasParty) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(7, 8) ? 1u : 0u);
        } else if (id == kGetTextW || id == kChatLine) {
            MakeWide(args[0]);
            *eax = args[0];
        }
        return true;
    };

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kSharedData, scene::SceneAt(kShared));
        scene::Put32(kShared + kSharedNetState, fill.Chance(4, 5) ? 4 + fill.Below(2) : fill.Below(8));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t column = fill.Next32();
        const std::uint32_t row = fill.Below(20);
        const std::uint32_t cell = fill.Next32();
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(20)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameLaunchDialog_OnChatCell(self, nullptr, column, row, cell);
        });
        const scene::Result b =
            dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, column, row, cell); });
        if (!scene::Same(ctx, a, b, 0, "OnChatCell", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the edit control of the next cell (and no extra stubs).
std::uint32_t __fastcall WrongChatCell(std::uintptr_t self, void* edx, std::uint32_t column, std::uint32_t row,
                                       std::uint32_t cell) {
    std::uint32_t result = 0;
    {
        dt::Stubs skip;
        skip.Custom(kTypeChatKey, reinterpret_cast<const void*>(&TypeChatKeyStub));
        result = CGameLaunchDialog_OnChatCell(self, edx, column, row, cell + 1);
    }
    return result;
}

}  // namespace

S3RE_TEST(GameLaunchChatCell_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_OnChatCell, 3000);
}

S3RE_TEST(GameLaunchChatCell_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongChatCell, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
