// platform.h on Windows, with Windows' real headers: here to try the portable
// program where the original can be compared with it. Another system gets another
// file like this one.

#include "platform/platform.h"

#include <windows.h>
#include <windowsx.h>

#include <dwmapi.h>
#include <mmsystem.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <utility>

namespace s3re::platform {

namespace {

HWND g_window = nullptr;
std::deque<Event> g_events;  // (the main thread's)
HCURSOR g_pointer = nullptr;
std::atomic<bool> g_active{false};

std::mutex g_pictureLock;
Size g_picture{640, 480};
std::vector<std::uint16_t> g_last;  // what Show got, for WM_PAINT

// Where the picture lies in the window.
RECT PictureArea() {
    RECT client{};
    GetClientRect(g_window, &client);
    const double scale = (std::min)(static_cast<double>(client.right) / g_picture.width,
                                    static_cast<double>(client.bottom) / g_picture.height);
    const int width = static_cast<int>(g_picture.width * scale + 0.5);
    const int height = static_cast<int>(g_picture.height * scale + 0.5);
    const int left = (client.right - width) / 2;
    const int top = (client.bottom - height) / 2;
    return {left, top, left + width, top + height};
}

void ToPicture(int* x, int* y) {
    const RECT area = PictureArea();
    if (area.right <= area.left || area.bottom <= area.top) {
        return;
    }
    *x = std::clamp((*x - static_cast<int>(area.left)) * g_picture.width / static_cast<int>(area.right - area.left), 0,
                    g_picture.width - 1);
    *y = std::clamp((*y - static_cast<int>(area.top)) * g_picture.height / static_cast<int>(area.bottom - area.top), 0,
                    g_picture.height - 1);
}

struct BitmapInfo {
    BITMAPINFOHEADER header;
    DWORD masks[3];
};

void Paint(HDC dc) {
    if (g_last.empty()) {
        return;
    }
    BitmapInfo info{};
    info.header.biSize = sizeof(info.header);
    info.header.biWidth = g_picture.width;
    info.header.biHeight = -g_picture.height;
    info.header.biPlanes = 1;
    info.header.biBitCount = 16;
    info.header.biCompression = BI_BITFIELDS;
    info.masks[0] = 0xf800;
    info.masks[1] = 0x07e0;
    info.masks[2] = 0x001f;
    const RECT area = PictureArea();
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, area.left, area.top, area.right - area.left, area.bottom - area.top, 0, 0, g_picture.width,
                  g_picture.height, g_last.data(), reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS, SRCCOPY);
}

void AddMouse(EventKind kind, LPARAM position, std::uint32_t button, bool down) {
    Event event{kind};
    event.x = GET_X_LPARAM(position);
    event.y = GET_Y_LPARAM(position);
    ToPicture(&event.x, &event.y);
    event.code = button;
    event.down = down;
    g_events.push_back(event);
}

// Where a crash was, on the error output: offsets into the program (its .map file has
// the functions).
LONG WINAPI ReportCrash(EXCEPTION_POINTERS* exception) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::fprintf(stderr, "s3re: crash %08lx at +%llx, address %llx; callers", exception->ExceptionRecord->ExceptionCode,
                 static_cast<unsigned long long>(
                     reinterpret_cast<std::uintptr_t>(exception->ExceptionRecord->ExceptionAddress) - base),
                 static_cast<unsigned long long>(exception->ExceptionRecord->ExceptionInformation[1]));
    CONTEXT context = *exception->ContextRecord;
    for (int k = 0; k < 40 && context.Rip != 0; ++k) {
        DWORD64 image = 0;
        const auto function = RtlLookupFunctionEntry(context.Rip, &image, nullptr);
        if (function == nullptr) {
            context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
            context.Rsp += sizeof(DWORD64);
        } else {
            void* data = nullptr;
            DWORD64 frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, context.Rip, function, &context, &data, &frame, nullptr);
        }
        if (context.Rip - base < 0x10000000) {
            std::fprintf(stderr, " +%llx", static_cast<unsigned long long>(context.Rip - base));
        }
    }
    std::fputc('\n', stderr);
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}
[[maybe_unused]] const auto g_previousFilter = SetUnhandledExceptionFilter(&ReportCrash);

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_MOUSEMOVE: AddMouse(EventKind::MouseMove, lParam, 0, false); return 0;
        case WM_LBUTTONDOWN: AddMouse(EventKind::MouseButton, lParam, 0, true); return 0;
        case WM_LBUTTONUP: AddMouse(EventKind::MouseButton, lParam, 0, false); return 0;
        case WM_RBUTTONDOWN: AddMouse(EventKind::MouseButton, lParam, 1, true); return 0;
        case WM_RBUTTONUP: AddMouse(EventKind::MouseButton, lParam, 1, false); return 0;
        case WM_MBUTTONDOWN: AddMouse(EventKind::MouseButton, lParam, 2, true); return 0;
        case WM_MBUTTONUP: AddMouse(EventKind::MouseButton, lParam, 2, false); return 0;
        case WM_INPUT: {
            RAWINPUT input{};
            UINT size = sizeof(input);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &input, &size,
                                sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1) &&
                input.header.dwType == RIM_TYPEMOUSE && (input.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0 &&
                (input.data.mouse.lLastX != 0 || input.data.mouse.lLastY != 0)) {
                Event event{EventKind::MouseDelta};
                event.x = input.data.mouse.lLastX;
                event.y = input.data.mouse.lLastY;
                g_events.push_back(event);
            }
            break;
        }
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP: {
            Event event{EventKind::Key};
            event.code = static_cast<std::uint32_t>(wParam);
            event.down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
            event.repeated = event.down && (lParam & (1 << 30)) != 0;
            event.scanCode = static_cast<std::uint32_t>(lParam >> 16) & 0x1ff;
            g_events.push_back(event);
            if (message == WM_SYSKEYDOWN && wParam == VK_F4) {
                break;  // (closes the window)
            }
            return 0;
        }
        case WM_CHAR: {
            Event event{EventKind::Character};
            event.code = static_cast<std::uint32_t>(wParam);
            g_events.push_back(event);
            return 0;
        }
        case WM_ACTIVATEAPP: {
            g_active = wParam != 0;
            Event event{EventKind::Active};
            event.down = wParam != 0;
            g_events.push_back(event);
            return 0;
        }
        case WM_CLOSE: g_events.push_back(Event{EventKind::Close}); return 0;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(g_pointer);
                return TRUE;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            const HDC dc = BeginPaint(window, &paint);
            const std::lock_guard guard(g_pictureLock);
            Paint(dc);
            EndPaint(window, &paint);
            return 0;
        }
        default: break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

