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
// Known difference (as elsewhere): no exception frames (but for ~CLock of
// step 4's lock, EH state 83); a throwing member destructor doesn't run the
// rest (the original's unwind would).

#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/dialog_destruction.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_44e240(VectorBase* self, void*);
// watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_44d290(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44d690(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44db90(VectorBase* self, void*);
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(VectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_lobby.cpp
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_small.cpp
void __fastcall Menu_FtpCloseHandle(s3re::game::menus::CFTPThread* self, void*);
// ui/controls.cpp
// ui/screen_element.cpp
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void*);
// ui/ui_group_members.cpp

using namespace ui;

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

S3RE_CODE_CONSTANT std::uintptr_t kScreenGroupDestroy = S3RE_CODE(0x00416da0, CScreenGroup_Destroy);   // CScreenGroup::~CScreenGroup
constexpr std::uintptr_t kControlDestroy = 0x004180a0;       // CControl::~CControl
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;        // CButton::~CButton
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00423870, CListView_Destroy);      // CListView::~CListView
S3RE_CODE_CONSTANT std::uintptr_t kListBoxDestroy = S3RE_CODE(0x00421fc0, CListBox_Destroy);       // CListBox::~CListBox
S3RE_CODE_CONSTANT std::uintptr_t kEditControlDestroy = S3RE_CODE(0x00421f50, CEditControl_Destroy);   // CEditControl::~CEditControl
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x0042ab70, CTextButton_Destroy);    // CTextButton::~CTextButton
S3RE_CODE_CONSTANT std::uintptr_t kTextViewDestroy = S3RE_CODE(0x0042a380, CTextView_Destroy);      // CTextView::~CTextView
S3RE_CODE_CONSTANT std::uintptr_t kStaticSurfaceDestroy = S3RE_CODE(0x0041dea0, CStaticSurface_Destroy);  // CStaticSurface::~CStaticSurface
constexpr std::uintptr_t kStringTidy = 0x00402170;           // std::string::_Tidy
constexpr std::uintptr_t kStringErase = 0x00407b10;          // std::string::erase
constexpr std::uintptr_t kStringDestroy = 0x00401b60;        // std::string::~string
constexpr std::uintptr_t kStringFromText = 0x00407a50;       // std::string::string(const char*, al)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;     // std::string::string(s, pos, n, al)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;   // std::string::assign(s, pos, n)
constexpr std::uintptr_t kGroupResize = 0x0044d4e0;          // WCValVector<CGroup>::bare_resize
constexpr std::uintptr_t kPlayerResize = 0x0044d0d0;         // WCValVector<CPlayer>::bare_resize
constexpr std::uintptr_t kChatResize = 0x0044d9e0;           // WCValVector<CPrivateChat>::bare_resize
constexpr std::uintptr_t kStatusVectorDestroy = 0x0044e240;  // WCBareVectorBase<CStatusMessage>::~
constexpr std::uintptr_t kChatVectorDestroy = 0x0044db90;    // WCBareVectorBase<CPrivateChat>::~
constexpr std::uintptr_t kPlayerVectorDestroy = 0x0044d290;  // WCBareVectorBase<CPlayer>::~
constexpr std::uintptr_t kGroupVectorDestroy = 0x0044d690;   // WCBareVectorBase<CGroup>::~
constexpr std::uintptr_t kShowChild = 0x00417090;            // CScreenGroup::ShowChild(show, child)
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock
constexpr std::uintptr_t kDisconnectFromLobby = 0x00467890;  // CMenuSharedData::DisconnectFromLobby
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380;        // GameConfig::SetLobbyLogin
constexpr std::uintptr_t kFtpCloseHandle = 0x004653d0;       // Menu_FtpCloseHandle

