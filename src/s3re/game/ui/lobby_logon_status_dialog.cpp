// Menus::priv::CLogonStatusDialog::CLogonStatusDialog (0x0043a5a0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, drawThread,
// sharedData, const string* name, const string* password, bool newPlayer,
// bool remember, mostDerived) ret 0x20. EAX = this. Only caller
// CLogonDialog::LogOn 0x43a130 (operator new 0x244). The dialog shown while
// the game logs on to the internet lobby: a status text and a Cancel
// button; it starts the connection itself.
//
//   most derived: vbptrs +4 = 0x656d20, +0x3c = 0x656d18, the virtual base
//     CScreenElement() 0x415610 at +0x224;
//   CDialog(rect, background, not most derived) 0x427850 with the rect
//     ScaleBy4(50, 40, 150, 90) (0x44c450 into a local, passed by value) and
//     the background GuiImagePointer(0x20010) 0x5fac70 of `graphics` (its
//     result written into the mostDerived argument's slot);
//   +0xc0 sharedData (CMenuSharedData*), +0xc4 graphics, +0xc8 drawThread,
//     +0xcc state = 0, +0xd0 = timeGetTime();
//   +0xd4 a WCValSortedVector<String> (WCBareVectorBase(10) 0x428c10, +0x14
//     = 0, +0x18 = 5, vtable 0x656d04);
//   +0xf0 newPlayer, +0xf1 remember (bytes);
//   +0xf4 name: allocator byte = newPlayer's, _Tidy(false) 0x402170,
//     assign(*name, 0, npos) 0x401d60; +0x104 password: the same with the
//     _Tidy inlined;
//   +0x114 a CStaticText 0x41c680 (ScaleBy4(55, 45, 145, 75), text 0x9005f,
//     0x24), +0x158 a CTextButton 0x41b640 (ScaleBy4(120, 79, 145, 85),
//     text 0x90060 "Cancel", 0, 0x20001, 1);
//   two member functors (vtable 0x656cfc): +0x1f0 {this, OnPoll 0x43adb0},
//     +0x208 {this, 0x43ada0 (Close(1))}; the vtables (+0 0x656cf4, +0x38
//     0x656ce8, the element 0x656c64) and the vtordisp before the element
//     (displacement - 0x220); the button's action +0x190 = &functor 0x208,
//     the poll functor +0x160 = &functor 0x1f0;
//   the text's SetFormat(0x10) 0x41ca50; AddChild 0x416f10 of the text and
//     the button's element to the group part +0x38;
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//     ~CLock 0x60da20, the lock object in the remember argument's slot):
//     sharedData+0x13c = name (inlined assign(x, 0, npos)),
//     ConnectToLobby 0x4676e0, state = 1, +0xd0 = timeGetTime();
//   the text shows text 0x90061 (TextAddress 0x5faaa0 (id, -1);
//     CStaticText::SetText 0x41c810 with a string by value, a copy of the
//     text or empty when there is none).
//
// Differences from the original (docs/todo/known-differences.md): the
// SetText argument is built through two temporaries sharing one buffer (one
// allocation, the count back at 0, as ours, like CLogonStatusDialog::Close
// in lobby_dialog_members.cpp); their allocator bytes and the argument's are
// the low byte of the argument's stack address (never read; ours 0). The EH
// unwinding (funcinfo 0x6342a1) of a throwing callee is mirrored only for
// the shared data's lock (~CLock, EH state 7): the members built so far
// stay undestroyed (the callees throw only on fatal errors).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace lsd {
S3RE_CODE_CONSTANT std::uint32_t kElementConstruct = S3RE_CODE(0x00415610, CScreenElement_Construct);  // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uint32_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);          // CGraphicsData::GuiImagePointer(out, id)
S3RE_CODE_CONSTANT std::uint32_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);         // Lobby_ScaleBy4_44c450(out, l, t, r, b)
constexpr std::uint32_t kDialogConstruct = 0x00427850;   // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kBareVector = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);        // WCBareVectorBase<String>(capacity)
S3RE_CODE_CONSTANT std::uint32_t kTidy = S3RE_CODE(0x00402170, String_Tidy);              // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uint32_t kAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);      // std::string::assign(x, pos, n)
S3RE_CODE_CONSTANT std::uint32_t kTextConstruct = S3RE_CODE(0x0041c680, CStaticText_ConstructTextId);     // CStaticText::CStaticText_textId(&rect, id, flags)
S3RE_CODE_CONSTANT std::uint32_t kButtonConstruct = S3RE_CODE(0x0041b640, CTextButton_ConstructTextId);   // CTextButton::CTextButton_textId(&rect, id, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kSetFormat = S3RE_CODE(0x0041ca50, CStaticText_SetFormat);         // CStaticText::SetFormat
S3RE_CODE_CONSTANT std::uint32_t kAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);           // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uint32_t kLockDestruct = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);      // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kConnectToLobby = S3RE_CODE(0x004676e0, CMenuSharedData_ConnectToLobby);    // CMenuSharedData::ConnectToLobby
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);       // CGraphicsData::TextAddress(id, n)
constexpr std::uint32_t kStaticSetText = 0x0041c810;     // CStaticText::SetText(string by value)
S3RE_CODE_CONSTANT std::uint32_t kOnPoll = S3RE_CODE(0x0043adb0, CLogonStatusDialog_OnPoll);            // CLogonStatusDialog::OnPoll (the poll functor's member)
S3RE_CODE_CONSTANT std::uint32_t kCloseOne = S3RE_CODE(0x0043ada0, CLogonStatusDialog_OnCancel);          // Close(1) (the Cancel functor's member)

constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kGroupPart = 0x38;
constexpr std::int32_t kGroupVbPtr = 0x3c;
constexpr std::int32_t kSharedData = 0xc0;
constexpr std::int32_t kGraphics = 0xc4;
constexpr std::int32_t kDrawThread = 0xc8;
constexpr std::int32_t kState = 0xcc;
constexpr std::int32_t kStateTime = 0xd0;
constexpr std::int32_t kVector = 0xd4;
constexpr std::int32_t kVectorUnk14 = 0x14;
constexpr std::int32_t kVectorUnk18 = 0x18;
constexpr std::int32_t kNewPlayer = 0xf0;
constexpr std::int32_t kRemember = 0xf1;
constexpr std::int32_t kName = 0xf4;
constexpr std::int32_t kPassword = 0x104;
constexpr std::int32_t kStatusText = 0x114;
constexpr std::int32_t kCancel = 0x158;
constexpr std::int32_t kPollAction = 0x160;    // the dialog's poll functor (pointer)
constexpr std::int32_t kCancelAction = 0x190;  // the Cancel button's action (functor pointer)
constexpr std::int32_t kPollFunctor = 0x1f0;
constexpr std::int32_t kCancelFunctor = 0x208;
constexpr std::int32_t kElement = 0x224;       // the virtual base
constexpr std::int32_t kVtorDispBase = 0x220;
constexpr std::int32_t kSharedLogonName = 0x13c;  // CMenuSharedData: the name to log on with
constexpr std::int32_t kVbPtr = 4;             // the button's vbptr

constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kStatusTextId = 0x9005f;  // raw-ok: text id
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kCancelTextId = 0x90060;  // raw-ok: text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kConnectingTextId = 0x90061;  // raw-ok: text id
constexpr std::uint32_t kAllChars = 0xffffffffu;
constexpr std::int32_t kStateConnecting = 1;
}  // namespace lsd

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

struct Rect {
    std::uint32_t left, top, right, bottom;
};

using DialogFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, Rect rect, std::uint32_t background,
                                            std::uint32_t mostDerived);

std::uint32_t Now() { return g_importTimeGetTime.get()(); }

// The element (virtual base through the vbptr at +4) of the control at `offset`.
std::uintptr_t Element(std::uintptr_t self, std::int32_t offset) {
    const std::uintptr_t vbptr = self + offset + lsd::kVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

// 0x43a5f5..0x43a642: the dialog base with its background.
void ConstructDialogBase(std::uintptr_t self, std::uintptr_t graphics) {
    std::uint32_t background = 0;  // the original's: the mostDerived argument's slot
    const std::uint32_t image =
        reinterpret_cast<gfx::CGraphicsData*>(graphics)->GuiImagePointer(Address(&background), lsd::kBackground);
    Rect local{};
    const std::uint32_t scaled = CallThis(lsd::kScaleRect, self, Address(&local), 50, 40, 150, 90);
    const Rect rect = *reinterpret_cast<const Rect*>(static_cast<std::uintptr_t>(scaled));
    S3RE_CALL_AS(lsd::kDialogConstruct, CDialog_Construct, DialogFn)(self, nullptr, rect,
                                                                     *reinterpret_cast<const std::uint32_t*>(image), 0);
}

// 0x43a939..0x43aa0f: the status text shows text 0x90061.
void ShowConnectingText(std::uintptr_t self) {
    const auto text = reinterpret_cast<const char*>(
        static_cast<std::uintptr_t>(reinterpret_cast<gfx::CGraphicsData*>(Field<std::uintptr_t>(self, lsd::kGraphics))
                                        ->TextAddress(lsd::kConnectingTextId, lsd::kAllChars)));
    String argument;
    argument.allocator = 0;  // the low byte of its stack address in the original; never read
    msvc6::detail::Clear(&argument);
    if (text != nullptr) {
        // (The original copies through two temporaries sharing one buffer.)
        msvc6::String_AssignChars(&argument, nullptr, text, msvc6::detail::Length(text));
    }
    S3RE_CALL(lsd::kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + lsd::kStatusText), nullptr,
                                                        argument);
}

}  // namespace