std::wstring Wide(const std::string& utf8) {
    std::wstring wide(utf8.size() + 1, L'\0');
    wide.resize(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                                                             wide.data(), static_cast<int>(wide.size()))));
    return wide;
}

}  // namespace

bool Open(const std::string& title) {
    SetProcessDPIAware();
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = &WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    g_pointer = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = L"s3re";
    windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassW(&windowClass);
    RECT area{0, 0, g_picture.width, g_picture.height};
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    g_window = CreateWindowExW(0, windowClass.lpszClassName, Wide(title).c_str(), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                               CW_USEDEFAULT, CW_USEDEFAULT, area.right - area.left, area.bottom - area.top, nullptr,
                               nullptr, windowClass.hInstance, nullptr);
    if (g_window == nullptr) {
        return false;
    }
    const RAWINPUTDEVICE mouse{1, 2, 0, g_window};  // (a mouse, for its movement at the screen's edge)
    RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
    SetForegroundWindow(g_window);
    return true;
}

void Close() {
    if (g_window != nullptr) {
        DestroyWindow(g_window);
        g_window = nullptr;
    }
}

void SetSize(Size picture, bool fullScreen) {
    {
        const std::lock_guard guard(g_pictureLock);
        g_picture = picture;
        g_last.clear();
    }
    const DWORD style = fullScreen ? WS_POPUP | WS_VISIBLE : WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    SetWindowLongPtrW(g_window, GWL_STYLE, static_cast<LONG_PTR>(style));
    if (fullScreen) {
        const Size screen = ScreenSize();
        SetWindowPos(g_window, HWND_TOP, 0, 0, screen.width, screen.height, SWP_FRAMECHANGED);
    } else {
        RECT area{0, 0, picture.width, picture.height};
        AdjustWindowRect(&area, style, FALSE);
        SetWindowPos(g_window, nullptr, 0, 0, area.right - area.left, area.bottom - area.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

Size ScreenSize() { return {GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)}; }

bool IsActive() { return g_active; }

bool Poll(Event* event) {
    MSG message;
    while (g_events.empty() && PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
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
        const HDC dc = GetDC(g_window);
        Paint(dc);
        ReleaseDC(g_window, dc);
    }
}

void WaitForRefresh() { DwmFlush(); }

namespace {

HCURSOR CursorOf(const PointerPicture& picture) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = picture.width;
    info.bmiHeader.biHeight = -picture.height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* memory = nullptr;
    ICONINFO icon{};
    icon.xHotspot = static_cast<DWORD>(picture.hotX);
    icon.yHotspot = static_cast<DWORD>(picture.hotY);
    icon.hbmColor = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &memory, nullptr, 0);
    icon.hbmMask = CreateBitmap(picture.width, picture.height, 1, 1, nullptr);
    std::memcpy(memory, picture.pixels.data(), picture.pixels.size() * sizeof(std::uint32_t));
    const HCURSOR cursor = CreateIconIndirect(&icon);
    DeleteObject(icon.hbmColor);
    DeleteObject(icon.hbmMask);
    return cursor;
}

}  // namespace

