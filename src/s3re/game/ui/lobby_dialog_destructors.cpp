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
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

template <typename T>
T& Field(std::uintptr_t address) {  // raw-ok: members below a virtual base's "this", see the header
    return *reinterpret_cast<T*>(address);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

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

// MSVC 6 std::string fields.
constexpr std::int32_t kStringPtr = 0x4;
constexpr std::int32_t kStringLen = 0x8;
constexpr std::int32_t kStringRes = 0xc;
constexpr std::uint8_t kFrozen = 0xff;

constexpr std::int32_t kGroupControlSize = 0xb8;
constexpr std::int32_t kButtonControlPart = 0x24;
constexpr std::int32_t kButtonText = 0x18;
constexpr std::int32_t kEditPart = 0x24;
constexpr std::int32_t kEditControlPart = 0x34;
constexpr std::int32_t kLabelText = 0x28;
constexpr std::uint32_t kEditDestroyFlag = 1;

enum class Member {
    kTextButton,       // ~string, ~CButton, ~CScreenElement
    kTextButtonErase,  // the same with erase + tidy for the string
    kStaticText,       // erase + tidy of the text, ~CScreenElement
    kStaticTextString,  // ~string of the text, ~CScreenElement
    kEdit,
    kString,           // erase + tidy
};

struct Step {
    Member member;
    std::int32_t offset;
};

void EraseAndTidy(std::uintptr_t s) {
    reinterpret_cast<msvc6::String*>(s)->Erase(0u, msvc6::detail::Npos());
    reinterpret_cast<msvc6::String*>(s)->Tidy(1u);
}

// The inlined _Tidy(true): drops the buffer's reference (frees it when
// unshared or frozen), then clears the fields.
void InlineTidy(std::uintptr_t s) {
    const std::uintptr_t ptr = Field<std::uintptr_t>(s + kStringPtr);
    if (ptr != 0) {
        auto& count = Field<std::uint8_t>(ptr - 1);
        if (count == 0 || count == kFrozen) {
            using DeleteFn = void(__cdecl*)(std::uintptr_t);
            S3RE_CALL_AS(callee::kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(ptr - 1);
        } else {
            --count;
        }
    }
    Field<std::uint32_t>(s + kStringPtr) = 0;
    Field<std::uint32_t>(s + kStringLen) = 0;
    Field<std::uint32_t>(s + kStringRes) = 0;
}

// The inlined ~string of 0x44f820: erase(0, npos) written out, then _Tidy.
void InlineStringDestroy(std::uintptr_t s) {
    reinterpret_cast<msvc6::String*>(s)->Split();
    std::uint32_t n = msvc6::detail::Npos();
    const std::uint32_t length = Field<std::uint32_t>(s + kStringLen);
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        const std::uintptr_t ptr = Field<std::uintptr_t>(s + kStringPtr);
        S3RE_CALL(callee::kMemmove, msvc6::Crt_memmove)(reinterpret_cast<void*>(ptr),
                                                        reinterpret_cast<const void*>(ptr + n), length - n);
        const std::uint32_t newLength = Field<std::uint32_t>(s + kStringLen) - n;
        if (static_cast<std::uint8_t>(CallThis(callee::kStringGrow, s, newLength, 0u)) != 0) {
            reinterpret_cast<msvc6::String*>(s)->Eos(newLength);
        }
    }
    reinterpret_cast<msvc6::String*>(s)->Tidy(1u);
}

void DestroyMember(std::uintptr_t self, const Step& step) {
    const std::uintptr_t element = self + step.offset;
    switch (step.member) {
    case Member::kTextButton:
        CallThis(callee::kStringDestroy, element - kButtonText);
        CallThis(callee::kButtonDestroy, element - kButtonControlPart);
        break;
    case Member::kTextButtonErase:
        EraseAndTidy(element - kButtonText);
        CallThis(callee::kButtonDestroy, element - kButtonControlPart);
        break;
    case Member::kStaticText:
        EraseAndTidy(element + kLabelText);
        break;
    case Member::kStaticTextString:
        CallThis(callee::kStringDestroy, element + kLabelText);
        break;
    case Member::kEdit:
        CallThis(callee::kEditDestroy, element - kEditPart, kEditDestroyFlag);
        CallThis(callee::kControlDestroy, element - kEditControlPart);
        break;
    case Member::kString:
        EraseAndTidy(element);
        return;
    }
    reinterpret_cast<ui::CScreenElement*>(element)->Destroy();
}

// The CGroupControl part's destructors (as ui_control_destructors.cpp).
std::uint32_t DestroyGroupControl(std::uintptr_t part) {
    CallThis(callee::kScreenGroupDestroy, part - kGroupControlSize != 0 ? part : 0x80);
    return CallThis(callee::kControlDestroy, part - 0x7c);
}

template <std::size_t N>
std::uint32_t DestroyDialog(std::uintptr_t self, const Step (&steps)[N], std::int32_t groupControl) {
    for (const Step& step : steps) {
        DestroyMember(self, step);
    }
    return DestroyGroupControl(self + groupControl);
}

constexpr Step kCreatePlayerMembers[] = {
    {Member::kTextButton, -0x40},  {Member::kTextButton, -0xd4},  {Member::kStaticText, -0x18c},
    {Member::kStaticText, -0x1d0}, {Member::kStaticText, -0x214}, {Member::kEdit, -0x234},
    {Member::kEdit, -0x2c4},       {Member::kEdit, -0x354},
};
constexpr std::int32_t kCreatePlayerPart = -0x3d4;

constexpr Step kCreateGroupMembers[] = {
    {Member::kTextButton, -0x54},  {Member::kTextButton, -0xe8},  {Member::kTextButton, -0x17c},
    {Member::kStaticText, -0x234}, {Member::kStaticText, -0x278}, {Member::kStaticText, -0x2bc},
    {Member::kEdit, -0x2dc},       {Member::kEdit, -0x36c},       {Member::kEdit, -0x3fc},
};
constexpr std::int32_t kCreateGroupPart = -0x47c;

constexpr Step kLogonMembers[] = {
    {Member::kTextButton, -0x88},        {Member::kTextButton, -0x11c},       {Member::kTextButton, -0x1b0},
    {Member::kTextButton, -0x244},       {Member::kEdit, -0x2d8},             {Member::kEdit, -0x368},
    {Member::kStaticText, -0x41c},       {Member::kStaticTextString, -0x460}, {Member::kStaticTextString, -0x4a4},
    {Member::kString, -0x4b4},           {Member::kString, -0x4c4},
};
constexpr std::int32_t kLogonPart = -0x4dc;

constexpr Step kLogonStatusMembers[] = {
    {Member::kTextButtonErase, -0x58},
    {Member::kStaticText, -0x110},
};
constexpr std::int32_t kLogonStatusInlineString = -0x120;
constexpr std::int32_t kLogonStatusString = -0x130;
constexpr std::int32_t kLogonStatusStringVector = -0x150;
constexpr std::int32_t kLogonStatusPart = -0x16c;

// CDownloadDialog's fields (relative to the thunk's this).
namespace download {
constexpr std::int32_t kVtable = -0x10c;
constexpr std::int32_t kVbPtr = -0x108;
constexpr std::int32_t kScreenGroupVtable = -0xd4;
constexpr std::int32_t kVbDisplacement = 4;  // the virtual base's entry in the vbtable
constexpr std::int32_t kTransfer = -0x40;    // object with a vbptr at +0
constexpr std::int32_t kOwnedB = -0x38;      // object with a vbptr at +4
constexpr std::int32_t kOwnedC = -0x3c;      // plain object
constexpr std::int32_t kPart = -0x54;
constexpr std::uint32_t kStopTimeout = 5000;
}  // namespace download

using SlotFn1 = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t);
using SlotFn2 = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t, std::uint32_t);

