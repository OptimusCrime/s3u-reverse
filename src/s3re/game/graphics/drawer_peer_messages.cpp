// CDrawer::ShowPeerConnectionMessages (0x0042de80; Dirk\DrawInitSurfaces.cpp):
// the text screens CDrawer::InitSurfaces (0x42e430, ours) shows at the end
// of its set-up while a network game starts. thiscall (CSurface* surface,
// CGraphicsData* graphics) ret 8; EAX is not used by the caller.
//
// One message string grows from screen to screen; each screen is
// ShowTextScreen(surface, a copy of it) (0x42dbb0, the copy passed by
// value and destroyed by the callee):
//   1. Network game (GameSettings::IsMultiplayer 0x4318d0 on g_gameSettings):
//      message = text 0x9013a ("Initiating player2player communication",
//      CGraphicsData::TextAddress(id, -1) 0x5faaa0; a null text gives "") +
//      "\n"; shown. Then for i = 0, 1, ... while i < the length of
//      SortedPlayerIdsOfType1 (0x434cd0; a new vector each time, destroyed
//      at once): the vector is fetched again, its entry i (operator[]'s
//      check 0x428ee0) is a network id, PlayerSetupById (0x435390) gives
//      the setup, 0x5db260 its name; message += name + "\n"; shown;
//      Sleep(250). The vectors get the vtable 0x655a0c before their
//      destructor 0x42f8c0 runs.
//   2. A lobby drawer (+0x5f6d4): Sleep(1000), then with Option2A
//      (0x435aa0) message += "\n" + text 0x9013b + "\n" (null text: ""),
//      else message += "\n" + string(text 0x90145, -1) + "\n" (0x401a10);
//      shown.
//   3. The message destroyed (0x401b60).
// The string temporaries are built and destroyed as the original's: text
// through the two constructed temporaries (0x407a50, 0x4078a0) and
// assign(0, npos), operator+ helpers 0x401c70 / 0x408e50, the out-of-line
// erase 0x407b10 + _Tidy(true), in branch 2b the destructor 0x401b60 for
// two of them, append(x, 0, npos) (0x42f920).
//
// Allocator bytes: the message's, the temporaries' and the screen copies'
// are uninitialized stack bytes in the original (ours use 0; the last
// screen copy of branch 2b is made by 0x408cc0, which takes the low byte
// of the message's address). None is ever read: the strings are freed or
// handed to ShowTextScreen, which frees them.
//
// Known difference: an exception from ShowTextScreen (CSurface::CheckResult
// throws for DirectDraw failures) unwinds through the original's frame,
// which destroys the message and the live temporaries; ours leaks them.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "system/threads.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Types of the declarations below.
struct DirkPlayer;
}  // namespace s3re::game

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CDrawer_ShowTextScreen(CDrawer* self, void*, s3re::game::framework::CSurface* surface, msvc6::String text);  // graphics/drawer_init_surfaces.cpp
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);  // ui/game_settings_access.cpp

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;       // GameSettings::IsMultiplayer
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;     // GameSettings::PlayerSetupById(id)
constexpr std::uintptr_t kOption2A = 0x00435aa0;            // GameSettings::Option2A
constexpr std::uintptr_t kPlayerName = 0x005db260;          // DirkPlayer: its name (+0x18) into result
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress(id, variant)
constexpr std::uintptr_t kShowTextScreen = 0x0042dbb0;      // CDrawer::ShowTextScreen(surface, string)

// Text ids: group << 16 | entry (CGraphicsData's text table).
constexpr std::uint32_t TextId(std::uint32_t group, std::uint32_t entry) {
    return group << 16 | entry;
}
constexpr std::uint32_t kTextInitiating = TextId(9, 314);  // 0x9013a "Initiating player2player communication"
constexpr std::uint32_t kTextLobbyReady = TextId(9, 315);  // 0x9013b, shown with Option2A
constexpr std::uint32_t kTextLobbyOther = TextId(9, 325);  // 0x90145, shown without it
constexpr std::int32_t kAnyVariant = -1;            // TextAddress's second argument
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;  // the literal -1 of the copies
constexpr std::uint32_t kPlayerPause = 250;          // ms between the player names
constexpr std::uint32_t kLobbyPause = 1000;

GameSettings* Settings() {
    return &g_gameSettings;
}

const char* Text(gfx::CGraphicsData* graphics, std::uint32_t id) {
    return graphics->TextAddress(id, kAnyVariant);
}

// A screen: a copy of the message (string(message, 0, -1) with `make`),
// shown and destroyed by ShowTextScreen.
void Show(CDrawer* self, void* surface, const String& copy) {
    S3RE_CALL(kShowTextScreen, CDrawer_ShowTextScreen)(self, nullptr, static_cast<s3re::game::framework::CSurface*>(surface), copy);
}