void SetPointer(bool visible, const PointerPicture* picture) {
    static HCURSOR made = nullptr;
    const HCURSOR before = made;
    made = visible && picture != nullptr ? CursorOf(*picture) : nullptr;
    g_pointer = !visible ? nullptr : made != nullptr ? made : LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    SetCursor(g_pointer);
    if (before != nullptr) {
        DestroyIcon(before);
    }
}

void HoldPointer(bool hold) {
    POINT point{};
    GetCursorPos(&point);
    const RECT here{point.x, point.y, point.x + 1, point.y + 1};
    ClipCursor(hold ? &here : nullptr);
}

void PointerPosition(int* x, int* y) {
    POINT point{};
    GetCursorPos(&point);
    ScreenToClient(g_window, &point);
    *x = point.x;
    *y = point.y;
    ToPicture(x, y);
}

// ---------------------------------------------------------------------------
// Sound
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kBlocks = 4;
constexpr std::size_t kBlockFrames = 441;  // 10 ms

class WaveOutput final : public SoundOutput {
public:
    explicit WaveOutput(FillSound fill) : fill_(std::move(fill)) {}

    bool Start() {
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 2, 44100, 44100 * 4, 4, 16, 0};
        played_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (waveOutOpen(&device_, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(played_), 0, CALLBACK_EVENT) !=
            MMSYSERR_NOERROR) {
            device_ = nullptr;
            return false;
        }
        for (std::size_t k = 0; k < kBlocks; ++k) {
            headers_[k].lpData = reinterpret_cast<LPSTR>(blocks_[k].data());
            headers_[k].dwBufferLength = sizeof(blocks_[k]);
            waveOutPrepareHeader(device_, &headers_[k], sizeof(WAVEHDR));
            headers_[k].dwFlags |= WHDR_DONE;
        }
        thread_ = std::thread([this] { Run(); });
        return true;
    }

    ~WaveOutput() override {
        stop_ = true;
        if (thread_.joinable()) {
            SetEvent(played_);
            thread_.join();
        }
        if (device_ != nullptr) {
            waveOutReset(device_);
            for (WAVEHDR& header : headers_) {
                waveOutUnprepareHeader(device_, &header, sizeof(WAVEHDR));
            }
            waveOutClose(device_);
        }
        CloseHandle(played_);
    }

private:
    void Run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        for (std::size_t next = 0; !stop_;) {
            if ((headers_[next].dwFlags & WHDR_DONE) == 0) {
                WaitForSingleObject(played_, INFINITE);
                continue;
            }
            fill_(blocks_[next].data(), kBlockFrames);
            headers_[next].dwFlags &= ~static_cast<DWORD>(WHDR_DONE);
            if (waveOutWrite(device_, &headers_[next], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                headers_[next].dwFlags |= WHDR_DONE;
                Sleep(10);
            }
            next = (next + 1) % kBlocks;
        }
    }

    FillSound fill_;
    HWAVEOUT device_ = nullptr;
    HANDLE played_ = nullptr;
    std::array<WAVEHDR, kBlocks> headers_{};
    std::array<std::array<std::int16_t, kBlockFrames * 2>, kBlocks> blocks_{};
    std::atomic<bool> stop_{false};
    std::thread thread_;
};

}  // namespace

SoundOutput* OpenSound(FillSound fill) {
    auto* const output = new WaveOutput(std::move(fill));
    if (!output->Start()) {
        delete output;
        return nullptr;
    }
    return output;
}

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------