// Slot 0 (the scalar deleting destructor) with 1: deletes the object.
void DeleteThrough(std::uintptr_t base) {
    (*reinterpret_cast<SlotFn1*>(Field<std::uint32_t>(base)))(base, nullptr, 1);
}

// LobbyManager members.
namespace lm {
constexpr std::int32_t kClient = 0x4;
constexpr std::int32_t kName = 0x10;              // std::string
constexpr std::int32_t kIconDict = 0xe90;         // WCValSkipListDict<uint, WCValOrderedVector<String>>
constexpr std::int32_t kTextDict = 0xe04;         // WCValSkipListDict<uint, String>
constexpr std::int32_t kDictValue = 0x7c;         // the dictionaries' value member
constexpr std::int32_t kEntries = 0xde4;          // WCValOrderedVector<unsigned int>
constexpr std::int32_t kChatMessages = 0xdc4;     // WCValOrderedVector<CChatMessage>
constexpr std::int32_t kText = 0xdb4;             // std::string
constexpr std::int32_t kGroupVector804 = 0x804;
constexpr std::int32_t kGroupVector6c8 = 0x6c8;
constexpr std::int32_t kGroupsHigh[] = {0xc98, 0xb7c, 0xa5c, 0x940, 0x824};
constexpr std::int32_t kGameGroup = 0x6e8;
constexpr std::int32_t kGroupsLow[] = {0x5ac, 0x490, 0x374, 0x258, 0x13c, 0x20};
}  // namespace lm

}  // namespace

