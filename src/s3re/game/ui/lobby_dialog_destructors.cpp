// Destructors of the lobby screens (lobbydialogs-r15): the dialogs of
// Dirk\LobbyDialogs.cpp and the lobby manager (Dirk\LobbyManager.cpp).
// Like the controls' destructors (ui_control_destructors.cpp) they are the
// compiler's chains of member destructors; "this" of a dialog's is the
// address the virtual base's thunk passes (the members lie below it), and
// each ends with the CGroupControl part (~CScreenGroup 0x416da0 on that
// part's "this", 0x80 for a part at address 0xb8; then ~CControl 0x4180a0
// on this - 0x7c), whose EAX they return.
//
// The dialogs are real C++ classes: the compiler destroys their members and
// bases. The members (offsets relative to "this"; "element" is the
// CScreenElement part):
//   text button   ~string 0x401b60(element - 0x18), ~CButton 0x41a900(element
//                 - 0x24), ~CScreenElement 0x4156b0(element)
//   static text   its text (element + 0x28): erase 0x407b10(0, npos), tidy
//                 0x402170(1); then ~CScreenElement
//   edit control  0x4286d0(element - 0x24, 1), ~CControl 0x4180a0(element -
//                 0x34), ~CScreenElement
//
// 0x0044ec50 CCreatePlayerDialog: buttons -0x40, -0xd4; texts -0x18c, -0x1d0,
//   -0x214; edits -0x234, -0x2c4, -0x354; the CGroupControl part at -0x3d4.
// 0x0044efc0 CCreateGroupDialog: buttons -0x54, -0xe8, -0x17c; texts -0x234,
//   -0x278, -0x2bc; edits -0x2dc, -0x36c, -0x3fc; the part at -0x47c.
// 0x0044f340 CLogonDialog: buttons -0x88, -0x11c, -0x1b0, -0x244; edits
//   -0x2d8, -0x368; text -0x41c; texts -0x460, -0x4a4 (their text through
//   ~string 0x401b60); strings -0x4b4, -0x4c4 (erase, tidy); the part at
//   -0x4dc.
// 0x0044f780 CLogonStatusDialog: a button at -0x58 whose string is erased
//   and tidied (instead of ~string); text -0x110; the string at -0x120 (an
//   inlined ~string: split 0x4020a0, erase by memmove 0x61e860 / grow
//   0x401f80 / eos 0x401f60, tidy 0x402170); the string at -0x130 (erase
//   0x407b10, inlined tidy); the WCVectorBase<String> at -0x150 (vtable
//   0x655a24, destructor 0x414770); the part at -0x16c.
// 0x0043d090 CDownloadDialog: restores its vtables (-0x10c, -0xd4, the
//   virtual base through the vbptr at -0x108 and its vtordisp), calls slot
//   0 (5000, 1) of the object at -0x40 (on its virtual base: object + the
//   vbtable's displacement), deletes the objects at -0x38 (vbptr at +4),
//   -0x3c (plain) and -0x40 (vbptr at +0) through slot 0 (1) when set, then
//   the part at -0x54.
// 0x00450c10 Menus::priv::CLobbyManager::~CLobbyManager (plain this): vtable
//   0x657194, +4 = 0; the skip lists +0xe90 (with the String vector at +0x7c,
//   0x40a280; 0x457cb0) and +0xe04 (with the string at +0x7c; 0x457bb0); the
//   vectors +0xde4 (0x458590), +0xdc4 (0x44dd10); the string +0xdb4; the
//   CGroups (~CGroup 0x5dac50) and group vectors (0x458770) from +0xc98 down
//   to +0x20; the string at +0x10 (erase, inlined tidy). EAX undefined.

#include "game/net/lobby_client_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/dialog_destruction.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

