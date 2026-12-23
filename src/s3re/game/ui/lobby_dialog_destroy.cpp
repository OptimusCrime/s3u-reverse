// Menus::priv::CLobbyDialog::~CLobbyDialog (0x00441850; Dirk\LobbyDialogs.cpp;
// r20-part1; was "ctor_or_dtor_441850"): the destructor of the lobby's main
// screen (the chat rooms, players and games of the online lobby). Like the
// other dialogs' destructors (lobby_dialog_destructors.cpp,
// menu_dialog_destructors_large.cpp) "this" is the address the virtual
// base's thunk passes (its only caller is the scalar deleting destructor
// 0x44f970); the object starts at this - 0x60bc and every member lies below
// "this" (offsets this - X). thiscall, no arguments; EAX = ~CControl's.
//
//   1. The vtables restored (the object's 0x656ff8, its CScreenGroup part's
//      0x656fec at +0x38, the CScreenElement virtual base's 0x656f68
//      through the vbptr at +4, and its vtordisp).
//   2. The lobby lists emptied: the four WCValVector<LobbyClient::CGroup>
//      at 0x330, 0x314, 0x2f8, 0x2dc (bare_resize(0) 0x44d4e0), the
//      players' at 0x2c0 (0x44d0d0) and the private chats' at 0x2a4
//      (0x44d9e0), each length (+0x14) set to 0 after its resize.
//   3. The six sub-dialogs at 0x5ff0, 0x5f50, 0x5eb0, 0x5e10, 0x5d70,
//      0x5cd0 (each with a vbptr at +4) hidden: CScreenGroup::ShowChild(0,
//      their element) on the dialog's group part (0x6084).
//   4. When the byte at 0x218 is set (probably "logged on to the lobby"):
//      under the shared menu data's lock (CMenuSharedData::GetLock 0x4672d0
//      on [this - 0x5ff4], Win32::CLock 0x60da00 / 0x60da20)
//      CMenuSharedData::DisconnectFromLobby (0x467890), then two empty
//      strings (each made from "" 0x7a7868 through string(text) 0x407a50,
//      string(that, 0, -1) 0x4078a0 and assign 0x401d60) passed to
//      GameConfig::SetLobbyLogin(0, &b, &a, 0) (0x412380 on g_config) and
//      freed (erase(0, npos), _Tidy(1)): the stored login is cleared.
//   5. The transfer object at 0x250 (a vbptr at +0), when set:
//      Menu_FtpCloseHandle (0x4653d0), slot 0 (5000, 1) of its virtual
//      base (probably "stop, waiting up to 5 s"), then deleted through
//      slot 0 (1) of object + 4 + the displacement (re-read), and 0 stored.
//   6. The members: the status message vector at 0x23c
//      (WCOrderedVectorBase<CStatusMessage> vtable, 0x44e240), the string
//      0x260 (~string), the string 0x284 (erase, _Tidy(1)), the lists of
//      step 2 (their vtables 0x6570e0 / 0x6570c8 / 0x6570b0, then their
//      bare destructors 0x44db90 / 0x44d290 / 0x44d690), then the controls
//      (kLobbyMembers), and the CGroupControl part at 0x6004 (inlined
//      ~CScreenGroup, ~CControl).
//
// When a member's destructor throws, the compiler destroys the rest, as the
// original's unwinding does (funcinfo states 0..85).

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/string_member.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
std::uint32_t __fastcall VectorDestructor_44e240(VectorBase* self, void*);
// watcom/vectors_lobby.cpp
std::uint32_t __fastcall ElementVectorDestructor_44d290(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44d690(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44db90(VectorBase* self, void*);
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(VectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uint32_t kStopTimeout = 5000;

// Step 2.
void EmptyLists(CLobbyDialog* dialog) {
    for (lobby::GroupVector* const groups : {&dialog->zones, &dialog->channels, &dialog->games, &dialog->groups}) {
        S3RE_CALL(0x0044d4e0, watcom::LobbyGroupVector_BareResize)(groups, nullptr, 0);
        groups->length = 0;
    }
    S3RE_CALL(0x0044d0d0, watcom::LobbyPlayerVector_BareResize)(&dialog->players, nullptr, 0);
    dialog->players.length = 0;
    S3RE_CALL(0x0044d9e0, watcom::LobbyPrivateChatVector_BareResize)(&dialog->private_chats, nullptr, 0);
    dialog->private_chats.length = 0;
}

// A string made from "" (0x441a65..0x441b51).
class EmptyLogin : public framework::StringMember {
public:
    EmptyLogin() : StringMember(0) {
        // (The allocator byte: an uninitialized byte of the original's frame.)
        const std::uint8_t allocator = 0;
        framework::AssignThroughConstructors(this, texts::kEmpty.c_str(), &allocator);
    }
};

// Step 5 (0x441bc0..0x441c04).
void CloseTransfer(CLobbyDialog* dialog) {
    if (dialog->download == nullptr) {
        return;
    }
    dialog->download->CloseConnection();
    dialog->download->Stop(kStopTimeout, 1);
    if (dialog->download != nullptr) {
        dialog->download->Delete();
    }
    dialog->download = nullptr;
}

}  // namespace

LobbyGroups::~LobbyGroups() noexcept(false) {
    vtable = vtables::kWCSortedVectorBase_CGroup;
    S3RE_CALL(0x0044d690, watcom::ElementVectorDestructor_44d690)(static_cast<watcom::VectorBase*>(this), nullptr);
}
LobbyPlayers::~LobbyPlayers() noexcept(false) {
    vtable = vtables::kWCSortedVectorBase_LobbyPlayer;
    S3RE_CALL(0x0044d290, watcom::ElementVectorDestructor_44d290)(static_cast<watcom::VectorBase*>(this), nullptr);
}
LobbyPrivateChats::~LobbyPrivateChats() noexcept(false) {
    vtable = vtables::kWCOrderedVectorBase_CPrivateChat;
    S3RE_CALL(0x0044db90, watcom::ElementVectorDestructor_44db90)(static_cast<watcom::VectorBase*>(this), nullptr);
}
LobbyMessages::~LobbyMessages() noexcept(false) {
    vtable = vtables::kWCOrderedVectorBase_CStatusMessage;
    S3RE_CALL(0x0044e240, watcom::VectorDestructor_44e240)(static_cast<watcom::VectorBase*>(this), nullptr);
}
BannerImage::~BannerImage() noexcept(false) { name.Destroy(); }

CLobbyDialog::~CLobbyDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CLobbyDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCLobbyDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCLobbyDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCLobbyDialog_element);
    EmptyLists(this);
    for (ui::CScreenGroup* const page :
         {&status_page, &menu_page, &room_page, &chat_page, &game_page, &private_page}) {
        ShowChild(0, page->Element());
    }
    if (leaving != 0) {  // step 4
        WithSharedLock(shared, [this] {
            shared->DisconnectFromLobby();
            EmptyLogin password;
            EmptyLogin name;
            g_config.get().SetLobbyLogin(0, &name, &password, 0);
        });
    }
    CloseTransfer(this);
}