// Purpose: Destructor of the lobby's "create player" dialog.
std::uint32_t __fastcall CCreatePlayerDialog_Destroy(std::uintptr_t self, void*) {
    return DestroyDialog(self, kCreatePlayerMembers, kCreatePlayerPart);
}

// Purpose: Destructor of the lobby's "create group" (new game room) dialog.
std::uint32_t __fastcall CCreateGroupDialog_Destroy(std::uintptr_t self, void*) {
    return DestroyDialog(self, kCreateGroupMembers, kCreateGroupPart);
}

// Purpose: Destructor of the lobby logon dialog.
std::uint32_t __fastcall CLogonDialog_Destroy(std::uintptr_t self, void*) {
    return DestroyDialog(self, kLogonMembers, kLogonPart);
}

// Purpose: Destructor of the lobby's "connecting..." status dialog.
std::uint32_t __fastcall CLogonStatusDialog_Destroy(std::uintptr_t self, void*) {
    for (const Step& step : kLogonStatusMembers) {
        DestroyMember(self, step);
    }
    InlineStringDestroy(self + kLogonStatusInlineString);
    reinterpret_cast<msvc6::String*>(self + kLogonStatusString)->Erase(0u, msvc6::detail::Npos());
    InlineTidy(self + kLogonStatusString);
    const std::uintptr_t strings = self + kLogonStatusStringVector;
    Field<std::uint32_t>(strings) = vtables::kWCVectorBase_String;
    CallThis(callee::kStringVectorDestroy, strings);
    return DestroyGroupControl(self + kLogonStatusPart);
}

// Purpose: Destructor of the lobby's download dialog: stops the transfer
// (waits up to 5 s) and deletes the objects it owns.
std::uint32_t __fastcall CDownloadDialog_Destroy(std::uintptr_t self, void*) {
    using namespace download;
    Field<std::uint32_t>(self + kVtable) = vtables::kCDownloadDialog;
    Field<std::uint32_t>(self + kScreenGroupVtable) = vtables::kCDownloadDialog_ScreenGroup;
    std::int32_t displacement = Field<std::int32_t>(Field<std::uintptr_t>(self + kVbPtr) + kVbDisplacement);
    Field<std::uint32_t>(self + kVbPtr + displacement) = vtables::kCDownloadDialog_ScreenElement;
    displacement = Field<std::int32_t>(Field<std::uintptr_t>(self + kVbPtr) + kVbDisplacement);
    Field<std::int32_t>(self + kVtable + displacement) = displacement + kVbPtr;  // the vtordisp
    {
        const std::uintptr_t transfer = Field<std::uintptr_t>(self + kTransfer);
        const std::uintptr_t base =
            transfer + Field<std::int32_t>(Field<std::uintptr_t>(transfer) + kVbDisplacement);
        (*reinterpret_cast<SlotFn2*>(Field<std::uint32_t>(base)))(base, nullptr, kStopTimeout, 1);
    }
    if (const std::uintptr_t owned = Field<std::uintptr_t>(self + kOwnedB); owned != 0) {
        DeleteThrough(owned + 4 + Field<std::int32_t>(Field<std::uintptr_t>(owned + 4) + kVbDisplacement));
    }
    if (const std::uintptr_t owned = Field<std::uintptr_t>(self + kOwnedC); owned != 0) {
        DeleteThrough(owned);
    }
    if (const std::uintptr_t owned = Field<std::uintptr_t>(self + kTransfer); owned != 0) {
        DeleteThrough(owned + 4 + Field<std::int32_t>(Field<std::uintptr_t>(owned) + kVbDisplacement));
    }
    return DestroyGroupControl(self + kPart);
}