// The functions called here.
namespace s3re::game {
std::uint32_t __fastcall WCUIntVector_Destroy(watcom::VectorBase* self, void*);  // 0x458590
}  // namespace s3re::game
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall StringVectorDestructor_40a280(s3re::watcom::VectorBase* self, void*);  // 0x40a280
std::uint32_t __fastcall StringVectorDestructor_414770(s3re::watcom::VectorBase* self, void*);  // 0x414770
std::uint32_t __fastcall ElementVectorDestructor_44dd10(s3re::watcom::VectorBase* self, void*);  // 0x44dd10
std::uint32_t __fastcall SkipListDestructor_457bb0(s3re::watcom::SkipNonTempBase* self, void*);  // 0x457bb0
std::uint32_t __fastcall SkipListDestructor_457cb0(s3re::watcom::SkipNonTempBase* self, void*);  // 0x457cb0
std::uint32_t __fastcall ElementVectorDestructor_458770(s3re::watcom::VectorBase* self, void*);  // 0x458770
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {


namespace callee {
S3RE_CODE_CONSTANT std::uint32_t kStringVectorDestroy = S3RE_CODE(0x00414770, StringVectorDestructor_414770);  // WCVectorBase<String> part
S3RE_CODE_CONSTANT std::uint32_t kStringVectorDestroy2 = S3RE_CODE(0x0040a280, StringVectorDestructor_40a280);  // WCValOrderedVector<String>
S3RE_CODE_CONSTANT std::uint32_t kSkipListDestroyVector = S3RE_CODE(0x00457cb0, SkipListDestructor_457cb0);  // WCValSkipListDict<uint, vector>
S3RE_CODE_CONSTANT std::uint32_t kSkipListDestroyString = S3RE_CODE(0x00457bb0, SkipListDestructor_457bb0);  // WCValSkipListDict<uint, String>
S3RE_CODE_CONSTANT std::uint32_t kUIntVectorDestroy = S3RE_CODE(0x00458590, WCUIntVector_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kChatVectorDestroy = S3RE_CODE(0x0044dd10, ElementVectorDestructor_44dd10);
S3RE_CODE_CONSTANT std::uint32_t kGroupVectorDestroy = S3RE_CODE(0x00458770, ElementVectorDestructor_458770);
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);        // LobbyClient::CGroup::~CGroup
}  // namespace callee

constexpr std::uint8_t kFrozen = 0xff;
constexpr std::uint32_t kStopTimeout = 5000;

// The inlined _Tidy(true): drops the buffer's reference (frees it when
// unshared or frozen), then clears the fields.
void InlineTidy(msvc6::String& s) {
    if (s.ptr != nullptr) {
        auto* const count = &s.ReferenceCount();
        if (*count == 0 || *count == kFrozen) {
            using DeleteFn = void(__cdecl*)(void*);
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    s.ptr = nullptr;
    s.len = 0;
    s.res = 0;
}

void DestroyGroups(std::initializer_list<lobby::Group*> groups) {
    for (lobby::Group* const group : groups) {
        group->Destroy();
    }
}

}  // namespace

extern "C" void __fastcall CCreatePlayerDialog_DestroyPart(ui::ElementThis<CCreatePlayerDialog>* self) noexcept(false);

// Purpose: Destructor of the lobby's "create player" dialog.
void __fastcall CCreatePlayerDialog_Destroy(ui::ElementThis<CCreatePlayerDialog>* self, void*) {
    CCreatePlayerDialog_DestroyPart(self);
}

extern "C" void __fastcall CCreateGroupDialog_DestroyPart(ui::ElementThis<CCreateGroupDialog>* self) noexcept(false);

// Purpose: Destructor of the lobby's "create group" (new game room) dialog.
void __fastcall CCreateGroupDialog_Destroy(ui::ElementThis<CCreateGroupDialog>* self, void*) {
    CCreateGroupDialog_DestroyPart(self);
}

extern "C" void __fastcall CLogonDialog_DestroyPart(ui::ElementThis<CLogonDialog>* self) noexcept(false);

// Purpose: Destructor of the lobby logon dialog.
void __fastcall CLogonDialog_Destroy(ui::ElementThis<CLogonDialog>* self, void*) {
    CLogonDialog_DestroyPart(self);
}

extern "C" void __fastcall CLogonStatusDialog_DestroyPart(ui::ElementThis<CLogonStatusDialog>* self) noexcept(false);

// Purpose: Destructor of the lobby's "connecting..." status dialog.
void __fastcall CLogonStatusDialog_Destroy(ui::ElementThis<CLogonStatusDialog>* self, void*) {
    CLogonStatusDialog_DestroyPart(self);
}

extern "C" void __fastcall CDownloadDialog_DestroyPart(ui::ElementThis<CDownloadDialog>* self) noexcept(false);

// Purpose: Destructor of the lobby's download dialog: stops the transfer
// (waits up to 5 s) and deletes the objects it owns.
void __fastcall CDownloadDialog_Destroy(ui::ElementThis<CDownloadDialog>* self, void*) {
    CDownloadDialog_DestroyPart(self);
}

// Purpose: Destructor of the lobby manager (the lobby screens' state:
// groups, chat messages, lists).
void __fastcall CLobbyManager_Destroy(CLobbyManager* manager, void*) {
    manager->CLobbyManager::~CLobbyManager();
}

}  // namespace s3re::game::ui

namespace s3re::game {
using namespace ui;  // (the helpers above)

CCreatePlayerDialog::~CCreatePlayerDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CCreatePlayerDialog_DestroyPart@4");
}

CCreateGroupDialog::~CCreateGroupDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CCreateGroupDialog_DestroyPart@4");
}

