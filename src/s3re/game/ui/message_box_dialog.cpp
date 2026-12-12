// Menus::priv::CMessageBox::CMessageBox (0x004927e0; Dirk\netdialogs.cpp,
// wip/r19-part5). thiscall (graphics, title, text, flags, mostDerived)
// ret 0x14; title and text are `const std::string*`. EAX = this.
//
//   most derived: vbptrs +4 = 0x6583cc, +0x3c = 0x6583c4, the virtual base
//     CScreenElement() 0x415610 at +0xf4 (EH state 0);
//   CDialog(rect {200, 160, 600, 360}, *graphics->GuiImagePointer(0x20010),
//     not most derived) 0x427850 (state 1); the rectangles all come from
//     Lobby_ScaleBy4 0x44c450 (a stack local, contents compared);
//   +0xc0 = text (the caller's string, written back by OnOk), +0xc4..+0xd0
//     = 0, the OK functor at +0xd8 (vtable 0x6583c0, this, OnOk 0x492d40,
//     0, 0); the vtables (+0 0x6583b8, +0x38 0x6583ac, element 0x658328)
//     and the vtordisp (displacement - 0xf0);
//   flags & 1: +0xc8 = new(0x94) CTextButton(&{480, 316, 580, 340},
//     0x90078, 0, 0x20001, 1) 0x41b640 (state 2 around it), its +0x38 =
//     the OK functor, AddChild(its element), SetDefaultButton;
//   flags & 2: +0xcc = new(0x94) CTextButton({360, 316, 460, 340},
//     0x90079, ...) (state 3), its +0x44 = 2, AddChild, SetCancelButton;
//   flags & 4: +0xd0 = new(0x90) CEditControl({220, 276, 580, 300},
//     string(*text, 0, npos) 0x408cc0 by value, 1) 0x418820 (state 4; the
//     callee destroys the string), ASSERT(lpInput) line 4981, AddChild(its
//     element), +0xb4 = *GuiImagePointer(0x20011), flags 8 / 0x10 / 0x20
//     set its bytes +0x45 / +0x46 / +0x47, its element's slot 6 (0); then
//     new(0x44) CStaticText(&{220, 180, 580, 260}, title, 0x24) 0x41c3e0
//     (state 6); without the input field the text is {220, 180, 580, 300}
//     (state 7);
//   +0xc4 = the text, ASSERT(lpText) line 5000, SetFormat(16) 0x41ca50, its
//     slot 6 (1), AddChild(the text); with an input field its element's
//     slot 3 (0) (probably SetFocus).
// Unwinding (funcinfo 0x67a368): states 2, 3, 4, 6, 7 operator delete the
// block being constructed (state 5, the string temporary, is never
// entered), 1 ~CDialog (0x42a0a0 on +0xc4), 0 with the base built
// ~CScreenElement (0x4156b0 on +0xf4). Ours does the same in a __finally.

#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* __fastcall String_FromSubstrDefault(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(void* self, void*, std::uint32_t out, std::uint32_t id);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/controls.cpp
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CStaticText_SetFormat(std::uintptr_t self, void*, std::uint32_t format);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(std::uintptr_t self, void*, std::uint32_t child);
// ui/ui_static_text.cpp
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);