// Purpose: Destructor of the lobby manager (the lobby screens' state:
// groups, chat messages, lists).
std::uint32_t __fastcall CLobbyManager_Destroy(std::uintptr_t self, void*) {
    Field<std::uint32_t>(self) = vtables::kCLobbyManager;
    Field<std::uint32_t>(self + lm::kClient) = 0;
    const std::uintptr_t icons = self + lm::kIconDict;
    Field<std::uint32_t>(icons) = vtables::kWCValSkipListDict_UIntStringVector;
    Field<std::uint32_t>(icons + lm::kDictValue) = vtables::kWCValOrderedVector_String;
    CallThis(callee::kStringVectorDestroy2, icons + lm::kDictValue);
    CallThis(callee::kSkipListDestroyVector, icons);
    const std::uintptr_t texts = self + lm::kTextDict;
    Field<std::uint32_t>(texts) = vtables::kWCValSkipListDict_UIntString;
    EraseAndTidy(texts + lm::kDictValue);
    CallThis(callee::kSkipListDestroyString, texts);
    Field<std::uint32_t>(self + lm::kEntries) = vtables::kWCVectorBase_uint;
    CallThis(callee::kUIntVectorDestroy, self + lm::kEntries);
    Field<std::uint32_t>(self + lm::kChatMessages) = vtables::kWCVectorBase_CChatMessage;
    CallThis(callee::kChatVectorDestroy, self + lm::kChatMessages);
    EraseAndTidy(self + lm::kText);
    for (const std::int32_t group : lm::kGroupsHigh) {
        reinterpret_cast<lobby::Group*>(self + group)->Destroy();
    }
    Field<std::uint32_t>(self + lm::kGroupVector804) = vtables::kWCVectorBase_CGroup;
    CallThis(callee::kGroupVectorDestroy, self + lm::kGroupVector804);
    reinterpret_cast<lobby::Group*>(self + lm::kGameGroup)->Destroy();
    Field<std::uint32_t>(self + lm::kGroupVector6c8) = vtables::kWCVectorBase_CGroup;
    CallThis(callee::kGroupVectorDestroy, self + lm::kGroupVector6c8);
    for (const std::int32_t group : lm::kGroupsLow) {
        reinterpret_cast<lobby::Group*>(self + group)->Destroy();
    }
    reinterpret_cast<msvc6::String*>(self + lm::kName)->Erase(0u, msvc6::detail::Npos());
    InlineTidy(self + lm::kName);
    return 0;  // EAX undefined
}

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0044ec50, CCreatePlayerDialog_Destroy, DestroyFn, Original_CCreatePlayerDialog_Destroy,
          CCreatePlayerDialog_Destroy);
S3RE_HOOK(0x0044efc0, CCreateGroupDialog_Destroy, DestroyFn, Original_CCreateGroupDialog_Destroy,
          CCreateGroupDialog_Destroy);
S3RE_HOOK(0x0044f340, CLogonDialog_Destroy, DestroyFn, Original_CLogonDialog_Destroy, CLogonDialog_Destroy);
S3RE_HOOK(0x0044f780, CLogonStatusDialog_Destroy, DestroyFn, Original_CLogonStatusDialog_Destroy,
          CLogonStatusDialog_Destroy);
S3RE_HOOK(0x0043d090, CDownloadDialog_Destroy, DestroyFn, Original_CDownloadDialog_Destroy, CDownloadDialog_Destroy);
S3RE_HOOK(0x00450c10, CLobbyManager_Destroy, DestroyFn, Original_CLobbyManager_Destroy, CLobbyManager_Destroy);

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

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kManagerThis = 0x100;
constexpr std::size_t kTwoArgVtable = 0x3b00;
constexpr std::uint32_t kTwoArgSlotId = 0xc1000000u;

// A member's offset in the buffer (members lie below "this").
constexpr std::size_t ThisPlus(std::int32_t offset) {
    return static_cast<std::size_t>(static_cast<std::ptrdiff_t>(kThis) + offset);
}

// A string's pointer: 0 or into the buffer (count byte before it random,
// often 0 or 0xff).
void InlineString(test::Rng& rng, std::uint8_t* b, std::size_t offset, std::size_t text) {
    if (rng.Below(4) == 0) {
        kit::Put(b, offset + kStringPtr, 0);
        return;
    }
    kit::Link(b, offset + kStringPtr, text);
    const std::uint8_t counts[] = {0, 1, 2, 0xfe, 0xff, static_cast<std::uint8_t>(rng.Below(256))};
    b[text - 1] = counts[rng.Below(6)];
}

void DialogSetup(test::Rng&, std::uint8_t*) {}

void LogonStatusSetup(test::Rng& rng, std::uint8_t* b) {
    InlineString(rng, b, ThisPlus(kLogonStatusString), 0x100);
    kit::Put(b, ThisPlus(kLogonStatusInlineString) + kStringLen, rng.Below(3) == 0 ? rng.Next32() : rng.Below(8));
}

void ManagerSetup(test::Rng& rng, std::uint8_t* b) { InlineString(rng, b, kManagerThis + lm::kName, 0x40); }

