// platform.h with SDL 3 (https://libsdl.org): the window, its events, the picture in it,
// sound and messages on Windows, macOS and Linux alike. No system's own headers here.
// Fonts: fonts_freetype.cpp. Formats and time zone: locale_standard.cpp.
//
// SDL wants its window used by the main thread only. Show from another thread therefore
// leaves the picture for the main thread, which puts it on the screen in its next Poll.

#include "platform/platform.h"

#include <SDL3/SDL.h>

#define SDL_MAIN_HANDLED  // (program.cpp has the main)
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>

namespace s3re::platform {

namespace {

SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
SDL_Texture* g_texture = nullptr;  // as large as g_picture, or null
SDL_Cursor* g_pointer = nullptr;   // the game's own shape, or null
std::thread::id g_mainThread;
std::deque<Event> g_events;  // (the main thread's)
std::atomic<bool> g_active{false};
bool g_held = false;
bool g_skipMovement = false;  // the next one is not the user's (HoldPointer)
SDL_FPoint g_heldAt{};         // in the window
float g_restX = 0;  // movement smaller than a pixel, kept for the next event
float g_restY = 0;

std::mutex g_pictureLock;
Size g_picture{640, 480};
std::vector<std::uint16_t> g_last;   // what Show got
std::atomic<bool> g_waiting{false};  // g_last is newer than the screen

std::atomic<int> g_screenWidth{0};
std::atomic<int> g_screenHeight{0};
std::atomic<double> g_refreshRate{60};

void Present() {
    if (g_renderer == nullptr) {
        return;
    }
    g_waiting = false;
    bool any = false;
    {
        const std::lock_guard guard(g_pictureLock);
        any = !g_last.empty();
        if (g_texture == nullptr) {
            g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                                          g_picture.width, g_picture.height);
            SDL_SetTextureScaleMode(g_texture, SDL_SCALEMODE_NEAREST);
            SDL_SetRenderLogicalPresentation(g_renderer, g_picture.width, g_picture.height,
                                             SDL_LOGICAL_PRESENTATION_LETTERBOX);
        }
        if (any) {
            SDL_UpdateTexture(g_texture, nullptr, g_last.data(), g_picture.width * static_cast<int>(sizeof(g_last[0])));
        }
    }
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(g_renderer);
    if (any) {
        SDL_RenderTexture(g_renderer, g_texture, nullptr, nullptr);
    }
    SDL_RenderPresent(g_renderer);
}

void ReadScreen() {
    const SDL_DisplayID display = g_window != nullptr ? SDL_GetDisplayForWindow(g_window) : SDL_GetPrimaryDisplay();
    if (const SDL_DisplayMode* const mode = SDL_GetDesktopDisplayMode(display)) {
        g_screenWidth = mode->w;
        g_screenHeight = mode->h;
        if (mode->refresh_rate > 1) {
            g_refreshRate = mode->refresh_rate;
        }
    }
}

// SDL's sound: started once, by the thread that takes the events (Start), as taking events looks at
// the sound devices too; the CD's sound is opened by a thread of its own.
bool StartSound() {
    static const bool started = SDL_InitSubSystem(SDL_INIT_AUDIO);
    return started;
}

bool Start() {
    static const bool started = [] {
        SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
        SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");  // (the click that activates counts, as on Windows)
        SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_CURSOR_VISIBLE, "1");
        SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_CENTER, "0");  // (a held pointer stays where it is)
        SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");  // (else closing the window is told twice)
        SDL_SetMainReady();
        const bool screen = SDL_Init(SDL_INIT_VIDEO);
        StartSound();
        return screen;
    }();
    return started;
}

// ---------------------------------------------------------------------------
// Keys: the game knows Windows' numbers
// ---------------------------------------------------------------------------

