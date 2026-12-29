// Menus::priv::CLoadGameDialog::OnEntryChosen (0x0047a860;
// Dirk\netdialogs.cpp, r20-part4). thiscall (sender, index) ret 8: the
// CSelectFunctor<CLoadGameDialog> target of the list (constructor
// 0x47a320). The sender is not read. EAX is what the last inlined _Tidy
// left (the functor's callers don't use it); ours returns 0.
//
//   a local string `chosen` built empty;
//   nothing more while GameSettings::FirstSetupHasParty 0x431900 says so
//     (a game is being set up);
//   campaign tab (+0x11c set), index != -1: the campaign number
//     ints[IndexCheck(index)] (WCValOrderedVector<int> +0x100, IndexCheck
//     0x428ee0 called again for each test) picks the CD: below 24 CD 3,
//     below 48 CD 4, below 72 CD 5, otherwise nothing.
//     CDrawThread::PromptForCD 0x497040 (on +0xc0; (&temp, cd, 1)) gives a
//     path, assigned to `chosen` (0x401d60), the temporary destroyed (the
//     inlined ~string: erase(0, npos) 0x407b10, _Tidy(true) 0x402170). When
//     the path is not "" (compare 0x40a0e0): PostCommand 0x416140 on the
//     element (3, campaign number; IndexCheck once more);
//   savegame tab, index != -1: PromptForCD(&temp, 7, 1); unless its path is
//     "", LoadSaveGame 0x432b00 on g_gameSettings with g_gameFolder +
//     "Save\" + names[IndexCheck(index)] (WCValOrderedVector<String> +0xc8,
//     IndexCheck 0x428c80; string helpers 0x401c70 / 0x4077f0), 0: the
//     element's PostCommand(10, 0); 1 / 2: the message box (CDrawThread::
//     ShowMessageBox 0x496d50 (&text, 1)) with the text 0x90157 / 0x90158
//     (CGraphicsData::TextAddress 0x5faaa0 (id, -1) on +0xc4; the text in a
//     local whose allocator byte is the low byte of `index`, built as
//     string(string(chars)) inlined: 0x407a50 with the allocator at
//     &index, 0x4078a0 (0, -1) with an allocator byte of the original's
//     frame that is never written (ours 0: the temporary is freed at once
//     and its allocator byte never read; docs/reimplementation_notes.md,
//     "Uninitialized stack data in general"), assign 0x401d60); a null text
//     leaves it empty;
//   `chosen` destroyed (erase, _Tidy(true)).
// The original compares with the empty text 0x7a7868 through
// compare(const char*), with a branch for a null text (compare(0, len,
// text, strlen)) that the constant address never takes; ours leaves it out.
// Unwinding (funcinfo 0x6776a0): the live strings by ~string 0x401b60 or
// _Tidy_free 0x401d20 as the map gives them; ours the same in a __finally.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here.
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
String* String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here.
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here.
// graphics/graphics_helpers.cpp
// ui/game_settings_access.cpp
// ui/game_settings_load.cpp
// ui/menu_thread_members.cpp
// ui/prompt_for_cd.cpp
// ui/ui_group_children.cpp
// ui/ui_list_vectors.cpp
std::uint32_t WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, std::int32_t index);

namespace {

using msvc6::String;

constexpr std::int32_t kNoEntry = -1;
constexpr std::int32_t kCampaignsPerCD = 24;
constexpr std::uint32_t kFirstCampaignCD = 3;
constexpr std::uint32_t kSaveGameCD = 7;
constexpr std::uint32_t kStartCampaign = 3;  // the element command: start the campaign (number)
constexpr std::uint32_t kGameLoaded = 10;    // the element command: the savegame is loaded
constexpr std::uint32_t kCannotOpenText = 0x90157;  // raw-ok: a text id ("The saved game could not be opened...")
constexpr std::uint32_t kWrongVersionText = 0x90158;  // raw-ok: a text id (the second error)

// The CD of a campaign mission (0: none).
std::uint32_t CampaignCD(std::int32_t mission) {
    for (std::uint32_t i = 0; i < 3; ++i) {
        if (mission < kCampaignsPerCD * static_cast<std::int32_t>(i + 1)) {
            return kFirstCampaignCD + i;
        }
    }
    return 0;
}

}  // namespace

S3RE_METHOD(0x0047a860, CLoadGameDialog::OnEntryChosen);

// Purpose: Starts the chosen campaign mission or loads the chosen saved
// game, once its CD is there.
std::uint32_t CLoadGameDialog::OnEntryChosen(ui::CScreenElement*, std::int32_t index) {
    if (index == kNoEntry || static_cast<std::uint8_t>(g_gameSettings.get().FirstSetupHasParty()) != 0) {
        return 0;
    }
    if (campaign_tab != 0) {
        const std::int32_t mission = indices.Checked(index);
        const std::uint32_t cd = CampaignCD(mission);
        if (cd != 0 && draw_thread->PromptForCD(cd, 1).len != 0) {
            Element()->PostCommand(kStartCampaign, mission);
        }
        return 0;
    }
    if (draw_thread->PromptForCD(kSaveGameCD, 1).len == 0) {
        return 0;
    }
    const String path = g_gameFolder.get() + texts::kSaveFolderPrefix.c_str() + names.Checked(index);
    switch (g_gameSettings.get().LoadSaveGame(&path, 0)) {
    case 0:
        Element()->PostCommand(kGameLoaded, 0);
        break;
    case 1:
        ui::message::ShowTextMessage(graphics, draw_thread, kCannotOpenText);
        break;
    case 2:
        ui::message::ShowTextMessage(graphics, draw_thread, kWrongVersionText);
        break;
    default:
        break;
    }
    return 0;
}

}  // namespace s3re::game