CLogonDialog::~CLogonDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CLogonDialog_DestroyPart@4");
}

ServerNames::~ServerNames() noexcept(false) {
    vtable = vtables::kWCVectorBase_String;
    S3RE_CALL(callee::kStringVectorDestroy, watcom::StringVectorDestructor_414770)(
        static_cast<s3re::watcom::VectorBase*>(this), nullptr);
}

CLogonStatusDialog::~CLogonStatusDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CLogonStatusDialog_DestroyPart@4");
}

CDownloadDialog::~CDownloadDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CDownloadDialog_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCDownloadDialog_ScreenGroup);
    S3RE_ORIGINAL_VTABLE(this, kCDownloadDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCDownloadDialog_ScreenElement);
    thread->Stop(kStopTimeout, 1);
    delete button;
    delete text;
    if (thread != nullptr) {
        thread->Delete();
    }
}

CLobbyManager::~CLobbyManager() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyManager);
    client = nullptr;
    text_lists.vtable = vtables::kWCValSkipListDict_UIntStringVector;
    text_lists.last.value.vtable = vtables::kWCValOrderedVector_String;
    S3RE_CALL(callee::kStringVectorDestroy2, watcom::StringVectorDestructor_40a280)(&text_lists.last.value,
                                                                                    nullptr);
    S3RE_CALL(callee::kSkipListDestroyVector, watcom::SkipListDestructor_457cb0)(&text_lists, nullptr);
    texts.vtable = vtables::kWCValSkipListDict_UIntString;
    EraseString(texts.lookup_value);
    S3RE_CALL(callee::kSkipListDestroyString, watcom::SkipListDestructor_457bb0)(&texts, nullptr);
    entries.vtable = vtables::kWCVectorBase_uint;
    S3RE_CALL(callee::kUIntVectorDestroy, WCUIntVector_Destroy)(static_cast<watcom::VectorBase*>(&entries), nullptr);
    chat_messages.vtable = vtables::kWCVectorBase_CChatMessage;
    S3RE_CALL(callee::kChatVectorDestroy, watcom::ElementVectorDestructor_44dd10)(&chat_messages, nullptr);
    EraseString(last_chat_password);
    DestroyGroups({last_chat_group.get(), saved_group_b7c.get(), group_a5c.get(),
                   group940.get(), group824.get()});
    game_groups.vtable = vtables::kWCVectorBase_CGroup;
    S3RE_CALL(callee::kGroupVectorDestroy, watcom::ElementVectorDestructor_458770)(&game_groups, nullptr);
    game_group->Destroy();
    zone_groups.vtable = vtables::kWCVectorBase_CGroup;
    S3RE_CALL(callee::kGroupVectorDestroy, watcom::ElementVectorDestructor_458770)(&zone_groups, nullptr);
    DestroyGroups({group5ac.get(), chat_group.get(), group374.get(), group258.get(),
                   group13c.get(), lobby_group.get()});
    player_name.Erase(0u, msvc6::detail::Npos());
    InlineTidy(player_name);
}

}  // namespace s3re::game

namespace s3re::game::ui {

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0044ec50, CCreatePlayerDialog_Destroy, decltype(&CCreatePlayerDialog_Destroy), Original_CCreatePlayerDialog_Destroy,
          CCreatePlayerDialog_Destroy);
S3RE_HOOK(0x0044efc0, CCreateGroupDialog_Destroy, decltype(&CCreateGroupDialog_Destroy), Original_CCreateGroupDialog_Destroy,
          CCreateGroupDialog_Destroy);
S3RE_HOOK(0x0044f340, CLogonDialog_Destroy, decltype(&CLogonDialog_Destroy), Original_CLogonDialog_Destroy, CLogonDialog_Destroy);
S3RE_HOOK(0x0044f780, CLogonStatusDialog_Destroy, decltype(&CLogonStatusDialog_Destroy), Original_CLogonStatusDialog_Destroy,
          CLogonStatusDialog_Destroy);