struct KeyNumbers {
    SDL_Scancode key;
    std::uint16_t scanCode;  // the PC keyboard's, bit 8 for an extended key
    std::uint8_t code;       // Windows' virtual key; letters and signs: of an American keyboard
};
// raw-ok: two standard tables of numbers
constexpr KeyNumbers kKeys[] = {
    {SDL_SCANCODE_ESCAPE, 0x01, 0x1b},       {SDL_SCANCODE_1, 0x02, '1'},
    {SDL_SCANCODE_2, 0x03, '2'},             {SDL_SCANCODE_3, 0x04, '3'},
    {SDL_SCANCODE_4, 0x05, '4'},             {SDL_SCANCODE_5, 0x06, '5'},
    {SDL_SCANCODE_6, 0x07, '6'},             {SDL_SCANCODE_7, 0x08, '7'},
    {SDL_SCANCODE_8, 0x09, '8'},             {SDL_SCANCODE_9, 0x0a, '9'},
    {SDL_SCANCODE_0, 0x0b, '0'},             {SDL_SCANCODE_MINUS, 0x0c, 0xbd},
    {SDL_SCANCODE_EQUALS, 0x0d, 0xbb},       {SDL_SCANCODE_BACKSPACE, 0x0e, 0x08},
    {SDL_SCANCODE_TAB, 0x0f, 0x09},          {SDL_SCANCODE_Q, 0x10, 'Q'},
    {SDL_SCANCODE_W, 0x11, 'W'},             {SDL_SCANCODE_E, 0x12, 'E'},
    {SDL_SCANCODE_R, 0x13, 'R'},             {SDL_SCANCODE_T, 0x14, 'T'},
    {SDL_SCANCODE_Y, 0x15, 'Y'},             {SDL_SCANCODE_U, 0x16, 'U'},
    {SDL_SCANCODE_I, 0x17, 'I'},             {SDL_SCANCODE_O, 0x18, 'O'},
    {SDL_SCANCODE_P, 0x19, 'P'},             {SDL_SCANCODE_LEFTBRACKET, 0x1a, 0xdb},
    {SDL_SCANCODE_RIGHTBRACKET, 0x1b, 0xdd}, {SDL_SCANCODE_RETURN, 0x1c, 0x0d},
    {SDL_SCANCODE_LCTRL, 0x1d, 0x11},        {SDL_SCANCODE_A, 0x1e, 'A'},
    {SDL_SCANCODE_S, 0x1f, 'S'},             {SDL_SCANCODE_D, 0x20, 'D'},
    {SDL_SCANCODE_F, 0x21, 'F'},             {SDL_SCANCODE_G, 0x22, 'G'},
    {SDL_SCANCODE_H, 0x23, 'H'},             {SDL_SCANCODE_J, 0x24, 'J'},
    {SDL_SCANCODE_K, 0x25, 'K'},             {SDL_SCANCODE_L, 0x26, 'L'},
    {SDL_SCANCODE_SEMICOLON, 0x27, 0xba},    {SDL_SCANCODE_APOSTROPHE, 0x28, 0xde},
    {SDL_SCANCODE_GRAVE, 0x29, 0xc0},        {SDL_SCANCODE_LSHIFT, 0x2a, 0x10},
    {SDL_SCANCODE_BACKSLASH, 0x2b, 0xdc},    {SDL_SCANCODE_Z, 0x2c, 'Z'},
    {SDL_SCANCODE_X, 0x2d, 'X'},             {SDL_SCANCODE_C, 0x2e, 'C'},
    {SDL_SCANCODE_V, 0x2f, 'V'},             {SDL_SCANCODE_B, 0x30, 'B'},
    {SDL_SCANCODE_N, 0x31, 'N'},             {SDL_SCANCODE_M, 0x32, 'M'},
    {SDL_SCANCODE_COMMA, 0x33, 0xbc},        {SDL_SCANCODE_PERIOD, 0x34, 0xbe},
    {SDL_SCANCODE_SLASH, 0x35, 0xbf},        {SDL_SCANCODE_RSHIFT, 0x36, 0x10},
    {SDL_SCANCODE_KP_MULTIPLY, 0x37, 0x6a},  {SDL_SCANCODE_LALT, 0x38, 0x12},
    {SDL_SCANCODE_SPACE, 0x39, 0x20},        {SDL_SCANCODE_CAPSLOCK, 0x3a, 0x14},
    {SDL_SCANCODE_F1, 0x3b, 0x70},           {SDL_SCANCODE_F2, 0x3c, 0x71},
    {SDL_SCANCODE_F3, 0x3d, 0x72},           {SDL_SCANCODE_F4, 0x3e, 0x73},
    {SDL_SCANCODE_F5, 0x3f, 0x74},           {SDL_SCANCODE_F6, 0x40, 0x75},
    {SDL_SCANCODE_F7, 0x41, 0x76},           {SDL_SCANCODE_F8, 0x42, 0x77},
    {SDL_SCANCODE_F9, 0x43, 0x78},           {SDL_SCANCODE_F10, 0x44, 0x79},
    {SDL_SCANCODE_PAUSE, 0x45, 0x13},        {SDL_SCANCODE_SCROLLLOCK, 0x46, 0x91},
    {SDL_SCANCODE_KP_7, 0x47, 0x67},         {SDL_SCANCODE_KP_8, 0x48, 0x68},
    {SDL_SCANCODE_KP_9, 0x49, 0x69},         {SDL_SCANCODE_KP_MINUS, 0x4a, 0x6d},
    {SDL_SCANCODE_KP_4, 0x4b, 0x64},         {SDL_SCANCODE_KP_5, 0x4c, 0x65},
    {SDL_SCANCODE_KP_6, 0x4d, 0x66},         {SDL_SCANCODE_KP_PLUS, 0x4e, 0x6b},
    {SDL_SCANCODE_KP_1, 0x4f, 0x61},         {SDL_SCANCODE_KP_2, 0x50, 0x62},
    {SDL_SCANCODE_KP_3, 0x51, 0x63},         {SDL_SCANCODE_KP_0, 0x52, 0x60},
    {SDL_SCANCODE_KP_PERIOD, 0x53, 0x6e},    {SDL_SCANCODE_NONUSBACKSLASH, 0x56, 0xe2},
    {SDL_SCANCODE_F11, 0x57, 0x7a},          {SDL_SCANCODE_F12, 0x58, 0x7b},
    {SDL_SCANCODE_KP_ENTER, 0x11c, 0x0d},    {SDL_SCANCODE_RCTRL, 0x11d, 0x11},
    {SDL_SCANCODE_KP_DIVIDE, 0x135, 0x6f},   {SDL_SCANCODE_PRINTSCREEN, 0x137, 0x2c},
    {SDL_SCANCODE_RALT, 0x138, 0x12},        {SDL_SCANCODE_NUMLOCKCLEAR, 0x145, 0x90},
    {SDL_SCANCODE_HOME, 0x147, 0x24},        {SDL_SCANCODE_UP, 0x148, 0x26},
    {SDL_SCANCODE_PAGEUP, 0x149, 0x21},      {SDL_SCANCODE_LEFT, 0x14b, 0x25},
    {SDL_SCANCODE_RIGHT, 0x14d, 0x27},       {SDL_SCANCODE_END, 0x14f, 0x23},
    {SDL_SCANCODE_DOWN, 0x150, 0x28},        {SDL_SCANCODE_PAGEDOWN, 0x151, 0x22},
    {SDL_SCANCODE_INSERT, 0x152, 0x2d},      {SDL_SCANCODE_DELETE, 0x153, 0x2e},
    {SDL_SCANCODE_LGUI, 0x15b, 0x5b},        {SDL_SCANCODE_RGUI, 0x15c, 0x5c},
    {SDL_SCANCODE_APPLICATION, 0x15d, 0x5d},
};

