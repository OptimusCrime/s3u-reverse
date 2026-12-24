#pragma once

// Logging stubs of the UI callees of dialog constructors, for in-process
// tests on the scene kit (test/scene.h; r20-part1: the lobby dialogs).
// Each stub logs (id, `this` and its arguments normalized: scene and heap
// addresses as offsets, stack addresses as one marker); rectangles passed
// by address or by value are logged by contents, strings passed by value
// by contents (allocator byte, length, capacity, a hash of the text) and
// then released as the real callee would (their buffers are on the scene
// heap). A test installs the stubs it needs with test::ScopedJump.

#include "game/call.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>

#if S3RE_WITH_TESTS
namespace s3re::game::ui::dialog_stubs {

namespace scene = test::scene;
using msvc6::String;

// The callees (S3.EXE addresses).
S3RE_CODE_CONSTANT std::uintptr_t kElementConstruct = S3RE_CODE(0x00415610, CScreenElement_Construct);  // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);          // CGraphicsData::GuiImagePointer(out, id)
S3RE_CODE_CONSTANT std::uintptr_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);         // Lobby_ScaleBy4_44c450(out, l, t, r, b)
constexpr std::uint32_t kDialogConstruct = 0x00427850;   // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uintptr_t kTextConstruct = S3RE_CODE(0x0041c680, CStaticText_ConstructTextId);     // CStaticText::CStaticText_textId(&rect, id, flags)
S3RE_CODE_CONSTANT std::uintptr_t kButtonConstruct = S3RE_CODE(0x0041b640, CTextButton_ConstructTextId);   // CTextButton::CTextButton_textId(&rect, id, a, b, c)
constexpr std::uint32_t kEditConstruct = 0x00418820;     // CEditControl::CEditControl(rect, string, mostDerived)
S3RE_CODE_CONSTANT std::uintptr_t kSetFormat = S3RE_CODE(0x0041ca50, CStaticText_SetFormat);         // CStaticText::SetFormat
S3RE_CODE_CONSTANT std::uintptr_t kSetFontType = S3RE_CODE(0x0041ca60, CStaticText_SetFontType);       // CStaticText::SetFontType
S3RE_CODE_CONSTANT std::uintptr_t kAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild
S3RE_CODE_CONSTANT std::uintptr_t kSetMaxLength = S3RE_CODE(0x00418e50, CEditControl_SetMaxLength);      // CEditControl::SetMaxLength
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);       // CEditControl::SetText(const string*)
S3RE_CODE_CONSTANT std::uintptr_t kSetDefaultButton = S3RE_CODE(0x00427920, CDialog_SetDefaultButton);  // CDialog::SetDefaultButton
S3RE_CODE_CONSTANT std::uintptr_t kSetCancelButton = S3RE_CODE(0x00427930, CDialog_SetCancelButton);   // CDialog::SetCancelButton
S3RE_CODE_CONSTANT std::uintptr_t kSetTooltip = S3RE_CODE(0x00418330, CControl_SetTooltipTextId);        // CControl::SetTooltipTextId
S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);        // CButton::SetChecked
constexpr std::uint32_t kStaticSetText = 0x0041c810;     // CStaticText::SetText(string by value)
S3RE_CODE_CONSTANT std::uintptr_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);       // CGraphicsData::TextAddress(id, n)

enum Id : std::uint32_t {
    kIdElement = 0x5100, kIdImage, kIdScale, kIdDialog, kIdText, kIdButton, kIdEdit, kIdFormat, kIdFontType,
    kIdAddChild, kIdMaxLength, kIdEditSetText, kIdDefault, kIdCancel, kIdTooltip, kIdChecked, kIdStaticSetText,
    kIdTextAddress
};

struct Rect {
    std::uint32_t left, top, right, bottom;
};

// Where the stubs put their results (scene offsets).
constexpr std::size_t kTextAt = 0x3e00;   // the text TextAddress returns (scene::PutText it)

inline std::uint32_t Norm(std::uint32_t value) { return scene::Norm(value); }
inline std::uint32_t NormP(const void* p) { return scene::Norm(scene::Address(p)); }