constexpr std::uint32_t kStopTimeout = 5000;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The members, last to first.
void DestroyMembers(CLobbyDialog* dialog) {
    DestroyText(dialog->info_caption);
    DestroyControl(dialog->last_button);
    DestroyControl(dialog->previous_button);
    DestroyControl(dialog->next_button);
    DestroyControl(dialog->info_view);
    DestroyControl(dialog->group_list);
    dialog->private_image.CScreenElement::Destroy();
    DestroyButton(dialog->all_button);
    DestroyButton(dialog->none_button);
    for (int k = 8; k >= 0; --k) {
        DestroyButton(dialog->filter_buttons[k]);
    }
    DestroyControl(dialog->game_message_button);
    DestroyControl(dialog->game_list);
    dialog->game_image.CScreenElement::Destroy();
    for (int k = 2; k >= 0; --k) {
        DestroyButton(dialog->private_close_buttons[k]);
    }
    for (int k = 2; k >= 0; --k) {
        DestroyButton(dialog->private_send_buttons[k]);
    }
    for (int k = 2; k >= 0; --k) {
        DestroyControl(dialog->private_edits[k]);
    }
    DestroyControl(dialog->private_view2);
    DestroyControl(dialog->private_view1);
    DestroyControl(dialog->private_view0);
    DestroyControl(dialog->ignore_button);
    DestroyControl(dialog->whisper_button);
    DestroyControl(dialog->help_button);
    dialog->splitter_v.CScreenElement::Destroy();
    dialog->splitter_h.CScreenElement::Destroy();
    EraseText(dialog->title);
    DestroyButton(dialog->private_button);
    DestroyButton(dialog->private_chat_button);
    DestroyButton(dialog->hidden_button);
    DestroyControl(dialog->player_list);
    DestroyButton(dialog->chat_send_button);
    DestroyControl(dialog->chat_edit);
    DestroyControl(dialog->chat_view);
    DestroyControl(dialog->room_message_button);
    DestroyControl(dialog->room_game_list);
    dialog->chat_image.CScreenElement::Destroy();
    EraseText(dialog->channel_caption2);
    EraseText(dialog->channels_caption);
    DestroyText(dialog->zones_caption);
    DestroyControl(dialog->create_group_button);
    DestroyControl(dialog->channel_list);
    DestroyControl(dialog->zone_list);
    dialog->room_image.CScreenElement::Destroy();
    DestroyTextButton(dialog->exit_button);
    for (int k = 3; k >= 0; --k) {
        DestroyControl(dialog->zone_buttons[k]);
    }
    dialog->menu_image.CScreenElement::Destroy();
    DestroyControl(dialog->server_list);
    DestroyControl(dialog->message_view);
    dialog->banner.Destroy();
    dialog->status_image.CScreenElement::Destroy();
    DestroyControl(dialog->spare_page);
    DestroyControl(dialog->private_page);
    DestroyControl(dialog->game_page);
    DestroyControl(dialog->chat_page);
    DestroyControl(dialog->room_page);
    DestroyControl(dialog->menu_page);
    DestroyControl(dialog->status_page);
}

// Step 4's empty strings (0x441a65..0x441b51): made from "" like the
// framework's string(text) constructor chain does.
void MakeEmptyString(msvc6::String* s, std::uint8_t* allocatorA, std::uint8_t* allocatorB) {
    s->Tidy(0);
    msvc6::String fromText{};
    msvc6::String copy{};
    const std::uint32_t text = reinterpret_cast<std::uint32_t>(fromText.FromText(reinterpret_cast<const char*>(texts::kEmpty.address()), allocatorA));
    const msvc6::String* const whole =
        (&copy)
                                            ->FromSubstr(reinterpret_cast<const msvc6::String*>(text), 0, 0xffffffffu,
                                                         allocatorB);
    s
        ->AssignSubstr(whole, 0, msvc6::detail::Npos());
    copy.Tidy(1);
    fromText.Tidy(1);
}

// Step 4 (0x441a32..0x441bbb).
void ClearLobbyLogin(CLobbyDialog* dialog) {
    framework::CLock lock{};  // Win32::CLock
    lock.Lock(dialog->shared->GetLock());
    __try {
        dialog->shared->DisconnectFromLobby();
        // The allocator bytes: two uninitialized bytes of the original's frame
        // (the strings are freed again); ours 0.
        std::uint8_t allocators[2] = {};
        msvc6::String a{};
        MakeEmptyString(&a, &allocators[0], &allocators[1]);
        msvc6::String b{};
        MakeEmptyString(&b, &allocators[1], &allocators[0]);
        (reinterpret_cast<game::GameConfig*>(static_cast<std::uintptr_t>(g_config.address())))
            ->SetLobbyLogin(0, &b, &a,
                            0);
        EraseString(b);
        EraseString(a);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 83
            lock.Unlock();
        }
    }
    lock.Unlock();
}

// Step 5 (0x441bc0..0x441c04).
std::uintptr_t At(const watcom::VectorBase& vector) { return reinterpret_cast<std::uintptr_t>(&vector); }

void EmptyLists(CLobbyDialog* dialog) {
    for (lobby::GroupVector* const groups : {&dialog->zones, &dialog->channels, &dialog->games, &dialog->groups}) {
        S3RE_CALL(kGroupResize, watcom::LobbyGroupVector_BareResize)(reinterpret_cast<s3re::watcom::VectorBase*>(At(*groups)), nullptr, 0);
        groups->length = 0;
    }
    S3RE_CALL(kPlayerResize, watcom::LobbyPlayerVector_BareResize)(
        reinterpret_cast<s3re::watcom::VectorBase*>(At(dialog->players)), nullptr, 0);
    dialog->players.length = 0;
    S3RE_CALL(kChatResize, watcom::LobbyPrivateChatVector_BareResize)(
        reinterpret_cast<s3re::watcom::VectorBase*>(At(dialog->private_chats)), nullptr, 0);
    dialog->private_chats.length = 0;
}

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

