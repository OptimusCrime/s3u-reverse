// The draw-data buffer (DrawData, 0xc7720 bytes; Volker\LogicDraw.cpp) that
// CLogicThread::PrepareDrawData (0x51f110) allocates for its +0x3d0 and fills
// for the draw thread.
//
// DrawData::DrawData (0x00523480): () thiscall, EAX = this. Constructs the
//   members that need it, in this order: 16 std::strings at +0xc65c0 and 20
//   message lines (0x1c bytes, a std::string first) at +0xc66d8, both
//   through the CRT's `eh vector constructor iterator` (0x61ff7f) with the
//   element constructor 0x523540; the std::string at +0xc66c0 inlined; 100
//   effect draw records (DrawExtraSprite::DrawExtraSprite 0x5437b0) at +0xc690c;
//   then +0x2ec = 0. Everything else keeps the heap block's bytes.
//   Known difference: the allocator byte of the string at +0xc66c0 comes
//   from an uninitialized local of the original's frame (the string lives on
//   in the object); ours writes 0 (docs/reimplementation_notes.md, case b).
//   The vector iterator only adds exception unwinding (the element
//   constructor can't throw), so ours calls the element constructor in a
//   loop.
// std::string::string_empty (0x00523540): () thiscall, EAX = this: an empty
//   string whose allocator byte is the high byte of `this` (the compiler's
//   `push ecx` spill slot doubles as the empty allocator: [esp+3] is ECX's
//   top byte), ptr/len/res = 0. Element constructor of DrawData's string
//   arrays, also used by the lobby, the CD prompt, ProcessEvents and
//   CGraphicsData::Open.

#include "game/call.h"
#include "game/graphics/draw_data_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void*);  // below
msvc6::WString* __fastcall WString_EmptyHighByteAllocator(msvc6::WString* self, void*);  // below (the same code)
DrawExtraSprite* __fastcall DrawExtraSprite_Construct(DrawExtraSprite* self, void*);  // graphics/graphics_helpers.cpp

namespace {

constexpr std::uintptr_t kRecordConstruct = 0x005437b0;  // DrawExtraSprite::DrawExtraSprite (verified)

}  // namespace

DrawDataView* __fastcall DrawData_Construct(DrawDataView* self, void* edx);
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void* edx);

using DrawDataConstructFn = decltype(&DrawData_Construct);
S3RE_HOOK(0x00523480, DrawData_Construct, DrawDataConstructFn, Original_DrawData_Construct, DrawData_Construct);
using StringEmptyFn = decltype(&String_EmptyHighByteAllocator);
S3RE_HOOK(0x00523540, String_EmptyHighByteAllocator, StringEmptyFn, Original_String_EmptyHighByteAllocator,
          String_EmptyHighByteAllocator);

// Purpose: Makes an empty std::string (the element constructor of string
// arrays in several classes).
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void* /*edx*/) {
    self->allocator = msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High);
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    return self;
}

// std::wstring's empty constructor: the same code as std::string's, which
// the linker folded.
msvc6::WString* __fastcall WString_EmptyHighByteAllocator(msvc6::WString* self, void* /*edx*/) {
    self->allocator = msvc6::AllocatorByteFrom(self, msvc6::LeftoverByte::High);
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    return self;
}
S3RE_FOLDED(0x00523540, String_EmptyHighByteAllocator, WString_EmptyHighByteAllocator);

// Purpose: Prepares a new draw-data buffer, which the logic thread fills
// with what the draw thread shows next (texts, messages, effects).
DrawDataView* __fastcall DrawData_Construct(DrawDataView* self, void* /*edx*/) {
    for (auto& slot : self->panel_captions) {
        for (msvc6::String& caption : slot) {
            S3RE_CALL(0x00523540, String_EmptyHighByteAllocator)(&caption, nullptr);
        }
    }
    msvc6::WString& header = self->message_header.text;
    header.allocator = 0;  // (an uninitialized local in the original)
    header.ptr = nullptr;
    header.len = 0;
    header.res = 0;
    for (MessageLine& line : self->messages) {
        S3RE_CALL(0x00523540, WString_EmptyHighByteAllocator)(&line.text, nullptr);
    }
    for (DrawExtraSprite& record : self->extras) {
        S3RE_CALL(kRecordConstruct, DrawExtraSprite_Construct)(&record, nullptr);
    }
    self->unk2ec = 0;
    return self;
}

// For the emulator's self-test (and the wrong-implementation check below):
// leaves the text pointer of the string at +0xc66c0 alone, next to the
// allocator byte the comparisons leave out.
DrawDataView* __fastcall WrongDrawDataConstruct(DrawDataView* self, void* edx) {
    char16_t* const ptr = self->message_header.text.ptr;
    DrawData_Construct(self, edx);
    self->message_header.text.ptr = ptr;
    return self;
}

}  // namespace s3re::game
