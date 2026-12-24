#pragma once

// Dirk::CTextSurface (Dirk\Text.cpp, text_surface.cpp): the 1-bit GDI
// surface the panel texts are drawn into, and its functions.

#include "game/framework/thread_layout.h"
#include "game/graphics/gfx_records.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_skip_list.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

using TextRect = gfx::ClipRect;
static_assert(sizeof(TextRect) == 16);

// RTTI base: Win32::CObject (re/classes.json).
struct CTextSurface : framework::CObject {
    CTextSurface();                          // 0x4a77c0
    CTextSurface(const CTextSurface&) = delete;
    virtual ~CTextSurface() noexcept(false);  // 0x4a7860; slot 0: 0x4a7840

    // vptr +0x00 (CObject's; vtable 0x6587f0)
    using FontDict = watcom::WCValSkipListDict<int, HFONT__*>;
    msvc6::ObjectBytes<FontDict> fonts;  // +0x04 font id -> HFONT
    void* bitmap;                   // +0x84 HBITMAP of the DIB section (0x4a78f0 creates it)
    std::uint8_t* bits;             // +0x88 its pixels, 1 bit per pixel, rows of `pitch` bytes
    std::uint32_t pitch;            // +0x8c bytes per row
    std::uint8_t busy;              // +0x90 set while drawing or locked

    // <generated methods: python tools/class_methods.py gen>
    void AddFont(std::int32_t font, const s3re::msvc6::String* face, std::int32_t height, std::uint32_t bold, std::uint32_t italic);
    s3re::game::CTextSurface* Construct();
    void Create(std::int32_t width, std::int32_t height);
    void Destroy();
    void DestroyBitmapAndFonts();
    std::uint8_t* Lock();
    void Unlock();
    std::uint32_t GetPitch() const;
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(CTextSurface, fonts) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CTextSurface, bitmap) == 0x84);
static_assert(sizeof(void*) != 4 || offsetof(CTextSurface, bits) == 0x88);
static_assert(sizeof(void*) != 4 || offsetof(CTextSurface, pitch) == 0x8c);
static_assert(sizeof(void*) != 4 || offsetof(CTextSurface, busy) == 0x90);


std::uint8_t* __fastcall CTextSurface_Lock(CTextSurface* self, void* edx);
void __fastcall CTextSurface_Unlock(CTextSurface* self, void* edx);
TextRect* __fastcall CTextSurface_DrawText(CTextSurface* self, void* edx, TextRect* result, std::int32_t font,
                                           const TextRect* rect, std::uint32_t flags, const msvc6::String* text);
TextRect* __fastcall CTextSurface_DrawWideText(CTextSurface* self, void* edx, TextRect* result, std::int32_t font,
                                               const TextRect* rect, std::uint32_t flags, const msvc6::WString* text);
void __fastcall CTextSurface_Create(CTextSurface* self, void* edx, std::int32_t width, std::int32_t height);
void __fastcall CTextSurface_AddFont(CTextSurface* self, void* edx, std::int32_t font, const msvc6::String* face,
                                              std::int32_t height, std::uint32_t bold, std::uint32_t italic);
TextRect* __cdecl CTextSurface_DrawTextF(CTextSurface* self, TextRect* result, std::int32_t font, const TextRect* rect,
                                         std::uint32_t flags, const char* format, ...);

}  // namespace s3re::game
#include "game/graphics/text_surface_methods.h"