extern "C" void __fastcall CLobbyDialog_DestroyPart(ui::ElementThis<CLobbyDialog>* self) noexcept(false);

// Purpose: Destroys the lobby's main screen: empties the lobby lists, hides
// its sub-dialogs, logs off the lobby (clearing the stored login) when
// logged on, closes a running transfer, then destroys its controls.
void __fastcall CLobbyDialog_Destroy(ui::ElementThis<CLobbyDialog>* self, void*) {
    CLobbyDialog_DestroyPart(self);
}
S3RE_HOOK(0x00441850, CLobbyDialog_Destroy, decltype(&CLobbyDialog_Destroy), Original_CLobbyDialog_Destroy, CLobbyDialog_Destroy);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr int kRecordedCalls = 120;       // about as many as a destruction makes
constexpr std::size_t kTransfer = 0x3100;  // the banner download (its vbptr at +0)

std::uint32_t __fastcall StopStub(std::uint32_t self, void*, std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    const std::uint32_t values[] = {timeout, throwOnTimeout};
    return kit::Record(0xc1000000u, self, values, 2, false);
}
std::uint32_t __fastcall SetLoginStub(std::uint32_t self, void*, std::uint32_t flag, const msvc6::String* name,
                                      const msvc6::String* password, std::uint32_t last) {
    const std::uint32_t values[] = {flag & 0xff, last & 0xff};
    kit::Record(0x00412380, self, values, 2, false);
    kit::RecordText(0x00412380, self, *name);
    return kit::RecordText(0x00412380, self, *password);
}

void MakeUp(test::Rng& r, std::uint8_t* b, CLobbyDialog* dialog) {
    kit::MadeUp madeUp(r, b, (kit::kLobbyStrings - kit::kStringBuffers) / 0x40, kit::kLobbyFakes);
    madeUp.Tooltip(*dialog);
    for (ui::CTextView* const view : {&dialog->message_view, &dialog->chat_view, &dialog->private_view0,
                                      &dialog->private_view1, &dialog->private_view2, &dialog->info_view}) {
        madeUp.Members(*view);
    }
    for (ui::CListView* const list : {&dialog->server_list, &dialog->zone_list, &dialog->channel_list,
                                      &dialog->room_game_list, &dialog->player_list, &dialog->game_list}) {
        madeUp.Members(*list);
    }
    madeUp.Members(dialog->group_list);
    for (auto& button : dialog->zone_buttons) {
        madeUp.Members(button);
    }
    for (ui::CTextButton* const button :
         {&dialog->exit_button, &dialog->create_group_button, &dialog->room_message_button, &dialog->help_button,
          &dialog->whisper_button, &dialog->ignore_button, &dialog->game_message_button, &dialog->next_button,
          &dialog->previous_button, &dialog->last_button}) {
        madeUp.Members(*button);
    }
    for (CButton* const button :
         {static_cast<CButton*>(&dialog->chat_send_button), static_cast<CButton*>(&dialog->hidden_button),
          static_cast<CButton*>(&dialog->private_chat_button), static_cast<CButton*>(&dialog->private_button),
          static_cast<CButton*>(&dialog->none_button), static_cast<CButton*>(&dialog->all_button)}) {
        madeUp.Members(*button);
    }
    for (auto& button : dialog->filter_buttons) {
        madeUp.Members(button);
    }
    madeUp.Members(dialog->chat_edit);
    for (int k = 0; k < 3; ++k) {
        madeUp.Members(dialog->private_edits[k]);
        madeUp.Members(dialog->private_send_buttons[k]);
        madeUp.Members(dialog->private_close_buttons[k]);
    }
    for (ui::CStaticText* const label : {&dialog->zones_caption, &dialog->channels_caption, &dialog->channel_caption2,
                                         &dialog->title, &dialog->info_caption}) {
        madeUp.Members(*label);
    }
    madeUp.Text(dialog->group_name);
    madeUp.Text(dialog->banner_image.name);
    dialog->leaving = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
    dialog->download = nullptr;
    if (r.Chance(2, 3)) {
        static std::uint32_t stopVtable[1];
        stopVtable[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&StopStub));
        dialog->download = reinterpret_cast<menus::CFTPThread*>(b + kTransfer);
        kit::Link(b, kTransfer, kit::kVbTables);
        kit::Put(b, kit::kVbTables + 4, 0x20);
        kit::Put(b, kTransfer + 0x20, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stopVtable)));
        kit::FakeObject(b, kTransfer + 0x24);
    }
}

