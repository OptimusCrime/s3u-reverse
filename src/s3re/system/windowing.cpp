// Windows and their messages.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/windowing.h"

#include "game/globals.h"

namespace s3re {

std::uint16_t AddWindowClass(const void* windowClass) { return game::g_importRegisterClassA.get()(windowClass); }
std::uint16_t AddSizedWindowClass(const void* windowClass) {
    return game::g_importRegisterClassExA.get()(windowClass);
}
void* NewWindow(std::uint32_t exStyle, const char* className, const char* title, std::uint32_t style, std::int32_t x,
                std::int32_t y, std::int32_t width, std::int32_t height, void* parent, void* menu, void* instance,
                void* param) {
    return game::g_importCreateWindowExA.get()(exStyle, className, title, style, x, y, width, height, parent, menu,
                                               instance, param);
}
int DropWindow(void* handle) { return game::g_importDestroyWindow.get()(handle); }
int ChangeWindowShow(void* window, std::int32_t show) { return game::g_importShowWindow.get()(window, show); }
std::int32_t PlaceWindow(void* window, std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height,
                         std::int32_t repaint) {
    return game::g_importMoveWindow.get()(window, x, y, width, height, repaint);
}
std::intptr_t WindowValue(void* window, std::int32_t index) {
    return game::g_importGetWindowLongA.get()(window, index);
}
std::intptr_t SetWindowValue(void* window, std::int32_t index, std::intptr_t value) {
    return game::g_importSetWindowLongA.get()(window, index, value);
}
std::int32_t InsideOfWindow(void* window, void* rect) { return game::g_importGetClientRect.get()(window, rect); }
std::int32_t PointOnScreen(void* window, void* point) { return game::g_importClientToScreen.get()(window, point); }
void* StartPainting(void* window, void* paint) { return game::g_importBeginPaint.get()(window, paint); }
std::uint32_t StopPainting(void* window, void* paint) { return game::g_importEndPaint.get()(window, paint); }
int NextMessage(void* message, void* window, std::uint32_t first, std::uint32_t last) {
    return game::g_importGetMessageA.get()(message, window, first, last);
}
int LookForMessage(void* msg, void* window, std::uint32_t first, std::uint32_t last, std::uint32_t remove) {
    return game::g_importPeekMessageA.get()(msg, window, first, last, remove);
}
std::int32_t MakeCharacters(const void* message) { return game::g_importTranslateMessage.get()(message); }
std::int32_t DeliverMessage(const void* message) { return game::g_importDispatchMessageA.get()(message); }
std::uintptr_t AnswerAsUsual(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    return game::g_importDefWindowProcA.get()(window, message, wParam, lParam);
}
int PostToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    return game::g_importPostMessageA.get()(window, message, wParam, lParam);
}
std::int32_t SendToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    return game::g_importSendMessageA.get()(window, message, wParam, lParam);
}
std::uint32_t SendToWindowWithin(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam,
                                 std::uint32_t flags, std::uint32_t timeout, std::uintptr_t* result) {
    return game::g_importSendMessageTimeoutA.get()(window, message, wParam, lParam, flags, timeout, result);
}
int PostToThread(std::uint32_t thread, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    return game::g_importPostThreadMessageA.get()(thread, message, wParam, lParam);
}
void PostQuit(std::int32_t exitCode) { game::g_importPostQuitMessage.get()(exitCode); }
std::int32_t SystemMeasure(std::int32_t index) { return game::g_importGetSystemMetrics.get()(index); }
int AskUser(void* window, const char* text, const char* caption, std::uint32_t type) {
    return game::g_importMessageBoxA.get()(window, text, caption, type);
}
void* LoadIconPicture(void* instance, std::uintptr_t name) { return game::g_importLoadIconA.get()(instance, name); }
void* LoadPointerPicture(void* instance, const char* name) { return game::g_importLoadCursorA.get()(instance, name); }
void* SetPointerPicture(void* cursor) { return game::g_importSetCursor.get()(cursor); }
std::int32_t CountPointerShown(std::int32_t show) { return game::g_importShowCursor.get()(show); }
std::int32_t PointerPlace(void* point) { return game::g_importGetCursorPos.get()(point); }
std::uint32_t PointerPlaceOfMessage() { return game::g_importGetMessagePos.get()(); }
std::int32_t KeepPointerInside(const void* rect) { return game::g_importClipCursor.get()(rect); }

}  // namespace s3re
