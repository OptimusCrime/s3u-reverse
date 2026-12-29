// The main menu's campaign buttons (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::OnCampaignButton (0x00475a20; was
//   Unknown_sub_475a20; our name): (sender) ret 4, thiscall, the functor
//   of the Campaign, Mission CD and Amazon campaign buttons
//   (re/ui_classes.md). A local string `cd` (allocator byte: the sender's
//   low byte, the original's argument slot; _Tidy(false) 0x402170). The
//   sender is compared with the CScreenElement virtual bases of three
//   buttons (member +0x15c / vbptr +0x160, +0x1f0 / +0x1f4, +0x284 /
//   +0x288; a null member address gives 0):
//   - first: cd = PromptForCD 0x497040 ([this+0xc0]; (3, 1), into a
//     temporary; assign(x, 0, npos) 0x401d60, the temporary erased 0x407b10
//     and _Tidy(true)); the CD is there when cd != "" (compare 0x40a0e0);
//     then CheckSerialNumber 0x476920; both true: PostCommand(3, 0) 0x416140
//     on the menu's CScreenElement virtual base (vbptr +4).
//   - second: GameConfig::HasMissionCD 0x413bc0 set: as the first with (4, 1),
//     compared by compare(0, len, "", 0) 0x40a140, command 4. Not set: the
//     text 0x9016e (CGraphicsData::TextAddress 0x5faaa0 on [this+0xc4],
//     (id, -1)) into a string (allocator the sender's low byte, _Tidy(false);
//     for a non-null text string(text, &sender) 0x407a50, a copy
//     substr(0, -1) 0x4078a0, assign(x, 0, npos), both temporaries
//     _Tidy(true), the copy first), shown by ShowMessageBox 0x496d50
//     ([this+0xc0]; (&text, 1)), then erased and _Tidy(true).
//   - third: as the second's CD path with (5, 1), command 5.
//   End: cd erased (0x407b10) and its buffer released inline (the
//   reference count byte before the characters: 0 or 0xff -> operator
//   delete 0x61e4ef, otherwise decremented; the fields are not cleared).
//   No result: the buttons' click functor is the only caller (0x41a9e5,
//   CButton::Click), and it writes EAX before it reads it.
// The allocator byte of the substr copies is an uninitialized stack byte
// in the original (0 in ours); it never leaves the function
// (docs/reimplementation_notes.md, "Uninitialized stack data in general").
// Unwinding: only the stubbed-out callees could throw (S3.EXE's operator
// new returns null); ours destroys the live strings like the original's
// states (~string 0x401b60 / _Tidy_free 0x401d20 while erasing).

#include "game/call.h"
#include "msvc6/leftover_register.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
// graphics/graphics_helpers.cpp
// ui/main_menu_serial.cpp
// ui/menu_thread_members.cpp
// ui/prompt_for_cd.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kPromptForCd = 0x00497040;         // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCheckSerialNumber = 0x00476920;   // CMainMenu::CheckSerialNumber
constexpr std::uintptr_t kHasMissionCD = 0x00413bc0;             // GameConfig::HasMissionCD
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;      // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand

constexpr std::uint32_t kCdCampaign = 3;     // PromptForCD's CD argument per button
constexpr std::uint32_t kCdMissionCd = 4;
constexpr std::uint32_t kCdAmazons = 5;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kCommandCampaign = 3;  // PostCommand's command per button (probably the dialog result)
constexpr std::uint32_t kCommandMissionCd = 4;
constexpr std::uint32_t kCommandAmazons = 5;
constexpr std::uint32_t kTextNeedsMissionCd = 0x9016e;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;    // substr length (a literal)
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint8_t kSharedCount = 0;    // reference count byte: not shared
constexpr std::uint8_t kFrozenCount = 0xff;  // reference count byte: frozen

// A button's CScreenElement (null for a null button), which the sender is
// compared with.
const ui::CScreenElement* ElementOf(const ui::WithElement<ui::CTextButton>& button) {
    return ui::ElementOrNull(&button);
}