using Fn = decltype(&CLobbyDialog_Destroy);

void Compare(test::Context& ctx, Fn ours, int cases) {
    const kit::LobbyStubs lobbyStubs;
    kit::Stubs stubs;
    stubs.This<0x00423ab0, 4>()    // CListView::AddColumn
        .This<0x00423d30, 5>()     // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()     // CListView::SetColumnTooltip
        .This<0x004240f0, 2>()     // CListView::AddLine
        .This<0x004245c0, 3>()     // CListView::SetCellText
        .This<0x00424f10, 2>()     // CListView::GetCellStaticText (passed on to SetFormat, a stub)
        .This<0x005ebfb0, 0>()     // Lobby::Init_5ebfb0
        .This<0x00413b60, 0>()     // GameConfig::LobbyValue68
        .This<0x00413b80, 2>()     // GameConfig::GetLobbyPair148
        .This<0x00457030, 1>()     // CLobbyManager::SetOptionMask
        .This<0x004489d0, 0>()     // CLobbyDialog::LoadBanner
        .This<0x0044d4e0, 1>()     // the lists' resize
        .This<0x0044d0d0, 1>()
        .This<0x0044d9e0, 1>()     // (their destructors run: the original's unwinding doesn't call the functions)
        .This<0x00417090, 2>()     // CScreenGroup::ShowChild
        .This<0x00467890, 0>()     // CMenuSharedData::DisconnectFromLobby
        .This<0x004653d0, 0>();    // Menu_FtpCloseHandle
    const test::ScopedJump login(0x00412380, reinterpret_cast<const void*>(&SetLoginStub));
    const auto with = [](Fn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            kit::g_dialogRun.calls = 0;  // (the constructor's)
            kit::g_dialogRun.salt = r.Next32();
            if (r.Chance(1, 2)) {  // a callee throws: the members left are still destroyed
                kit::g_dialogRun.throwAt = static_cast<int>(r.Below(kRecordedCalls));
            }
            return kit::CatchingDialog([&] {
                fn(ui::ElementPlace(reinterpret_cast<CLobbyDialog*>(base + kit::kLobbyThis)), nullptr);
            });
        };
    };
    kit::CompareLobbyDialog(
        ctx, "~CLobbyDialog", cases,
        [](test::Rng& r, std::uint8_t* b) {
            auto* const dialog = reinterpret_cast<CLobbyDialog*>(b + kit::kLobbyThis);
            dialog->Construct(nullptr, nullptr, reinterpret_cast<MenuSharedData*>(b + kit::kLobbyShared), 1);
            MakeUp(r, b, dialog);
        },
        with(Original_CLobbyDialog_Destroy), with(ours), &kit::DialogEffect);
}

// Wrong: the login cleared also when not logged on.
void __fastcall WrongDestroy(ui::ElementThis<CLobbyDialog>* self, void* edx) {
    ui::ObjectFromElement<CLobbyDialog>(self)->leaving = 1;
    CLobbyDialog_Destroy(self, edx);
}

// Wrong: one control's text not freed.
void __fastcall WrongDestroy2(ui::ElementThis<CLobbyDialog>* self, void* edx) {
    msvc6::detail::Clear(&ui::ObjectFromElement<CLobbyDialog>(self)->help_button.text);
    CLobbyDialog_Destroy(self, edx);
}

}  // namespace

S3RE_TEST(CLobbyDialogDestroy_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CLobbyDialog_Destroy, 300);
    S3RE_EXPECT(kit::g_dialogsThrown > 60);
}

S3RE_TEST(CLobbyDialogDestroy_ComparisonDetectsWrongImplementation) {
    for (const Fn wrong : {&WrongDestroy, &WrongDestroy2}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, wrong, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