S3RE_HOOK(0x0043d090, CDownloadDialog_Destroy, decltype(&CDownloadDialog_Destroy), Original_CDownloadDialog_Destroy, CDownloadDialog_Destroy);
S3RE_HOOK(0x00450c10, CLobbyManager_Destroy,decltype(&CLobbyManager_Destroy), Original_CLobbyManager_Destroy, CLobbyManager_Destroy);

#if S3RE_WITH_TESTS
// ---- tests
//
// The dialogs whole, their members with made-up texts and tooltips
// (built_dialog_test_kit.h). The lobby manager with the member test kit
// (member_test_kit.h): every callee is a recording stub; the inlined _Tidy
// reads the count byte before the buffer (its pointer is 0 or points into
// the test buffer).

namespace {

namespace kit = game::ui::kit;

constexpr std::size_t kManagerThis = 0x100;

// A string's pointer: 0 or into the buffer (count byte before it random,
// often 0 or 0xff).
void InlineString(test::Rng& rng, std::uint8_t* b, std::size_t offset, std::size_t text) {
    if (rng.Below(4) == 0) {
        kit::Put(b, offset + offsetof(msvc6::String, ptr), 0);
        return;
    }
    kit::Link(b, offset + offsetof(msvc6::String, ptr), text);
    const std::uint8_t counts[] = {0, 1, 2, 0xfe, 0xff, static_cast<std::uint8_t>(rng.Below(256))};
    b[text - 1] = counts[rng.Below(6)];
}

void ManagerSetup(test::Rng& rng, std::uint8_t* b) { InlineString(rng, b, kManagerThis + offsetof(CLobbyManager, player_name), 0x40); }

template <typename Dialog>
using Destroy = void(__fastcall*)(ui::ElementThis<Dialog>*, void*);

struct Members {
    Destroy<CCreatePlayerDialog> createPlayer = &CCreatePlayerDialog_Destroy;
    Destroy<CCreateGroupDialog> createGroup = &CCreateGroupDialog_Destroy;
    Destroy<CLogonDialog> logon = &CLogonDialog_Destroy;
    Destroy<CLogonStatusDialog> logonStatus = &CLogonStatusDialog_Destroy;
    Destroy<CDownloadDialog> download = &CDownloadDialog_Destroy;
    void(__fastcall* manager)(CLobbyManager*, void*) = &CLobbyManager_Destroy;
};

void CompareCreateDialogs(test::Context& ctx, const Members& ours, int cases) {
    kit::CompareDialogDestructors<CCreatePlayerDialog>(
        ctx, "~CCreatePlayerDialog", cases, Original_CCreatePlayerDialog_Destroy, ours.createPlayer,
        [](test::Rng&, CCreatePlayerDialog* dialog) { dialog->Construct(nullptr, nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CCreatePlayerDialog* dialog) {
            for (CEditControl* const edit : {&dialog->name_edit, &dialog->password_edit, &dialog->repeat_edit}) {
                madeUp.Members(*edit);
            }
            for (CStaticText* const caption :
                 {&dialog->name_caption, &dialog->password_caption, &dialog->repeat_caption}) {
                madeUp.Members(*caption);
            }
            madeUp.Members(dialog->ok_button);
            madeUp.Members(dialog->cancel_button);
        });
    kit::CompareDialogDestructors<CCreateGroupDialog>(
        ctx, "~CCreateGroupDialog", cases, Original_CCreateGroupDialog_Destroy, ours.createGroup,
        [](test::Rng&, CCreateGroupDialog* dialog) { dialog->Construct(nullptr, nullptr, 1); },
        [](kit::MadeUp& madeUp, test::Rng&, CCreateGroupDialog* dialog) {
            for (CEditControl* const edit : {&dialog->name_edit, &dialog->description_edit, &dialog->password_edit}) {
                madeUp.Members(*edit);
            }
            for (CStaticText* const caption :
                 {&dialog->name_caption, &dialog->description_caption, &dialog->password_caption}) {
                madeUp.Members(*caption);
            }
            for (CTextButton* const button : {&dialog->ok_button, &dialog->cancel_button, &dialog->third_button}) {
                madeUp.Members(*button);
            }
        });
}

// What the constructor of the log-on dialog calls besides its controls'.
const msvc6::String* __fastcall NoNameStub(void*, void*) {
    static constexpr msvc6::String kNone{};
    return &kNone;
}
msvc6::String* __fastcall NoSerialStub(void*, void*, msvc6::String* result) {
    *result = msvc6::String{};
    return result;
}

void CompareLogonDialog(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00412270, 0>()  // GameConfig::Byte24
        .This<0x004399d0, 1>()   // Lobby_ForgetLogin
        .This<0x00416f10, 1>();  // CScreenGroup::AddChild
    const test::ScopedJump name(0x00412120, reinterpret_cast<const void*>(&NoNameStub));      // GameConfig::String14
    const test::ScopedJump serial(0x00439540, reinterpret_cast<const void*>(&NoSerialStub));  // Lobby_AskSerial
    kit::CompareDialogDestructors<CLogonDialog>(
        ctx, "~CLogonDialog", cases, Original_CLogonDialog_Destroy, ours.logon,
        [](test::Rng&, CLogonDialog* dialog) {
            dialog->Construct(nullptr, nullptr, nullptr, 0, 0, nullptr, nullptr, 0, 1);
        },
        [](kit::MadeUp& madeUp, test::Rng&, CLogonDialog* dialog) {
            madeUp.Text(dialog->name);
            madeUp.Text(dialog->password);
            for (CStaticText* const text : {&dialog->title, &dialog->name_caption, &dialog->password_caption}) {
                madeUp.Members(*text);
            }
            madeUp.Members(dialog->name_edit);
            madeUp.Members(dialog->password_edit);
            for (CTextButton* const button :
                 {&dialog->log_on_button, &dialog->button370, &dialog->cancel_button, &dialog->remember_box}) {
                madeUp.Members(*button);
            }
        });
}

void* __fastcall LockStub(void* self, void*, void*) { return self; }
void __fastcall UnlockStub(void*, void*) {}

constexpr std::size_t kSharedData = 0x1500;  // behind the tooltips made up for the log-on status dialog
constexpr std::size_t kNames = 0x3000;       // behind the dialog
constexpr std::size_t kTransfer = 0x3100;    // the download thread
constexpr std::size_t kButton = 0x3200;
constexpr std::size_t kText = 0x3300;

void CompareLogonStatusDialog(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x004672d0, 0>()    // CMenuSharedData::GetLock
        .This<0x004676e0, 0>()     // CMenuSharedData::ConnectToLobby
        .This<0x0059f200, 0>()     // the containers' error hook
        .This<0x00416f10, 1>();    // CScreenGroup::AddChild
    const test::ScopedJump lock(0x0060da00, reinterpret_cast<const void*>(&LockStub));
    const test::ScopedJump unlock(0x0060da20, reinterpret_cast<const void*>(&UnlockStub));
    kit::CompareDialogDestructors<CLogonStatusDialog>(
        ctx, "~CLogonStatusDialog", cases, Original_CLogonStatusDialog_Destroy, ours.logonStatus,
        [](test::Rng&, CLogonStatusDialog* dialog) {
            static constexpr msvc6::String kNone{};
            auto* const shared = reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uint8_t*>(dialog) - kit::kThis +
                                                                   kSharedData);
            shared->player_name = msvc6::String{};
            dialog->Construct(nullptr, nullptr, shared, &kNone, &kNone, 0, 0, 1);
        },
        [](kit::MadeUp& madeUp, test::Rng& rng, CLogonStatusDialog* dialog) {
            madeUp.Text(dialog->name);
            madeUp.Text(dialog->password);
            madeUp.Members(dialog->status_text);
            madeUp.Members(dialog->cancel_button);
            // The servers: none, or up to three names.
            auto* const names = reinterpret_cast<msvc6::String*>(reinterpret_cast<std::uint8_t*>(dialog) - kit::kThis +
                                                                 kNames);
            for (int k = 0; k < 3; ++k) {
                madeUp.Text(names[k]);
            }
            dialog->servers.data = rng.Chance(1, 4) ? nullptr : names;
            dialog->servers.filled = static_cast<std::int32_t>(rng.Below(4));
        });
}

std::uint32_t __fastcall StopStub(std::uint32_t self, void*, std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    const std::uint32_t values[] = {timeout, throwOnTimeout};
    return kit::Record(0xc1000000u, self, values, 2, false);
}

void CompareDownloadDialog(test::Context& ctx, const Members& ours, int cases) {
    // (Built without its constructor's last part, which starts the thread.)
    kit::CompareDialogDestructors<CDownloadDialog>(
        ctx, "~CDownloadDialog", cases, Original_CDownloadDialog_Destroy, ours.download,
        [](test::Rng&, CDownloadDialog* dialog) {
            ui::build::StartMostDerived(dialog, vbtables::kCDownloadDialog, vbtables::kCDownloadDialog_group);
            dialog->ui::CDialog::Construct(RECT{200, 160, 600, 360}, 0, 0);
        },
        [](kit::MadeUp&, test::Rng& rng, CDownloadDialog* dialog) {
            static std::uint32_t stopVtable[1];
            stopVtable[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&StopStub));
            auto* const buffer = reinterpret_cast<std::uint8_t*>(dialog) - kit::kThis;
            // The transfer (vbptr at +0): its waitable, then its CThread part.
            dialog->thread = reinterpret_cast<menus::CFTPThread*>(buffer + kTransfer);
            kit::Link(buffer, kTransfer, kit::kVbTables);
            kit::Put(buffer, kit::kVbTables + 4, 0x20);
            kit::Put(buffer, kTransfer + 0x20, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stopVtable)));
            kit::FakeObject(buffer, kTransfer + 0x24);
            // The button (vbptr at +4, its element's vtable) and the text, or none.
            dialog->button = rng.Chance(1, 3) ? nullptr : reinterpret_cast<CTextButton*>(buffer + kButton);
            kit::VbPtr(buffer, kButton + 4, 0x30, 1);
            dialog->text = rng.Chance(1, 3) ? nullptr : reinterpret_cast<CStaticText*>(buffer + kText);
            kit::FakeObject(buffer, kText);
        });
}