namespace {

constexpr std::uintptr_t kElementConstruct = 0x00415610;  // CScreenElement::CScreenElement() (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;    // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;   // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kDialogConstruct = 0x00427850;   // CDialog::CDialog (ours)
constexpr std::uintptr_t kDialogDestroy = 0x0042a0a0;     // CDialog::~CDialog (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;       // operator new (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;    // operator delete (ours)
constexpr std::uintptr_t kTextButtonConstruct = 0x0041b640;  // CTextButton::CTextButton(text id) (ours)
constexpr std::uintptr_t kStringSubstr = 0x00408cc0;      // std::string(x, pos, n) (ours)
constexpr std::uintptr_t kEditConstruct = 0x00418820;     // CEditControl::CEditControl (ours)
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;  // CStaticText::CStaticText (ours)
constexpr std::uintptr_t kSetFormat = 0x0041ca50;         // CStaticText::SetFormat (ours)
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;  // CDialog::SetDefaultButton (ours)
constexpr std::uintptr_t kSetCancelButton = 0x00427930;   // CDialog::SetCancelButton (ours)
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;     // CScreenGroup::AddChild (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kOnOk = 0x00492d40;              // CMessageBox::OnOk (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kInputImage = 0xb4;
constexpr std::size_t kText = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kTextControl = 0xc4;
constexpr std::size_t kOkButton = 0xc8;
constexpr std::size_t kCancelButton = 0xcc;
constexpr std::size_t kInputField = 0xd0;
constexpr std::size_t kOkFunctor = 0xd8;  // vtable, dialog, member function, 0, 0
constexpr std::size_t kElement = 0xf4;
constexpr std::int32_t kVtorDispBase = 0xf0;

constexpr std::size_t kButtonFunctor = 0x38;  // CTextButton: its callback object
constexpr std::size_t kButtonKind = 0x44;     // CTextButton: 2 for the cancel button
constexpr std::uint32_t kCancelKind = 2;
constexpr std::size_t kEditFlags = 0x45;      // CEditControl: three option bytes +0x45..+0x47

constexpr std::uint32_t kBoxImage = 0x20010;    // GUI group 2, frame 16
constexpr std::uint32_t kInputImageId = 0x20011;  // GUI group 2, frame 17
constexpr std::uint32_t kButtonSize = 0x94;
constexpr std::uint32_t kEditSize = 0x90;
constexpr std::uint32_t kStaticTextSize = 0x44;
constexpr std::uint32_t kOkTextId = 0x90078;  // raw-ok: a text id (group 9, text 0x78), not an offset
constexpr std::uint32_t kCancelTextId = 0x90079;  // raw-ok: a text id
constexpr std::uint32_t kButtonFile = 0x20001;
constexpr std::uint32_t kTextFont = 0x24;
constexpr std::uint32_t kTextFormat = 16;
constexpr std::uint32_t kNpos = 0xffffffffu;
constexpr std::uint32_t kLpInputLine = 4981;
constexpr std::uint32_t kLpTextLine = 5000;
constexpr std::size_t kSlotShow = 6;   // the element's virtual slot 6 (bool), probably Show / Enable
constexpr std::size_t kSlotFocus = 3;  // slot 3 (0), probably SetFocus

enum : std::uint32_t {
    kFlagOk = 1,
    kFlagCancel = 2,
    kFlagInput = 4,
    kFlagInputOption0 = 8,
    kFlagInputOption1 = 16,
    kFlagInputOption2 = 32,
};

// Lobby_ScaleBy4: the layout is in units of 4 pixels.
constexpr RECT Scaled(LONG left, LONG top, LONG right, LONG bottom) {
    return RECT{left * 4, top * 4, right * 4, bottom * 4};
}

struct StringBytes {  // a std::string passed by value (MSVC 6 layout, 16 bytes)
    std::uint32_t words[4];
};

std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's and its controls' fields
}
std::uint8_t& Byte(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint8_t*>(self + offset);  // raw-ok: the edit control's option bytes
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using EditFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect, StringBytes text,
                                          std::uint32_t mostDerived);
using DeleteFn = void(__cdecl*)(std::uintptr_t block);
using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line);

template <typename F>
std::uint32_t Call0(F fn, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(fn)(self, nullptr);
}
template <typename F>
void Call1(F fn, std::uintptr_t self, std::uintptr_t a) {
    reinterpret_cast<Thiscall1>(fn)(self, nullptr, static_cast<std::uint32_t>(a));
}

std::int32_t Displacement(std::uintptr_t vbptrAt) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(vbptrAt, 0)))[1];
}

// A control's CScreenElement part (vbptr +4); null for a null control.
std::uintptr_t ElementOf(std::uintptr_t control) {
    return control == 0 ? 0 : control + kElementVbPtr + static_cast<std::size_t>(Displacement(control + kElementVbPtr));
}

std::uint32_t GuiImage(std::uintptr_t graphics, std::uint32_t id) {
    std::uint32_t out = 0;
    const auto* image = reinterpret_cast<const std::uint32_t*>(
        static_cast<std::uintptr_t>(S3RE_CALL(kGuiImagePointer, CGraphicsData_GuiImagePointer)(
            reinterpret_cast<void*>(graphics), nullptr,
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&out)), id)));
    return *image;
}

std::uintptr_t New(std::uint32_t size) {
    return reinterpret_cast<std::uintptr_t>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(size));
}

void VirtualCall(std::uintptr_t object, std::size_t slot, std::uint32_t argument) {
    const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(Field(object, 0)));
    reinterpret_cast<Thiscall1>(vtable[slot])(object, nullptr, argument);
}