void __fastcall CLobbyDialog_Destroy(ui::ElementThis<CLobbyDialog>* self, void* edx);
S3RE_HOOK(0x00441850, CLobbyDialog_Destroy, decltype(&CLobbyDialog_Destroy), Original_CLobbyDialog_Destroy, CLobbyDialog_Destroy);

// Purpose: Destroys the lobby's main screen: empties the lobby lists, hides
// its sub-dialogs, logs off the lobby (clearing the stored login) when
// logged on, closes a running transfer, then destroys its controls.
void __fastcall CLobbyDialog_Destroy(ui::ElementThis<CLobbyDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CLobbyDialog>(self);
    StoreOwnVtables(dialog, vtables::kCLobbyDialog, vtables::kCLobbyDialog_group, vtables::kCLobbyDialog_element);
    EmptyLists(dialog);
    for (auto* const page : {&dialog->status_page, &dialog->menu_page, &dialog->room_page, &dialog->chat_page,
                             &dialog->game_page, &dialog->private_page}) {
        dialog->ShowChild(0, page->Element());
    }
    if (dialog->leaving != 0) {
        ClearLobbyLogin(dialog);
    }
    CloseTransfer(dialog);

    // Step 6.
    dialog->messages.vtable = vtables::kWCOrderedVectorBase_CStatusMessage;
    S3RE_CALL(kStatusVectorDestroy, watcom::VectorDestructor_44e240)(
        reinterpret_cast<s3re::watcom::VectorBase*>(At(dialog->messages)), nullptr);
    dialog->banner_image.name.Destroy();
    EraseString(dialog->group_name);
    dialog->private_chats.vtable = vtables::kWCOrderedVectorBase_CPrivateChat;
    S3RE_CALL(kChatVectorDestroy, watcom::ElementVectorDestructor_44db90)(
        reinterpret_cast<s3re::watcom::VectorBase*>(At(dialog->private_chats)), nullptr);
    dialog->players.vtable = vtables::kWCSortedVectorBase_LobbyCPlayer;
    S3RE_CALL(kPlayerVectorDestroy, watcom::ElementVectorDestructor_44d290)(
        reinterpret_cast<s3re::watcom::VectorBase*>(At(dialog->players)), nullptr);
    for (lobby::GroupVector* const groups : {&dialog->groups, &dialog->games, &dialog->channels, &dialog->zones}) {
        groups->vtable = vtables::kWCSortedVectorBase_CGroup;
        S3RE_CALL(kGroupVectorDestroy, watcom::ElementVectorDestructor_44d690)(reinterpret_cast<s3re::watcom::VectorBase*>(At(*groups)), nullptr);
    }
    DestroyMembers(dialog);
    DestroyGroupAndControl(dialog);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (the member test kit's stubs, game/ui/member_test_kit.h, on a buffer
// of its own: the object reaches 0x60bc bytes below "this"): "this" at
// kThis in a random 0x8000-byte buffer, the vbptrs of the object and the
// six sub-dialogs pointing into it, the shared data pointer, the logged-on
// byte random, the transfer object set or 0 (vbptr at +0; its virtual base
// and the deleting element with vtables of recording stubs). Every callee
// is a recording stub. Compared: EAX, the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kBytes = 0x8000;
constexpr std::size_t kThis = 0x6200;
constexpr std::size_t kElementArea = 0x6300;  // the virtual base (object + 4 + displacement)
constexpr std::size_t kVbTables = 0x7000;     // 16 vbtables (8 bytes each)
constexpr std::size_t kSubElements = 0x7100;  // the sub-dialogs' elements (0x10 each)
constexpr std::size_t kTransferObject = 0x7200;
constexpr std::size_t kTransferTables = 0x7300;  // two vtables of one slot
constexpr std::size_t kShared = 0x7400;
constexpr std::uint32_t kStopId = 0xa5500000u;
constexpr std::uint32_t kDeleteId = 0xa5500004u;

void VbPtr(std::uint8_t* b, std::size_t at, std::int32_t displacement, std::size_t table) {
    kit::Link(b, at, kVbTables + 8 * table);
    kit::Put(b, kVbTables + 8 * table + 4, static_cast<std::uint32_t>(displacement));
}

void Setup(test::Rng& r, std::uint8_t* b) {
    // The object's vbptr: the element at kElementArea.
    const CLobbyDialog* const d = ObjectFromElement(reinterpret_cast<ui::ElementThis<CLobbyDialog>*>(kThis));
    const auto at = [](const auto& member) { return reinterpret_cast<std::size_t>(&member); };
    const auto object = reinterpret_cast<std::size_t>(d);
    VbPtr(b, object + 4, static_cast<std::int32_t>(kElementArea - object - 4), 0);
    std::size_t k = 0;
    for (const auto* page :
         {&d->status_page, &d->menu_page, &d->room_page, &d->chat_page, &d->game_page, &d->private_page}) {
        const std::size_t dialog = at(*page);
        VbPtr(b, dialog + 4, static_cast<std::int32_t>(kSubElements + 0x10 * k - dialog - 4), 1 + k);
        ++k;
    }
    kit::Link(b, at(d->shared), kShared);
    b[at(d->leaving)] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
    if (r.Chance(1, 3)) {
        kit::Put(b, at(d->download), 0);
    } else {
        kit::Link(b, at(d->download), kTransferObject);
        const std::int32_t displacement = 0x20;
        VbPtr(b, kTransferObject, displacement, 8);
        kit::Link(b, kTransferObject + displacement, kTransferTables);
        kit::Link(b, kTransferObject + 4 + displacement, kTransferTables + 8);
        kit::Put(b, kTransferTables,
                 Address(kit::ThisStubFor<kStopId>(std::make_index_sequence<2>{})));
        kit::Put(b, kTransferTables + 8,
                 Address(kit::ThisStubFor<kDeleteId>(std::make_index_sequence<1>{})));
    }
}

using Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

int Compare(test::Context& ctx, Fn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kScreenGroupDestroy, 0>()
        .This<kControlDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kElementDestroy, 0>()
        .This<kListViewDestroy, 0>()
        .This<kListBoxDestroy, 0>()
        .This<kEditControlDestroy, 0>()
        .This<kTextButtonDestroy, 0>()
        .This<kTextViewDestroy, 0>()
        .This<kStaticSurfaceDestroy, 0>()
        .This<kStringTidy, 1>()
        .This<kStringErase, 2>()
        .This<kStringDestroy, 0>()
        .ThisOut<kStringFromText, 2>()
        .ThisOut<kStringFromSubstr, 4>()
        .This<kStringAssignSubstr, 3>()
        .This<kGroupResize, 1>()
        .This<kPlayerResize, 1>()
        .This<kChatResize, 1>()
        .This<kStatusVectorDestroy, 0>()
        .This<kChatVectorDestroy, 0>()
        .This<kPlayerVectorDestroy, 0>()
        .This<kGroupVectorDestroy, 0>()
        .This<kShowChild, 2>()
        .This<kGetLock, 0>()
        .This<kDisconnectFromLobby, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kSetLobbyLogin, 4>()
        .This<kFtpCloseHandle, 0>();
    static std::uint8_t buffer[kBytes];
    static std::uint8_t afterOriginal[kBytes];
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        auto prepare = [&] {
            test::Rng fill(seed);
            fill.Fill(buffer, kBytes);
            Setup(fill, buffer);
        };
        prepare();
        const kit::Run a = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) {
            return Original_CLobbyDialog_Destroy(reinterpret_cast<ui::ElementThis<CLobbyDialog>*>(base + kThis), nullptr);
        });
        std::memcpy(afterOriginal, buffer, kBytes);
        prepare();
        const kit::Run b = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) { return ours(base + kThis, nullptr); });
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls.size(), b.calls.size()) ||
            !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  ~CLobbyDialog case %d", i);
            break;
        }
    }
    return ctx.failures() - before;
}

// Wrong: the login cleared also when not logged on.
std::uint32_t __fastcall WrongDestroy(ui::ElementThis<CLobbyDialog>* self, void* edx) {
    ObjectFromElement<CLobbyDialog>(self)->leaving = 1;
    CLobbyDialog_Destroy(self, edx);
    return 0;
}

// Wrong: one control destroyed twice.
std::uint32_t __fastcall WrongDestroy2(ui::ElementThis<CLobbyDialog>* self, void* edx) {
    DestroyButton(ObjectFromElement<CLobbyDialog>(self)->private_button);
    CLobbyDialog_Destroy(self, edx);
    return 0;
}

}  // namespace

S3RE_TEST(CLobbyDialogDestroy_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, test::AnyFunction(&CLobbyDialog_Destroy), 300), 0);
}

S3RE_TEST(CLobbyDialogDestroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(&WrongDestroy), 50) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, test::AnyFunction(&WrongDestroy2), 50) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