void CompareManager(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00407b10, 2>()   // std::string::erase
        .This<0x00402170, 1>()    // std::string::_Tidy
        .Cdecl<0x0061e4ef, 1>()   // operator delete
        .This<callee::kStringVectorDestroy2, 0>()
        .This<callee::kSkipListDestroyVector, 0>()
        .This<callee::kSkipListDestroyString, 0>()
        .This<callee::kUIntVectorDestroy, 0>()
        .This<callee::kChatVectorDestroy, 0>()
        .This<callee::kGroupVectorDestroy, 0>()
        .This<callee::kGroupDestroy, 0>();
    const auto with = [](void(__fastcall* fn)(CLobbyManager*, void*)) {
        return [fn](std::uintptr_t base, test::Rng&) {
            fn(reinterpret_cast<s3re::game::CLobbyManager*>(base + kManagerThis), nullptr);
            return 0u;  // EAX undefined
        };
    };
    kit::Compare(ctx, "~CLobbyManager", cases, ManagerSetup, with(Original_CLobbyManager_Destroy), with(ours.manager));
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    CompareCreateDialogs(ctx, ours, cases);
    CompareLogonDialog(ctx, ours, cases);
    CompareLogonStatusDialog(ctx, ours, cases);
    CompareDownloadDialog(ctx, ours, cases);
    CompareManager(ctx, ours, cases);
}