void Unwind(std::uintptr_t self, int state, bool builtBase, std::uintptr_t pending) {
    if (state >= 2) {  // 2, 3, 4, 6, 7: the block being constructed
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(pending);
    }
    if (state >= 1) {
        Call0(S3RE_CALL(kDialogDestroy, CDialog_Destroy), self + kDialogEnd);
    }
    if (state >= 0 && builtBase) {
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self + kElement);
    }
}

}  // namespace

std::uintptr_t __fastcall CMessageBox_Construct(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                std::uintptr_t title, std::uintptr_t text, std::uint32_t flags,
                                                std::uint32_t mostDerived);
using MessageBoxConstructFn = decltype(&CMessageBox_Construct);

S3RE_HOOK(0x004927e0, CMessageBox_Construct, MessageBoxConstructFn, Original_CMessageBox_Construct,
          CMessageBox_Construct);

// Purpose: Builds the menus' message box: a title text, optionally an OK
// and a Cancel button and an input field whose text OK writes back into
// the caller's string (flags 1, 2, 4; flags 8..32 are input field options).
std::uintptr_t __fastcall CMessageBox_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                std::uintptr_t title, std::uintptr_t text, std::uint32_t flags,
                                                std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    volatile std::uintptr_t pending = 0;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCMessageBox;
            Field(self, kGroupVbPtr) = vbtables::kCMessageBox_group;
            Call0(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        const std::uint32_t background = GuiImage(graphics, kBoxImage);
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, Scaled(50, 40, 150, 90), background, 0);
        Field(self, kText) = static_cast<std::uint32_t>(text);
        Field(self, kTextControl) = 0;
        Field(self, kOkButton) = 0;
        Field(self, kCancelButton) = 0;
        Field(self, kInputField) = 0;
        Field(self, kOkFunctor) = vtables::kCMessageBoxOkFunctor;
        Field(self, kOkFunctor + 4) = static_cast<std::uint32_t>(self);
        Field(self, kOkFunctor + 8) = static_cast<std::uint32_t>(kOnOk);
        Field(self, kOkFunctor + 12) = 0;
        Field(self, kOkFunctor + 16) = 0;
        state = 1;
        Field(self, 0) = vtables::kCMessageBox;
        Field(self, kGroupPart) = vtables::kCMessageBox_group;
        Field(self, kElementVbPtr + static_cast<std::size_t>(Displacement(self + kElementVbPtr))) =
            vtables::kCMessageBox_element;
        const std::int32_t displacement = Displacement(self + kElementVbPtr);
        Field(self, static_cast<std::size_t>(displacement)) = static_cast<std::uint32_t>(displacement - kVtorDispBase);

        if ((flags & kFlagOk) != 0) {  // 0x492909
            const std::uintptr_t block = New(kButtonSize);
            pending = block;
            state = 2;
            std::uintptr_t button = 0;
            if (block != 0) {
                const RECT rect = Scaled(120, 79, 145, 85);
                button = S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId)(block, nullptr, &rect, kOkTextId,
                                                                                      0, kButtonFile, 1);
            }
            Field(self, kOkButton) = static_cast<std::uint32_t>(button);
            Field(button, kButtonFunctor) = static_cast<std::uint32_t>(self + kOkFunctor);
            state = 1;
            Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart,
                  ElementOf(Field(self, kOkButton)));
            Call1(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, Field(self, kOkButton));
        }
        if ((flags & kFlagCancel) != 0) {  // 0x49299d
            const std::uintptr_t block = New(kButtonSize);
            pending = block;
            state = 3;
            std::uintptr_t button = 0;
            if (block != 0) {
                const RECT rect = Scaled(90, 79, 115, 85);
                button = S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId)(block, nullptr, &rect,
                                                                                      kCancelTextId, 0, kButtonFile, 1);
            }
            Field(self, kCancelButton) = static_cast<std::uint32_t>(button);
            Field(button, kButtonKind) = kCancelKind;
            state = 1;
            Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart,
                  ElementOf(Field(self, kCancelButton)));
            Call1(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, Field(self, kCancelButton));
        }
        std::uintptr_t textControl = 0;
        if ((flags & kFlagInput) != 0) {  // 0x492a32
            const std::uintptr_t block = New(kEditSize);
            pending = block;
            state = 4;
            std::uintptr_t edit = 0;
            if (block != 0) {
                StringBytes copy;
                S3RE_CALL(kStringSubstr, msvc6::String_FromSubstrDefault)(
                    reinterpret_cast<msvc6::String*>(reinterpret_cast<std::uintptr_t>(&copy)), nullptr,
                    reinterpret_cast<const msvc6::String*>(static_cast<std::uint32_t>(text)), 0, kNpos);
                edit = S3RE_CALL_AS(kEditConstruct, CEditControl_Construct, EditFn)(block, nullptr,
                                                                                    Scaled(55, 69, 145, 75), copy, 1);
            }
            state = 1;
            Field(self, kInputField) = static_cast<std::uint32_t>(edit);
            if (edit == 0) {
                S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpInput, texts::kNetdialogsFile,
                                                                     kLpInputLine);
            }
            Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart,
                  ElementOf(Field(self, kInputField)));
            Field(self, kInputImage) = GuiImage(graphics, kInputImageId);
            if ((flags & kFlagInputOption0) != 0) {
                Byte(Field(self, kInputField), kEditFlags) = 1;
            }
            if ((flags & kFlagInputOption1) != 0) {
                Byte(Field(self, kInputField), kEditFlags + 1) = 1;
            }
            if ((flags & kFlagInputOption2) != 0) {
                Byte(Field(self, kInputField), kEditFlags + 2) = 1;
            }
            VirtualCall(ElementOf(Field(self, kInputField)), kSlotShow, 0);
            const std::uintptr_t textBlock = New(kStaticTextSize);
            pending = textBlock;
            state = 6;
            if (textBlock != 0) {
                const RECT rect = Scaled(55, 45, 145, 65);
                textControl = reinterpret_cast<std::uint32_t>(S3RE_CALL(kStaticTextConstruct, CStaticText_Construct)(
                    reinterpret_cast<void*>(textBlock), nullptr, &rect, reinterpret_cast<const msvc6::String*>(title),
                    kTextFont));
            }
        } else {  // 0x492b8e
            const std::uintptr_t textBlock = New(kStaticTextSize);
            pending = textBlock;
            state = 7;
            if (textBlock != 0) {
                const RECT rect = Scaled(55, 45, 145, 75);
                textControl = reinterpret_cast<std::uint32_t>(S3RE_CALL(kStaticTextConstruct, CStaticText_Construct)(
                    reinterpret_cast<void*>(textBlock), nullptr, &rect, reinterpret_cast<const msvc6::String*>(title),
                    kTextFont));
            }
        }
        state = 1;
        Field(self, kTextControl) = static_cast<std::uint32_t>(textControl);
        if (textControl == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpText, texts::kNetdialogsFile, kLpTextLine);
        }
        Call1(S3RE_CALL(kSetFormat, CStaticText_SetFormat), Field(self, kTextControl), kTextFormat);
        VirtualCall(Field(self, kTextControl), kSlotShow, 1);
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart, Field(self, kTextControl));
        if (Field(self, kInputField) != 0) {
            VirtualCall(ElementOf(Field(self, kInputField)), kSlotFocus, 0);
        }
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, state, builtBase, pending);
        }
    }
    return self;
}

// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): every callee a recording stub;
// operator new hands out blocks in the buffer, the control constructor
// stubs give them a vbptr / vtable leading to the kit's recording vtable.
// The element's vbtable either the class's own (most derived) or one in
// the buffer. One case in three makes the n-th recorded call throw a game
// exception (Win32::ThrowOutOfMemory, real): the unwind actions are
// compared through the destructor / delete stubs' calls. A null block
// from operator new is not tested (both crash on the button's field).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kHeap = 0x2000;      // operator new's blocks (0x100 each)
constexpr std::size_t kGraphics = 0x3000;  // only passed on
constexpr std::size_t kTitle = 0x3100;     // only passed on
constexpr std::size_t kCallerText = 0x3200;

int g_calls = 0;
int g_throwAt = -1;
int g_blocks = 0;
std::size_t g_nextSlot = 4;  // vbtable slots for the new controls

std::uint8_t* Buffer() { return reinterpret_cast<std::uint8_t*>(kit::Current().base); }

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_calls++ == g_throwAt) {
        reinterpret_cast<ThrowFn>(kThrowOutOfMemory)("x", "y", 1);
    }
    if (call.callee == kOperatorNew) {
        return static_cast<std::uint32_t>(kit::Current().base + kHeap + 0x100 * static_cast<std::size_t>(g_blocks++));
    }
    return (call.callee * 2654435761u) ^ call.self;
}