// cd = PromptForCD(which, 1), through a temporary.
void PromptInto(const CMainMenu* menu, String* cd, std::uint32_t which) {
    String temporary;
    const String* got = nullptr;
    S3RE_TRY {
        got = menu->draw_thread
                  ->PromptForCD(&temporary, which, kCdPromptFlag);
        cd->AssignSubstr(got, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            temporary.Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        temporary.Erase(0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            temporary.TidyFree();
        }
    } S3RE_END;
    temporary.Tidy(1);
}

bool SerialOk(CMainMenu* self) {
    return static_cast<std::uint8_t>(self->CheckSerialNumber()) != 0;
}

void Post(const CMainMenu* menu, std::uint32_t command) {
    menu->Element()->PostCommand(command, 0);
}

// The second and third buttons' CD path.
void StartWithCd(CMainMenu* self, String* cd, std::uint32_t which, std::uint32_t command) {
    const CMainMenu* menu = self;
    PromptInto(menu, cd, which);
    const char* empty = texts::kEmpty.c_str();
    const bool present = cd->CompareChars(0, cd->len, empty, static_cast<std::uint32_t>(std::strlen(empty))) != 0;
    if (present && SerialOk(self)) {
        Post(menu, command);
    }
}

// "The mission CD is needed" (probably), in a message box.
void ShowNeedsMissionCd(const CMainMenu* menu, std::uint8_t allocatorByte) {
    const char* text = (menu->graphics)->TextAddress(kTextNeedsMissionCd, kAnyRace);
    String message;
    message.allocator = allocatorByte;
    message.Tidy(0);
    S3RE_TRY {
        if (text != nullptr) {
            String first;
            const String* made = first.FromText(text, &allocatorByte);
            S3RE_TRY {
                const std::uint8_t copyAllocator = 0;  // an uninitialized stack byte in the original (header)
                String second;
                const String* copy =
                    second.FromSubstr(made, 0, kWhole, &copyAllocator);
                S3RE_TRY {
                    message.AssignSubstr(copy, 0,
                                                                         g_stringNpos.get());
                } S3RE_FINALLY {
                    if (S3RE_UNWINDING) {
                        second.Destroy();
                    }
                } S3RE_END;
                second.Tidy(1);
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {
                    first.Destroy();
                }
            } S3RE_END;
            first.Tidy(1);
        }
        (menu->draw_thread)
            ->ShowMessageBox(&message,
                             kMessageBoxOk);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message.Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        message.Erase(0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message.TidyFree();
        }
    } S3RE_END;
    message.Tidy(1);
}

void HandleButton(CMainMenu* self, const ui::CScreenElement* sender, String* cd) {
    const CMainMenu* menu = self;
    if (sender == ElementOf(menu->campaign_button)) {
        PromptInto(menu, cd, kCdCampaign);
        const bool present =
            cd->CompareText(texts::kEmpty.c_str()) != 0;
        if (present && SerialOk(self)) {
            Post(menu, kCommandCampaign);
        }
    } else if (sender == ElementOf(menu->mission_cd_button)) {
        if (static_cast<std::uint8_t>(g_config.get().HasMissionCD()) != 0) {
            StartWithCd(self, cd, kCdMissionCd, kCommandMissionCd);
        } else {
            ShowNeedsMissionCd(menu, msvc6::AllocatorByteFrom(sender));
        }
    } else if (sender == ElementOf(menu->amazon_campaign_button)) {
        StartWithCd(self, cd, kCdAmazons, kCommandAmazons);
    }
}

// The end of `cd`: erase, then the inlined release of its buffer.
void ReleaseCd(String* cd) {
    cd->Erase(0, g_stringNpos.get());
    if (cd->ptr == nullptr) {
        return;
    }
    auto* count = &cd->ReferenceCount();
    if (*count == kSharedCount || *count == kFrozenCount) {
        msvc6::GameOperatorDelete(count);
        return;
    }
    *count = static_cast<std::uint8_t>(*count - 1);
}

}  // namespace

// Purpose: Starts a campaign (the original, the mission CD's or the
// Amazons') from the main menu after the CD and serial number checks, or
// says that the mission CD is needed.
void __fastcall CMainMenu_OnCampaignButton(CMainMenu* self, void* /*edx*/, ui::CScreenElement* sender) {
    String cd;
    cd.allocator = msvc6::AllocatorByteFrom(sender);  // the original's allocator byte is the argument slot's
    cd.Tidy(0);
    S3RE_TRY {
        HandleButton(self, sender, &cd);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            cd.Destroy();
        }
    } S3RE_END;
    ReleaseCd(&cd);
}

using OnCampaignButtonFn = decltype(&CMainMenu_OnCampaignButton);
S3RE_HOOK(0x00475a20, CMainMenu_OnCampaignButton, decltype(&CMainMenu_OnCampaignButton), Original_CMainMenu_OnCampaignButton,
          CMainMenu_OnCampaignButton);

}  // namespace s3re::game