// A string by contents (not its address).
inline void LogString(const String* s, bool allocator = true) {
    std::uint32_t h = 2166136261u;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        h = (h ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    scene::Log({allocator ? s->allocator : 0u, NormP(s->ptr), s->len, s->res, h});
}

inline std::uint32_t __fastcall ElementStub(void* self, void*) {
    scene::Log({kIdElement, NormP(self)});
    return scene::Address(self);
}
// As the real one: the image pointer written to *out, EAX = out.
inline std::uint32_t __fastcall ImageStub(void* self, void*, std::uint32_t* out, std::uint32_t id) {
    scene::Log({kIdImage, NormP(self), NormP(out), id});
    *out = scene::Current().rng.Next32();
    return scene::Address(out);
}
// (a static function: `this` isn't passed by every caller, nor read)
inline std::uint32_t __fastcall ScaleStub(void*, void*, Rect* out, std::uint32_t l, std::uint32_t t,
                                          std::uint32_t r, std::uint32_t b) {
    scene::Log({kIdScale, NormP(out), l, t, r, b});
    *out = Rect{l * 4, t * 4, r * 4 + 1, b * 4 + 2};
    return scene::Address(out);
}
// CStaticText(const RECT*, const string&, flags) 0x41c3e0 (the string's
// allocator byte compared when g_textStringAllocatorKnown).
S3RE_CODE_CONSTANT std::uintptr_t kTextConstructString = S3RE_CODE(0x0041c3e0, CStaticText_Construct);
inline bool g_textStringAllocatorKnown = true;
inline std::uint32_t __fastcall TextStringStub(void* self, void*, const Rect* rect, const String* text,
                                               std::uint32_t flags) {
    scene::Log({kIdText, NormP(self), rect->left, rect->top, rect->right, rect->bottom, NormP(text), flags});
    LogString(text, g_textStringAllocatorKnown);
    return scene::Address(self);
}
inline std::uint32_t __fastcall DialogStub(void* self, void*, Rect rect, std::uint32_t background,
                                           std::uint32_t most) {
    scene::Log({kIdDialog, NormP(self), rect.left, rect.top, rect.right, rect.bottom, background, most});
    return scene::Address(self);
}
inline std::uint32_t __fastcall TextStub(void* self, void*, const Rect* rect, std::uint32_t id,
                                         std::uint32_t flags) {
    scene::Log({kIdText, NormP(self), rect->left, rect->top, rect->right, rect->bottom, id, flags});
    return scene::Address(self);
}
inline std::uint32_t __fastcall ButtonStub(void* self, void*, const Rect* rect, std::uint32_t id, std::uint32_t a,
                                           std::uint32_t b, std::uint32_t c) {
    scene::Log({kIdButton, NormP(self), rect->left, rect->top, rect->right, rect->bottom, id, a, b, c});
    return scene::Address(self);
}
inline std::uint32_t __fastcall EditStub(void* self, void*, Rect rect, String text, std::uint32_t most) {
    scene::Log({kIdEdit, NormP(self), rect.left, rect.top, rect.right, rect.bottom, most});
    LogString(&text);
    msvc6::String_Tidy(&text, nullptr, 1);  // the callee owns the copy
    return scene::Address(self);
}
inline std::uint32_t __fastcall FormatStub(void* self, void*, std::uint32_t format) {
    scene::Log({kIdFormat, NormP(self), format});
    return 0;
}
inline std::uint32_t __fastcall FontTypeStub(void* self, void*, std::uint32_t type) {
    scene::Log({kIdFontType, NormP(self), type});
    return 0;
}
inline std::uint32_t __fastcall AddChildStub(void* self, void*, std::uint32_t child) {
    scene::Log({kIdAddChild, NormP(self), Norm(child)});
    return 0;
}
inline std::uint32_t __fastcall MaxLengthStub(void* self, void*, std::uint32_t n) {
    scene::Log({kIdMaxLength, NormP(self), n});
    return 0;
}
inline std::uint32_t __fastcall EditSetTextStub(void* self, void*, const String* text) {
    scene::Log({kIdEditSetText, NormP(self), NormP(text)});
    LogString(text);
    return 0;
}
inline std::uint32_t __fastcall DefaultStub(void* self, void*, std::uint32_t button) {
    scene::Log({kIdDefault, NormP(self), Norm(button)});
    return 0;
}
inline std::uint32_t __fastcall CancelStub(void* self, void*, std::uint32_t button) {
    scene::Log({kIdCancel, NormP(self), Norm(button)});
    return 0;
}
inline std::uint32_t __fastcall TooltipStub(void* self, void*, std::uint32_t id) {
    scene::Log({kIdTooltip, NormP(self), id});
    return 0;
}
inline std::uint32_t __fastcall CheckedStub(void* self, void*, std::uint32_t checked) {
    scene::Log({kIdChecked, NormP(self), checked & 0xff});  // a bool: the low byte
    return 0;
}
// `allocatorKnown`: whether the argument's allocator byte is compared.
inline bool g_staticTextAllocatorKnown = true;
inline std::uint32_t __fastcall StaticSetTextStub(void* self, void*, String text) {
    scene::Log({kIdStaticSetText, NormP(self)});
    LogString(&text, g_staticTextAllocatorKnown);
    msvc6::String_Tidy(&text, nullptr, 1);
    return 0;
}
inline std::uint32_t __fastcall TextAddressStub(void* self, void*, std::uint32_t id, std::uint32_t n) {
    scene::Log({kIdTextAddress, NormP(self), id, n});
    return scene::Current().rng.Chance(1, 4) ? 0 : scene::SceneAt(kTextAt);
}

// A vbptr at `offset` (scene) leading to a vbtable at `table` whose entry
// [1] is `displacement`; the virtual base gets the scene's fake thiscall
// vtable (its calls logged by slot).
inline void VbPtr(std::size_t offset, std::size_t table, std::int32_t displacement) {
    scene::Put32(offset, scene::SceneAt(table));
    scene::Put32(table + 4, static_cast<std::uint32_t>(displacement));
    scene::Put32(offset + displacement, scene::ThisVtableAddress());
}

}  // namespace s3re::game::ui::dialog_stubs
#endif  // S3RE_WITH_TESTS
