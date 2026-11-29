#include "test/fake_gdi.h"

#include "game/globals.h"
#include "test/callee_stub.h"

#include <cstring>
#include <initializer_list>

namespace s3re::test {

namespace {

using namespace s3re::game;

FakeGdi* g_active = nullptr;

enum CallId : std::uint32_t {
    kCallSelectObject = 0x6d10001,
    kCallGetTextExtentPoint32,
    kCallSetBkMode,
    kCallSetTextColor,
    kCallSetBkColor,
    kCallTextOut,
    kCallCreateCompatibleDC,
    kCallDeleteDC,
    kCallGdiFlush,
    kCallDrawText,
    kCallGetStockObject,
    kCallCreateFontIndirect,
    kCallGetDC,
    kCallReleaseDC,
    kCallCreateDIBSection,
    kCallCreateRectRgn,
    kCallSelectClipRgn,
    kCallDeleteObject,
    kCallGetTextMetrics,
    kCallGetTextExtentExPoint,
    kCallMoveToEx,
    kCallLineTo,
    kCallCreatePen,
    kCallGetDeviceCaps,
    kCallGetCurrentObject,  // libs-r11
    kCallCreateFontA,
};

// With failures on: true for about one call in eight.
bool Fails() {
    return g_active->failures_ && g_active->rng_.Chance(1, 8);
}

constexpr std::uint32_t kClrInvalid = 0xffffffff;

void Log(std::initializer_list<std::uint32_t> values) {
    g_active->log_.insert(g_active->log_.end(), values);
}

std::uint32_t U(const void* p) {
    return reinterpret_cast<std::uint32_t>(p);
}

// The first `length` characters (at most 256), by contents.
void LogText(const char* text, std::int32_t length) {
    if (text == nullptr) {
        Log({0xffffffff});
        return;
    }
    const std::int32_t n = length < 0 ? 0 : (length > 256 ? 256 : length);
    std::uint32_t hash = 2166136261u;
    for (std::int32_t i = 0; i < n; ++i) {
        hash = (hash ^ static_cast<std::uint8_t>(text[i])) * 16777619u;
    }
    Log({static_cast<std::uint32_t>(n), hash});
}

void* __stdcall FakeSelectObject(void* dc, void* object) {
    Log({kCallSelectObject, U(dc), U(object)});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32());
}

int __stdcall FakeGetTextExtentPoint32(void* dc, const char* text, std::int32_t length, void* size) {
    Log({kCallGetTextExtentPoint32, U(dc), static_cast<std::uint32_t>(length), size != nullptr ? 1u : 0u});
    LogText(text, length);
    Rng& rng = g_active->rng_;
    // Mostly text-like sizes; sometimes anything (the callers clamp).
    std::int32_t extent[2];
    if (rng.Chance(1, 8)) {
        extent[0] = static_cast<std::int32_t>(rng.Next32());
        extent[1] = static_cast<std::int32_t>(rng.Next32());
    } else {
        extent[0] = rng.Range(0, 700);
        extent[1] = rng.Range(0, 40);
    }
    if (size != nullptr) {
        std::memcpy(size, extent, sizeof(extent));
    }
    return rng.Chance(1, 8) ? 0 : 1;
}

std::int32_t __stdcall FakeSetBkMode(void* dc, std::int32_t mode) {
    Log({kCallSetBkMode, U(dc), static_cast<std::uint32_t>(mode)});
    if (Fails()) {
        return 0;
    }
    return g_active->rng_.Range(0, 2);
}

std::uint32_t __stdcall FakeSetTextColor(void* dc, std::uint32_t colour) {
    Log({kCallSetTextColor, U(dc), colour});
    if (Fails()) {
        return kClrInvalid;
    }
    return g_active->rng_.Next32() & 0xffffff;
}

std::uint32_t __stdcall FakeSetBkColor(void* dc, std::uint32_t colour) {
    Log({kCallSetBkColor, U(dc), colour});
    if (Fails()) {
        return kClrInvalid;
    }
    return g_active->rng_.Next32() & 0xffffff;
}

int __stdcall FakeTextOut(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length) {
    Log({kCallTextOut, U(dc), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
         static_cast<std::uint32_t>(length)});
    LogText(text, length);
    return g_active->rng_.Chance(1, 8) ? 0 : 1;
}

void* __stdcall FakeCreateCompatibleDC(void* dc) {
    Log({kCallCreateCompatibleDC, U(dc)});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

int __stdcall FakeDeleteDC(void* dc) {
    Log({kCallDeleteDC, U(dc)});
    return Fails() ? 0 : 1;
}

int __stdcall FakeGdiFlush() {
    Log({kCallGdiFlush});
    return Fails() ? 0 : 1;
}

// DrawTextA(dc, text, length, rect, format): logs the rect and returns a
// text-like height (sometimes anything).
std::int32_t __stdcall FakeDrawText(void* dc, const char* text, std::int32_t length, void* rect,
                                    std::uint32_t format) {
    Log({kCallDrawText, U(dc), static_cast<std::uint32_t>(length), format});
    LogText(text, length);
    if (rect != nullptr) {
        std::uint32_t r[4];
        std::memcpy(r, rect, sizeof(r));
        Log({r[0], r[1], r[2], r[3]});
    }
    Rng& rng = g_active->rng_;
    return rng.Chance(1, 8) ? static_cast<std::int32_t>(rng.Next32()) : rng.Range(0, 60);
}

void* __stdcall FakeGetStockObject(std::int32_t object) {
    Log({kCallGetStockObject, static_cast<std::uint32_t>(object)});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

// CreateFontIndirectA(logFont): logs the 60 bytes of the LOGFONTA.
void* __stdcall FakeCreateFontIndirect(const void* logFont) {
    Log({kCallCreateFontIndirect});
    std::uint32_t words[15];
    std::memcpy(words, logFont, sizeof(words));
    for (std::uint32_t word : words) {
        Log({word});
    }
    if (g_active->rng_.Chance(1, 8)) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

void* __stdcall FakeGetDC(void* window) {
    Log({kCallGetDC, U(window)});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

int __stdcall FakeReleaseDC(void* window, void* dc) {
    Log({kCallReleaseDC, U(window), U(dc)});
    return g_active->rng_.Range(0, 1);
}

// CreateDIBSection(dc, info, usage, bits*, section, offset): logs the 48
// bytes of the BITMAPINFO; on success writes a fake bits pointer.
void* __stdcall FakeCreateDIBSection(void* dc, const void* info, std::uint32_t usage, void** bits, void* section,
                                     std::uint32_t offset) {
    Log({kCallCreateDIBSection, U(dc), usage, bits != nullptr ? 1u : 0u, U(section), offset});
    std::uint32_t words[12];
    std::memcpy(words, info, sizeof(words));
    for (std::uint32_t word : words) {
        Log({word});
    }
    if (Fails()) {
        if (bits != nullptr && g_active->rng_.Chance(1, 2)) {
            *bits = nullptr;
        }
        return nullptr;
    }
    if (bits != nullptr) {
        *bits = reinterpret_cast<void*>(g_active->rng_.Next32());
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

// wip/dialog-r10: the dialog controls' calls (EnableDialogCalls).
void* __stdcall FakeCreateRectRgn(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    Log({kCallCreateRectRgn, static_cast<std::uint32_t>(left), static_cast<std::uint32_t>(top),
         static_cast<std::uint32_t>(right), static_cast<std::uint32_t>(bottom)});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

std::int32_t __stdcall FakeSelectClipRgn(void* dc, void* region) {
    Log({kCallSelectClipRgn, U(dc), U(region)});
    if (Fails()) {
        return 0;  // ERROR
    }
    return g_active->rng_.Range(1, 3);
}

int __stdcall FakeDeleteObject(void* object) {
    Log({kCallDeleteObject, U(object)});
    return Fails() ? 0 : 1;
}

// GetTextMetricsA(dc, metrics): text-like metrics (the TEXTMETRICA is
// filled even when the call fails, so callers that go on read the same).
int __stdcall FakeGetTextMetrics(void* dc, void* metrics) {
    Log({kCallGetTextMetrics, U(dc)});
    Rng& rng = g_active->rng_;
    std::uint8_t bytes[56];
    rng.Fill(bytes, sizeof(bytes));
    std::int32_t fields[5];
    for (std::int32_t& field : fields) {
        field = rng.Chance(1, 16) ? static_cast<std::int32_t>(rng.Next32()) : rng.Range(0, 30);
    }
    std::memcpy(bytes, fields, sizeof(fields));  // height, ascent, descent, internal and external leading
    std::memcpy(metrics, bytes, sizeof(bytes));
    return Fails() ? 0 : 1;
}

// GetTextExtentExPointA(dc, text, length, maxExtent, fit*, dx*, size*):
// a fit count 0..length (sometimes anything), a size; dx is not written.
int __stdcall FakeGetTextExtentExPoint(void* dc, const char* text, std::int32_t length, std::int32_t maxExtent,
                                       std::int32_t* fit, std::int32_t* dx, void* size) {
    Log({kCallGetTextExtentExPoint, U(dc), static_cast<std::uint32_t>(length), static_cast<std::uint32_t>(maxExtent),
         fit != nullptr ? 1u : 0u, dx != nullptr ? 1u : 0u, size != nullptr ? 1u : 0u});
    LogText(text, length);
    Rng& rng = g_active->rng_;
    if (fit != nullptr) {
        *fit = rng.Chance(1, 16) ? static_cast<std::int32_t>(rng.Next32())
                                 : rng.Range(0, length > 0 && length < 1000 ? length : 0);
    }
    if (size != nullptr) {
        const std::int32_t extent[2] = {rng.Range(0, 700), rng.Range(0, 40)};
        std::memcpy(size, extent, sizeof(extent));
    }
    return Fails() ? 0 : 1;
}

int __stdcall FakeMoveToEx(void* dc, std::int32_t x, std::int32_t y, void* point) {
    Log({kCallMoveToEx, U(dc), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), U(point)});
    return Fails() ? 0 : 1;
}

int __stdcall FakeLineTo(void* dc, std::int32_t x, std::int32_t y) {
    Log({kCallLineTo, U(dc), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)});
    return Fails() ? 0 : 1;
}

void* __stdcall FakeCreatePen(std::int32_t style, std::int32_t width, std::uint32_t colour) {
    Log({kCallCreatePen, static_cast<std::uint32_t>(style), static_cast<std::uint32_t>(width), colour});
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

std::int32_t __stdcall FakeGetDeviceCaps(void* dc, std::int32_t index) {
    Log({kCallGetDeviceCaps, U(dc), static_cast<std::uint32_t>(index)});
    return g_active->rng_.Chance(1, 8) ? static_cast<std::int32_t>(g_active->rng_.Next32())
                                       : g_active->rng_.Range(60, 140);
}

void* __stdcall FakeGetCurrentObject(void* dc, std::uint32_t type) {
    Log({kCallGetCurrentObject, U(dc), type});
    if (g_active->rng_.Chance(1, 8)) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

void* __stdcall FakeCreateFontA(std::int32_t height, std::int32_t width, std::int32_t escapement,
                                std::int32_t orientation, std::int32_t weight, std::uint32_t italic,
                                std::uint32_t underline, std::uint32_t strikeOut, std::uint32_t charSet,
                                std::uint32_t outPrecision, std::uint32_t clipPrecision, std::uint32_t quality,
                                std::uint32_t pitchAndFamily, const char* face) {
    Log({kCallCreateFontA, static_cast<std::uint32_t>(height), static_cast<std::uint32_t>(width),
         static_cast<std::uint32_t>(escapement), static_cast<std::uint32_t>(orientation),
         static_cast<std::uint32_t>(weight), italic, underline, strikeOut, charSet, outPrecision, clipPrecision,
         quality, pitchAndFamily});
    LogText(face, face != nullptr ? static_cast<std::int32_t>(std::strlen(face)) : 0);
    if (Fails()) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_active->rng_.Next32() | 1);
}

struct Slot {
    std::uintptr_t address;
    const void* fake;
};

const Slot kSlots[] = {
    {g_importSelectObject.address(), reinterpret_cast<const void*>(&FakeSelectObject)},
    {g_importGetTextExtentPoint32A.address(), reinterpret_cast<const void*>(&FakeGetTextExtentPoint32)},
    {g_importSetBkMode.address(), reinterpret_cast<const void*>(&FakeSetBkMode)},
    {g_importSetTextColor.address(), reinterpret_cast<const void*>(&FakeSetTextColor)},
    {g_importSetBkColor.address(), reinterpret_cast<const void*>(&FakeSetBkColor)},
    {g_importTextOutA.address(), reinterpret_cast<const void*>(&FakeTextOut)},
    {g_importCreateCompatibleDC.address(), reinterpret_cast<const void*>(&FakeCreateCompatibleDC)},
    {g_importDeleteDC.address(), reinterpret_cast<const void*>(&FakeDeleteDC)},
    {g_importGdiFlush.address(), reinterpret_cast<const void*>(&FakeGdiFlush)},
    {g_importDrawTextA.address(), reinterpret_cast<const void*>(&FakeDrawText)},
    {g_importGetStockObject.address(), reinterpret_cast<const void*>(&FakeGetStockObject)},
    {g_importCreateFontIndirectA.address(), reinterpret_cast<const void*>(&FakeCreateFontIndirect)},
    {g_importGetDC.address(), reinterpret_cast<const void*>(&FakeGetDC)},
    {g_importReleaseDC.address(), reinterpret_cast<const void*>(&FakeReleaseDC)},
    {g_importCreateDIBSection.address(), reinterpret_cast<const void*>(&FakeCreateDIBSection)},
};

const Slot kDialogSlots[] = {
    {g_importCreateRectRgn.address(), reinterpret_cast<const void*>(&FakeCreateRectRgn)},
    {g_importSelectClipRgn.address(), reinterpret_cast<const void*>(&FakeSelectClipRgn)},
    {g_importDeleteObject.address(), reinterpret_cast<const void*>(&FakeDeleteObject)},
    {g_importGetTextMetricsA.address(), reinterpret_cast<const void*>(&FakeGetTextMetrics)},
    {g_importGetTextExtentExPointA.address(), reinterpret_cast<const void*>(&FakeGetTextExtentExPoint)},
    {g_importMoveToEx.address(), reinterpret_cast<const void*>(&FakeMoveToEx)},
    {g_importLineTo.address(), reinterpret_cast<const void*>(&FakeLineTo)},
    {g_importCreatePen.address(), reinterpret_cast<const void*>(&FakeCreatePen)},
    {g_importGetDeviceCaps.address(), reinterpret_cast<const void*>(&FakeGetDeviceCaps)},
};

const Slot kCreditsSlots[] = {
    {g_importGetCurrentObject.address(), reinterpret_cast<const void*>(&FakeGetCurrentObject)},
    {g_importCreateFontA.address(), reinterpret_cast<const void*>(&FakeCreateFontA)},
};

}  // namespace

void FakeGdi::Install() {
    g_active = this;
    for (const Slot& slot : kSlots) {
        PatchBytes(slot.address, &slot.fake, sizeof(slot.fake));
    }
    if (dialog_) {
        for (const Slot& slot : kDialogSlots) {
            PatchBytes(slot.address, &slot.fake, sizeof(slot.fake));
        }
    }
    if (credits_) {
        for (const Slot& slot : kCreditsSlots) {
            PatchBytes(slot.address, &slot.fake, sizeof(slot.fake));
        }
    }
    installed_ = true;
}

void FakeGdi::Uninstall() {
    if (!installed_) {
        return;
    }
    if (credits_) {
        for (const Slot& slot : kCreditsSlots) {
            UnpatchBytes(slot.address);
        }
    }
    if (dialog_) {
        for (const Slot& slot : kDialogSlots) {
            UnpatchBytes(slot.address);
        }
    }
    for (const Slot& slot : kSlots) {
        UnpatchBytes(slot.address);
    }
    installed_ = false;
    g_active = nullptr;
}

}  // namespace s3re::test