namespace {

// Each letter is drawn by itself in white on black and copied.
class WindowsFont final : public Font {
public:
    explicit WindowsFont(const FontWish& wish) {
        if (!wish.systemDefault) {
            LOGFONTA font{};
            font.lfHeight = wish.height;
            font.lfWeight = wish.bold ? FW_BOLD : FW_DONTCARE;
            font.lfItalic = wish.italic ? 1 : 0;
            font.lfCharSet = DEFAULT_CHARSET;
            strcpy_s(font.lfFaceName, wish.face.substr(0, LF_FACESIZE - 1).c_str());
            font_ = CreateFontIndirectA(&font);
        }
        if (font_ == nullptr) {
            font_ = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        }
        dc_ = CreateCompatibleDC(nullptr);
        SelectObject(dc_, font_);
        TEXTMETRICA metrics{};
        GetTextMetricsA(dc_, &metrics);
        metrics_ = {metrics.tmHeight, metrics.tmAscent, metrics.tmDescent, metrics.tmExternalLeading,
                    metrics.tmAveCharWidth, metrics.tmMaxCharWidth, metrics.tmAscent + 1, 1, metrics.tmOverhang};
        FindUnderline();
        FindPairs(metrics.tmHeight - metrics.tmInternalLeading);
    }
    ~WindowsFont() override {
        DeleteDC(dc_);
        DeleteObject(font_);
    }

    const FontMetrics& Metrics() const override { return metrics_; }

    int PairSpace(unsigned char first, unsigned char second) const override {
        const auto found = pairs_.find({first, second});
        return found == pairs_.end() ? 0 : found->second;
    }
    const Glyph& Shape(unsigned char character, bool smooth) override {
        const std::lock_guard guard(lock_);
        const auto [it, added] = shapes_[smooth ? 1 : 0].try_emplace(character);
        if (added) {
            Draw(character, smooth, &it->second);
        }
        return it->second;
    }

private:
    std::map<std::pair<WORD, WORD>, int> pairs_;

    // The spacing of letter pairs as DrawTextA has it: from the font's own units, scaled to
    // the real size of the letters (GetKerningPairsA at this size scales to the size asked
    // for: up to a pixel off in small fonts), and none next to typographic quotes.
    void FindPairs(int size) {
        OUTLINETEXTMETRICA outline{};
        if (GetOutlineTextMetricsA(dc_, sizeof(outline), &outline) == 0 || outline.otmEMSquare == 0) {
            return;
        }
        const int units = static_cast<int>(outline.otmEMSquare);
        LOGFONTA font{};
        GetObjectA(font_, sizeof(font), &font);
        font.lfHeight = -units;
        font.lfWidth = 0;
        const HFONT full = CreateFontIndirectA(&font);
        const HGDIOBJ before = SelectObject(dc_, full);
        std::vector<KERNINGPAIR> pairs(GetKerningPairsA(dc_, 0, nullptr));
        const DWORD count = pairs.empty() ? 0 : GetKerningPairsA(dc_, static_cast<DWORD>(pairs.size()), pairs.data());
        SelectObject(dc_, before);
        DeleteObject(full);
        const auto isQuote = [](WORD letter) { return letter >= 0x91 && letter <= 0x94; };  // raw-ok: code page 1252
        for (DWORD k = 0; k < count; ++k) {
            if (!isQuote(pairs[k].wFirst) && !isQuote(pairs[k].wSecond)) {
                pairs_[{pairs[k].wFirst, pairs[k].wSecond}] =
                    static_cast<int>(std::lround(static_cast<double>(pairs[k].iKernAmount) * size / units));
            }
        }
    }

    // Where the font's underline is: by drawing an underlined space.
    void FindUnderline() {
        LOGFONTA font{};
        GetObjectA(font_, sizeof(font), &font);
        font.lfUnderline = 1;
        const HFONT underlined = CreateFontIndirectA(&font);
        const HBITMAP bitmap = CreateBitmap(32, metrics_.height, 1, 1, nullptr);
        const HGDIOBJ bitmapBefore = SelectObject(dc_, bitmap);
        const HGDIOBJ fontBefore = SelectObject(dc_, underlined);
        PatBlt(dc_, 0, 0, 32, metrics_.height, BLACKNESS);
        SetTextColor(dc_, RGB(255, 255, 255));
        SetBkColor(dc_, RGB(0, 0, 0));
        TextOutA(dc_, 0, 0, " ", 1);
        int first = metrics_.height;
        int end = 0;
        for (int y = 0; y < metrics_.height; ++y) {
            if (GetPixel(dc_, 1, y) != 0) {
                first = (std::min)(first, y);
                end = y + 1;
            }
        }
        if (first < end) {
            metrics_.underlineTop = first;
            metrics_.underlineHeight = end - first;
        }
        SelectObject(dc_, fontBefore);
        SelectObject(dc_, bitmapBefore);
        DeleteObject(underlined);
        DeleteObject(bitmap);
    }

