// Destructors of the lobby screens (lobbydialogs-r15): the dialogs of
// Dirk\LobbyDialogs.cpp and the lobby manager (Dirk\LobbyManager.cpp).
// Like the controls' destructors (ui_control_destructors.cpp) they are the
// compiler's chains of member destructors; "this" of a dialog's is the
// address the virtual base's thunk passes (the members lie below it), and
// each ends with the CGroupControl part (~CScreenGroup 0x416da0 on that
// part's "this", 0x80 for a part at address 0xb8; then ~CControl 0x4180a0
// on this - 0x7c), whose EAX they return.
//
// The members (offsets relative to "this"; "element" is the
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
#include "game/ui/dialog_destruction.h"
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
S3RE_CODE_CONSTANT std::uint32_t kScreenGroupDestroy = S3RE_CODE(0x00416da0, CScreenGroup_Destroy);  // CScreenGroup::~CScreenGroup
S3RE_CODE_CONSTANT std::uint32_t kControlDestroy = S3RE_CODE(0x004180a0, CControl_Destroy);      // CControl::~CControl
S3RE_CODE_CONSTANT std::uint32_t kButtonDestroy = S3RE_CODE(0x0041a900, CButton_Destroy);       // CButton::~CButton
S3RE_CODE_CONSTANT std::uint32_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);      // CScreenElement::~CScreenElement
S3RE_CODE_CONSTANT std::uint32_t kEditDestroy = S3RE_CODE(0x004286d0, WString_Tidy);         // the edit control's part (1)
S3RE_CODE_CONSTANT std::uint32_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // std::string::~string
S3RE_CODE_CONSTANT std::uint32_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);         // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uint32_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);          // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uint32_t kStringSplit = S3RE_CODE(0x004020a0, String_Split);         // std::string::_Split
S3RE_CODE_CONSTANT std::uint32_t kStringGrow = S3RE_CODE(0x00401f80, String_Grow);          // std::string::_Grow(n, trim)
S3RE_CODE_CONSTANT std::uint32_t kStringEos = S3RE_CODE(0x00401f60, String_Eos);           // std::string::_Eos(n)
constexpr std::uint32_t kMemmove = 0x0061e860;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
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

// The inlined ~string of 0x44f820: erase(0, npos) written out, then _Tidy.
void InlineStringDestroy(msvc6::String& s) {
    s.Split();
    std::uint32_t n = msvc6::detail::Npos();
    const std::uint32_t length = s.len;
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        S3RE_CALL(callee::kMemmove, msvc6::Crt_memmove)(s.ptr, s.ptr + n, length - n);
        const std::uint32_t newLength = s.len - n;
        if (s.Grow(newLength, 0u)) {
            s.Eos(newLength);
        }
    }
    s.Tidy(1u);
}

// An edit control with ~CEditControl inlined: its text, ~CControl.
void DestroyEdit(WithElement<CEditControl>& edit) {
    edit.text.Tidy(1u);
    S3RE_CALL(callee::kControlDestroy, CControl_Destroy)(ElementPlace<CControl>(&edit), nullptr);
    CompleteElement(edit).Destroy();
}

void DestroyGroups(std::initializer_list<lobby::Group*> groups) {
    for (lobby::Group* const group : groups) {
        group->Destroy();
    }
}

}  // namespace