// The number pad without Num Lock: the keys also printed on it.
constexpr std::uint8_t kPadWithoutNumLock[] = {0x2d, 0x23, 0x28, 0x22, 0x25, 0x0c, 0x27, 0x24, 0x26, 0x21};  // raw-ok
constexpr std::uint8_t kPadDigit = 0x60;   // raw-ok: VK_NUMPAD0
constexpr std::uint8_t kPadPoint = 0x6e;   // raw-ok: VK_DECIMAL
constexpr std::uint8_t kDelete = 0x2e;     // raw-ok: VK_DELETE

// The key's letter on this user's keyboard goes before its place on the American one;
// digits are the number row's keys on every keyboard.
void AddKey(const SDL_KeyboardEvent& key) {
    const auto* const found = std::find_if(std::begin(kKeys), std::end(kKeys),
                                           [&](const KeyNumbers& numbers) { return numbers.key == key.scancode; });
    if (found == std::end(kKeys)) {
        return;
    }
    Event event{EventKind::Key};
    event.code = found->code;
    event.scanCode = found->scanCode;
    event.down = key.down;
    event.repeated = key.repeat;
    const SDL_Keycode letter = SDL_GetKeyFromScancode(key.scancode, SDL_KMOD_NONE, false);
    if (letter >= 'a' && letter <= 'z') {
        event.code = letter - 'a' + 'A';
    } else if (letter == ',' || letter == '-' || letter == '.' || letter == '+') {
        event.code = letter == ',' ? 0xbc : letter == '-' ? 0xbd : letter == '.' ? 0xbe : 0xbb;  // raw-ok: VK_OEM_*
        if (found->scanCode >= 0x47 && found->scanCode <= 0x53) {                                // raw-ok: the pad
            event.code = found->code;
        }
    }
    if ((key.mod & SDL_KMOD_NUM) == 0) {
        if (event.code >= kPadDigit && event.code < kPadDigit + std::size(kPadWithoutNumLock)) {
            event.code = kPadWithoutNumLock[event.code - kPadDigit];
        } else if (event.code == kPadPoint) {
            event.code = kDelete;
        }
    }
    g_events.push_back(event);

    // The characters that are no text for SDL, but are on Windows.
    if (!key.down || (key.mod & SDL_KMOD_ALT) != 0) {
        return;
    }
    const bool control = (key.mod & SDL_KMOD_CTRL) != 0;
    Event character{EventKind::Character};
    character.repeated = key.repeat;
    switch (key.scancode) {
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER: character.code = control ? '\n' : '\r'; break;
        case SDL_SCANCODE_BACKSPACE: character.code = control ? 0x7f : '\b'; break;  // raw-ok: DEL
        case SDL_SCANCODE_TAB:
            if (!control) {
                character.code = '\t';
            }
            break;
        case SDL_SCANCODE_ESCAPE: character.code = 0x1b; break;  // raw-ok: ESC
        default:
            if (control && event.code >= 'A' && event.code <= 'Z') {
                character.code = event.code - 'A' + 1;
            }
            break;
    }
    if (character.code != 0) {
        g_events.push_back(character);
    }
}