// Purpose: Builds the dialog shown while the game logs on to the internet
// lobby (a status text and Cancel) and starts the connection with the
// player's name.
std::uintptr_t __fastcall CLogonStatusDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                       std::uint32_t drawThread, std::uint32_t sharedData,
                                                       const String* name, const String* password,
                                                       std::uint32_t newPlayer, std::uint32_t remember,
                                                       std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        Field<std::uint32_t>(self, lsd::kElementVbPtr) = vbtables::kCLogonStatusDialog;
        Field<std::uint32_t>(self, lsd::kGroupVbPtr) = vbtables::kCLogonStatusDialog_group;
        reinterpret_cast<ui::CScreenElement*>(self + lsd::kElement)->Construct();
    }
    ConstructDialogBase(self, graphics);
    Field<std::uint32_t>(self, lsd::kSharedData) = sharedData;
    Field<std::uint32_t>(self, lsd::kGraphics) = static_cast<std::uint32_t>(graphics);
    Field<std::uint32_t>(self, lsd::kDrawThread) = drawThread;
    Field<std::int32_t>(self, lsd::kState) = 0;
    Field<std::uint32_t>(self, lsd::kStateTime) = Now();

    // 0x43a675..0x43a694: the sorted string vector.
    const std::uintptr_t vector = self + lsd::kVector;
    CallThis(lsd::kBareVector, vector, lsd::kVectorCapacity);
    Field<std::uint32_t>(vector, lsd::kVectorUnk14) = 0;
    Field<std::uint32_t>(vector, lsd::kVectorUnk18) = lsd::kVectorGrow;
    Field<std::uint32_t>(vector, 0) = vtables::kWCValSortedVector_String;

    // 0x43a69a..0x43a6f8: the flags and the copies of name and password
    // (their allocator bytes: newPlayer's low byte, as the original reads it).
    const auto newPlayerByte = static_cast<std::uint8_t>(newPlayer);
    Field<std::uint8_t>(self, lsd::kRemember) = static_cast<std::uint8_t>(remember);
    Field<std::uint8_t>(self, lsd::kNewPlayer) = newPlayerByte;
    String& nameCopy = Field<String>(self, lsd::kName);
    nameCopy.allocator = newPlayerByte;
    nameCopy.Tidy(0u);
    nameCopy.AssignSubstr(name, 0u, lsd::kAllChars);
    String& passwordCopy = Field<String>(self, lsd::kPassword);
    passwordCopy.allocator = newPlayerByte;
    msvc6::detail::Clear(&passwordCopy);
    passwordCopy.AssignSubstr(password, 0u, lsd::kAllChars);

    // 0x43a6fd..0x43a760: the status text and the Cancel button.
    Rect local{};
    std::uint32_t rect = CallThis(lsd::kScaleRect, self, Address(&local), 55, 45, 145, 75);
    CallThis(lsd::kTextConstruct, self + lsd::kStatusText, rect, lsd::kStatusTextId, lsd::kTextFlags);
    rect = CallThis(lsd::kScaleRect, self, Address(&local), 120, 79, 145, 85);
    CallThis(lsd::kButtonConstruct, self + lsd::kCancel, rect, lsd::kCancelTextId, 0u, lsd::kButtonStyle, 1u);

    // 0x43a765..0x43a7f3: the two functors, the vtables, the actions.
    const std::uintptr_t poll = self + lsd::kPollFunctor;
    Field<std::uint32_t>(poll, 4) = static_cast<std::uint32_t>(self);
    Field<std::uint32_t>(poll, 0) = vtables::kCLogonStatusDialog_functor;
    Field<std::uint32_t>(poll, 8) = lsd::kOnPoll;
    Field<std::uint32_t>(poll, 12) = 0;
    Field<std::uint32_t>(poll, 16) = 0;
    const std::uintptr_t cancel = self + lsd::kCancelFunctor;
    Field<std::uint32_t>(cancel, 4) = static_cast<std::uint32_t>(self);
    Field<std::uint32_t>(cancel, 0) = vtables::kCLogonStatusDialog_functor;
    Field<std::uint32_t>(cancel, 8) = lsd::kCloseOne;
    Field<std::uint32_t>(cancel, 12) = 0;
    Field<std::uint32_t>(cancel, 16) = 0;
    Field<std::uint32_t>(self, 0) = vtables::kCLogonStatusDialog;
    Field<std::uint32_t>(self, lsd::kGroupPart) = vtables::kCLogonStatusDialog_group;
    const std::int32_t displacement = Field<std::int32_t>(Field<std::uintptr_t>(self, lsd::kElementVbPtr), 4);
    Field<std::uint32_t>(self, lsd::kElementVbPtr + displacement) = vtables::kCLogonStatusDialog_element;
    const std::int32_t displacement2 = Field<std::int32_t>(Field<std::uintptr_t>(self, lsd::kElementVbPtr), 4);
    Field<std::int32_t>(self, displacement2) = displacement2 - lsd::kVtorDispBase;
    Field<std::uint32_t>(self, lsd::kCancelAction) = static_cast<std::uint32_t>(cancel);
    Field<std::uint32_t>(self, lsd::kPollAction) = static_cast<std::uint32_t>(poll);

    // 0x43a7f9..0x43a823: the text's format; the children.
    reinterpret_cast<ui::CStaticText*>(self + lsd::kStatusText)->SetFormat(lsd::kTextFormat);
    reinterpret_cast<ui::CScreenGroup*>(self + lsd::kGroupPart)
        ->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(self + lsd::kStatusText)));
    reinterpret_cast<ui::CScreenGroup*>(self + lsd::kGroupPart)
        ->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lsd::kCancel))));

    // 0x43a828..0x43a934: under the shared data's lock: the log-on name,
    // the connection, state 1 with its time.
    const std::uintptr_t shared = Field<std::uintptr_t>(self, lsd::kSharedData);
    std::uint32_t lock = 0;
    CallThis(lsd::kLockConstruct, Address(&lock), CallThis(lsd::kGetLock, shared));
    __try {
        msvc6::String_AssignSubstr(&Field<String>(shared, lsd::kSharedLogonName), nullptr, &nameCopy, 0,
                                   g_stringNpos.get());
        reinterpret_cast<MenuSharedData*>(Field<std::uintptr_t>(self, lsd::kSharedData))->ConnectToLobby();
        Field<std::int32_t>(self, lsd::kState) = lsd::kStateConnecting;
        Field<std::uint32_t>(self, lsd::kStateTime) = Now();
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 7
            reinterpret_cast<framework::CLock*>(&lock)->Unlock();
        }
    }
    reinterpret_cast<framework::CLock*>(&lock)->Unlock();

    ShowConnectingText(self);
    return self;
}

using LogonStatusConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                           std::uint32_t drawThread, std::uint32_t sharedData,
                                                           const String* name, const String* password,
                                                           std::uint32_t newPlayer, std::uint32_t remember,
                                                           std::uint32_t mostDerived);

S3RE_HOOK(0x0043a5a0, CLogonStatusDialog_Construct, LogonStatusConstructFn, Original_CLogonStatusDialog_Construct,
          CLogonStatusDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests: the scene kit (test/scene.h; heap, logs); every callee a
// logging stub except the string members (ours, on the scene heap).

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x400;       // the dialog (0x244 bytes)
constexpr std::size_t kVbTable = 0x100;    // this+4's table
constexpr std::size_t kButtonVbTable = 0x110;
constexpr std::size_t kGraphicsAt = 0x200;
constexpr std::size_t kShared = 0xa00;     // the CMenuSharedData (its +0x13c string)
constexpr std::size_t kNameAt = 0x900;
constexpr std::size_t kPasswordAt = 0x920;
constexpr std::size_t kTextAt = 0xe00;     // the text TextAddress returns
constexpr std::size_t kImageAt = 0xf00;    // GuiImagePointer's result

enum StubId : std::uint32_t {
    kIdElement = 0x30, kIdImage, kIdScale, kIdDialog, kIdVector, kIdText, kIdButton, kIdFormat, kIdAddChild,
    kIdGetLock, kIdLock, kIdUnlock, kIdConnect, kIdTextAddress, kIdSetText, kIdClock
};

std::uint32_t Norm(std::uint32_t value) { return scene::Norm(value); }
std::uint32_t NormP(const void* p) { return scene::Norm(scene::Address(p)); }

std::uint32_t g_clock = 0;
std::uint32_t __stdcall FakeTimeGetTime() {
    scene::Log({kIdClock});
    return g_clock += 1 + scene::Current().rng.Below(1000);
}

void LogText(const String* s) {
    std::uint32_t h = 2166136261u;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        h = (h ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    scene::Log({NormP(s->ptr), s->len, s->res, h});
}

std::uint32_t __fastcall ElementStub(void* self, void*) {
    scene::Log({kIdElement, NormP(self)});
    return 0;
}
std::uint32_t __fastcall ImageStub(void* self, void*, std::uint32_t* out, std::uint32_t id) {
    scene::Log({kIdImage, NormP(self), NormP(out), id});
    scene::Put32(kImageAt, scene::Current().rng.Next32());
    return scene::SceneAt(kImageAt);
}
std::uint32_t __fastcall ScaleStub(void* self, void*, Rect* out, std::uint32_t l, std::uint32_t t, std::uint32_t r,
                                   std::uint32_t b) {
    scene::Log({kIdScale, NormP(self), NormP(out), l, t, r, b});
    *out = Rect{l * 4, t * 4, r * 4 + 1, b * 4 + 2};
    return Address(out);
}
std::uint32_t __fastcall DialogStub(void* self, void*, Rect rect, std::uint32_t background, std::uint32_t most) {
    scene::Log({kIdDialog, NormP(self), rect.left, rect.top, rect.right, rect.bottom, background, most});
    return Address(self);
}
std::uint32_t __fastcall VectorStub(void* self, void*, std::uint32_t capacity) {
    scene::Log({kIdVector, NormP(self), capacity});
    std::memset(self, 0x5a, 0x14);
    return Address(self);
}
std::uint32_t __fastcall TextStub(void* self, void*, const Rect* rect, std::uint32_t id, std::uint32_t flags) {
    scene::Log({kIdText, NormP(self), rect->left, rect->top, rect->right, rect->bottom, id, flags});
    return Address(self);
}
std::uint32_t __fastcall ButtonStub(void* self, void*, const Rect* rect, std::uint32_t id, std::uint32_t a,
                                    std::uint32_t b, std::uint32_t c) {
    scene::Log({kIdButton, NormP(self), rect->left, rect->top, rect->right, rect->bottom, id, a, b, c});
    return Address(self);
}
std::uint32_t __fastcall FormatStub(void* self, void*, std::uint32_t format) {
    scene::Log({kIdFormat, NormP(self), format});
    return 0;
}
std::uint32_t __fastcall AddChildStub(void* self, void*, std::uint32_t child) {
    scene::Log({kIdAddChild, NormP(self), Norm(child)});
    return 0;
}
std::uint32_t __fastcall GetLockStub(void* self, void*) {
    scene::Log({kIdGetLock, NormP(self)});
    return scene::SceneAt(0x300);
}
std::uint32_t __fastcall LockStub(void* self, void*, std::uint32_t section) {
    scene::Log({kIdLock, NormP(self), Norm(section)});
    return Address(self);
}
std::uint32_t __fastcall UnlockStub(void* self, void*) {
    scene::Log({kIdUnlock, NormP(self)});
    return 0;
}
std::uint32_t __fastcall ConnectStub(void* self, void*) {
    // The name copied into the shared data, as the connection sees it.
    scene::Log({kIdConnect, NormP(self)});
    LogText(reinterpret_cast<const String*>(static_cast<std::uint8_t*>(self) + lsd::kSharedLogonName));
    return 0;
}
std::uint32_t __fastcall TextAddressStub(void* self, void*, std::uint32_t id, std::uint32_t n) {
    scene::Log({kIdTextAddress, NormP(self), id, n});
    return scene::Current().rng.Chance(1, 4) ? 0 : scene::SceneAt(kTextAt);
}
std::uint32_t __fastcall SetTextStub(void* self, void*, String text) {
    scene::Log({kIdSetText, NormP(self)});  // the allocator byte: see the header
    LogText(&text);
    msvc6::String_Tidy(&text, nullptr, 1);
    return 0;
}

void ConstructCompare(test::Context& ctx, LogonStatusConstructFn ours, int cases) {
    test::ScopedJump j1(lsd::kElementConstruct, reinterpret_cast<const void*>(&ElementStub));
    test::ScopedJump j2(lsd::kGuiImage, reinterpret_cast<const void*>(&ImageStub));
    test::ScopedJump j3(lsd::kScaleRect, reinterpret_cast<const void*>(&ScaleStub));
    test::ScopedJump j4(lsd::kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump j5(lsd::kBareVector, reinterpret_cast<const void*>(&VectorStub));
    test::ScopedJump j6(lsd::kTextConstruct, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump j7(lsd::kButtonConstruct, reinterpret_cast<const void*>(&ButtonStub));
    test::ScopedJump j8(lsd::kSetFormat, reinterpret_cast<const void*>(&FormatStub));
    test::ScopedJump j9(lsd::kAddChild, reinterpret_cast<const void*>(&AddChildStub));
    test::ScopedJump j10(lsd::kGetLock, reinterpret_cast<const void*>(&GetLockStub));
    test::ScopedJump j11(lsd::kLockConstruct, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j12(lsd::kLockDestruct, reinterpret_cast<const void*>(&UnlockStub));
    test::ScopedJump j13(lsd::kConnectToLobby, reinterpret_cast<const void*>(&ConnectStub));
    test::ScopedJump j14(lsd::kTextAddress, reinterpret_cast<const void*>(&TextAddressStub));
    test::ScopedJump j15(lsd::kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    const std::uint32_t fake = Address(reinterpret_cast<const void*>(&FakeTimeGetTime));
    test::PatchBytes(g_importTimeGetTime.address(), &fake, 4);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + lsd::kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, lsd::kVtorDispBase + 4 * fill.Below(16));
        scene::Put32(kThis + lsd::kCancel + lsd::kVbPtr, scene::SceneAt(kButtonVbTable));
        scene::Put32(kButtonVbTable + 4, 0x40 + 4 * fill.Below(16));
        scene::PutRandomString(fill, kNameAt, 0x1000);
        scene::PutRandomString(fill, kPasswordAt, 0x1100);
        scene::PutRandomString(fill, kShared + lsd::kSharedLogonName, 0x1200);
        scene::PutText(fill, kTextAt);
        // The shared data placed so that its log-on name is the dialog's own
        // name copy (the inlined assign's self-assignment branch) sometimes.
        const std::size_t shared = fill.Chance(1, 8) ? kThis + lsd::kName - lsd::kSharedLogonName : kShared;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t drawThread = fill.Next32();
        // The password: the name's string itself sometimes.
        const std::size_t password = fill.Chance(1, 8) ? kNameAt : kPasswordAt;
        const std::uint32_t newPlayer = fill.Next32();
        const std::uint32_t remember = fill.Next32();
        const std::uint32_t mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](LogonStatusConstructFn fn) {
            return scene::Run(initial, options, [&] {
                g_clock = 1000;
                const std::uintptr_t self = scene::SceneAt(kThis);
                return Norm(static_cast<std::uint32_t>(
                    fn(self, nullptr, scene::SceneAt(kGraphicsAt), drawThread, scene::SceneAt(shared),
                       reinterpret_cast<const String*>(scene::ScenePtr(kNameAt)),
                       reinterpret_cast<const String*>(scene::ScenePtr(password)), newPlayer, remember,
                       mostDerived)));
            });
        };
        const scene::Result a = run(Original_CLogonStatusDialog_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CLogonStatusDialog_Construct", i)) {
            break;
        }
    }
    test::UnpatchBytes(g_importTimeGetTime.address());
}

// Wrong: the remember flag lands in the newPlayer byte too.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                         std::uint32_t drawThread, std::uint32_t sharedData, const String* name,
                                         const String* password, std::uint32_t newPlayer, std::uint32_t remember,
                                         std::uint32_t mostDerived) {
    CLogonStatusDialog_Construct(self, edx, graphics, drawThread, sharedData, name, password, newPlayer, remember,
                                 mostDerived);
    Field<std::uint8_t>(self, lsd::kNewPlayer) = static_cast<std::uint8_t>(remember);
    return self;
}

}  // namespace

S3RE_TEST(LobbyLogonStatusDialog_MatchOriginal) {
    ConstructCompare(ctx, &CLogonStatusDialog_Construct, 1500);
}

S3RE_TEST(LobbyLogonStatusDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ConstructCompare(probe, &WrongConstruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