// Purpose: Destructor of the lobby's "create player" dialog.
void __fastcall CCreatePlayerDialog_Destroy(ui::ElementThis<CCreatePlayerDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CCreatePlayerDialog>(self);
    DestroyTextButton(dialog->cancel_button);
    DestroyTextButton(dialog->ok_button);
    EraseText(dialog->repeat_caption);
    EraseText(dialog->password_caption);
    EraseText(dialog->name_caption);
    DestroyEdit(dialog->repeat_edit);
    DestroyEdit(dialog->password_edit);
    DestroyEdit(dialog->name_edit);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destructor of the lobby's "create group" (new game room) dialog.
void __fastcall CCreateGroupDialog_Destroy(ui::ElementThis<CCreateGroupDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CCreateGroupDialog>(self);
    DestroyTextButton(dialog->third_button);
    DestroyTextButton(dialog->cancel_button);
    DestroyTextButton(dialog->ok_button);
    EraseText(dialog->password_caption);
    EraseText(dialog->description_caption);
    EraseText(dialog->name_caption);
    DestroyEdit(dialog->password_edit);
    DestroyEdit(dialog->description_edit);
    DestroyEdit(dialog->name_edit);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destructor of the lobby logon dialog.
void __fastcall CLogonDialog_Destroy(ui::ElementThis<CLogonDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CLogonDialog>(self);
    DestroyTextButton(dialog->remember_box);
    DestroyTextButton(dialog->cancel_button);
    DestroyTextButton(dialog->button370);
    DestroyTextButton(dialog->log_on_button);
    DestroyEdit(dialog->password_edit);
    DestroyEdit(dialog->name_edit);
    EraseText(dialog->password_caption);
    DestroyText(dialog->name_caption);
    DestroyText(dialog->title);
    EraseString(dialog->password);
    EraseString(dialog->name);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destructor of the lobby's "connecting..." status dialog.
void __fastcall CLogonStatusDialog_Destroy(ui::ElementThis<CLogonStatusDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CLogonStatusDialog>(self);
    EraseTextButton(dialog->cancel_button);
    EraseText(dialog->status_text);
    InlineStringDestroy(dialog->password);
    dialog->name.Erase(0u, msvc6::detail::Npos());
    InlineTidy(dialog->name);
    dialog->servers.vtable = vtables::kWCVectorBase_String;
    S3RE_CALL(callee::kStringVectorDestroy, watcom::StringVectorDestructor_414770)(static_cast<s3re::watcom::VectorBase *>(&dialog->servers), nullptr);
    DestroyGroupAndControl(dialog);
}

// Purpose: Destructor of the lobby's download dialog: stops the transfer
// (waits up to 5 s) and deletes the objects it owns.
void __fastcall CDownloadDialog_Destroy(ui::ElementThis<CDownloadDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CDownloadDialog>(self);
    StoreOwnVtables(dialog, vtables::kCDownloadDialog, vtables::kCDownloadDialog_ScreenGroup, vtables::kCDownloadDialog_ScreenElement);
    dialog->thread->Stop(kStopTimeout, 1);
    DeleteControl(dialog->button);
    DeleteOwned(dialog->text);
    if (dialog->thread != nullptr) {
        dialog->thread->Delete();
    }
    DestroyGroupAndControl(dialog);
}

// Purpose: Destructor of the lobby manager (the lobby screens' state:
// groups, chat messages, lists).
void __fastcall CLobbyManager_Destroy(CLobbyManager* manager, void*) {
    manager->CLobbyManager::~CLobbyManager();
}

}  // namespace s3re::game::ui

namespace s3re::game {
using namespace ui;  // (the helpers above)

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
// The member test kit (member_test_kit.h): every callee is a recording
// stub (the string functions too), so the strings need no buffers except
// where the code itself reads them: the inlined _Tidy reads the count byte
// before the buffer (its pointer is 0 or points into the test buffer). The
// download dialog's objects have vbtables in the buffer; its transfer
// object's first call takes two arguments (a vtable of its own).

namespace {

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kManagerThis = 0x100;
constexpr std::size_t kTwoArgVtable = 0x3b00;
constexpr std::uint32_t kTwoArgSlotId = 0xc1000000u;

// The dialog whose destructor gets kThis, and a member's offset in the buffer.
template <typename Dialog>
const Dialog* DialogAt() {
    return ObjectFromElement(reinterpret_cast<ui::ElementThis<Dialog>*>(kThis));
}
template <typename T>
std::size_t At(const T& member) {
    return reinterpret_cast<std::size_t>(&member);
}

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

void DialogSetup(test::Rng&, std::uint8_t*) {}

void LogonStatusSetup(test::Rng& rng, std::uint8_t* b) {
    InlineString(rng, b, At(DialogAt<CLogonStatusDialog>()->name), 0x100);
    kit::Put(b, At(DialogAt<CLogonStatusDialog>()->password.len), rng.Below(3) == 0 ? rng.Next32() : rng.Below(8));
}

void ManagerSetup(test::Rng& rng, std::uint8_t* b) { InlineString(rng, b, kManagerThis + offsetof(CLobbyManager, player_name), 0x40); }

void DownloadSetup(test::Rng& rng, std::uint8_t* b) {
    const auto* const dialog = DialogAt<CDownloadDialog>();
    // The dialog's own vbptr: its virtual base 0x40..0x7c bytes past it.
    kit::Link(b, At(*dialog) + ui::kVbptrOffset, kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, 0x40 + 4 * rng.Below(16));
    // The transfer object at 0x200 (vbptr at +0, displacement 0x20): the
    // two-argument vtable at +0x20, the plain fake one at +0x24.
    kit::Link(b, At(dialog->thread), 0x200);
    kit::Link(b, 0x200, kit::kVbTables + 8);
    kit::Put(b, kit::kVbTables + 8 + 4, 0x20);
    kit::Link(b, 0x220, kTwoArgVtable);
    kit::FakeObject(b, 0x224);
    kit::Put(b, kTwoArgVtable, reinterpret_cast<std::uintptr_t>(&kit::ThisStub<kTwoArgSlotId, 0, 1>));
    // B (vbptr at +4, base at +4 + 0x30) and C (plain), or none.
    if (rng.Below(3) != 0) {
        kit::Link(b, At(dialog->button), 0x300);
        kit::Link(b, 0x304, kit::kVbTables + 16);
        kit::Put(b, kit::kVbTables + 16 + 4, 0x30);
        kit::FakeObject(b, 0x334);
    } else {
        kit::Put(b, At(dialog->button), 0);
    }
    if (rng.Below(3) != 0) {
        kit::Link(b, At(dialog->text), 0x380);
        kit::FakeObject(b, 0x380);
    } else {
        kit::Put(b, At(dialog->text), 0);
    }
}

// Group-control parts at address 0xb8 are not reachable in the buffer;
// the null-check case is covered by the controls' destructors.

struct Members {
    DestroyFn createPlayer = test::AnyFunction(&CCreatePlayerDialog_Destroy);
    DestroyFn logonStatus = test::AnyFunction(&CLogonStatusDialog_Destroy);
    DestroyFn download = test::AnyFunction(&CDownloadDialog_Destroy);
    DestroyFn manager = test::AnyFunction(&CLobbyManager_Destroy);
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<callee::kScreenGroupDestroy, 0>()
        .This<callee::kControlDestroy, 0>()
        .This<callee::kButtonDestroy, 0>()
        .This<callee::kElementDestroy, 0>()
        .This<callee::kEditDestroy, 1>()
        .This<callee::kStringDestroy, 0>()
        .This<callee::kStringErase, 2>()
        .This<callee::kStringTidy, 1>()
        .This<callee::kStringSplit, 0>()
        .This<callee::kStringGrow, 2>()
        .This<callee::kStringEos, 1>()
        .Cdecl<callee::kMemmove, 3>()
        .Cdecl<callee::kOperatorDelete, 1>()
        .This<callee::kStringVectorDestroy, 0>()
        .This<callee::kStringVectorDestroy2, 0>()
        .This<callee::kSkipListDestroyVector, 0>()
        .This<callee::kSkipListDestroyString, 0>()
        .This<callee::kUIntVectorDestroy, 0>()
        .This<callee::kChatVectorDestroy, 0>()
        .This<callee::kGroupVectorDestroy, 0>()
        .This<callee::kGroupDestroy, 0>();
    auto on = [&](const char* name, auto setup, DestroyFn original, DestroyFn mine, std::size_t self) {
        kit::Compare(
            ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng&) { return original(base + self, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return mine(base + self, nullptr); });
    };
    on("~CCreatePlayerDialog", DialogSetup, test::AnyFunction(Original_CCreatePlayerDialog_Destroy), ours.createPlayer, kThis);
    on("~CCreateGroupDialog", DialogSetup, test::AnyFunction(Original_CCreateGroupDialog_Destroy), test::AnyFunction(&CCreateGroupDialog_Destroy), kThis);
    on("~CLogonDialog", DialogSetup, test::AnyFunction(Original_CLogonDialog_Destroy), test::AnyFunction(&CLogonDialog_Destroy), kThis);
    on("~CLogonStatusDialog", LogonStatusSetup, test::AnyFunction(Original_CLogonStatusDialog_Destroy), ours.logonStatus, kThis);
    on("~CDownloadDialog", DownloadSetup, test::AnyFunction(Original_CDownloadDialog_Destroy), ours.download, kThis);
    kit::Compare(
        ctx, "~CLobbyManager", cases, ManagerSetup,
        [&](std::uintptr_t base, test::Rng&) {
            Original_CLobbyManager_Destroy(reinterpret_cast<s3re::game::CLobbyManager*>(base + kManagerThis), nullptr);
            return 0u;  // EAX undefined
        },
        [&](std::uintptr_t base, test::Rng&) {
            ours.manager(base + kManagerThis, nullptr);
            return 0u;
        });
}

// Wrong implementations.
std::uint32_t __fastcall WrongCreatePlayer(ui::ElementThis<CCreatePlayerDialog>* self, void* edx) {
    EraseText(ObjectFromElement<CCreatePlayerDialog>(self)->name_caption);  // destroyed twice
    CCreatePlayerDialog_Destroy(self, edx);
    return 0;
}
std::uint32_t __fastcall WrongLogonStatus(ui::ElementThis<CLogonStatusDialog>* self, void*) {
    auto* const dialog = ObjectFromElement<CLogonStatusDialog>(self);
    EraseTextButton(dialog->cancel_button);
    EraseText(dialog->status_text);
    InlineStringDestroy(dialog->password);
    EraseString(dialog->name);  // the tidy as a call
    dialog->servers.vtable = vtables::kWCVectorBase_String;
    CallThis(callee::kStringVectorDestroy, reinterpret_cast<std::uintptr_t>(&dialog->servers));
    DestroyGroupAndControl(dialog);
    return 0;
}
std::uint32_t __fastcall WrongDownload(ui::ElementThis<CDownloadDialog>* self, void* edx) {
    ObjectFromElement<CDownloadDialog>(self)->text = nullptr;  // not deleted
    CDownloadDialog_Destroy(self, edx);
    return 0;
}
std::uint32_t __fastcall WrongManager(CLobbyManager* self, void* edx) {
    CLobbyManager_Destroy(self, edx);
    self->player_name.res = 1;  // a field left
    return 0;
}

}  // namespace

S3RE_TEST(LobbyDialogDestructors_MatchOriginal) {
    CompareAll(ctx, Members{}, 300);
}

S3RE_TEST(LobbyDialogDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.createPlayer = test::AnyFunction(&WrongCreatePlayer); break;
        case 1: wrong.logonStatus = test::AnyFunction(&WrongLogonStatus); break;
        case 2: wrong.download = test::AnyFunction(&WrongDownload); break;
        default: wrong.manager = test::AnyFunction(&WrongManager); break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 60);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
