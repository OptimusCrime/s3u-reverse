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
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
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
    for (auto* const groups : {&dialog->zones, &dialog->channels, &dialog->games, &dialog->groups}) {
        S3RE_CALL(0x0044d4e0, watcom::LobbyGroupVector_BareResize)(groups->Plain(), nullptr, 0);
        groups->length = 0;
    }
    S3RE_CALL(0x0044d0d0, watcom::LobbyPlayerVector_BareResize)(dialog->players.Plain(), nullptr, 0);
    dialog->players.length = 0;
    S3RE_CALL(0x0044d9e0, watcom::LobbyPrivateChatVector_BareResize)(dialog->private_chats.Plain(), nullptr, 0);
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

BannerImage::~BannerImage() noexcept(false) { name.Destroy(); }

CLobbyDialog::~CLobbyDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CLobbyDialog_DestroyPart, 4);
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

S3RE_DESTROY_PART(ui::ElementThis<CLobbyDialog>, CLobbyDialog_DestroyPart);

// Purpose: Destroys the lobby's main screen: empties the lobby lists, hides
// its sub-dialogs, logs off the lobby (clearing the stored login) when
// logged on, closes a running transfer, then destroys its controls.
void __fastcall CLobbyDialog_Destroy(ui::ElementThis<CLobbyDialog>* self, void*) {
    CLobbyDialog_DestroyPart(self);
}
S3RE_HOOK(0x00441850, CLobbyDialog_Destroy, decltype(&CLobbyDialog_Destroy), Original_CLobbyDialog_Destroy, CLobbyDialog_Destroy);

}  // namespace s3re::game