void AddText(const char* text) {
    for (std::uint32_t letter; (letter = SDL_StepUTF8(&text, nullptr)) != 0;) {
        Event event{EventKind::Character};
        event.code = letter;
        g_events.push_back(event);
    }
}

// ---------------------------------------------------------------------------
// The mouse
// ---------------------------------------------------------------------------

void AddMouse(EventKind kind, float x, float y, std::uint32_t button, bool down) {
    Event event{kind};
    event.x = std::clamp(static_cast<int>(std::floor(x)), 0, g_picture.width - 1);
    event.y = std::clamp(static_cast<int>(std::floor(y)), 0, g_picture.height - 1);
    event.code = button;
    event.down = down;
    g_events.push_back(event);
}

void AddMovement(const SDL_MouseMotionEvent& motion) {
    g_restX += motion.xrel;
    g_restY += motion.yrel;
    Event event{EventKind::MouseDelta};
    event.x = static_cast<int>(g_restX);
    event.y = static_cast<int>(g_restY);
    g_restX -= static_cast<float>(event.x);
    g_restY -= static_cast<float>(event.y);
    if (event.x != 0 || event.y != 0) {
        g_events.push_back(event);
    }
}

void AddButton(const SDL_MouseButtonEvent& button) {
    switch (button.button) {
        case SDL_BUTTON_LEFT: AddMouse(EventKind::MouseButton, button.x, button.y, 0, button.down); break;
        case SDL_BUTTON_RIGHT: AddMouse(EventKind::MouseButton, button.x, button.y, 1, button.down); break;
        case SDL_BUTTON_MIDDLE: AddMouse(EventKind::MouseButton, button.x, button.y, 2, button.down); break;
        default: break;
    }
}