    void Draw(unsigned char character, bool smooth, Glyph* glyph) {
        const char text = static_cast<char>(character);
        SIZE size{};
        GetTextExtentPoint32A(dc_, &text, 1, &size);
        glyph->advance = size.cx;
        const int margin = metrics_.height;
        const int width = size.cx + 2 * margin;
        const int height = metrics_.height;
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colours[2];
        } info{};
        info.header.biSize = sizeof(info.header);
        info.header.biWidth = width;
        info.header.biHeight = -height;
        info.header.biPlanes = 1;
        info.header.biBitCount = smooth ? 32 : 1;
        info.colours[1] = {255, 255, 255, 0};
        void* memory = nullptr;
        const HBITMAP bitmap =
            CreateDIBSection(dc_, reinterpret_cast<BITMAPINFO*>(&info), DIB_RGB_COLORS, &memory, nullptr, 0);
        const HGDIOBJ before = SelectObject(dc_, bitmap);
        SetTextColor(dc_, RGB(255, 255, 255));
        SetBkColor(dc_, RGB(0, 0, 0));
        SetBkMode(dc_, TRANSPARENT);
        TextOutA(dc_, margin, 0, &text, 1);
        GdiFlush();
        const auto* const bytes = static_cast<const std::uint8_t*>(memory);
        const auto covered = [&](int x, int y) -> int {
            if (smooth) {
                const std::uint8_t* const pixel = bytes + (y * width + x) * 4;
                return (pixel[0] + pixel[1] + pixel[2]) / 3;
            }
            return (bytes[y * ((width + 31) / 32 * 4) + x / 8] & (0x80 >> (x % 8))) != 0 ? 255 : 0;
        };
        int left = width;
        int right = 0;
        int top = height;
        int bottom = 0;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (covered(x, y) != 0) {
                    left = (std::min)(left, x);
                    right = (std::max)(right, x + 1);
                    top = (std::min)(top, y);
                    bottom = (std::max)(bottom, y + 1);
                }
            }
        }
        if (left < right) {
            glyph->left = left - margin;
            glyph->top = top;
            glyph->width = right - left;
            glyph->height = bottom - top;
            for (int y = top; y < bottom; ++y) {
                for (int x = left; x < right; ++x) {
                    glyph->coverage.push_back(static_cast<std::uint8_t>(covered(x, y)));
                }
            }
        }
        SelectObject(dc_, before);
        DeleteObject(bitmap);
    }

    HFONT font_ = nullptr;
    HDC dc_ = nullptr;
    FontMetrics metrics_{};
    std::mutex lock_;
    std::map<unsigned char, Glyph> shapes_[2];
};

}  // namespace

Font* OpenFont(const FontWish& wish) { return new WindowsFont(wish); }

namespace {

std::string UserFormat(LCTYPE type) {
    char text[80] = {};
    GetLocaleInfoA(LOCALE_USER_DEFAULT, type, text, sizeof(text));
    return text;
}

}  // namespace

std::string DatePattern() { return UserFormat(LOCALE_SSHORTDATE); }
std::string TimePattern() { return UserFormat(LOCALE_STIMEFORMAT); }
std::string DecimalSign() { return UserFormat(LOCALE_SDECIMAL); }

Zone LocalZone() {
    _tzset();
    Zone zone{};
    int daylight = 0;
    _get_timezone(&zone.secondsWest);
    _get_daylight(&daylight);
    _get_dstbias(&zone.daylightBias);
    zone.hasDaylight = daylight != 0;
    for (int k = 0; k < 2; ++k) {
        char name[64] = {};
        std::size_t size = 0;
        if (_get_tzname(&size, name, sizeof(name), k) == 0) {
            zone.names[k] = name;
        }
    }
    return zone;
}

bool LocalTime(std::int64_t seconds, std::tm* fields) {
    const __time64_t time = seconds;
    return _localtime64_s(fields, &time) == 0;
}

bool OpenDocument(const std::string& path) {
    constexpr INT_PTR kLastError = 32;  // (ShellExecuteW's answer above it: it worked)
    return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", Wide(path).c_str(), nullptr, nullptr,
                                                   SW_SHOWDEFAULT)) > kLastError;
}

bool Message(const std::string& title, const std::string& text, bool question) {
    return MessageBoxW(g_window, Wide(text).c_str(), Wide(title).c_str(), question ? MB_YESNO : MB_OK) != IDNO;
}

}  // namespace s3re::platform