std::uint32_t __fastcall GuiImageStub(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t values[2] = {out, id};
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(out)) =
        kit::Record(kGuiImagePointer, self, values, 2, false);
    return out;
}
std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
}
// A control with a vbptr at +4 (its element in the buffer, fake vtable).
void GiveElement(std::uint32_t self) {
    kit::VbPtr(Buffer(), self - kit::Current().base + kElementVbPtr, 0x60, g_nextSlot++);
}
std::uint32_t __fastcall TextButtonStub(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t textId,
                                        std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived) {
    const std::uint32_t values[5] = {rect, textId, toggle, file, mostDerived};
    kit::Record(kTextButtonConstruct, self, values, 5, true);
    GiveElement(self);
    return self;
}
std::uint32_t __fastcall StringStub(std::uint32_t self, void*, std::uint32_t x, std::uint32_t pos, std::uint32_t n) {
    const std::uint32_t values[3] = {x, pos, n};
    const std::uint32_t hash = kit::Record(kStringSubstr, self, values, 3, false);
    auto* words = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self));
    words[0] = hash;
    words[1] = kit::Normalize(x);
    words[2] = pos;
    words[3] = n;
    return self;
}
std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, StringBytes text, std::uint32_t mostDerived) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect.left),
                                     static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right),
                                     static_cast<std::uint32_t>(rect.bottom),
                                     text.words[0],
                                     text.words[1] ^ (text.words[2] * 31),
                                     text.words[3],
                                     mostDerived};
    kit::Record(kEditConstruct, self, values, 8, false);
    GiveElement(self);
    return self;
}
std::uint32_t __fastcall StaticTextStub(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t title,
                                        std::uint32_t font) {
    const std::uint32_t values[3] = {rect, title, font};
    kit::Record(kStaticTextConstruct, self, values, 3, true);
    kit::FakeObject(Buffer(), self - kit::Current().base);
    return self;
}

template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        return 0xdead;
    }
    return 0;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    if (r.Chance(1, 2)) {
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCMessageBox);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
}

struct Args {
    std::uint32_t flags, most;
    int throwAt;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.flags = r.Chance(1, 8) ? r.Next32() : r.Below(64);
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(26)) : -1;
    return args;
}

void Reset(const Args& args) {
    g_calls = 0;
    g_throwAt = args.throwAt;
    g_blocks = 0;
    g_nextSlot = 4;
}

void CompareAll(test::Context& ctx, MessageBoxConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kSetDefaultButton, 1>()
        .This<kSetCancelButton, 1>()
        .This<kGroupAddChild, 1>()
        .This<kSetFormat, 1>()
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>();
    test::ScopedJump image(kGuiImagePointer, reinterpret_cast<const void*>(&GuiImageStub));
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump button(kTextButtonConstruct, reinterpret_cast<const void*>(&TextButtonStub));
    test::ScopedJump string(kStringSubstr, reinterpret_cast<const void*>(&StringStub));
    test::ScopedJump edit(kEditConstruct, reinterpret_cast<const void*>(&EditStub));
    test::ScopedJump label(kStaticTextConstruct, reinterpret_cast<const void*>(&StaticTextStub));
    kit::Compare(
        ctx, "CMessageBox", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            Reset(args);
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = Original_CMessageBox_Construct(base + kThis, nullptr, base + kGraphics, base + kTitle,
                                                     base + kCallerText, args.flags, args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            Reset(args);
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = ours(base + kThis, nullptr, base + kGraphics, base + kTitle, base + kCallerText, args.flags,
                           args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the cancel button's kind (+0x44) not 2.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics, std::uintptr_t title,
                                         std::uintptr_t text, std::uint32_t flags, std::uint32_t mostDerived) {
    const std::uintptr_t result = CMessageBox_Construct(self, edx, graphics, title, text, flags, mostDerived);
    if (Field(self, kCancelButton) != 0) {
        Field(Field(self, kCancelButton), kButtonKind) = 3;
    }
    return result;
}

}  // namespace

S3RE_TEST(MessageBoxDialog_MatchOriginal) {
    CompareAll(ctx, &CMessageBox_Construct, 600);
}

S3RE_TEST(MessageBoxDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