void Add(SDL_Event native) {
    switch (native.type) {
        case SDL_EVENT_MOUSE_MOTION:
            if (std::exchange(g_skipMovement, false)) {
                break;
            }
            if (g_held) {
                AddMovement(native.motion);
            } else {  // (then SDL has only the pointer's movement; the game doesn't ask for more)
                SDL_ConvertEventToRenderCoordinates(g_renderer, &native);
                AddMouse(EventKind::MouseMove, native.motion.x, native.motion.y, 0, false);
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (g_held) {  // (SDL's own idea of the place goes on with the movement)
                native.button.x = g_heldAt.x;
                native.button.y = g_heldAt.y;
            }
            SDL_ConvertEventToRenderCoordinates(g_renderer, &native);
            AddButton(native.button);
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: AddKey(native.key); break;
        case SDL_EVENT_TEXT_INPUT: AddText(native.text.text); break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_FOCUS_LOST: {
            Event event{EventKind::Active};
            event.down = native.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
            if (g_active.exchange(event.down) != event.down) {
                g_events.push_back(event);
            }
            break;
        }
        case SDL_EVENT_QUIT:  // (Cmd+Q, or the system ends)
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: g_events.push_back(Event{EventKind::Close}); break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: g_waiting = true; break;
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
        case SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED: ReadScreen(); break;
        default: break;
    }
}

}  // namespace

bool Open(const std::string& title) {
    if (!Start()) {
        return false;
    }
    g_mainThread = std::this_thread::get_id();
    if (!SDL_CreateWindowAndRenderer(title.c_str(), g_picture.width, g_picture.height, SDL_WINDOW_RESIZABLE, &g_window,
                                     &g_renderer)) {
        return false;
    }
    ReadScreen();
    SDL_StartTextInput(g_window);
    SDL_RaiseWindow(g_window);
    // For checks with several programs (--stay-active): a window that opens behind another never gets the focus, and
    // the game waits for it before its menus begin.
    if (const char* const stay = SDL_getenv("S3RE_STAY_ACTIVE"); stay != nullptr && std::strcmp(stay, "1") == 0) {
        SDL_Event active{};
        active.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
        SDL_PushEvent(&active);
    }
    return true;
}

void Close() {
    if (g_window == nullptr) {
        return;
    }
    HoldPointer(false);
    SDL_DestroyTexture(g_texture);
    SDL_DestroyRenderer(g_renderer);
    SDL_DestroyWindow(g_window);
    g_texture = nullptr;
    g_renderer = nullptr;
    const std::lock_guard guard(g_pictureLock);  // (a film's thread may still be in Show)
    g_window = nullptr;
}

void SetSize(Size picture, bool fullScreen) {
    {
        const std::lock_guard guard(g_pictureLock);
        g_picture = picture;
        g_last.clear();
        SDL_DestroyTexture(g_texture);
        g_texture = nullptr;
    }
    SDL_SetWindowFullscreen(g_window, fullScreen);
    if (!fullScreen) {
        SDL_SetWindowSize(g_window, picture.width, picture.height);
    }
    SDL_SyncWindow(g_window);
    Present();
    // The pointer is somewhere else in the new picture (Windows tells that, SDL doesn't).
    Event event{EventKind::MouseMove};
    PointerPosition(&event.x, &event.y);
    g_events.push_back(event);
}

Size ScreenSize() {
    if (g_screenWidth == 0 && Start()) {
        ReadScreen();
    }
    return {g_screenWidth, g_screenHeight};
}

bool IsActive() { return g_active; }

bool Poll(Event* event) {
    SDL_Event native;
    while (g_events.empty() && SDL_PollEvent(&native)) {
        Add(native);
    }
    if (g_waiting) {
        Present();
    }
    if (g_events.empty()) {
        return false;
    }
    *event = g_events.front();
    g_events.pop_front();
    return true;
}