// Wrong implementations: a member destroyed twice, one not destroyed, ...
void __fastcall WrongCreatePlayer(ui::ElementThis<CCreatePlayerDialog>* self, void* edx) {
    ObjectFromElement<CCreatePlayerDialog>(self)->name_caption.text.Tidy(1);
    CCreatePlayerDialog_Destroy(self, edx);
}
void __fastcall WrongLogonStatus(ui::ElementThis<CLogonStatusDialog>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement<CLogonStatusDialog>(self)->name);  // its buffer kept
    CLogonStatusDialog_Destroy(self, edx);
}
void __fastcall WrongDownload(ui::ElementThis<CDownloadDialog>* self, void* edx) {
    ObjectFromElement<CDownloadDialog>(self)->text = nullptr;  // not deleted
    CDownloadDialog_Destroy(self, edx);
}
void __fastcall WrongManager(CLobbyManager* self, void* edx) {
    CLobbyManager_Destroy(self, edx);
    self->player_name.res = 1;  // a field left
}

}  // namespace

S3RE_TEST(LobbyDialogDestructors_MatchOriginal) {
    CompareAll(ctx, Members{}, 300);
}

S3RE_TEST(LobbyDialogDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.createPlayer = &WrongCreatePlayer; break;
        case 1: wrong.logonStatus = &WrongLogonStatus; break;
        case 2: wrong.download = &WrongDownload; break;
        default: wrong.manager = &WrongManager; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 60);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