void DownloadSetup(test::Rng& rng, std::uint8_t* b) {
    using namespace download;
    // The dialog's own vbptr: its virtual base 0x40..0x7c bytes past it.
    kit::Link(b, ThisPlus(kVbPtr), kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, 0x40 + 4 * rng.Below(16));
    // The transfer object at 0x200 (vbptr at +0, displacement 0x20): the
    // two-argument vtable at +0x20, the plain fake one at +0x24.
    kit::Link(b, ThisPlus(kTransfer), 0x200);
    kit::Link(b, 0x200, kit::kVbTables + 8);
    kit::Put(b, kit::kVbTables + 8 + 4, 0x20);
    kit::Link(b, 0x220, kTwoArgVtable);
    kit::FakeObject(b, 0x224);
    kit::Put(b, kTwoArgVtable, reinterpret_cast<std::uintptr_t>(&kit::ThisStub<kTwoArgSlotId, 0, 1>));
    // B (vbptr at +4, base at +4 + 0x30) and C (plain), or none.
    if (rng.Below(3) != 0) {
        kit::Link(b, ThisPlus(kOwnedB), 0x300);
        kit::Link(b, 0x304, kit::kVbTables + 16);
        kit::Put(b, kit::kVbTables + 16 + 4, 0x30);
        kit::FakeObject(b, 0x334);
    } else {
        kit::Put(b, ThisPlus(kOwnedB), 0);
    }
    if (rng.Below(3) != 0) {
        kit::Link(b, ThisPlus(kOwnedC), 0x380);
        kit::FakeObject(b, 0x380);
    } else {
        kit::Put(b, ThisPlus(kOwnedC), 0);
    }
}

// Group-control parts at address 0xb8 are not reachable in the buffer;
// the null-check case is covered by the controls' destructors.

struct Members {
    DestroyFn createPlayer = &CCreatePlayerDialog_Destroy;
    DestroyFn logonStatus = &CLogonStatusDialog_Destroy;
    DestroyFn download = &CDownloadDialog_Destroy;
    DestroyFn manager = &CLobbyManager_Destroy;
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
    on("~CCreatePlayerDialog", DialogSetup, Original_CCreatePlayerDialog_Destroy, ours.createPlayer, kThis);
    on("~CCreateGroupDialog", DialogSetup, Original_CCreateGroupDialog_Destroy, &CCreateGroupDialog_Destroy, kThis);
    on("~CLogonDialog", DialogSetup, Original_CLogonDialog_Destroy, &CLogonDialog_Destroy, kThis);
    on("~CLogonStatusDialog", LogonStatusSetup, Original_CLogonStatusDialog_Destroy, ours.logonStatus, kThis);
    on("~CDownloadDialog", DownloadSetup, Original_CDownloadDialog_Destroy, ours.download, kThis);
    kit::Compare(
        ctx, "~CLobbyManager", cases, ManagerSetup,
        [&](std::uintptr_t base, test::Rng&) {
            Original_CLobbyManager_Destroy(base + kManagerThis, nullptr);
            return 0u;  // EAX undefined
        },
        [&](std::uintptr_t base, test::Rng&) {
            ours.manager(base + kManagerThis, nullptr);
            return 0u;
        });
}

// Wrong implementations.
std::uint32_t __fastcall WrongCreatePlayer(std::uintptr_t self, void*) {
    constexpr Step swapped[] = {
        {Member::kTextButton, -0xd4},  {Member::kTextButton, -0x40},  {Member::kStaticText, -0x18c},
        {Member::kStaticText, -0x1d0}, {Member::kStaticText, -0x214}, {Member::kEdit, -0x234},
        {Member::kEdit, -0x2c4},       {Member::kEdit, -0x354},
    };
    return DestroyDialog(self, swapped, kCreatePlayerPart);
}
std::uint32_t __fastcall WrongLogonStatus(std::uintptr_t self, void*) {
    for (const Step& step : kLogonStatusMembers) {
        DestroyMember(self, step);
    }
    InlineStringDestroy(self + kLogonStatusInlineString);
    EraseAndTidy(self + kLogonStatusString);  // the tidy as a call
    const std::uintptr_t strings = self + kLogonStatusStringVector;
    Field<std::uint32_t>(strings) = vtables::kWCVectorBase_String;
    CallThis(callee::kStringVectorDestroy, strings);
    return DestroyGroupControl(self + kLogonStatusPart);
}
std::uint32_t __fastcall WrongDownload(std::uintptr_t self, void* edx) {
    Field<std::uint32_t>(self + download::kOwnedC) = 0;  // C not deleted
    return CDownloadDialog_Destroy(self, edx);
}
std::uint32_t __fastcall WrongManager(std::uintptr_t self, void* edx) {
    Field<std::uint32_t>(self + lm::kClient) = 1;
    CLobbyManager_Destroy(self, edx);
    Field<std::uint32_t>(self + lm::kName + kStringRes) = 1;  // a field left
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