void Show(const std::uint16_t* pixels, Size size) {
    {
        const std::lock_guard guard(g_pictureLock);
        if (g_window == nullptr || size.width != g_picture.width || size.height != g_picture.height) {
            return;
        }
        g_last.assign(pixels, pixels + static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height));
        g_waiting = true;
    }
    if (std::this_thread::get_id() == g_mainThread) {
        Present();
    }
}

// The screen's rhythm by the clock: any thread may wait, and the picture is brought to
// the screen by another one.
void WaitForRefresh() {
    using Clock = std::chrono::steady_clock;
    static const Clock::time_point start = Clock::now();
    const std::chrono::duration<double> period(1 / g_refreshRate);
    const std::chrono::duration<double> passed = Clock::now() - start;
    const double next = std::floor(passed / period) + 1;
    std::this_thread::sleep_until(start + std::chrono::duration_cast<Clock::duration>(next * period));
}

void SetPointer(bool visible, const PointerPicture* picture) {
    SDL_Cursor* const before = g_pointer;
    g_pointer = nullptr;
    if (visible && picture != nullptr) {
        SDL_Surface* const surface = SDL_CreateSurfaceFrom(
            picture->width, picture->height, SDL_PIXELFORMAT_ARGB8888, const_cast<std::uint32_t*>(picture->pixels.data()),
            picture->width * static_cast<int>(sizeof(picture->pixels[0])));
        g_pointer = SDL_CreateColorCursor(surface, picture->hotX, picture->hotY);
        SDL_DestroySurface(surface);
    }
    SDL_SetCursor(g_pointer != nullptr ? g_pointer : SDL_GetDefaultCursor());
    if (visible) {
        SDL_ShowCursor();
    } else {
        SDL_HideCursor();
    }
    if (before != nullptr) {
        SDL_DestroyCursor(before);
    }
}

void HoldPointer(bool hold) {
    if (hold != g_held && g_window != nullptr) {
        g_held = hold;
        g_restX = 0;
        g_restY = 0;
        if (hold) {
            SDL_GetMouseState(&g_heldAt.x, &g_heldAt.y);
        }
#ifdef __APPLE__
        // No SDL_SetWindowMouseRect: SDL moves the held pointer to the window's middle there, and macOS
        // pulls it back into the rectangle now and then, which comes as movement: the map would jump.
        SDL_SetWindowRelativeMouseMode(g_window, hold);
        if (!hold) {
            SDL_WarpMouseInWindow(g_window, g_heldAt.x, g_heldAt.y);
        }
        // SDL also adds the way to the middle to the first movement after it (Cocoa_HandleMouseEvent),
        // but macOS doesn't count it.
        SDL_FlushEvent(SDL_EVENT_MOUSE_MOTION);
        g_skipMovement = hold;
#else
        const SDL_Rect here{static_cast<int>(g_heldAt.x), static_cast<int>(g_heldAt.y), 1, 1};
        SDL_SetWindowMouseRect(g_window, hold ? &here : nullptr);
        SDL_SetWindowRelativeMouseMode(g_window, hold);
#endif
    }
}

void PointerPosition(int* x, int* y) {
    float windowX = g_heldAt.x;
    float windowY = g_heldAt.y;
    if (!g_held) {
        SDL_GetMouseState(&windowX, &windowY);
    }
    float pictureX = 0;
    float pictureY = 0;
    SDL_RenderCoordinatesFromWindow(g_renderer, windowX, windowY, &pictureX, &pictureY);
    *x = std::clamp(static_cast<int>(std::floor(pictureX)), 0, g_picture.width - 1);
    *y = std::clamp(static_cast<int>(std::floor(pictureY)), 0, g_picture.height - 1);
}

