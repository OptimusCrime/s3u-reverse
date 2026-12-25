// Drawing texts and lines on a picture (a device context).
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/drawing.h"

#include "game/globals.h"

namespace s3re {

void* NewDeviceContext(void* dc) { return game::g_importCreateCompatibleDC.get()(dc); }
int DropDeviceContext(void* dc) { return game::g_importDeleteDC.get()(dc); }
void* ScreenDeviceContext(void* window) { return game::g_importGetDC.get()(window); }
int ReleaseScreenDeviceContext(void* window, void* dc) { return game::g_importReleaseDC.get()(window, dc); }
std::int32_t DeviceProperty(void* dc, std::int32_t index) { return game::g_importGetDeviceCaps.get()(dc, index); }
void* NewDrawingPicture(void* dc, const void* info, std::uint32_t usage, void** bits, void* section,
                        std::uint32_t offset) {
    return game::g_importCreateDIBSection.get()(dc, info, usage, bits, section, offset);
}
void* UseForDrawing(void* dc, void* object) { return game::g_importSelectObject.get()(dc, object); }
void* UsedForDrawing(void* dc, std::uint32_t type) { return game::g_importGetCurrentObject.get()(dc, type); }
void* SystemDrawingObject(std::int32_t object) { return game::g_importGetStockObject.get()(object); }
int DropDrawingObject(void* object) { return game::g_importDeleteObject.get()(object); }
void* NewFont(std::int32_t height, std::int32_t width, std::int32_t escapement, std::int32_t orientation,
              std::int32_t weight, std::uint32_t italic, std::uint32_t underline, std::uint32_t strikeOut,
              std::uint32_t charSet, std::uint32_t outPrecision, std::uint32_t clipPrecision, std::uint32_t quality,
              std::uint32_t pitchAndFamily, const char* face) {
    return game::g_importCreateFontA.get()(height, width, escapement, orientation, weight, italic, underline,
                                           strikeOut, charSet, outPrecision, clipPrecision, quality, pitchAndFamily,
        face);
}
void* NewFontLike(const void* logFont) { return game::g_importCreateFontIndirectA.get()(logFont); }
int MeasureFont(void* dc, void* metrics) { return game::g_importGetTextMetricsA.get()(dc, metrics); }
int MeasureText(void* dc, const char* text, std::int32_t length, void* size) {
    return game::g_importGetTextExtentPoint32A.get()(dc, text, length, size);
}
int MeasureTextThatFits(void* dc, const char* text, std::int32_t length, std::int32_t maxExtent, std::int32_t* fit,
                        std::int32_t* dx, void* size) {
    return game::g_importGetTextExtentExPointA.get()(dc, text, length, maxExtent, fit, dx, size);
}
std::int32_t DrawTextInside(void* dc, const char* text, std::int32_t length, void* rect, std::uint32_t format) {
    return game::g_importDrawTextA.get()(dc, text, length, rect, format);
}
int DrawTextAt(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length) {
    return game::g_importTextOutA.get()(dc, x, y, text, length);
}
std::uint32_t SetTextColour(void* dc, std::uint32_t colour) { return game::g_importSetTextColor.get()(dc, colour); }
std::uint32_t SetPaperColour(void* dc, std::uint32_t colour) { return game::g_importSetBkColor.get()(dc, colour); }
std::int32_t SetPaperMode(void* dc, std::int32_t mode) { return game::g_importSetBkMode.get()(dc, mode); }
void* NewPen(std::int32_t style, std::int32_t width, std::uint32_t colour) {
    return game::g_importCreatePen.get()(style, width, colour);
}
int MovePen(void* dc, std::int32_t x, std::int32_t y, void* point) {
    return game::g_importMoveToEx.get()(dc, x, y, point);
}
int DrawLineTo(void* dc, std::int32_t x, std::int32_t y) { return game::g_importLineTo.get()(dc, x, y); }
void* NewDrawingArea(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return game::g_importCreateRectRgn.get()(left, top, right, bottom);
}
std::int32_t DrawOnlyInside(void* dc, void* region) { return game::g_importSelectClipRgn.get()(dc, region); }
int FinishDrawing() { return game::g_importGdiFlush.get()(); }
int FillRectangle(void* rect, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return game::g_importSetRect.get()(rect, left, top, right, bottom);
}
int IntersectRectangles(void* out, const void* a, const void* b) {
    return game::g_importIntersectRect.get()(out, a, b);
}

}  // namespace s3re