void ShowCopy(CDrawer* self, void* surface, const String* message) {
    const std::uint8_t allocator = 0;
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, message, 0, kWholeString, &allocator);
    Show(self, surface, copy);
}

// A text as `line` = string() then, unless null, the text through the two
// constructed temporaries.
void TextLine(String* line, const char* text) {
    const std::uint8_t allocator = 0;
    msvc6::String_Default(line, nullptr, &allocator);
    if (text != nullptr) {
        framework::AssignThroughConstructors(line, text, &allocator);
    }
}

// (Fetches the ids again for each use, as the original's loop condition and
// body do.)
bool HasPlayer(std::uint32_t index) {
    const SortedPlayerIds ids(Settings());
    return index < ids->length;
}

// 0x42e04d..0x42e119: message += the name of player `index` + "\n".
void AppendPlayerName(String* message, std::uint32_t index) {
    const SortedPlayerIds ids(Settings());
    const std::uint32_t at = ids->Plain()->Index(static_cast<std::int32_t>(index));
    const auto id = static_cast<std::uint32_t>((*ids.get())[at]);
    const DirkPlayer* const setup = Settings()->PlayerSetupById(id);
    String name;
    setup->Name(&name);
    String line;
    msvc6::String_ConcatChars(&line, &name, texts::kNewline.c_str());
    msvc6::String_AppendSubstr(message, nullptr, &line, 0, msvc6::detail::Npos());
    framework::CallEraseAndFree(&line);
    framework::CallEraseAndFree(&name);
}

}  // namespace

void __fastcall CDrawer_ShowPeerConnectionMessages(CDrawer* self, void* edx, void* surface, gfx::CGraphicsData* graphics);
using ShowPeerConnectionMessagesFn = decltype(&CDrawer_ShowPeerConnectionMessages);

S3RE_HOOK(0x0042de80, CDrawer_ShowPeerConnectionMessages, ShowPeerConnectionMessagesFn,
          Original_CDrawer_ShowPeerConnectionMessages, CDrawer_ShowPeerConnectionMessages);

// Purpose: While a network game starts, shows the connection progress on
// the screen: "initiating player-to-player communication", then the name
// of each player as it is listed, and in the lobby a closing message.
void __fastcall CDrawer_ShowPeerConnectionMessages(CDrawer* self, void* /*edx*/, void* surface, gfx::CGraphicsData* graphics) {
    const std::uint8_t allocator = 0;
    String message;
    msvc6::String_Default(&message, nullptr, &allocator);
    if ((Settings()->IsMultiplayer() & 0xff) != 0) {
        // 1. The heading, then one line per player.
        String line;
        TextLine(&line, Text(graphics, kTextInitiating));
        String withNewline;
        msvc6::String_ConcatChars(&withNewline, &line, texts::kNewline.c_str());
        msvc6::String_AssignSubstr(&message, nullptr, &withNewline, 0, msvc6::detail::Npos());
        framework::CallEraseAndFree(&withNewline);
        framework::CallEraseAndFree(&line);
        ShowCopy(self, surface, &message);
        for (std::uint32_t i = 0; HasPlayer(i); ++i) {
            AppendPlayerName(&message, i);
            ShowCopy(self, surface, &message);
            PauseThread(kPlayerPause);
        }
    }
    if (self->lobby != 0) {
        // 2. The lobby's closing message.
        if ((g_gameSettings->Option2A() & 0xff) != 0) {
            PauseThread(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyReady);
            String line;
            TextLine(&line, text);
            String withLead, whole;
            msvc6::String_ConcatCharsLeft(&withLead, texts::kNewline.c_str(), &line);
            msvc6::String_ConcatChars(&whole, &withLead, texts::kNewline.c_str());
            msvc6::String_AppendSubstr(&message, nullptr, &whole, 0, msvc6::detail::Npos());
            framework::CallEraseAndFree(&whole);
            framework::CallEraseAndFree(&withLead);
            framework::CallEraseAndFree(&line);
            ShowCopy(self, surface, &message);
        } else {
            PauseThread(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyOther);
            String line;
            msvc6::String_FromChars(&line, nullptr, text, kWholeString);
            String withLead, whole;
            msvc6::String_ConcatCharsLeft(&withLead, texts::kNewline.c_str(), &line);
            msvc6::String_ConcatChars(&whole, &withLead, texts::kNewline.c_str());
            msvc6::String_AppendSubstr(&message, nullptr, &whole, 0, msvc6::detail::Npos());
            framework::CallEraseAndFree(&whole);
            msvc6::String_Destroy(&withLead, nullptr);
            msvc6::String_Destroy(&line, nullptr);
            String copy;
            msvc6::String_FromSubstrDefault(&copy, nullptr, &message, 0, kWholeString);
            Show(self, surface, copy);
        }
    }
    msvc6::String_Destroy(&message, nullptr);
}

}  // namespace s3re::game