bool PretendMouse(const Event& event) {
    SDL_Event native{};
    const SDL_WindowID window = SDL_GetWindowID(g_window);
    const auto x = static_cast<float>(event.x);
    const auto y = static_cast<float>(event.y);
    if (event.kind == EventKind::MouseDelta) {
        native.motion.type = SDL_EVENT_MOUSE_MOTION;
        native.motion.windowID = window;
        native.motion.xrel = x;
        native.motion.yrel = y;
    } else {
        constexpr Uint8 kButtons[] = {SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, SDL_BUTTON_MIDDLE};
        native.button.type = event.down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        native.button.windowID = window;
        native.button.button = kButtons[event.code];
        native.button.down = event.down;
        native.button.clicks = 1;
        SDL_RenderCoordinatesToWindow(g_renderer, x, y, &native.button.x, &native.button.y);
    }
    return SDL_PushEvent(&native);
}

// ---------------------------------------------------------------------------
// Sound
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kBlockFrames = 441;  // 10 ms
constexpr std::size_t kFrameBytes = 2 * sizeof(std::int16_t);

class SdlSound final : public SoundOutput {
public:
    explicit SdlSound(FillSound fill) : fill_(std::move(fill)) {}

    bool Start() {
        if (!StartSound()) {
            return false;
        }
        const SDL_AudioSpec format{SDL_AUDIO_S16, 2, 44100};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, &SdlSound::More, this);
        return stream_ != nullptr && SDL_ResumeAudioStreamDevice(stream_);
    }

    ~SdlSound() override {
        SDL_DestroyAudioStream(stream_);  // (waits for More)
    }

private:
    static void SDLCALL More(void* self, SDL_AudioStream* stream, int bytes, int /*total*/) {
        auto* const sound = static_cast<SdlSound*>(self);
        for (; bytes > 0; bytes -= static_cast<int>(sizeof(sound->block_))) {
            sound->fill_(sound->block_.data(), kBlockFrames);
            SDL_PutAudioStreamData(stream, sound->block_.data(), static_cast<int>(sizeof(sound->block_)));
        }
    }

    FillSound fill_;
    SDL_AudioStream* stream_ = nullptr;
    std::array<std::int16_t, kBlockFrames * kFrameBytes / sizeof(std::int16_t)> block_{};
};

}  // namespace

SoundOutput* OpenSound(FillSound fill) {
    auto* const output = new SdlSound(std::move(fill));
    if (!output->Start()) {
        delete output;
        return nullptr;
    }
    return output;
}

// ---------------------------------------------------------------------------
// Messages, documents
// ---------------------------------------------------------------------------

bool OpenDocument(const std::string& path) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string url = path.empty() || path.front() != '/' ? "file:///" : "file://";
    for (const char letter : path) {
        const auto byte = static_cast<unsigned char>(letter);
        if (letter == '\\') {
            url += '/';
        } else if (SDL_isalnum(byte) != 0 || std::strchr("/:.-_~", letter) != nullptr) {
            url += letter;
        } else {
            url += '%';
            url += kHex[byte >> 4];
            url += kHex[byte & 0xf];
        }
    }
    return SDL_OpenURL(url.c_str());
}

namespace {

// For the game its own message is no other program: it stayed active.
void ForgetFocusChange() {
    SDL_PumpEvents();
    if (g_window != nullptr && g_active == ((SDL_GetWindowFlags(g_window) & SDL_WINDOW_INPUT_FOCUS) != 0)) {
        SDL_FlushEvents(SDL_EVENT_WINDOW_FOCUS_GAINED, SDL_EVENT_WINDOW_FOCUS_LOST);
    }
}

}  // namespace

bool Message(const std::string& title, const std::string& text, bool question) {
    if (!question) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), g_window);
        ForgetFocusChange();
        return true;
    }
    static constexpr SDL_MessageBoxButtonData kButtons[] = {{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes"},
                                                            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No"}};
    const SDL_MessageBoxData data{SDL_MESSAGEBOX_INFORMATION, g_window, title.c_str(), text.c_str(),
                                  static_cast<int>(std::size(kButtons)), kButtons, nullptr};
    int answer = 1;
    SDL_ShowMessageBox(&data, &answer);
    ForgetFocusChange();
    return answer != 0;
}

}  // namespace s3re::platform
