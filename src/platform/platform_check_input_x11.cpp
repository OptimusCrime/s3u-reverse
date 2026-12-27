// platform_check.h on Linux: key presses and mouse movements made by the X server (XTest),
// and what its screen shows. tools/check_platform.py runs it in a server of its own.
//
// That server (Xvfb) has no window manager, and SDL's windows ask one for everything a user's
// desktop does: the whole screen, the focus, the window's x. So the smallest one that does
// these three is here too; it ends with the check.

#include "platform/platform_check.h"

#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <X11/extensions/Xfixes.h>

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace s3re::platform_check {

namespace {

// ---------------------------------------------------------------------------
// The window manager
// ---------------------------------------------------------------------------

struct Place {
    int x;
    int y;
    unsigned width;
    unsigned height;
};

class WindowManager {
public:
    // Null: the screen has one already.
    static WindowManager* Start() {
        Display* const display = XOpenDisplay(nullptr);
        if (display == nullptr) {
            return nullptr;
        }
        auto* const manager = new WindowManager(display);
        if (XGetSelectionOwner(display, manager->AtomOf("_NET_WM_CM_S0")) != None || manager->IsManaged()) {
            return nullptr;
        }
        manager->Announce();
        std::thread([manager] { manager->Run(); }).detach();
        return manager;
    }

private:
    explicit WindowManager(Display* display) : display_(display), root_(DefaultRootWindow(display)) {}

    ::Atom AtomOf(const char* name) { return XInternAtom(display_, name, False); }

    bool IsManaged() {
        ::Atom type = None;
        int format = 0;
        unsigned long count = 0;
        unsigned long left = 0;
        unsigned char* data = nullptr;
        XGetWindowProperty(display_, root_, AtomOf("_NET_SUPPORTING_WM_CHECK"), 0, 1, False, XA_WINDOW, &type, &format,
                           &count, &left, &data);
        XFree(data);
        return count != 0;
    }

    void Announce() {
        XSetErrorHandler([](Display*, XErrorEvent*) { return 0; });  // (windows that are gone already)
        XSelectInput(display_, root_, SubstructureRedirectMask | SubstructureNotifyMask);
        const Window self = XCreateSimpleWindow(display_, root_, -1, -1, 1, 1, 0, 0, 0);
        for (const Window window : {root_, self}) {
            XChangeProperty(display_, window, AtomOf("_NET_SUPPORTING_WM_CHECK"), XA_WINDOW, 32, PropModeReplace,
                            reinterpret_cast<const unsigned char*>(&self), 1);
        }
        const ::Atom supported[] = {AtomOf("_NET_SUPPORTING_WM_CHECK"), AtomOf("_NET_WM_STATE"),
                                    AtomOf("_NET_WM_STATE_FULLSCREEN"), AtomOf("_NET_ACTIVE_WINDOW")};
        XChangeProperty(display_, root_, AtomOf("_NET_SUPPORTED"), XA_ATOM, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(supported), static_cast<int>(std::size(supported)));
        XSync(display_, False);
    }

    void Focus(Window window) {
        XRaiseWindow(display_, window);
        XSetInputFocus(display_, window, RevertToPointerRoot, CurrentTime);
        XChangeProperty(display_, root_, AtomOf("_NET_ACTIVE_WINDOW"), XA_WINDOW, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(&window), 1);
    }

    void SetFullScreen(Window window, bool full) {
        const ::Atom state = AtomOf("_NET_WM_STATE_FULLSCREEN");
        if (full && before_.count(window) == 0) {
            XWindowAttributes now{};
            XGetWindowAttributes(display_, window, &now);
            before_[window] = {now.x, now.y, static_cast<unsigned>(now.width), static_cast<unsigned>(now.height)};
            XMoveResizeWindow(display_, window, 0, 0, static_cast<unsigned>(DisplayWidth(display_, 0)),
                              static_cast<unsigned>(DisplayHeight(display_, 0)));
        } else if (!full && before_.count(window) != 0) {
            const Place place = before_[window];
            before_.erase(window);
            XMoveResizeWindow(display_, window, place.x, place.y, place.width, place.height);
        }
        XChangeProperty(display_, window, AtomOf("_NET_WM_STATE"), XA_ATOM, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(&state), full ? 1 : 0);
    }

    void OnMessage(const XClientMessageEvent& message) {
        if (message.message_type == AtomOf("_NET_ACTIVE_WINDOW")) {
            Focus(message.window);
        } else if (message.message_type == AtomOf("_NET_WM_STATE")) {
            const auto fullScreen = static_cast<long>(AtomOf("_NET_WM_STATE_FULLSCREEN"));
            if (message.data.l[1] == fullScreen || message.data.l[2] == fullScreen) {
                constexpr long kToggle = 2;
                const bool isFull = before_.count(message.window) != 0;
                SetFullScreen(message.window, message.data.l[0] == kToggle ? !isFull : message.data.l[0] != 0);
            }
        }
    }

    void Run() {
        for (;;) {
            XEvent event;
            XNextEvent(display_, &event);
            switch (event.type) {
                case MapRequest: {
                    const Window window = event.xmaprequest.window;
                    XMapWindow(display_, window);
                    shown_.push_back(window);
                    Focus(window);
                    break;
                }
                case UnmapNotify:
                case DestroyNotify: {
                    const Window window = event.type == UnmapNotify ? event.xunmap.window : event.xdestroywindow.window;
                    const auto gone = std::find(shown_.begin(), shown_.end(), window);
                    if (gone != shown_.end()) {
                        shown_.erase(gone);
                        if (!shown_.empty()) {
                            Focus(shown_.back());
                        }
                    }
                    break;
                }
                case ConfigureRequest: {
                    const XConfigureRequestEvent& wish = event.xconfigurerequest;
                    XWindowChanges changes{wish.x, wish.y, wish.width, wish.height, wish.border_width, wish.above,
                                           wish.detail};
                    if (before_.count(wish.window) == 0) {
                        XConfigureWindow(display_, wish.window, static_cast<unsigned>(wish.value_mask), &changes);
                    }
                    break;
                }
                case ClientMessage: OnMessage(event.xclient); break;
                default: break;
            }
        }
    }

    Display* display_;
    Window root_;
    std::vector<Window> shown_;
    std::map<Window, Place> before_;  // the windows that cover the screen, and where they were
};

// ---------------------------------------------------------------------------
// The keyboard and the screen
// ---------------------------------------------------------------------------

Display* Screen() {
    static Display* const display = [] {
        XInitThreads();
        WindowManager::Start();
        return XOpenDisplay(nullptr);
    }();
    return display;
}
std::mutex g_lock;  // (keys come from a thread of their own while a message is shown)

// The kernel's numbers of the extended keys; X adds 8 to all of them. The others are the PC
// keyboard's own numbers.
constexpr std::pair<std::uint32_t, unsigned> kExtendedKeys[] = {
    {0x11c, 96},  {0x11d, 97},  {0x135, 98},  {0x137, 99},  {0x138, 100}, {0x145, 69},  {0x147, 102},
    {0x148, 103}, {0x149, 104}, {0x14b, 105}, {0x14d, 106}, {0x14f, 107}, {0x150, 108}, {0x151, 109},
    {0x152, 110}, {0x153, 111}, {0x15b, 125}, {0x15c, 126}, {0x15d, 127}};
constexpr unsigned kFirstKeyOfX = 8;

unsigned KeyOf(std::uint32_t scanCode) {
    for (const auto& [code, key] : kExtendedKeys) {
        if (code == scanCode) {
            return key + kFirstKeyOfX;
        }
    }
    return scanCode + kFirstKeyOfX;
}

Window FocusedWindow() {
    Window window = None;
    int revert = 0;
    XGetInputFocus(Screen(), &window, &revert);
    return window == PointerRoot ? None : window;
}

}  // namespace

// (On a screen of its own every window is ours.)
bool IsInFront() {
    const std::lock_guard guard(g_lock);
    return FocusedWindow() != None;
}

bool PressKey(std::uint32_t scanCode, bool down) {
    if (!IsInFront()) {
        return false;
    }
    const std::lock_guard guard(g_lock);
    XTestFakeKeyEvent(Screen(), KeyOf(scanCode), down ? True : False, CurrentTime);
    XSync(Screen(), False);
    return true;
}

bool MoveMouse(int x, int y) {
    const std::lock_guard guard(g_lock);
    XTestFakeRelativeMotionEvent(Screen(), x, y, CurrentTime);
    XSync(Screen(), False);
    return true;
}

bool PressButton(int button, bool down) {
    constexpr unsigned kButtons[] = {Button1, Button3, Button2};
    const std::lock_guard guard(g_lock);
    XTestFakeButtonEvent(Screen(), kButtons[button], down ? True : False, CurrentTime);
    XSync(Screen(), False);
    return true;
}

void PutPointer(int x, int y) {
    const std::lock_guard guard(g_lock);
    XTestFakeMotionEvent(Screen(), 0, x, y, CurrentTime);
    XSync(Screen(), False);
}

void WherePointer(int* x, int* y) {
    const std::lock_guard guard(g_lock);
    Window root = None;
    Window child = None;
    int insideX = 0;
    int insideY = 0;
    unsigned buttons = 0;
    XQueryPointer(Screen(), DefaultRootWindow(Screen()), &root, &child, x, y, &insideX, &insideY, &buttons);
}

std::string DescribePointer() {
    const std::lock_guard guard(g_lock);
    XFixesCursorImage* const image = XFixesGetCursorImage(Screen());
    std::uint32_t sum = 0;
    bool seen = false;
    for (int k = 0; k < image->width * image->height; ++k) {
        const auto pixel = static_cast<std::uint32_t>(image->pixels[k]);
        const std::uint32_t covered = pixel >> 24;
        seen = seen || covered != 0;
        std::uint32_t onGrey = 0;  // (the colours are multiplied by the coverage already)
        for (int shift = 16; shift >= 0; shift -= 8) {
            onGrey = onGrey << 8 | ((pixel >> shift & 0xff) + 128 * (255 - covered) / 255);
        }
        sum = sum * 31 + onGrey;
    }
    char text[120];
    std::snprintf(text, sizeof(text), "%dx%d hot %d,%d pixels %08x", image->width, image->height, image->xhot, image->yhot,
                  sum);
    XFree(image);
    return seen ? text : "hidden";
}

bool CloseWindow() {
    const std::lock_guard guard(g_lock);
    const Window window = FocusedWindow();
    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = XInternAtom(Screen(), "WM_PROTOCOLS", False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = static_cast<long>(XInternAtom(Screen(), "WM_DELETE_WINDOW", False));
    XSendEvent(Screen(), window, False, NoEventMask, &event);
    XSync(Screen(), False);
    return window != None;
}

std::vector<std::uint32_t> ReadScreen(int* width, int* height) {
    const std::lock_guard guard(g_lock);
    *width = DisplayWidth(Screen(), 0);
    *height = DisplayHeight(Screen(), 0);
    XImage* const image = XGetImage(Screen(), DefaultRootWindow(Screen()), 0, 0, static_cast<unsigned>(*width),
                                    static_cast<unsigned>(*height), AllPlanes, ZPixmap);
    std::vector<std::uint32_t> pixels;
    for (int y = 0; y < *height; ++y) {
        for (int x = 0; x < *width; ++x) {
            pixels.push_back(static_cast<std::uint32_t>(XGetPixel(image, x, y)) & 0xffffff);
        }
    }
    XDestroyImage(image);
    return pixels;
}

}  // namespace s3re::platform_check
